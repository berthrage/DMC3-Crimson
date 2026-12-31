#include "CrimsonMouseMenu.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../ThirdParty/ImGui/imgui.h"
#include "Core/Core.hpp"
#include "Global.hpp"
#include "CrimsonButtonPrompts.hpp"
#include "CrimsonMenuInput.hpp"
#include "CrimsonMouse.hpp"
#include "CrimsonTitleScreen.hpp"
#include "Vars.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonUltrawide.hpp"
#include "DMC3Input.hpp"
#include "Config.hpp"
#include "CrimsonReversedCalls.hpp"
#include "Utility/Detour.hpp"

namespace CrimsonMouseMenu {
bool g_showMenuRectsWindow = false;
bool g_showMenuMeshes = false;

namespace {

// dmc3.exe+553038 / +55303C, the bind masks the menus test their input against.
constexpr uintptr_t CONFIRM_MASK_OFFSET = 0x553038;
constexpr uintptr_t CANCEL_MASK_OFFSET  = 0x55303C;
constexpr uintptr_t INFO_MASK_OFFSET    = 0x55302C;

constexpr int WHEEL_QUEUE_SIZE = 64;
constexpr int RECT_CAPACITY    = 64;

uint64_t s_held        = 0;
uint64_t s_pressed     = 0;
uint64_t s_cancelHeld  = 0;
uint64_t s_cancelPressed = 0;
bool s_leftPressed     = false;
bool s_wasFocused      = false;
bool s_menuActive      = false;
bool s_confirmEdge     = false;
bool s_textCancel      = false;

bool s_buttonHeld[5]       = {};
bool s_buttonSuppressed[5] = {};

// One per MenuAction, in the same order.
constexpr int MENU_ACTION_COUNT = 5;
constexpr int MENU_ACTIONS[MENU_ACTION_COUNT] = {
	CrimsonInput::MENU_BIND_CONFIRM,
	CrimsonInput::MENU_BIND_BACK,
	CrimsonInput::MENU_BIND_TAB_L1,
	CrimsonInput::MENU_BIND_TAB_R1,
	CrimsonInput::MENU_BIND_INFO,
};
enum MenuAction { ACTION_CONFIRM, ACTION_BACK, ACTION_TAB_L1, ACTION_TAB_R1, ACTION_INFO };
bool s_actionWas[NUM_MENU_BINDS] = {};

long long s_wheelRemainder       = 0;
int s_wheelQueue[WHEEL_QUEUE_SIZE] = {};
int s_wheelHead                  = 0;
int s_wheelCount                 = 0;
int s_wheelPulse                 = 0;
bool s_pulsedLastFrame           = false;
bool s_wheelEligible             = false;
bool s_wheelOverflowLogged       = false;

constexpr uint32 PAD_UP_BIT    = 0x1000;
constexpr uint32 PAD_DOWN_BIT  = 0x4000;
constexpr uint32 PAD_LEFT_BIT  = 0x8000;
constexpr uint32 PAD_RIGHT_BIT = 0x2000;
constexpr uint32 PAD_L2_BIT    = 0x1;
constexpr uint32 PAD_R2_BIT    = 0x2;
constexpr uint32 PAD_L1_BIT    = 0x4;
constexpr uint32 PAD_R1_BIT    = 0x8;

struct ArrowWheelNotch {
	int screen;
	uint32 direction;
};

ArrowWheelNotch s_arrowWheelQueue[WHEEL_QUEUE_SIZE] = {};
int s_arrowWheelHead = 0;
int s_arrowWheelCount = 0;
uint32 s_arrowWheelPulse = 0;
int s_arrowWheelScreen = -1;
bool s_arrowWheelPulsedLastFrame = false;

// Same cadence as the pad repeat in ProcessMenuInput_sub_14032CDE0, real time since menus tick per rendered frame.
constexpr std::chrono::milliseconds ARROW_REPEAT_FIRST(500);
constexpr std::chrono::microseconds ARROW_REPEAT_EVERY(83333);

int s_arrowHoldScreen = -1;
int s_arrowHoldRow = -1;
int s_arrowHoldRole = 0;
uint32 s_arrowHoldBit = 0;
std::chrono::steady_clock::time_point s_arrowHoldNext{};
uint32 s_arrowPulse = 0;
int s_arrowPulseScreen = -1;
uint32 s_arrowRepeatPulse = 0;
int s_arrowRepeatScreen = -1;

uint32 s_tabPulse = 0;
int s_tabPulseScreen = -1;
uint32 s_sideTab = 0;
uint32 s_infoPulse = 0;
int s_infoPulseScreen = -1;

int s_stepScreen = -1;
int s_stepTarget = -1;
int s_stepLastRow = -1;
int s_stepCount = 0;
bool s_stepHorizontal = false;

void ClearStep() {
	s_stepScreen     = -1;
	s_stepTarget     = -1;
	s_stepLastRow    = -1;
	s_stepCount      = 0;
	s_stepHorizontal = false;
}

// FileSec tabs move one L1/R1 per animation, a click walks the highlight to the picked slot.
int s_tabStepScreen   = -1;
int s_tabStepTarget   = -1;
int s_tabStepLastSlot = -1;
int s_tabStepCount    = 0;

void ClearTabStep() {
	s_tabStepScreen   = -1;
	s_tabStepTarget   = -1;
	s_tabStepLastSlot = -1;
	s_tabStepCount    = 0;
}

int s_currentUpdateScreen = -1;

struct MenuTextRect {
	int32 x;
	int32 y;
	int32 width;
	int32 height;
	uint32 caller;
};

MenuTextRect s_captured[RECT_CAPACITY] = {};
MenuTextRect s_drawn[RECT_CAPACITY]    = {};
int s_capturedCount = 0;
int s_drawnCount    = 0;

uint32_t Mask(uintptr_t offset) {
	return *reinterpret_cast<uint32_t*>(appBaseAddr + offset);
}

} // namespace

bool ImGuiMouseOpen() {
	return g_show || IsControlUIOpen() || g_showControllerRemap || g_showKeyboardConfig;
}

bool ImGuiGetsWheel() {
	return ImGuiMouseOpen();
}

bool MenuInputAllowed() {
	return appWindow
		&& GetForegroundWindow() == appWindow
		&& !ImGuiMouseOpen();
}

bool MenuActive() {
	return s_menuActive;
}

namespace {

// During gameplay, a recent menu pad read is our clue that a page is up.
// The caller filter is coarse, so some gameplay reads can slip through.
bool InMenuScene(bool menuSeen) {
	if (g_scene == SCENE::GAME) {
		return menuSeen && !InCutscene();
	}

	return g_scene == SCENE::MAIN
		|| g_scene == SCENE::MISSION_SELECT
		|| g_scene == SCENE::MISSION_START
		|| g_scene == SCENE::MISSION_RESULT
		|| g_scene == SCENE::GAME_OVER;
}

bool ArrowScreenAtMouse(int& outScreen, bool& outVertical);
bool WheelScreen(int& outScreen, bool& outHorizontal);
bool McAppliPromptOpen();
bool ScreenActiveRecently();
bool IsPromptSuppressed(int screen);

void PushWheel(int direction) {
	if (s_wheelCount >= WHEEL_QUEUE_SIZE) {
		return;
	}

	s_wheelQueue[(s_wheelHead + s_wheelCount) % WHEEL_QUEUE_SIZE] = direction;
	s_wheelCount++;
}

void PushArrowWheel(int screen, uint32 direction) {
	if (s_arrowWheelCount >= WHEEL_QUEUE_SIZE) {
		return;
	}

	auto& notch = s_arrowWheelQueue[(s_arrowWheelHead + s_arrowWheelCount) % WHEEL_QUEUE_SIZE];
	notch.screen    = screen;
	notch.direction = direction;
	s_arrowWheelCount++;
}

long long TakeWheelNotches() {
	s_wheelRemainder += static_cast<long long>(mouse.state.lZ);

	const long long notches = s_wheelRemainder / WHEEL_DELTA;
	s_wheelRemainder -= notches * WHEEL_DELTA;
	return notches;
}

// One notch per present at most, with a zero pulse in between.
// Anything queued while another screen was up is dropped.
void UpdateWheel(bool focused) {
	const bool pageActive   = CrimsonMenuInput::ConsumeOptionsPageActivity();
	const bool eligible     = (!ImGuiMouseOpen() && focused && pageActive);
	const bool baseEligible = (!ImGuiMouseOpen() && focused);

	int arrowScreen = -1;
	bool arrowVertical = false;
	const bool overArrow = baseEligible && ArrowScreenAtMouse(arrowScreen, arrowVertical);
	int rowScreen = -1;
	bool rowHorizontal = false;
	const bool overRows = baseEligible && !overArrow && !pageActive && WheelScreen(rowScreen, rowHorizontal);
	const long long notches = TakeWheelNotches();
	const long long wanted  = (notches < 0) ? -notches : notches;

	if (!baseEligible) {
		s_wheelRemainder      = 0;
		s_wheelHead           = 0;
		s_wheelCount          = 0;
		s_wheelPulse          = 0;
		s_pulsedLastFrame     = false;
		s_wheelOverflowLogged = false;
		s_wheelEligible       = false;
		s_arrowWheelHead      = 0;
		s_arrowWheelCount     = 0;
		s_arrowWheelPulse     = 0;
		s_arrowWheelScreen    = -1;
		s_arrowWheelPulsedLastFrame = false;
		s_arrowHoldScreen     = -1;
		s_arrowHoldBit        = 0;
		s_arrowHoldNext       = {};
		s_arrowRepeatPulse    = 0;
		s_arrowRepeatScreen   = -1;
		ClearStep();
		return;
	}

	const long long capped = (wanted > WHEEL_QUEUE_SIZE) ? WHEEL_QUEUE_SIZE : wanted;
	if (wanted > capped && !s_wheelOverflowLogged) {
		s_wheelOverflowLogged = true;
		Log("Menu mouse: wheel burst dropped %lld notches", wanted - capped);
	} else if (wanted == 0) {
		s_wheelOverflowLogged = false;
	}

	for (int i = 0; i < static_cast<int>(capped); i++) {
		if (overArrow) {
			PushArrowWheel(arrowScreen, arrowVertical
				? (notches > 0 ? PAD_UP_BIT : PAD_DOWN_BIT)
				: (notches > 0 ? PAD_RIGHT_BIT : PAD_LEFT_BIT));
		} else if (overRows) {
			PushArrowWheel(rowScreen, rowHorizontal
				? (notches > 0 ? PAD_LEFT_BIT : PAD_RIGHT_BIT)
				: (notches > 0 ? PAD_UP_BIT : PAD_DOWN_BIT));
		} else {
			PushWheel(notches > 0 ? 1 : -1);
		}
	}

	if (!eligible || !s_wheelEligible) {
		s_wheelHead           = 0;
		s_wheelCount          = 0;
		s_wheelPulse          = 0;
		s_pulsedLastFrame     = false;
		s_wheelOverflowLogged = false;
		s_wheelEligible       = eligible;
	} else if (s_pulsedLastFrame) {
		s_wheelPulse      = 0;
		s_pulsedLastFrame = false;
	} else if (s_wheelCount > 0) {
		s_wheelPulse = s_wheelQueue[s_wheelHead];
		s_wheelHead  = (s_wheelHead + 1) % WHEEL_QUEUE_SIZE;
		s_wheelCount--;
		s_pulsedLastFrame = true;

		if (s_wheelCount == 0) {
			s_wheelOverflowLogged = false;
		}
	} else {
		s_wheelPulse = 0;
	}

	if (!ScreenActiveRecently()) {
		s_arrowWheelHead = 0;
		s_arrowWheelCount = 0;
		s_arrowWheelPulse = 0;
		s_arrowWheelScreen = -1;
		s_arrowWheelPulsedLastFrame = false;
		s_arrowHoldScreen = -1;
		s_arrowHoldBit = 0;
		s_arrowHoldNext = {};
		s_arrowRepeatPulse = 0;
		s_arrowRepeatScreen = -1;
		ClearStep();
		ClearTabStep();
	} else if (s_arrowWheelPulsedLastFrame) {
		s_arrowWheelPulse = 0;
		s_arrowWheelScreen = -1;
		s_arrowWheelPulsedLastFrame = false;
	} else if (s_arrowWheelCount > 0) {
		const auto& notch = s_arrowWheelQueue[s_arrowWheelHead];
		s_arrowWheelPulse = notch.direction;
		s_arrowWheelScreen = notch.screen;
		s_arrowWheelHead  = (s_arrowWheelHead + 1) % WHEEL_QUEUE_SIZE;
		s_arrowWheelCount--;
		s_arrowWheelPulsedLastFrame = true;

		// A shared prompt can come up between queueing and delivery, don't move the parent's row.
		if (s_arrowWheelScreen >= 0 && IsPromptSuppressed(s_arrowWheelScreen)) {
			s_arrowWheelPulse  = 0;
			s_arrowWheelScreen = -1;
		}
	} else {
		s_arrowWheelPulse = 0;
		s_arrowWheelScreen = -1;
	}
}
} // namespace

namespace {

enum MenuScreen {
	MENU_SCREEN_YESNO,
	MENU_SCREEN_TITLE,
	MENU_SCREEN_OPTIONS,
	MENU_SCREEN_PAUSE,
	MENU_SCREEN_PAUSE_CONFIRM,
	MENU_SCREEN_MEMCARD_YESNO,
	MENU_SCREEN_COUNT
};

// Return addresses of the prompt text draws, index 0 is Yes and 1 is No.
struct PromptTextCallers {
	int screen;
	uint32 yesCaller;
	uint32 noCaller;
};

constexpr PromptTextCallers PROMPT_TEXT_CALLERS[] = {
	{ MENU_SCREEN_YESNO, 0x5005A, 0x500B4 },
	{ MENU_SCREEN_MEMCARD_YESNO, 0x297C39, 0x297C91 },
};

const PromptTextCallers* FindPromptCallers(int screen) {
	for (const auto& callers : PROMPT_TEXT_CALLERS) {
		if (callers.screen == screen) {
			return &callers;
		}
	}
	return nullptr;
}

const char* const SCREEN_NAMES[MENU_SCREEN_COUNT] = { "YESNO", "TITLE", "OPTIONS", "PAUSE", "PAUSE_CONFIRM", "MEMCARD_YESNO" };

// Generic CUID screens, all hooked at vtable slot 1.
struct GenericScreenDef {
	const char* name;
	uint32 updateRva;
	uint32 vtableRva;
	uint16 fixedOffset;
	uint8 fixedSize;
	uint32 fieldRva;
	uint32 gateRva;
	uint32 gateMask;
	uint8 fixedRows;
	uint8 shoulderBits;
};

bool IsFixedField(const GenericScreenDef& def) {
	return def.fixedOffset != 0 || def.fieldRva != 0;
}

constexpr GenericScreenDef GENERIC_SCREENS[] = {
	{ "CUID" "Bright",        0x27B340, 0x4E8E98, 0, 0 },
	{ "CUID" "Control",       0x2824D0, 0x4E92E8, 0x2E41, 1, 0, 0, 0, 17, 0 },
	{ "CUID" "CustomGun",     0x283D60, 0x4E93A0, 0x3D0C, 1, 0, 0, 0, 16, 0x3 },
	{ "CUID" "CustomGunV",    0x284F20, 0x4E9458, 0x3594, 4, 0, 0, 0, 2, 0x3 },
	// Game value 1..6 with row 0 unused, the highlight comes from CUIDCustomIndex_Refresh_sub_1402854F0.
	{ "CUID" "CustomIndex",   0x2856D0, 0x4E9510, 0x2904, 4, 0, 0, 0, 7, 0 },
	{ "CUID" "CustomIndexV",  0x2856D0, 0x4E9510, 0x2904, 4, 0, 0, 0, 7, 0 },
	{ "CUID" "CustomItem",    0x286E80, 0x4E95C8, 0x419C, 4, 0, 0, 0, 7, 0x3 },
	{ "CUID" "CustomSkill",   0x288280, 0x4E9680, 0x2E29, 1, 0, 0, 0, 4, 0xF },
	{ "CUID" "CustomWeapon",  0x28AF70, 0x4E9738, 0x419D, 1, 0, 0, 0, 8, 0xF },
	{ "CUID" "DemoDigest",    0x28DF80, 0x4E97F0, 0x3600, 4, 0, 0, 0, 2, 0 },
	{ "CUID" "ExtraInfo",     0x28EC80, 0x4E98A8, 0, 0 },
	{ "CUID" "Gallery",       0x290330, 0x4E9960, 0, 0, 0, 0, 0, 0, 0xC },
	{ "CUID" "GameOptions",   0x291820, 0x4E9A18, 0, 0 },
	{ "CUID" "GoldOrb",       0x292020, 0x4E9AD0, 0, 0 },
	{ "CUID" "Language",      0x296660, 0x4E9C48, 0x4C42, 1, 0, 0, 0, 8, 0 },
	{ "CUID" "MemoryCard",    0x299390, 0x4E9D98, 0, 4, 0xCF3310 + offsetof(CMcAppli, slot), 0xCF3310 + offsetof(CMcAppli, flags), 0x10000000, 10, 0 },
	{ "CUID" "MissionStart",  0x29BB40, 0x4E9F08, 0x2748, 4, 0, 0, 0, 3, 0 },
	{ "CUID" "MisSelect",     0x29A7B0, 0x4E9E50, 0x6297, 1, 0, 0, 0, 16, 0xC },
	// CUIDOption_UpdateMain_sub_14029DE20 skips values 3 and 7, pick rows by the game value.
	{ "CUID" "Option",        0x29EF50, 0x4E9FC0, 0x1F42, 1, 0, 0, 0, 11, 0 },
	{ "CUID" "Result",        0x2A3170, 0x4EA138, 0x727C, 4, 0, 0, 0, 3, 0 },
	{ "CUID" "ResultBP",      0x2A5770, 0x4EA280, 0x88C8, 4, 0, 0, 0, 2, 0 },
	{ "CUID" "Screen",        0x2A6DA0, 0x4EA428, 0, 0 },
	{ "CUID" "StatusFile",    0x2A7AA0, 0x4EA5B0, 0x290C, 4, 0, 0, 0, 6, 0x3 },
	{ "CUID" "StatusFileV",   0x2A7AA0, 0x4EA5B0, 0x290C, 4, 0, 0, 0, 6, 0x3 },
	{ "CUID" "StatusFileIpu", 0x2A82E0, 0x4EA690, 0, 0 },
	// Absolute file index, not the visible row.
	{ "CUID" "StatusFileSec", 0x2AAE00, 0x4EA748, 0xD10E, 1, 0, 0, 0, 32, 0xC },
	// Game value is 1..5 with row 0 unused, pick rows by the game value.
	{ "CUID" "StatusIndex",   0x2AD9C0, 0x4EA808, 0x2904, 4, 0, 0, 0, 6, 0 },
	{ "CUID" "StatusItem",    0x2AECD0, 0x4EA8C0, 0x411C, 4, 0, 0, 0, 7, 0x3 },
	{ "CUID" "StatusMap",     0x2B14A0, 0x4EA978, 0xBD18, 2, 0, 0, 0, 22, 0x3 },
	{ "CUID" "StatusWeapon",  0x2B3FE0, 0x4EAAA0, 0, 0, 0, 0, 0, 0, 0xF },
	{ "CUID" "StyleLvup",     0x2B56F0, 0x4EAB58, 0, 0 },
	{ "CUID" "StyleSelect",   0x2B82D0, 0x4EAC40, 0x9928, 4, 0, 0, 0, 6, 0x3 },
	{ "CUID" "StyleSelectV",  0x2B9EC0, 0x4EAE40, 0, 0, 0, 0, 0, 0, 0x3 },
	{ "CUID" "TotalRanking",  0x2BE980, 0x4EB0F8, 0, 0 },
	{ "CUID" "Tutorial",      0x2BF050, 0x4EB188, 0, 0 },
	{ "CUID" "VergilWeapon",  0x2BFE70, 0x4EB240, 0x3E04, 1, 0, 0, 0, 4, 0x3 },
};

constexpr int GENERIC_SCREEN_COUNT = static_cast<int>(sizeof(GENERIC_SCREENS) / sizeof(GENERIC_SCREENS[0]));
constexpr int MENU_SCREEN_TOTAL     = MENU_SCREEN_COUNT + GENERIC_SCREEN_COUNT;
constexpr int MENU_ROW_MAX          = 24;
constexpr int MENU_HIT_RECT_MAX     = MENU_ROW_MAX * 4;

bool IsGenericScreen(int screen) {
	return screen >= MENU_SCREEN_COUNT && screen < MENU_SCREEN_TOTAL;
}

int GenericIndex(int screen) {
	return screen - MENU_SCREEN_COUNT;
}

constexpr bool SameGenericName(const char* a, const char* b) {
	while (*a != 0 && *a == *b) {
		++a;
		++b;
	}
	return *a == *b;
}

constexpr int FindGenericScreen(const char* name) {
	for (int i = 0; i < GENERIC_SCREEN_COUNT; ++i) {
		if (SameGenericName(GENERIC_SCREENS[i].name, name)) {
			return i;
		}
	}
	return -1;
}

constexpr int MEMCARD_GENERIC_INDEX = FindGenericScreen("CUIDMemoryCard");
constexpr int MISSELECT_GENERIC_INDEX = FindGenericScreen("CUIDMisSelect");
constexpr int STATUSFILE_GENERIC_INDEX = FindGenericScreen("CUIDStatusFile");
constexpr int STATUSFILEV_GENERIC_INDEX = FindGenericScreen("CUIDStatusFileV");
constexpr int STATUSFILESEC_GENERIC_INDEX = FindGenericScreen("CUIDStatusFileSec");
constexpr int STATUSMAP_GENERIC_INDEX = FindGenericScreen("CUIDStatusMap");
constexpr int CUSTOMGUN_GENERIC_INDEX = FindGenericScreen("CUIDCustomGun");
constexpr int CUSTOMGUNV_GENERIC_INDEX = FindGenericScreen("CUIDCustomGunV");
constexpr int CUSTOMINDEX_GENERIC_INDEX = FindGenericScreen("CUIDCustomIndex");
constexpr int CUSTOMINDEXV_GENERIC_INDEX = FindGenericScreen("CUIDCustomIndexV");
constexpr int CUSTOMITEM_GENERIC_INDEX = FindGenericScreen("CUIDCustomItem");
constexpr int CUSTOMSKILL_GENERIC_INDEX = FindGenericScreen("CUIDCustomSkill");
constexpr int CUSTOMWEAPON_GENERIC_INDEX = FindGenericScreen("CUIDCustomWeapon");
constexpr int MISSIONSTART_GENERIC_INDEX = FindGenericScreen("CUIDMissionStart");
constexpr int RESULT_GENERIC_INDEX = FindGenericScreen("CUIDResult");
constexpr int RESULTBP_GENERIC_INDEX = FindGenericScreen("CUIDResultBP");
constexpr int STYLESELECT_GENERIC_INDEX = FindGenericScreen("CUIDStyleSelect");
constexpr int GOLDORB_GENERIC_INDEX = FindGenericScreen("CUIDGoldOrb");
constexpr int BRIGHT_GENERIC_INDEX = FindGenericScreen("CUIDBright");
constexpr int CONTROL_GENERIC_INDEX = FindGenericScreen("CUIDControl");
constexpr int DEMODIGEST_GENERIC_INDEX = FindGenericScreen("CUIDDemoDigest");
constexpr int GALLERY_GENERIC_INDEX = FindGenericScreen("CUIDGallery");
constexpr int VERGILWEAPON_GENERIC_INDEX = FindGenericScreen("CUIDVergilWeapon");

int s_recentScreen = -1;

ImVec2 s_lastScreenMouse[MENU_SCREEN_TOTAL] = {};
bool s_screenMouseSeen[MENU_SCREEN_TOTAL] = {};

// If the pad or wheel moves the row, a click follows the game until the mouse moves.
bool s_rowDesync[MENU_SCREEN_TOTAL] = {};
int s_prevRow[MENU_SCREEN_TOTAL] = {};
int s_prevHovered[MENU_SCREEN_TOTAL] = {};
int s_mouseWriteRow[MENU_SCREEN_TOTAL] = {};
int64 s_syncSeenFrame[MENU_SCREEN_TOTAL] = {};
bool s_syncSeen[MENU_SCREEN_TOTAL] = {};

int s_pickRow = 0;
int s_pickRole = 0;
int s_pickScreenId = -1;
bool s_pickPanels = false;
int s_pickCandidate = 0;

bool s_blockConfirm = false;

// The CMcAppli input detours run outside the memcard screen update, they reuse the block we worked out there.
bool s_memcardBlock = false;

uint64 s_frameCounter = 0;
int64 s_screenSeenFrame[MENU_SCREEN_TOTAL] = {};
bool s_screenSeenEver[MENU_SCREEN_TOTAL] = {};
void* s_screenObject[MENU_SCREEN_TOTAL] = {};
int s_screenRowCount[MENU_SCREEN_TOTAL] = {};

bool IsScreenActive(int screen) {
	if (screen < 0 || screen >= MENU_SCREEN_TOTAL || !s_screenSeenEver[screen]) {
		return false;
	}
	return (static_cast<int64>(s_frameCounter) - s_screenSeenFrame[screen]) <= 2;
}
// Same rule the screen updates use, a shared prompt makes its parent ignore mouse input.
// MEMCARD_YESNO owns its own prompt, so it is never suppressed by the shared one.
bool IsPromptSuppressed(int screen) {
	return screen != MENU_SCREEN_YESNO
		&& screen != MENU_SCREEN_MEMCARD_YESNO
		&& s_screenSeenEver[MENU_SCREEN_YESNO]
		&& (static_cast<int64>(s_frameCounter) - s_screenSeenFrame[MENU_SCREEN_YESNO]) <= 1;
}

constexpr int PACKET_CAPACITY = 1024;

struct DrawnPacket {
	uintptr_t packet;
	float minX;
	float minY;
	float maxX;
	float maxY;
	int mode;
	uint32 signature;
	int occurrence;
	int64 model;
	int meshIndex;
};

DrawnPacket s_packetBuilding[PACKET_CAPACITY] = {};
DrawnPacket s_packetDrawn[PACKET_CAPACITY] = {};
int s_packetBuildingCount = 0;
int s_packetDrawnCount = 0;

uint32 s_packetSkippedMode = 0;
uint32 s_packetSkippedStride = 0;
uint32 s_packetSkippedPalette = 0;
uint32 s_packetSkippedClip = 0;

constexpr int MESH_RANGE_COUNT   = 2048;
constexpr int MESH_TAG_MAX      = 256;
constexpr int MESH_CALL_DEPTH   = 4;

struct MeshRange {
	uintptr_t start;
	uintptr_t end;
	int64 model;
	int meshIndex;
	uint32 frame;
};

MeshRange s_meshRanges[MESH_RANGE_COUNT] = {};
int s_meshRangeHead = 0;

void PushMeshRange(uintptr_t start, uintptr_t end, int64 model, int meshIndex) {
	if (start < 0x10000 || start >= end) {
		return;
	}

	MeshRange& range = s_meshRanges[s_meshRangeHead];
	range.start     = start;
	range.end       = end;
	range.model     = model;
	range.meshIndex = meshIndex;
	range.frame     = static_cast<uint32>(s_frameCounter);
	s_meshRangeHead = (s_meshRangeHead + 1) % MESH_RANGE_COUNT;
}

bool FindMeshRange(uintptr_t packet, int64& model, int& meshIndex) {
	for (int i = 1; i <= MESH_RANGE_COUNT; i++) {
		const MeshRange& range = s_meshRanges[(s_meshRangeHead + MESH_RANGE_COUNT - i) % MESH_RANGE_COUNT];
		if (range.start != 0 && packet >= range.start && packet < range.end) {
			model     = range.model;
			meshIndex = range.meshIndex;
			return true;
		}
	}
	return false;
}

// Mesh payloads are REF/CALL out of the chain, so we walk it like ExecuteDisplayList_sub_140029880 does.
void WalkMeshChain(uintptr_t first, uintptr_t last, uintptr_t base, int64 model, int meshIndex) {
	uintptr_t tag = first;
	uintptr_t stack[MESH_CALL_DEPTH];
	int depth = 0;

	for (int step = 0; step < MESH_TAG_MAX; step++) {
		if (tag < 0x10000) {
			return;
		}

		const auto dma = reinterpret_cast<const DmaTag*>(tag);
		const uint32 id   = (dma->qwcId >> 28) & 7;
		const uintptr_t size = static_cast<uintptr_t>(dma->qwcId & 0xFFFF) * 16;
		const bool nullAddr = (dma->addr & 1) != 0;
		const uintptr_t ref = base + dma->addr;

		PushMeshRange(tag + 8, tag + 16, model, meshIndex);

		const bool atTail = (tag == last);
		uintptr_t next = 0;

		switch (id) {
		case 1:
			PushMeshRange(tag + 16, tag + 16 + size, model, meshIndex);
			next = tag + 16 + size;
			break;
		case 2:
			if (nullAddr) {
				return;
			}
			PushMeshRange(tag + 16, tag + 16 + size, model, meshIndex);
			next = ref;
			break;
		case 3:
			if (nullAddr) {
				return;
			}
			PushMeshRange(ref, ref + size, model, meshIndex);
			next = tag + 16;
			break;
		case 5:
			if (nullAddr || depth >= MESH_CALL_DEPTH) {
				return;
			}
			PushMeshRange(tag + 16, tag + 16 + size, model, meshIndex);
			stack[depth++] = tag + 16 + size;
			next = ref;
			break;
		case 6:
			PushMeshRange(tag + 16, tag + 16 + size, model, meshIndex);
			if (depth <= 0) {
				return;
			}
			next = stack[--depth];
			break;
		case 7:
			PushMeshRange(tag + 16, tag + 16 + size, model, meshIndex);
			return;
		default:
			return;
		}

		if (atTail) {
			return;
		}
		tag = next;
	}
}

void LinkScreenMeshes(int64 modelPtr, uint16 buf) {
	if (buf > 1 || modelPtr == 0) {
		return;
	}

	const auto base = *reinterpret_cast<const uintptr_t*>(appBaseAddr + 0x5D9EA8);
	if (base < 0x10000) {
		return;
	}

	const auto model = reinterpret_cast<uint8*>(modelPtr);
	const auto meshes = *reinterpret_cast<uint8**>(model + 0x100);
	const uint16 count = *reinterpret_cast<uint16*>(model + 0xE8);
	if (!meshes) {
		return;
	}

	for (int i = 0; i < static_cast<int>(count); i++) {
		const auto mesh = meshes + static_cast<size_t>(i) * 0x380;
		const uint32 flags = *reinterpret_cast<uint32*>(mesh);
		if ((flags & 3) != 3) {
			continue;
		}
		if ((flags & 4) != 0 && *reinterpret_cast<uint32*>(mesh + 0x300) != 0) {
			continue;
		}

		const auto first = *reinterpret_cast<uintptr_t*>(mesh + 0x50 + 8 * buf);
		const auto last  = *reinterpret_cast<uintptr_t*>(mesh + 0x60 + 8 * buf);
		if (first < 0x10000 || last < 0x10000) {
			continue;
		}
		WalkMeshChain(first, last, base, modelPtr, i);
	}
}

bool ScreenActiveRecently() {
	for (int screen = 0; screen < MENU_SCREEN_TOTAL; screen++) {
		if (IsScreenActive(screen)) {
			return true;
		}
	}
	return false;
}

constexpr int PANEL_PICK_MAX = 256;

enum PanelRole {
	PANEL_ROLE_ROW,
	PANEL_ROLE_LEFT,
	PANEL_ROLE_RIGHT,
	PANEL_ROLE_MIDDLE,
	PANEL_ROLE_L1,
	PANEL_ROLE_R1,
	PANEL_ROLE_L2,
	PANEL_ROLE_R2,
	PANEL_ROLE_UP,
	PANEL_ROLE_DOWN,
	PANEL_ROLE_SCROLL,
};

constexpr int PANEL_ROLE_COUNT = PANEL_ROLE_SCROLL + 1;

const char* const ROLE_SUFFIX[PANEL_ROLE_COUNT] = { "", "L", "R", "M", "L1", "R1", "L2", "R2", "U", "D", "S" };

bool IsTabRole(PanelRole role) {
	return role >= PANEL_ROLE_L1 && role <= PANEL_ROLE_R2;
}

bool IsScreenRole(PanelRole role) {
	return role >= PANEL_ROLE_L1;
}

bool IsVerticalRole(PanelRole role) {
	return role >= PANEL_ROLE_UP && role <= PANEL_ROLE_SCROLL;
}

uint32 TabRoleBit(PanelRole role) {
	switch (role) {
	case PANEL_ROLE_L1:
		return PAD_L1_BIT;
	case PANEL_ROLE_R1:
		return PAD_R1_BIT;
	case PANEL_ROLE_L2:
		return PAD_L2_BIT;
	case PANEL_ROLE_R2:
		return PAD_R2_BIT;
	default:
		return 0;
	}
}

int RolePriority(PanelRole role) {
	if (role == PANEL_ROLE_ROW) {
		return 0;
	}
	if (IsTabRole(role)) {
		return 3;
	}
	return (role == PANEL_ROLE_MIDDLE) ? 1 : 2;
}

const char* RoleSpacedName(PanelRole role) {
	switch (role) {
	case PANEL_ROLE_LEFT:
		return " left";
	case PANEL_ROLE_RIGHT:
		return " right";
	case PANEL_ROLE_MIDDLE:
		return " middle";
	case PANEL_ROLE_L1:
		return " L1";
	case PANEL_ROLE_R1:
		return " R1";
	case PANEL_ROLE_L2:
		return " L2";
	case PANEL_ROLE_R2:
		return " R2";
	case PANEL_ROLE_UP:
		return " up";
	case PANEL_ROLE_DOWN:
		return " down";
	case PANEL_ROLE_SCROLL:
		return " scroll";
	default:
		return "";
	}
}

struct PanelPick {
	uint32 signature;
	int occurrence;
	int row;
	bool mesh;
	uint32 meshOffset;
	int meshIndex;
	PanelRole role;
};

PanelPick s_panelPicks[MENU_SCREEN_TOTAL][PANEL_PICK_MAX] = {};
int s_panelPickCounts[MENU_SCREEN_TOTAL] = {};

enum WheelAxis {
	WHEEL_AXIS_AUTO,
	WHEEL_AXIS_VERTICAL,
	WHEEL_AXIS_HORIZONTAL,
	WHEEL_AXIS_OFF
};

WheelAxis s_wheelAxis[MENU_SCREEN_TOTAL] = {};

bool s_panelsParsed = false;

// Panel picks per screen, matched by screen name. Copy all as code in the Menu Rects window dumps these.
const char* const DEFAULT_PANELS[] = {
	"TITLE=0:M900_0;1:M900_1;2:M900_2;3:M2E80_2;4:M2E80_3;5:M1800_0;6:M1800_1;7:M1800_4;8:M1800_3;9:M1080_1;10:M1080_0;11:M1800_5;12:M1800_6",
	"OPTIONS=0:M1000_1;0L:M1000_2;0R:M1000_3;0M:M1000_4,M1000_5;1:M1000_6;1L:M1000_7;1R:M1000_8;1M:M1000_9,M1000_10;2:M1000_11",
	"PAUSE=0:7C946D09.0;1:9ACC2DBD.0;2:C303D6A9.0;3:0DBD8669.0;4:A83EA0D1.0;5:CD43F2E5.0",
	"PAUSE_CONFIRM=0:6D1F193D.0;1:2F0F5879.0",
	"CUIDBright=0L:M1000_6;0R:M1000_7;0M:M880_1,M880_2",
	"CUIDCustomGun=0:M880_0;1:M880_1;2:M880_2;3:M880_3;4:M1000_0",
	"CUIDCustomGunV=0:M2680_1;1:M2680_3",
	"CUIDCustomIndex=1:M2100_0;2:M2100_1;3:M2100_2;4:M2100_3;5:M2100_4;6:M2100_5",
	"CUIDCustomIndexV=1:M2100_1;2:M2100_2;3:M2100_3;4:M2100_4;5:M2100_5;6:M2100_0",
	"CUIDCustomItem=0:MBC0_0;1:MBC0_1;2:MBC0_2;3:MBC0_3;4:MBC0_4;5:MBC0_5;6:MBC0_6",
	"CUIDCustomSkill=0:M1780_1,M1000_5;0L1:M1000_4,M1000_3;0R1:M1000_1,M1000_2;1:M1780_2,M1000_6;2:M1000_7,M1780_3",
	"CUIDCustomWeapon=0:M1A40_0,M12C0_0;0L1:M21C0_2,M21C0_7,M21C0_3;0R1:M21C0_0,M21C0_8,M21C0_1;1:M1A40_1,M12C0_1;2:M1A40_2,M12C0_2;3:M1A40_3,M12C0_3;4:M1A40_4,M12C0_4",
	"CUIDDemoDigest=0:M2680_0,M1780_0;1:M1780_1;1L:M1F00_1;1R:M1F00_0",
	"CUIDGallery=0:M1780_0;0L1:M100_2;0R1:M880_3;0U:M880_1;0D:M880_2;1:M1F00_0;2:M2680_0;3:M2E00_0,M2E00_2;4:M3580_0,M3580_2",
	"CUIDGameOptions=0:MBB00_0;1:MBB00_1",
	"CUIDGoldOrb=0:M10C0_1;1:M10C0_2;2:M10C0_3;3:M10C0_4,M10C0_6,M10C0_10,M10C0_8;4:M10C0_5,M10C0_7,M10C0_11,M10C0_9",
	"CUIDLanguage=0:M1F00_0,M2E00_0,M3580_0,M3D00_0,M4480_0;1:M1F00_1,M2E00_1,M3580_1,M3D00_1,M4480_1;2:M1F00_2,M2E00_2,M3580_2,M3D00_2,M4480_2;3:M1F00_3,M2E00_3,M3580_3,M3D00_3,M4480_3;4:M1F00_4,M2E00_4,M3580_4,M3D00_4,M4480_4;5:M1F00_5,M2E00_5,M3580_5,M3D00_5,M4480_5;6:M1F00_6,M2E00_6,M3580_6,M3D00_6,M4480_6;7:M1F00_7,M2E00_7,M3580_7,M3D00_7,M4480_7",
	"CUIDMemoryCard=0:M1A00_0;1:M1A00_1;2:M1A00_2;3:M1A00_3;4:M1A00_4;5:M1A00_5;6:M1A00_6;7:M1A00_7;8:M1A00_8;9:M1A00_9;W:H",
	"CUIDMissionStart=1:M1FC0_1;2:M1FC0_0",
	"CUIDMisSelect=0:M1000_0;0L:M880_1;0R:M880_0;0M:M1F00_18,M1F00_0,M1F00_1,M1F00_2,M1F00_3,M1F00_4,M1F00_5,M1F00_6,M1F00_7,M1F00_8,M1F00_9,M1F00_10,M1F00_11,M1F00_12,M1F00_13,M1F00_14,M1F00_15,M1F00_16,M1F00_17,M1F00_19;0L1:M880_13,M880_11;0R1:M880_12,M880_10;1:M1000_1;1L:M880_3;1R:M880_2;1M:M2680_19,M2680_18,M2680_17,M2680_16,M2680_15,M2680_14,M2680_13,M2680_12,M2680_11,M2680_10,M2680_9,M2680_8,M2680_7,M2680_6,M2680_5,M2680_4,M2680_3,M2680_2,M2680_1,M2680_0;2:M1000_2;2L:M880_5;2R:M880_4;2M:M2E00_19,M2E00_18,M2E00_17,M2E00_16,M2E00_15,M2E00_14,M2E00_13,M2E00_12,M2E00_11,M2E00_10,M2E00_9,M2E00_8,M2E00_7,M2E00_6,M2E00_5,M2E00_4,M2E00_3,M2E00_2,M2E00_1,M2E00_0;3:M1000_8;3L:M880_15;3R:M880_14;3M:M4480_19,M4480_18,M4480_17,M4480_16,M4480_15,M4480_14,M4480_13,M4480_12,M4480_11,M4480_10,M4480_9,M4480_8,M4480_7,M4480_6,M4480_5,M4480_4,M4480_3,M4480_2,M4480_1,M4480_0;4:M1000_3;4L:M880_7;4R:M880_6;4M:M3580_18,M3580_19,M3580_17,M3580_16,M3580_15,M3580_14,M3580_13,M3580_12,M3580_11,M3580_10,M3580_9,M3580_8,M3580_7,M3580_6,M3580_5,M3580_4,M3580_3,M3580_2,M3580_1,M3580_0;5L:M880_9;5R:M880_8;5M:M3D00_19,M1000_4,M3D00_18,M3D00_17,M3D00_16,M3D00_15,M3D00_14,M3D00_13,M3D00_12,M3D00_11,M3D00_10,M3D00_9,M3D00_8,M3D00_7,M3D00_6,M3D00_5,M3D00_4,M3D00_3,M3D00_2,M3D00_1,M3D00_0;6:M1000_9;7:M1000_10;8:M1000_5;9:M1000_6;10:M1780_7;11:M1780_8",
	"CUIDOption=0:M880_26;1:M880_19;2:M880_2;2L:M1780_0;2R:M1780_1;2M:M880_13,M880_15,M880_27,M880_20,M880_10,M880_23,M880_24,M880_25,M880_22;4:M880_21;4L:M1780_4;4R:M1780_5;4M:M1780_15,M1780_14,M1780_13,M1780_12,M1780_11,M1780_10,M1780_9,M1780_8;5:M880_3;5L:M1780_6;5R:M1780_7;5M:M880_11,M880_12;6:M880_4;8:M880_6;9:M880_7;10:M880_8",
	"CUIDResult=0:M5BC0_0;1:M5BC0_1;2:M5BC0_2",
	"CUIDResultBP=0M:M8140_0;1M:M8140_1",
	"CUIDStatusFile=0:MA80_1,M2100_0;1:M2100_1,MA80_2;2:MA80_3,M2100_2;3:M2100_3,MA80_4;4:M2100_4,MA80_5;5:MA80_6",
	"CUIDStatusFileV=0:M2100_1;1:M2100_2;2:M2100_3;3:M2100_4;4:M2100_5;5:M2100_0",
	"CUIDStatusFileSec=0:M36C0_0;0L1:M2040_1;0R1:M27C0_1,M2F40_1;0U:M9C0_1;0D:M9C0_2;1:M3E40_0;2:M45C0_0;3:M4D40_0;4:M54C0_0;5:M5C40_0",
	"CUIDStatusIndex=1:MA80_1,M2100_1;2:M2100_2,MA80_2;3:M2100_3,MA80_3;4:M2100_4,MA80_4;5:MA80_5,M2100_5",
	"CUIDStatusItem=0:MBC0_0,M1340_0,M1AC0_0,M1AC0_1,M1AC0_2;1:MBC0_1,M1340_1,M1AC0_3,M1AC0_4,M1AC0_5;2:MBC0_2,M1340_2,M1AC0_6,M1AC0_7,M1AC0_8;3:MBC0_3,M1340_3,M1AC0_9,M1AC0_11,M1AC0_10",
	"CUIDStatusWeapon=0L1:M10C0_7,M10C0_3,M10C0_2;0R1:M10C0_8,M10C0_0,M10C0_1",
	"CUIDStyleSelect=0:M2680_1;1:M2E00_1;2:M3580_1;3:M3D00_1;4:M4480_1;5:M4C00_1",
	"CUIDVergilWeapon=0:M1100_5;1:M1100_6;2:M1100_7;3:M1100_8",
};

constexpr int DEFAULT_PANEL_COUNT = static_cast<int>(sizeof(DEFAULT_PANELS) / sizeof(DEFAULT_PANELS[0]));

struct RowField {
	int offset;
	int size;
	int bias;
	bool valid;
	uint32 rva; // 0 = object relative
};

constexpr int ROW_SAMPLE_MAX    = 16;
constexpr int ROW_SAMPLE_BYTES  = 0x4000;
constexpr int ROW_CANDIDATE_MAX = 8;

struct RowSample {
	int row;
	std::vector<uint8> bytes;
};

RowField s_rowFields[GENERIC_SCREEN_COUNT] = {};
std::vector<RowSample> s_rowSamples[GENERIC_SCREEN_COUNT];
std::vector<RowField> s_rowCandidates[GENERIC_SCREEN_COUNT];

void SeedRowField(int index) {
	s_rowFields[index] = {};
	const GenericScreenDef& def = GENERIC_SCREENS[index];
	if (def.fieldRva != 0) {
		s_rowFields[index].rva   = def.fieldRva;
		s_rowFields[index].size  = def.fixedSize;
		s_rowFields[index].bias  = 0;
		s_rowFields[index].valid = def.fixedSize != 0;
	} else if (def.fixedOffset != 0 && def.fixedSize != 0) {
		s_rowFields[index].offset = def.fixedOffset;
		s_rowFields[index].size   = def.fixedSize;
		s_rowFields[index].bias   = 0;
		s_rowFields[index].valid  = true;
	}
}

void SeedRowFields() {
	for (int i = 0; i < GENERIC_SCREEN_COUNT; i++) {
		SeedRowField(i);
	}
}

constexpr uint32 STATUSMAP_AREA_CALLER  = 0x2B2A6D;
constexpr uint32 STATUSMAP_ROOM_CALLER  = 0x2B1C94;
constexpr uint32 STATUSMAP_ARROW_CALLER = 0x2B1DBE;

bool IsStatusMapScreen(int screen) {
	return IsGenericScreen(screen) && GenericIndex(screen) == STATUSMAP_GENERIC_INDEX;
}

int MaxPickedRow(int screen) {
	int maxRow = -1;
	for (int i = 0; i < s_panelPickCounts[screen]; i++) {
		if (s_panelPicks[screen][i].row > maxRow) {
			maxRow = s_panelPicks[screen][i].row;
		}
	}
	return maxRow;
}

int HitRowCount(int screen) {
	if (IsStatusMapScreen(screen)) {
		return s_screenRowCount[screen];
	}
	if (IsGenericScreen(screen)) {
		return MaxPickedRow(screen) + 1;
	}
	return s_screenRowCount[screen];
}

int ReadBytesField(const uint8* bytes, int size) {
	switch (size) {
	case 1:
		return static_cast<int8>(bytes[0]);
	case 2: {
		int16 value;
		memcpy(&value, bytes, sizeof(value));
		return value;
	}
	case 4: {
		int32 value;
		memcpy(&value, bytes, sizeof(value));
		return value;
	}
	default:
		return 0;
	}
}

void WriteBytesField(uint8* bytes, int size, int value) {
	switch (size) {
	case 1:
		bytes[0] = static_cast<uint8>(value);
		break;
	case 2: {
		const int16 narrow = static_cast<int16>(value);
		memcpy(bytes, &narrow, sizeof(narrow));
		break;
	}
	case 4: {
		const int32 wide = value;
		memcpy(bytes, &wide, sizeof(wide));
		break;
	}
	default:
		break;
	}
}

int ReadFieldValue(void* object, const RowField& field) {
	const uint8* bytes = field.rva
		? reinterpret_cast<const uint8*>(appBaseAddr + field.rva)
		: static_cast<const uint8*>(object) + field.offset;
	return ReadBytesField(bytes, field.size);
}

void WriteFieldValue(void* object, const RowField& field, int value) {
	uint8* bytes = field.rva
		? reinterpret_cast<uint8*>(appBaseAddr + field.rva)
		: static_cast<uint8*>(object) + field.offset;
	WriteBytesField(bytes, field.size, value);
}

bool ParseRowField(const std::string& spec, RowField& field) {
	const size_t dot = spec.find(".");
	if (dot == std::string::npos) {
		return false;
	}
	const size_t sign = spec.find_first_of("+-", dot + 1);
	if (sign == std::string::npos) {
		return false;
	}

	const int size = std::atoi(spec.substr(dot + 1, sign - dot - 1).c_str());
	if (size != 1 && size != 2 && size != 4) {
		return false;
	}

	field.offset = static_cast<int>(std::strtoul(spec.substr(0, dot).c_str(), nullptr, 16));
	field.size   = size;
	field.bias   = std::atoi(spec.c_str() + sign);
	field.valid  = true;
	return true;
}

std::string ScreenGroupName(int screen) {
	if (!IsGenericScreen(screen)) {
		return ScreenName(screen);
	}

	const int index = GenericIndex(screen);
	if (IsFixedField(GENERIC_SCREENS[index])) {
		return ScreenName(screen);
	}

	const RowField& field = s_rowFields[index];
	if (!field.valid) {
		return ScreenName(screen);
	}

	char header[96];
	snprintf(header, sizeof(header), "%s@%X.%d%+d", ScreenName(screen), field.offset, field.size, field.bias);
	return header;
}

std::string PanelKey(const PanelPick& pick) {
	char key[24];
	if (pick.mesh) {
		snprintf(key, sizeof(key), "M%X_%d", static_cast<unsigned>(pick.meshOffset), pick.meshIndex);
	} else {
		snprintf(key, sizeof(key), "%08X.%d", static_cast<unsigned>(pick.signature), pick.occurrence);
	}
	return key;
}

bool SamePickKey(const PanelPick& a, const PanelPick& b) {
	if (a.mesh || b.mesh) {
		return a.mesh && b.mesh && a.meshOffset == b.meshOffset && a.meshIndex == b.meshIndex;
	}
	return a.signature == b.signature && a.occurrence == b.occurrence;
}

bool MeshKeyFromDrawn(int screen, const DrawnPacket& drawn, uint32& offset, int& meshIndex) {
	const void* object = s_screenObject[screen];
	if (!object || drawn.meshIndex < 0) {
		return false;
	}

	const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(object);
	const uintptr_t modelAddr  = static_cast<uintptr_t>(drawn.model);
	if (modelAddr < objectAddr || modelAddr >= objectAddr + 0x10000) {
		return false;
	}

	offset    = static_cast<uint32>(modelAddr - objectAddr);
	meshIndex = drawn.meshIndex;
	return true;
}

PanelPick MakePanelKey(int screen, const DrawnPacket& drawn) {
	PanelPick key = {};
	key.meshIndex = -1;
	if (MeshKeyFromDrawn(screen, drawn, key.meshOffset, key.meshIndex)) {
		key.mesh = true;
	} else {
		key.signature  = drawn.signature;
		key.occurrence = drawn.occurrence;
	}
	return key;
}

void ParsePanelBody(int screen, const std::string& body) {
	int& count = s_panelPickCounts[screen];
	count = 0;

	size_t rowPos = 0;
	while (rowPos < body.size()) {
		size_t rowEnd = body.find(";", rowPos);
		if (rowEnd == std::string::npos) {
			rowEnd = body.size();
		}
		const std::string item = body.substr(rowPos, rowEnd - rowPos);
		rowPos = rowEnd + 1;

		const size_t colon = item.find(":");
		if (colon == std::string::npos) {
			continue;
		}
		const std::string rowText = item.substr(0, colon);
		if (rowText == "W") {
			const std::string axis = item.substr(colon + 1);
			s_wheelAxis[screen] = (axis == "V") ? WHEEL_AXIS_VERTICAL
				: (axis == "H") ? WHEEL_AXIS_HORIZONTAL
				: (axis == "O") ? WHEEL_AXIS_OFF : WHEEL_AXIS_AUTO;
			continue;
		}
		const int row = std::atoi(rowText.c_str());
		size_t digits = (!rowText.empty() && rowText[0] == '-') ? 1 : 0;
		while (digits < rowText.size() && rowText[digits] >= '0' && rowText[digits] <= '9') {
			digits++;
		}
		const std::string suffix = rowText.substr(digits);
		PanelRole role = PANEL_ROLE_ROW;
		for (int r = 1; r < PANEL_ROLE_COUNT; r++) {
			if (suffix == ROLE_SUFFIX[r]) {
				role = static_cast<PanelRole>(r);
				break;
			}
		}

		size_t keyPos = colon + 1;
		while (keyPos < item.size() && count < PANEL_PICK_MAX) {
			size_t keyEnd = item.find(",", keyPos);
			if (keyEnd == std::string::npos) {
				keyEnd = item.size();
			}
			const std::string key = item.substr(keyPos, keyEnd - keyPos);
			keyPos = keyEnd + 1;

			PanelPick& pick = s_panelPicks[screen][count];
			if (!key.empty() && key[0] == 'M') {
				const size_t underscore = key.find("_");
				if (underscore == std::string::npos) {
					continue;
				}
				pick.mesh       = true;
				pick.meshOffset = static_cast<uint32>(std::strtoul(key.substr(1, underscore - 1).c_str(), nullptr, 16));
				pick.meshIndex  = std::atoi(key.substr(underscore + 1).c_str());
				pick.signature  = 0;
				pick.occurrence = 0;
			} else {
				const size_t dot = key.find(".");
				if (dot == std::string::npos) {
					continue;
				}
				pick.mesh       = false;
				pick.meshOffset = 0;
				pick.meshIndex  = -1;
				pick.signature  = static_cast<uint32>(std::strtoul(key.substr(0, dot).c_str(), nullptr, 16));
				pick.occurrence = std::atoi(key.substr(dot + 1).c_str());
			}
			pick.row  = IsScreenRole(role) ? 0 : row;
			pick.role = role;
			count++;
		}
	}
}

bool ApplyPanelGroup(const std::string& group, bool* seen) {
	const size_t eq = group.find("=");
	if (eq == std::string::npos) {
		return false;
	}

	std::string name = group.substr(0, eq);
	std::string fieldSpec;
	const size_t at = name.find("@");
	if (at != std::string::npos) {
		fieldSpec = name.substr(at + 1);
		name      = name.substr(0, at);
	}

	for (int screen = 0; screen < MENU_SCREEN_TOTAL; screen++) {
		if (name != ScreenName(screen)) {
			continue;
		}
		if (!fieldSpec.empty() && IsGenericScreen(screen) && !IsFixedField(GENERIC_SCREENS[GenericIndex(screen)])) {
			RowField field = {};
			if (ParseRowField(fieldSpec, field)) {
				s_rowFields[GenericIndex(screen)] = field;
			}
		}
		ParsePanelBody(screen, group.substr(eq + 1));
		seen[screen] = true;
		return true;
	}
	return false;
}

void RefreshPanelPicks() {
	if (s_panelsParsed) {
		return;
	}
	s_panelsParsed = true;

	bool seen[MENU_SCREEN_TOTAL] = {};
	for (int i = 0; i < MENU_SCREEN_TOTAL; i++) {
		s_panelPickCounts[i] = 0;
		s_wheelAxis[i] = WHEEL_AXIS_AUTO;
	}
	SeedRowFields();

	for (int i = 0; i < DEFAULT_PANEL_COUNT; i++) {
		ApplyPanelGroup(DEFAULT_PANELS[i], seen);
	}
}

std::string SerializeScreenPicks(int screen) {
	const bool hasField = IsGenericScreen(screen) && s_rowFields[GenericIndex(screen)].valid;
	const bool hasWheel = s_wheelAxis[screen] != WHEEL_AXIS_AUTO;
	if (s_panelPickCounts[screen] <= 0 && !hasField && !hasWheel) {
		return "";
	}

	std::string text = ScreenGroupName(screen);
	text += "=";

	bool firstEntry = true;
	for (int row = 0; row < MENU_ROW_MAX; row++) {
		for (int role = PANEL_ROLE_ROW; role < PANEL_ROLE_COUNT; role++) {
			std::string keys;
			for (int i = 0; i < s_panelPickCounts[screen]; i++) {
				const auto& pick = s_panelPicks[screen][i];
				if (pick.row != row || static_cast<int>(pick.role) != role) {
					continue;
				}
				if (!keys.empty()) {
					keys += ",";
				}
				keys += PanelKey(pick);
			}
			if (keys.empty()) {
				continue;
			}
			if (!firstEntry) {
				text += ";";
			}
			firstEntry = false;
			text += std::to_string(row);
			text += ROLE_SUFFIX[role];
			text += ":";
			text += keys;
		}
	}

	if (hasWheel) {
		if (!firstEntry) {
			text += ";";
		}
		text += "W:";
		text += (s_wheelAxis[screen] == WHEEL_AXIS_VERTICAL) ? "V"
			: (s_wheelAxis[screen] == WHEEL_AXIS_HORIZONTAL) ? "H" : "O";
	}
	return text;
}

void RemovePanelPick(int screen, int index) {
	int& count = s_panelPickCounts[screen];
	if (index < 0 || index >= count) {
		return;
	}
	for (int i = index; i < count - 1; i++) {
		s_panelPicks[screen][i] = s_panelPicks[screen][i + 1];
	}
	count--;
}

int DistinctSampleRows(int index) {
	int rows[ROW_SAMPLE_MAX];
	int count = 0;
	for (const auto& sample : s_rowSamples[index]) {
		bool known = false;
		for (int i = 0; i < count; i++) {
			if (rows[i] == sample.row) {
				known = true;
				break;
			}
		}
		if (!known && count < ROW_SAMPLE_MAX) {
			rows[count++] = sample.row;
		}
	}
	return count;
}

int ReadSampleField(const RowSample& sample, int offset, int size) {
	return ReadBytesField(sample.bytes.data() + offset, size);
}

void RecomputeRowField(int index) {
	std::vector<RowField>& candidates = s_rowCandidates[index];
	candidates.clear();

	const auto& samples = s_rowSamples[index];
	if (DistinctSampleRows(index) < 2) {
		return;
	}

	int limit = ROW_SAMPLE_BYTES;
	for (const auto& sample : samples) {
		if (static_cast<int>(sample.bytes.size()) < limit) {
			limit = static_cast<int>(sample.bytes.size());
		}
	}

	for (int offset = 0; offset < limit; offset++) {
		for (int size = 4; size >= 1; size >>= 1) {
			if (size == 4 && (offset & 3) != 0) {
				continue;
			}
			if (size == 2 && (offset & 1) != 0) {
				continue;
			}
			if (offset + size > limit) {
				continue;
			}

			const int bias = ReadSampleField(samples[0], offset, size) - samples[0].row;
			if (bias < -2 || bias > 2) {
				continue;
			}

			bool match = true;
			for (int s = 1; s < static_cast<int>(samples.size()); s++) {
				if (ReadSampleField(samples[s], offset, size) - samples[s].row != bias) {
					match = false;
					break;
				}
			}
			if (!match) {
				continue;
			}

			RowField candidate = {};
			candidate.offset = offset;
			candidate.size   = size;
			candidate.bias   = bias;
			candidate.valid  = true;
			candidates.push_back(candidate);
			break;
		}
	}

	if (candidates.size() == 1 && DistinctSampleRows(index) >= 3) {
		s_rowFields[index] = candidates[0];
	}
}

void AddRowSample(int screen, int row) {
	const int index = GenericIndex(screen);
	if (IsFixedField(GENERIC_SCREENS[index])) {
		return;
	}
	if (s_rowFields[index].valid) {
		return;
	}

	auto& samples = s_rowSamples[index];
	if (static_cast<int>(samples.size()) >= ROW_SAMPLE_MAX) {
		return;
	}
	for (const auto& sample : samples) {
		if (sample.row == row) {
			return;
		}
	}

	void* object = s_screenObject[screen];
	if (!object) {
		return;
	}

	MEMORY_BASIC_INFORMATION info;
	if (VirtualQuery(object, &info, sizeof(info)) == 0) {
		return;
	}
	if (info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) {
		return;
	}

	const uintptr_t start = reinterpret_cast<uintptr_t>(object);
	const uintptr_t end   = reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize;
	if (end <= start) {
		return;
	}

	const uintptr_t available = end - start;
	const int wanted = (available < static_cast<uintptr_t>(ROW_SAMPLE_BYTES)) ? static_cast<int>(available) : ROW_SAMPLE_BYTES;
	if (wanted <= 0) {
		return;
	}

	RowSample sample;
	sample.row = row;
	sample.bytes.resize(wanted);
	memcpy(sample.bytes.data(), object, wanted);
	samples.push_back(std::move(sample));

	RecomputeRowField(index);
}

void TogglePanelPick(int screen, int row, const PanelPick& key) {
	int& count = s_panelPickCounts[screen];
	if (IsScreenRole(key.role)) {
		row = 0;
	}
	for (int i = 0; i < count; i++) {
		auto& pick = s_panelPicks[screen][i];
		if (!SamePickKey(pick, key)) {
			continue;
		}
		if (pick.row == row && pick.role == key.role) {
			RemovePanelPick(screen, i);
		} else {
			pick.row  = row;
			pick.role = key.role;
		}
		return;
	}

	if (count >= PANEL_PICK_MAX) {
		return;
	}
	s_panelPicks[screen][count] = key;
	s_panelPicks[screen][count].row = row;
	count++;

	if (!IsScreenRole(key.role) && IsGenericScreen(screen) && !s_rowFields[GenericIndex(screen)].valid) {
		AddRowSample(screen, row);
	}
}
std::unique_ptr<Utility::Detour_t> s_yesNoHook;
std::unique_ptr<Utility::Detour_t> s_mcSlotInputHook;
std::unique_ptr<Utility::Detour_t> s_mcYesNoInputHook;
std::unique_ptr<Utility::Detour_t> s_titleHook;
std::unique_ptr<Utility::Detour_t> s_optionsHook;
std::unique_ptr<Utility::Detour_t> s_pauseHook;
std::unique_ptr<Utility::Detour_t> s_drawMeshPacketHook;
std::unique_ptr<Utility::Detour_t> s_linkMeshPacketsHook;
std::array<std::unique_ptr<Utility::Detour_t>, GENERIC_SCREEN_COUNT> s_genericHooks;

struct FrameProjection {
	int frameWidth;
	int frameHeight;
	float screenWidth;
	float screenHeight;
	float clipScaleX;
	float clipScaleY;
	float originX;
	float originY;
	float halfY;
	bool widescreen;
	float ultrawide;
};

// Same mapping as the sprite path in RenderFlushCommands_sub_14002B160, (gs - 2048) * [dmc3.exe+5DE250], ultrawide shrinks x at dmc3.exe+2B6C7
bool ReadFrameProjection(FrameProjection& projection) {
	const auto frameState = *reinterpret_cast<const uintptr_t*>(appBaseAddr + 0xD6D300);
	if (!frameState) {
		return false;
	}

	const int16 frameWidth  = *reinterpret_cast<const int16*>(frameState + 0x20);
	// Glyphs center on the buffer height like FontEmitGlyph_sub_1402EAE40, the 224 visible lines are already baked into [dmc3.exe+5DE250]
	const int16 frameHeight = *reinterpret_cast<const int16*>(frameState + 0x22);
	if (frameWidth <= 0 || frameHeight <= 0) {
		return false;
	}

	projection.frameWidth   = frameWidth;
	projection.frameHeight  = frameHeight;
	projection.screenWidth  = g_uiSize.x;
	projection.screenHeight = g_uiSize.y;
	projection.widescreen   = *reinterpret_cast<const uint8*>(appBaseAddr + 0x553034) != 0;
	projection.ultrawide    = CrimsonUltrawide::Multiplier();
	projection.halfY        = *reinterpret_cast<const uint8*>(frameState + 0x03) != 0 ? 0.5f : 1.0f;

	const auto clipScale  = reinterpret_cast<const float*>(appBaseAddr + 0x5DE250);
	const auto clipOffset = reinterpret_cast<const float*>(appBaseAddr + 0x5DE130);
	if (clipScale[0] == 0.0f || clipScale[1] == 0.0f || projection.ultrawide <= 0.0f) {
		return false;
	}

	projection.clipScaleX = clipScale[0] / projection.ultrawide;
	projection.clipScaleY = clipScale[1] * CrimsonUltrawide::HudVerticalScale();
	projection.originX = static_cast<float>((0x1000 - frameWidth) / 2) + clipOffset[0];
	projection.originY = static_cast<float>((0x1000 - frameHeight) / 2) + clipOffset[1];
	return true;
}

ImVec2 FrameToScreen(const FrameProjection& projection, float x, float y) {
	return ImVec2(
		(0.5f + 0.5f * (x + projection.originX) * projection.clipScaleX) * projection.screenWidth,
		(0.5f + 0.5f * (y * projection.halfY + projection.originY) * projection.clipScaleY) * projection.screenHeight);
}

bool ContainsScreenPoint(const MenuHitRect& rect, const ImVec2& point) {
	return point.x >= rect.x && point.x < rect.x + rect.w && point.y >= rect.y && point.y < rect.y + rect.h;
}

uint32 HashBytes(uint32 hash, const void* data, size_t size) {
	const auto bytes = static_cast<const uint8*>(data);
	for (size_t i = 0; i < size; i++) {
		hash = (hash ^ bytes[i]) * 16777619u;
	}
	return hash;
}

void CapturePacket(int64 packetAddress) {
	if (s_packetBuildingCount >= PACKET_CAPACITY) {
		return;
	}

	const int32 mode = *reinterpret_cast<const int32*>(appBaseAddr + 0x5E1748);
	if (mode == 2 || mode == 3) {
		s_packetSkippedMode++;
		return;
	}

	const auto packet = reinterpret_cast<const MeshDrawPacket*>(packetAddress);
	if (!packet || !packet->positions || !packet->blendIndices || packet->vertexCount == 0) {
		return;
	}

	const auto render = reinterpret_cast<const uint8*>(appBaseAddr + 0xC0B410);
	const uint64 stride0 = *reinterpret_cast<const uint64*>(render + 0x1418);
	const uint64 stride7 = *reinterpret_cast<const uint64*>(render + 0x1418 + 0x38 * 7);

	uint64 blendOffset = 0;
	if (stride7 >= 16) {
		blendOffset = 4;
	} else if (stride7 == 4) {
		blendOffset = 1;
	} else {
		s_packetSkippedStride++;
		return;
	}
	if (!stride0) {
		s_packetSkippedStride++;
		return;
	}

	const auto src = *reinterpret_cast<const float* const*>(appBaseAddr + 0x5E1708);
	const uint32 paletteCount = *reinterpret_cast<const uint32*>(appBaseAddr + 0x5E1704);
	const auto mats = *reinterpret_cast<const float* const*>(appBaseAddr + 0x5E1710);
	if (!src || !mats || paletteCount == 0) {
		s_packetSkippedPalette++;
		return;
	}

	const auto scale = reinterpret_cast<const float*>(appBaseAddr + 0x5DE250);
	const auto offset = reinterpret_cast<const float*>(appBaseAddr + 0x5DE270);
	const auto ws = mats + 16;
	const auto positions = reinterpret_cast<const uint8*>(packet->positions);
	const auto blends = reinterpret_cast<const uint8*>(packet->blendIndices);

	const ImVec2 display = ImGui::GetIO().DisplaySize;
	const int vertexCount = static_cast<int>(packet->vertexCount);

	uint32 signature = 2166136261u;
	signature = HashBytes(signature, &packet->vertexCount, sizeof(packet->vertexCount));
	signature = HashBytes(signature, &packet->indexCount, sizeof(packet->indexCount));

	const int sampleCount = (vertexCount < 4) ? vertexCount : 4;
	for (int i = 0; i < sampleCount; i++) {
		signature = HashBytes(signature, positions + i * stride0, sizeof(float) * 3);
	}

	const uint32 firstBlend = (blendOffset == 4)
		? *reinterpret_cast<const uint32*>(blends + 4)
		: static_cast<uint32>(*reinterpret_cast<const uint8*>(blends + 1));
	signature = HashBytes(signature, &firstBlend, sizeof(firstBlend));

	float minX = 1e30f;
	float minY = 1e30f;
	float maxX = -1e30f;
	float maxY = -1e30f;

	for (int i = 0; i < vertexCount; i++) {
		const uint32 idx = (blendOffset == 4)
			? *reinterpret_cast<const uint32*>(blends + i * stride7 + 4)
			: *reinterpret_cast<const uint8*>(blends + i * stride7 + 1);
		if (idx + 3 >= paletteCount * 4) {
			s_packetSkippedPalette++;
			continue;
		}

		const auto pos = reinterpret_cast<const float*>(positions + i * stride0);
		const float* b0 = src + (idx + 0) * 4;
		const float* b1 = src + (idx + 1) * 4;
		const float* b2 = src + (idx + 2) * 4;
		const float* b3 = src + (idx + 3) * 4;

		const float x = pos[0];
		const float y = pos[1];
		const float z = pos[2];

		const float px = x * b0[0] + y * b1[0] + z * b2[0] + b3[0];
		const float py = x * b0[1] + y * b1[1] + z * b2[1] + b3[1];
		const float pz = x * b0[2] + y * b1[2] + z * b2[2] + b3[2];
		const float pw = x * b0[3] + y * b1[3] + z * b2[3] + b3[3];

		const float c0 = px * ws[0] + py * ws[4] + pz * ws[8] + pw * ws[12];
		const float c1 = px * ws[1] + py * ws[5] + pz * ws[9] + pw * ws[13];
		const float c3 = px * ws[3] + py * ws[7] + pz * ws[11] + pw * ws[15];

		const float o0 = c0 * scale[0] + c3 * offset[0];
		const float o1 = -(c1 * scale[1] + c3 * offset[1]);
		const float o3 = c3 * scale[3] + c3 * offset[3];

		if (o3 <= 1e-6f) {
			s_packetSkippedClip++;
			continue;
		}

		const float sx = (o0 / o3 * 0.5f + 0.5f) * display.x;
		const float sy = (0.5f - o1 / o3 * 0.5f) * display.y;

		if (sx < minX) minX = sx;
		if (sx > maxX) maxX = sx;
		if (sy < minY) minY = sy;
		if (sy > maxY) maxY = sy;
	}

	if (maxX < minX || maxY < minY) {
		return;
	}

	auto& entry = s_packetBuilding[s_packetBuildingCount++];
	entry.packet = static_cast<uintptr_t>(packetAddress);
	entry.minX   = minX;
	entry.minY   = minY;
	entry.maxX   = maxX;
	entry.maxY   = maxY;
	entry.mode       = mode;
	entry.signature  = signature;
	entry.occurrence = 0;
	entry.model      = 0;
	entry.meshIndex  = -1;
	FindMeshRange(static_cast<uintptr_t>(packetAddress), entry.model, entry.meshIndex);
}

using DrawMeshPacketFn = int64(__fastcall*)(int64);

int64 __fastcall DrawMeshPacketHook(int64 packet) {
	const int before = s_packetBuildingCount;
	if (g_showMenuRectsWindow || g_showMenuMeshes || ScreenActiveRecently()
		|| CrimsonButtonPrompts::g_captureMenuMeshes) {
		CapturePacket(packet);
	}

	if (CrimsonButtonPrompts::g_replaceMeshGlyphs && s_packetBuildingCount > before) {
		const DrawnPacket& entry = s_packetBuilding[before];
		if (entry.meshIndex >= 0) {
			const uintptr_t modelAddr = static_cast<uintptr_t>(entry.model);
			for (int screen = 0; screen < MENU_SCREEN_TOTAL; screen++) {
				const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(s_screenObject[screen]);
				if (!objectAddr || modelAddr < objectAddr || modelAddr >= objectAddr + 0x10000 || !IsScreenActive(screen)) {
					continue;
				}
				const char* name = ScreenName(screen);
				const int cell = CrimsonButtonPrompts::FindMeshGlyphCell(name, static_cast<uint32>(modelAddr - objectAddr), entry.meshIndex);
				if (cell < 0) {
					continue;
				}
				if (CrimsonButtonPrompts::ShouldDrawMeshGlyphAtNative(name)) {
					CrimsonButtonPrompts::AddMeshGlyph(cell, entry.minX, entry.minY, entry.maxX, entry.maxY);
				}
				if (CrimsonButtonPrompts::g_captureMenuMeshes) {
					const float rect[4] = { entry.minX, entry.minY, entry.maxX, entry.maxY };
					CrimsonButtonPrompts::OnMeshPacketDrawn(packet, rect, entry.model, entry.meshIndex);
				}
				return 0;
			}
		}
	}

	const int64 result = s_drawMeshPacketHook->GetTrampoline<DrawMeshPacketFn>()(packet);

	if (CrimsonButtonPrompts::g_captureMenuMeshes) {
		if (s_packetBuildingCount > before) {
			const DrawnPacket& entry = s_packetBuilding[before];
			const float rect[4] = { entry.minX, entry.minY, entry.maxX, entry.maxY };
			CrimsonButtonPrompts::OnMeshPacketDrawn(packet, rect, entry.model, entry.meshIndex);
		}
		else {
			CrimsonButtonPrompts::OnMeshPacketDrawn(packet, nullptr, 0, -1);
		}
	}

	if (((CrimsonButtonPrompts::g_drawPanelGlyphs && CrimsonButtonPrompts::HasPanelOverlays()) ||
		CrimsonButtonPrompts::g_listPanelTextures) && s_packetBuildingCount > before) {
		const DrawnPacket& entry = s_packetBuilding[before];
		if (entry.meshIndex >= 0) {
			const uintptr_t modelAddr = static_cast<uintptr_t>(entry.model);
			for (int screen = 0; screen < MENU_SCREEN_TOTAL; screen++) {
				const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(s_screenObject[screen]);
				if (!objectAddr || modelAddr < objectAddr || modelAddr >= objectAddr + 0x10000 || !IsScreenActive(screen)) {
					continue;
				}
				// sRender+0x10, PS slot 0 still has the panel's texture after the draw call
				ID3D11ShaderResourceView* srv = nullptr;
				auto deviceContext = *reinterpret_cast<ID3D11DeviceContext**>(appBaseAddr + 0xC0B410 + 0x10);
				if (deviceContext) {
					deviceContext->PSGetShaderResources(0, 1, &srv);
				}
				const float rect[4] = { entry.minX, entry.minY, entry.maxX, entry.maxY };
				CrimsonButtonPrompts::OnPanelPacketDrawn(ScreenName(screen), srv,
					static_cast<uint32>(modelAddr - objectAddr), entry.meshIndex, rect);
				if (srv) {
					srv->Release();
				}
				break;
			}
		}
	}
	return result;
}

using LinkMeshPacketsFn = int64(__fastcall*)(int64, uint16);

int64 __fastcall LinkMeshPacketsHook(int64 model, uint16 buf) {
	const int64 result = s_linkMeshPacketsHook->GetTrampoline<LinkMeshPacketsFn>()(model, buf);

	if (g_showMenuRectsWindow || g_showMenuMeshes || ScreenActiveRecently()) {
		LinkScreenMeshes(model, buf);
	}
	return result;
}

struct IndexedRect {
	MenuHitRect rect;
	int index;
	PanelRole role;
};

bool PickMatchesDrawn(const PanelPick& pick, const DrawnPacket& drawn, uintptr_t objectAddr) {
	if (pick.mesh) {
		if (!objectAddr || drawn.meshIndex < 0) {
			return false;
		}
		const uintptr_t modelAddr = static_cast<uintptr_t>(drawn.model);
		if (modelAddr < objectAddr || modelAddr >= objectAddr + 0x10000) {
			return false;
		}
		return static_cast<uint32>(modelAddr - objectAddr) == pick.meshOffset && drawn.meshIndex == pick.meshIndex;
	}
	return drawn.signature == pick.signature && drawn.occurrence == pick.occurrence;
}

int StatusMapPenY(int value, int16 offset, int scale) {
	return (value + offset) * scale;
}

// Area rows start at 0x18, the room list draws its six visible slots at 0x30, those are picker rows 16 and up.
int CollectStatusMapRects(int screen, IndexedRect* out, int maxOut, MenuHitRect* arrow, bool* hasArrow) {
	if (hasArrow) {
		*hasArrow = false;
	}

	const auto bytes = static_cast<const uint8*>(s_screenObject[screen]);
	if (!bytes || bytes[9] != 1) {
		return 0;
	}

	const int state = bytes[8];
	if (state != 3 && state != 4) {
		return 0;
	}

	FrameProjection projection;
	if (!ReadFrameProjection(projection)) {
		return 0;
	}

	const uintptr_t frameState = *reinterpret_cast<const uintptr_t*>(appBaseAddr + 0xD6D300);
	const int16 penOffset = *reinterpret_cast<const int16*>(frameState + 0x2E);
	const int penScale = (*reinterpret_cast<const uint8*>(frameState + 0x03) != 0) ? 2 : 1;

	const bool areaList = (state == 3);
	const uint32 caller = areaList ? STATUSMAP_AREA_CALLER : STATUSMAP_ROOM_CALLER;
	const int base = areaList ? 0x18 : 0x30;
	const int firstRow = areaList ? 0 : 16;
	const int slots = areaList ? 16 : 6;

	int minX[MENU_ROW_MAX] = {};
	int maxX[MENU_ROW_MAX] = {};
	bool any[MENU_ROW_MAX] = {};

	for (int i = 0; i < s_drawnCount; i++) {
		const auto& rect = s_drawn[i];
		// The area caller also draws a header at 0x20, only the list entries start at 0x100.
		if (rect.caller != caller || (areaList && rect.x < 0x100)) {
			continue;
		}
		const int a = rect.y / penScale - penOffset;
		if (a - base < -6) {
			continue;
		}
		const int slot = (a - base + 6) / 12;
		if (slot < 0 || slot >= slots || std::abs(a - (base + 12 * slot)) > 3) {
			continue;
		}
		const int row = firstRow + slot;
		if (!any[row]) {
			minX[row] = rect.x;
			maxX[row] = rect.x + rect.width;
			any[row] = true;
			continue;
		}
		minX[row] = (std::min)(minX[row], static_cast<int>(rect.x));
		maxX[row] = (std::max)(maxX[row], static_cast<int>(rect.x + rect.width));
	}

	int count = 0;
	for (int row = 0; row < MENU_ROW_MAX && count < maxOut; row++) {
		if (!any[row]) {
			continue;
		}
		const int slot = row - firstRow;
		const ImVec2 min = FrameToScreen(projection, static_cast<float>(minX[row]),
			static_cast<float>(StatusMapPenY(base + 12 * slot, penOffset, penScale)));
		const ImVec2 max = FrameToScreen(projection, static_cast<float>(maxX[row]),
			static_cast<float>(StatusMapPenY(base + 12 * (slot + 1), penOffset, penScale)));
		out[count].rect.x = static_cast<int16>(std::floor(min.x));
		out[count].rect.y = static_cast<int16>(std::floor(min.y));
		out[count].rect.w = static_cast<int16>(std::ceil(max.x) - std::floor(min.x));
		out[count].rect.h = static_cast<int16>(std::ceil(max.y) - std::floor(min.y));
		out[count].index  = row;
		out[count].role   = PANEL_ROLE_ROW;
		count++;
	}

	// More-rooms arrow, text in some languages and an uncaptured triangle otherwise, only while rooms are left.
	if (!areaList) {
		const int room = ReadBytesField(bytes + 0xBD1A, 2) - ReadBytesField(bytes + 0xBD1C, 2) + 6;
		if (room < 0 || room >= 20 || ReadBytesField(bytes + 0xBE30 + room * 4, 4) == -1) {
			return count;
		}

		int arrowMinX = 0;
		int arrowMinY = 0;
		int arrowMaxX = 0;
		int arrowMaxY = 0;
		bool anySegment = false;
		for (int i = 0; i < s_drawnCount; i++) {
			const auto& rect = s_drawn[i];
			if (rect.caller != STATUSMAP_ARROW_CALLER) {
				continue;
			}
			if (!anySegment) {
				arrowMinX = rect.x;
				arrowMinY = rect.y;
				arrowMaxX = rect.x + rect.width;
				arrowMaxY = rect.y + rect.height;
				anySegment = true;
				continue;
			}
			arrowMinX = (std::min)(arrowMinX, static_cast<int>(rect.x));
			arrowMinY = (std::min)(arrowMinY, static_cast<int>(rect.y));
			arrowMaxX = (std::max)(arrowMaxX, static_cast<int>(rect.x + rect.width));
			arrowMaxY = (std::max)(arrowMaxY, static_cast<int>(rect.y + rect.height));
		}
		if (!anySegment) {
			arrowMinX = 0x64;
			arrowMinY = StatusMapPenY(0x76, penOffset, penScale);
			arrowMaxX = 0x7C;
			arrowMaxY = StatusMapPenY(0x86, penOffset, penScale);
		}

		const ImVec2 min = FrameToScreen(projection, static_cast<float>(arrowMinX), static_cast<float>(arrowMinY));
		const ImVec2 max = FrameToScreen(projection, static_cast<float>(arrowMaxX), static_cast<float>(arrowMaxY));
		if (arrow) {
			arrow->x = static_cast<int16>(std::floor(min.x));
			arrow->y = static_cast<int16>(std::floor(min.y));
			arrow->w = static_cast<int16>(std::ceil(max.x) - std::floor(min.x));
			arrow->h = static_cast<int16>(std::ceil(max.y) - std::floor(min.y));
		}
		if (hasArrow) {
			*hasArrow = true;
		}
	}

	return count;
}

// The map always uses captured text. Yes/No prompts use it if they have no picks.
int CollectHitRects(int screen, int rowCount, IndexedRect* out) {
	if (IsStatusMapScreen(screen)) {
		const int total = CollectStatusMapRects(screen, out, MENU_HIT_RECT_MAX, nullptr, nullptr);
		int count = 0;
		for (int i = 0; i < total; i++) {
			if (out[i].index >= rowCount) {
				continue;
			}
			out[count++] = out[i];
		}
		return count;
	}

	RefreshPanelPicks();

	const int pickCount = s_panelPickCounts[screen];
	if (pickCount > 0) {
		float minX[MENU_ROW_MAX * PANEL_ROLE_COUNT];
		float minY[MENU_ROW_MAX * PANEL_ROLE_COUNT];
		float maxX[MENU_ROW_MAX * PANEL_ROLE_COUNT];
		float maxY[MENU_ROW_MAX * PANEL_ROLE_COUNT];
		bool any[MENU_ROW_MAX * PANEL_ROLE_COUNT] = {};
		for (int i = 0; i < MENU_ROW_MAX * PANEL_ROLE_COUNT; i++) {
			minX[i] = 1e30f;
			minY[i] = 1e30f;
			maxX[i] = -1e30f;
			maxY[i] = -1e30f;
		}

		const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(s_screenObject[screen]);

		for (int p = 0; p < pickCount; p++) {
			const auto& pick = s_panelPicks[screen][p];
			if (IsScreenRole(pick.role) || pick.row < 0 || pick.row >= rowCount || pick.row >= MENU_ROW_MAX) {
				continue;
			}
			for (int i = 0; i < s_packetDrawnCount; i++) {
				const auto& drawn = s_packetDrawn[i];
				if (!PickMatchesDrawn(pick, drawn, objectAddr)) {
					continue;
				}
				const int group = pick.row * PANEL_ROLE_COUNT + static_cast<int>(pick.role);
				if (drawn.minX < minX[group]) minX[group] = drawn.minX;
				if (drawn.minY < minY[group]) minY[group] = drawn.minY;
				if (drawn.maxX > maxX[group]) maxX[group] = drawn.maxX;
				if (drawn.maxY > maxY[group]) maxY[group] = drawn.maxY;
				any[group] = true;
			}
		}

		int count = 0;
		for (int row = 0; row < rowCount && row < MENU_ROW_MAX && count < MENU_HIT_RECT_MAX; row++) {
			for (int role = 0; role < PANEL_ROLE_COUNT && count < MENU_HIT_RECT_MAX; role++) {
				const int group = row * PANEL_ROLE_COUNT + role;
				if (!any[group]) {
					continue;
				}
				out[count].rect.x = static_cast<int16>(std::floor(minX[group]));
				out[count].rect.y = static_cast<int16>(std::floor(minY[group]));
				out[count].rect.w = static_cast<int16>(std::ceil(maxX[group]) - std::floor(minX[group]));
				out[count].rect.h = static_cast<int16>(std::ceil(maxY[group]) - std::floor(minY[group]));
				out[count].index  = row;
				out[count].role   = static_cast<PanelRole>(role);
				count++;
			}
		}
		return count;
	}

	const PromptTextCallers* callers = FindPromptCallers(screen);
	if (!callers) {
		return 0;
	}

	FrameProjection projection;
	if (!ReadFrameProjection(projection)) {
		return 0;
	}

	int count = 0;
	for (int i = 0; i < s_drawnCount && count < MENU_ROW_MAX; i++) {
		const auto& rect = s_drawn[i];
		if (rect.caller != callers->yesCaller && rect.caller != callers->noCaller) {
			continue;
		}

		const ImVec2 min = FrameToScreen(projection, static_cast<float>(rect.x), static_cast<float>(rect.y));
		const ImVec2 max = FrameToScreen(projection, static_cast<float>(rect.x + rect.width), static_cast<float>(rect.y + rect.height));
		auto& hit  = out[count++];
		hit.rect.x = static_cast<int16>(std::floor(min.x));
		hit.rect.y = static_cast<int16>(std::floor(min.y));
		hit.rect.w = static_cast<int16>(std::ceil(max.x) - std::floor(min.x));
		hit.rect.h = static_cast<int16>(std::ceil(max.y) - std::floor(min.y));
		hit.index  = (rect.caller == callers->yesCaller) ? 0 : 1;
		hit.role   = PANEL_ROLE_ROW;
	}
	return count;
}

// FileSec tab panels, the three tab models sit at 0x2040 + 0x780 * k whatever the labels say.
int FileSecTabAtMouse(int screen, ImVec2 mouse) {
	RefreshPanelPicks();

	const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(s_screenObject[screen]);
	for (int p = 0; p < s_panelPickCounts[screen]; p++) {
		const auto& pick = s_panelPicks[screen][p];
		if (!pick.mesh || (pick.role != PANEL_ROLE_L1 && pick.role != PANEL_ROLE_R1)) {
			continue;
		}
		if (pick.meshOffset < 0x2040) {
			continue;
		}
		const uint32 rel = pick.meshOffset - 0x2040;
		if (rel % 0x780 != 0 || rel >= 0x780 * 3) {
			continue;
		}
		const int tab = static_cast<int>(rel / 0x780);

		for (int i = 0; i < s_packetDrawnCount; i++) {
			const auto& drawn = s_packetDrawn[i];
			if (!PickMatchesDrawn(pick, drawn, objectAddr)) {
				continue;
			}
			MenuHitRect rect;
			rect.x = static_cast<int16>(std::floor(drawn.minX));
			rect.y = static_cast<int16>(std::floor(drawn.minY));
			rect.w = static_cast<int16>(std::ceil(drawn.maxX) - std::floor(drawn.minX));
			rect.h = static_cast<int16>(std::ceil(drawn.maxY) - std::floor(drawn.minY));
			if (ContainsScreenPoint(rect, mouse)) {
				return tab;
			}
		}
	}
	return -1;
}

int CollectTabRects(int screen, IndexedRect* out) {
	RefreshPanelPicks();

	const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(s_screenObject[screen]);

	float minX[PANEL_ROLE_COUNT];
	float minY[PANEL_ROLE_COUNT];
	float maxX[PANEL_ROLE_COUNT];
	float maxY[PANEL_ROLE_COUNT];
	bool any[PANEL_ROLE_COUNT] = {};
	for (int i = 0; i < PANEL_ROLE_COUNT; i++) {
		minX[i] = 1e30f;
		minY[i] = 1e30f;
		maxX[i] = -1e30f;
		maxY[i] = -1e30f;
	}

	for (int p = 0; p < s_panelPickCounts[screen]; p++) {
		const auto& pick = s_panelPicks[screen][p];
		if (!IsScreenRole(pick.role)) {
			continue;
		}
		const int role = static_cast<int>(pick.role);
		for (int i = 0; i < s_packetDrawnCount; i++) {
			const auto& drawn = s_packetDrawn[i];
			if (!PickMatchesDrawn(pick, drawn, objectAddr)) {
				continue;
			}
			if (drawn.minX < minX[role]) minX[role] = drawn.minX;
			if (drawn.minY < minY[role]) minY[role] = drawn.minY;
			if (drawn.maxX > maxX[role]) maxX[role] = drawn.maxX;
			if (drawn.maxY > maxY[role]) maxY[role] = drawn.maxY;
			any[role] = true;
		}
	}

	int count = 0;
	for (int role = PANEL_ROLE_L1; role < PANEL_ROLE_COUNT && count < MENU_HIT_RECT_MAX; role++) {
		if (!any[role]) {
			continue;
		}
		out[count].rect.x = static_cast<int16>(std::floor(minX[role]));
		out[count].rect.y = static_cast<int16>(std::floor(minY[role]));
		out[count].rect.w = static_cast<int16>(std::ceil(maxX[role]) - std::floor(minX[role]));
		out[count].rect.h = static_cast<int16>(std::ceil(maxY[role]) - std::floor(minY[role]));
		out[count].index  = 0;
		out[count].role   = static_cast<PanelRole>(role);
		count++;
	}

	if (IsStatusMapScreen(screen)) {
		IndexedRect rows[MENU_HIT_RECT_MAX] = {};
		MenuHitRect arrow = {};
		bool hasArrow = false;
		const int rowTotal = CollectStatusMapRects(screen, rows, MENU_HIT_RECT_MAX, &arrow, &hasArrow);

		if (hasArrow && count < MENU_HIT_RECT_MAX) {
			auto& down = out[count++];
			down.rect  = arrow;
			down.index = 0;
			down.role  = PANEL_ROLE_DOWN;
		}

		const MenuHitRect* parts[MENU_ROW_MAX + 1] = {};
		int partCount = 0;
		for (int i = 0; i < rowTotal; i++) {
			parts[partCount++] = &rows[i].rect;
		}
		if (hasArrow) {
			parts[partCount++] = &arrow;
		}

		if (partCount > 0 && count < MENU_HIT_RECT_MAX) {
			int scrollMinX = parts[0]->x;
			int scrollMinY = parts[0]->y;
			int scrollMaxX = parts[0]->x + parts[0]->w;
			int scrollMaxY = parts[0]->y + parts[0]->h;
			for (int i = 1; i < partCount; i++) {
				scrollMinX = (std::min)(scrollMinX, static_cast<int>(parts[i]->x));
				scrollMinY = (std::min)(scrollMinY, static_cast<int>(parts[i]->y));
				scrollMaxX = (std::max)(scrollMaxX, static_cast<int>(parts[i]->x) + parts[i]->w);
				scrollMaxY = (std::max)(scrollMaxY, static_cast<int>(parts[i]->y) + parts[i]->h);
			}
			auto& scroll = out[count++];
			scroll.rect.x = static_cast<int16>(scrollMinX);
			scroll.rect.y = static_cast<int16>(scrollMinY);
			scroll.rect.w = static_cast<int16>(scrollMaxX - scrollMinX);
			scroll.rect.h = static_cast<int16>(scrollMaxY - scrollMinY);
			scroll.index  = 0;
			scroll.role   = PANEL_ROLE_SCROLL;
		}
	}
	return count;
}

bool ArrowScreenAtMouse(int& outScreen, bool& outVertical) {
	const ImVec2 mouse = ImGui::GetIO().MousePos;
	int hitScreen[3] = { -1, -1, -1 };
	int hitX[3] = { 0, 0, 0 };
	int hitPriority = -1;

	for (int screen = 0; screen < MENU_SCREEN_TOTAL; screen++) {
		if (!IsScreenActive(screen) || IsPromptSuppressed(screen)
			|| (s_panelPickCounts[screen] <= 0 && !IsStatusMapScreen(screen))) {
			continue;
		}

		IndexedRect screenRects[MENU_HIT_RECT_MAX] = {};
		const int screenCount = CollectTabRects(screen, screenRects);
		for (int i = 0; i < screenCount; i++) {
			if (!IsVerticalRole(screenRects[i].role) || !ContainsScreenPoint(screenRects[i].rect, mouse)) {
				continue;
			}
			const int rank = (screenRects[i].role == PANEL_ROLE_SCROLL) ? 2 : 0;
			if (hitScreen[rank] < 0 || screenRects[i].rect.x > hitX[rank]) {
				hitScreen[rank] = screen;
				hitX[rank]      = screenRects[i].rect.x;
			}
		}

		IndexedRect rects[MENU_HIT_RECT_MAX] = {};
		const int count = CollectHitRects(screen, HitRowCount(screen), rects);
		for (int i = 0; i < count; i++) {
			if (rects[i].role == PANEL_ROLE_ROW || !ContainsScreenPoint(rects[i].rect, mouse)) {
				continue;
			}

			const int priority = RolePriority(rects[i].role);
			if (hitScreen[1] < 0 || priority > hitPriority || (priority == hitPriority && rects[i].rect.x > hitX[1])) {
				hitScreen[1] = screen;
				hitX[1]      = rects[i].rect.x;
				hitPriority  = priority;
			}
		}
	}

	for (int rank = 0; rank < 3; rank++) {
		if (hitScreen[rank] >= 0) {
			outScreen   = hitScreen[rank];
			outVertical = rank != 1;
			return true;
		}
	}

	outScreen   = -1;
	outVertical = false;
	return false;
}

WheelAxis AutoWheelAxis(int screen) {
	if (screen == MENU_SCREEN_YESNO
		|| screen == MENU_SCREEN_MEMCARD_YESNO
		|| screen == MENU_SCREEN_COUNT + MEMCARD_GENERIC_INDEX) {
		return WHEEL_AXIS_HORIZONTAL;
	}

	IndexedRect rects[MENU_HIT_RECT_MAX] = {};
	const int count = CollectHitRects(screen, HitRowCount(screen), rects);

	bool seen[MENU_ROW_MAX] = {};
	int rowY[MENU_ROW_MAX] = {};
	int rowX[MENU_ROW_MAX] = {};
	for (int i = 0; i < count; i++) {
		if (rects[i].role != PANEL_ROLE_ROW || rects[i].index < 0 || rects[i].index >= MENU_ROW_MAX) {
			continue;
		}
		if (!seen[rects[i].index]) {
			seen[rects[i].index] = true;
			rowY[rects[i].index] = rects[i].rect.y + rects[i].rect.h / 2;
			rowX[rects[i].index] = rects[i].rect.x + rects[i].rect.w / 2;
		}
	}

	int rows = 0;
	for (int index = 0; index < MENU_ROW_MAX; index++) {
		rows += seen[index] ? 1 : 0;
	}
	if (rows < 2) {
		return WHEEL_AXIS_OFF;
	}

	bool ordered = true;
	bool first = true;
	int lastY = 0;
	for (int index = 0; index < MENU_ROW_MAX; index++) {
		if (!seen[index]) {
			continue;
		}
		if (!first && rowY[index] <= lastY) {
			ordered = false;
			break;
		}
		first = false;
		lastY = rowY[index];
	}
	if (ordered) {
		return WHEEL_AXIS_VERTICAL;
	}

	ordered = true;
	first = true;
	int lastX = 0;
	for (int index = 0; index < MENU_ROW_MAX; index++) {
		if (!seen[index]) {
			continue;
		}
		if (!first && rowX[index] <= lastX) {
			ordered = false;
			break;
		}
		first = false;
		lastX = rowX[index];
	}
	if (ordered) {
		return WHEEL_AXIS_HORIZONTAL;
	}

	int minY = 0;
	int maxY = 0;
	int minX = 0;
	int maxX = 0;
	bool any = false;
	for (int index = 0; index < MENU_ROW_MAX; index++) {
		if (!seen[index]) {
			continue;
		}
		if (!any) {
			minY = maxY = rowY[index];
			minX = maxX = rowX[index];
			any = true;
			continue;
		}
		minY = (std::min)(minY, rowY[index]);
		maxY = (std::max)(maxY, rowY[index]);
		minX = (std::min)(minX, rowX[index]);
		maxX = (std::max)(maxX, rowX[index]);
	}
	return ((maxY - minY) >= (maxX - minX)) ? WHEEL_AXIS_VERTICAL : WHEEL_AXIS_HORIZONTAL;
}

WheelAxis ResolveWheelAxis(int screen) {
	if (s_wheelAxis[screen] != WHEEL_AXIS_AUTO) {
		return s_wheelAxis[screen];
	}
	return AutoWheelAxis(screen);
}

// The screen the wheel steps, the one with rows under the mouse first, else the first live one.
// A screen picked by the mouse that resolves to off stays off, we don't hop to another one.
bool WheelScreen(int& outScreen, bool& outHorizontal) {
	const ImVec2 mouse = ImGui::GetIO().MousePos;

	int fallback = -1;
	for (int screen = 0; screen < MENU_SCREEN_TOTAL; screen++) {
		if (!IsScreenActive(screen) || IsPromptSuppressed(screen)) {
			continue;
		}
		if (screen == MENU_SCREEN_COUNT + MEMCARD_GENERIC_INDEX && McAppliPromptOpen()) {
			continue;
		}

		IndexedRect rects[MENU_HIT_RECT_MAX] = {};
		const int count = CollectHitRects(screen, HitRowCount(screen), rects);
		for (int i = 0; i < count; i++) {
			if (rects[i].role != PANEL_ROLE_ROW || !ContainsScreenPoint(rects[i].rect, mouse)) {
				continue;
			}
			const WheelAxis axis = ResolveWheelAxis(screen);
			if (axis == WHEEL_AXIS_OFF) {
				outScreen     = -1;
				outHorizontal = false;
				return false;
			}
			outScreen     = screen;
			outHorizontal = (axis == WHEEL_AXIS_HORIZONTAL);
			return true;
		}

		if (fallback < 0 && ResolveWheelAxis(screen) != WHEEL_AXIS_OFF) {
			fallback = screen;
		}
	}

	if (fallback < 0) {
		outScreen     = -1;
		outHorizontal = false;
		return false;
	}
	outScreen     = fallback;
	outHorizontal = (ResolveWheelAxis(fallback) == WHEEL_AXIS_HORIZONTAL);
	return true;
}

bool GenericGateOpen(int index, const uint8* bytes) {
	if (index == CUSTOMGUN_GENERIC_INDEX || index == CUSTOMGUNV_GENERIC_INDEX) {
		return bytes[8] == 2 && bytes[9] == 1;
	}
	if (index == CUSTOMINDEX_GENERIC_INDEX || index == CUSTOMINDEXV_GENERIC_INDEX
		|| index == CUSTOMITEM_GENERIC_INDEX || index == VERGILWEAPON_GENERIC_INDEX) {
		return bytes[8] == 2;
	}
	if (index == CUSTOMSKILL_GENERIC_INDEX) {
		return bytes[8] == 1 && (bytes[0x2E2D] & 1) == 0;
	}
	if (index == CUSTOMWEAPON_GENERIC_INDEX) {
		return (bytes[9] == 3 || bytes[9] == 5) && bytes[0x41A9] == 0;
	}
	if (index == MISSIONSTART_GENERIC_INDEX) {
		return bytes[8] == 2 && bytes[0x2740] == 1 && *reinterpret_cast<const int32*>(bytes + 0x2744) != 0;
	}
	if (index == RESULT_GENERIC_INDEX) {
		return bytes[9] == 8 && bytes[0x7272] == 0;
	}
	if (index == RESULTBP_GENERIC_INDEX) {
		return bytes[8] == 1 && bytes[9] == 5;
	}
	if (index == STYLESELECT_GENERIC_INDEX) {
		return bytes[8] == 1 && bytes[9] == 0;
	}
	if (index == BRIGHT_GENERIC_INDEX) {
		return bytes[8] == 1 && bytes[9] == 1;
	}
	if (index == CONTROL_GENERIC_INDEX) {
		return bytes[8] == 1 && bytes[0x2E43] == 0 && bytes[0x2E44] != 1;
	}
	if (index == DEMODIGEST_GENERIC_INDEX) {
		return bytes[8] == 1;
	}
	if (index == GALLERY_GENERIC_INDEX) {
		return bytes[8] == 1 && bytes[9] == 2;
	}
	return true;
}

bool GenericRowValid(int index, const uint8* bytes, int row) {
	switch (index) {
	case CUSTOMGUN_GENERIC_INDEX:
		return ((*reinterpret_cast<const uint16*>(bytes + 0x3D0E) >> row) & 1) != 0;
	case CUSTOMINDEX_GENERIC_INDEX:
	case CUSTOMINDEXV_GENERIC_INDEX:
		return row >= 1 && row <= 6;
	case CUSTOMSKILL_GENERIC_INDEX:
		return static_cast<signed char>(bytes[0x2E32 + row]) >= 0;
	case CUSTOMWEAPON_GENERIC_INDEX: {
		const uint8 mask = (bytes[9] == 3) ? bytes[0x41A4] : bytes[0x41A5];
		return ((mask >> row) & 1) != 0;
	}
	case MISSIONSTART_GENERIC_INDEX:
		return row >= 1 && row <= 2;
	case STYLESELECT_GENERIC_INDEX:
		return row < 6 && bytes[0x98C6 + row] != 0;
	default:
		return true;
	}
}

int TitleRowBase(uint8 substate) {
	switch (substate) {
	case 0: return 0;
	case 1: return 3;
	case 2: return 5;
	case 3: return 7;
	case 4: return 9;
	case 5: return 11;
	default: return -1;
	}
}

int TitleOptionValue(int value) {
	return (value == 0 || value == 1) ? value : -1;
}

int TitleOptionIndex(const uint8* bytes, uint8 substate) {
	switch (substate) {
	case 1:
		return (bytes[0x4565] == 0) ? 0 : ((bytes[0x4565] == 3) ? 1 : -1);
	case 2:
		return TitleOptionValue(*reinterpret_cast<const int32*>(appBaseAddr + 0xC8F25C));
	case 3:
		return TitleOptionValue(*reinterpret_cast<const uint8*>(appBaseAddr + 0xC8F261));
	case 4:
		return TitleOptionValue(*reinterpret_cast<const uint8*>(appBaseAddr + 0xC8F262));
	case 5:
		return TitleOptionValue(*reinterpret_cast<const uint8*>(appBaseAddr + 0xC8F263));
	default:
		return -1;
	}
}

// CUIDGoldOrb_MenuInput_sub_1402930F0 only reads input on these mode and substate pairs.
bool GoldOrbInputOpen(const uint8* bytes) {
	if (bytes[8] != 2) {
		return false;
	}
	const int mode = *reinterpret_cast<const int32*>(bytes + 0x1900);
	const uint8 substate = bytes[9];
	if (mode == 5) {
		return substate == 5 || substate == 7 || substate == 8;
	}
	if (mode == 6) {
		return substate == 7 || substate == 8 || substate == 0xA || substate == 0xB;
	}
	return false;
}

int ReadRow(int screen, void* object, int& rowCount) {
	const auto bytes = static_cast<uint8*>(object);
	rowCount = 0;

	if (IsGenericScreen(screen)) {
		const int index = GenericIndex(screen);
		const GenericScreenDef& def = GENERIC_SCREENS[index];
		if (def.gateRva != 0 && (*reinterpret_cast<uint32*>(appBaseAddr + def.gateRva) & def.gateMask) == 0) {
			return 0;
		}
		if (index == STATUSFILESEC_GENERIC_INDEX) {
			if (bytes[8] != 5) {
				return 0;
			}
			if (MaxPickedRow(screen) + 1 <= 0) {
				return 0;
			}
			// Row is the absolute file at +0xD10E, in file units, the game rejects invalid files itself.
			rowCount = 256;
			return static_cast<int>(bytes[0xD10E]);
		}
		if (index == STATUSMAP_GENERIC_INDEX) {
			if (bytes[9] != 1) {
				return 0;
			}
			if (bytes[8] == 3) {
				rowCount = 16;
				return ReadBytesField(bytes + 0xBD18, 2);
			}
			if (bytes[8] == 4) {
				rowCount = 22;
				return 16 + ReadBytesField(bytes + 0xBD1C, 2);
			}
			return 0;
		}
		if (index == GOLDORB_GENERIC_INDEX) {
			if (!GoldOrbInputOpen(bytes)) {
				return 0;
			}
			if (bytes[0x1908] == 1) {
				rowCount = 5;
				return 3 + bytes[0x1906];
			}
			rowCount = 3;
			return bytes[0x1905];
		}
		if (index == GALLERY_GENERIC_INDEX) {
			if (!GenericGateOpen(index, bytes)) {
				return 0;
			}
			// Rows are the 5 visible slots, +0x478C item and +0x4780 its slot, CUIDGallery_ListInput_sub_140290AE0.
			rowCount = 5;
			return ReadBytesField(bytes + 0x4780, 4);
		}
		if (!GenericGateOpen(index, bytes)) {
			return 0;
		}
		if (index == BRIGHT_GENERIC_INDEX) {
			rowCount = 1;
			return 0;
		}
		const RowField& field = s_rowFields[index];
		if (!field.valid) {
			return 0;
		}
		rowCount = MaxPickedRow(screen) + 1;
		if (rowCount <= 0) {
			return 0;
		}
		return ReadFieldValue(object, field) - field.bias;
	}

	switch (screen) {
	case MENU_SCREEN_YESNO:
		if (!bytes[0x1440]) {
			return 0;
		}
		rowCount = 2;
		return bytes[0x1441];
	case MENU_SCREEN_TITLE: {
		if (bytes[0x4561] != 0 || *reinterpret_cast<uint8*>(appBaseAddr + 0xCA7890) != 0) {
			return 0;
		}
		const uint8 substate = bytes[0x09];
		const int base = TitleRowBase(substate);
		if (base < 0) {
			return 0;
		}
		if (base == 0) {
			rowCount = 3;
			return bytes[0x4563];
		}
		// The character page keeps its rows closed until the roster is up.
		if (substate == 1 && bytes[0x0A] != 2) {
			return 0;
		}
		const int option = TitleOptionIndex(bytes, substate);
		if (option < 0) {
			return 0;
		}
		rowCount = base + 2;
		return base + option;
	}
	case MENU_SCREEN_OPTIONS:
		rowCount = 3;
		return bytes[0x1782];
	case MENU_SCREEN_PAUSE:
		rowCount = 6;
		return static_cast<int>(*reinterpret_cast<int32*>(bytes + 0xCC));
	case MENU_SCREEN_PAUSE_CONFIRM:
		rowCount = 2;
		return static_cast<int>(*reinterpret_cast<int32*>(bytes + 0xD0));
	case MENU_SCREEN_MEMCARD_YESNO: {
		const auto mc = reinterpret_cast<CMcAppli*>(appBaseAddr + 0xCF3310);
		if ((mc->flags & 0x80000000) == 0) {
			return 0;
		}
		rowCount = 2;
		return mc->yesNo;
	}
	default:
		return 0;
	}
}

bool StepRow(int screen, void* object, int row) {
	const auto bytes = static_cast<uint8*>(object);
	const bool generic = IsGenericScreen(screen);
	const int index = generic ? GenericIndex(screen) : -1;

	int rowCount = 0;
	const int current = ReadRow(screen, object, rowCount);
	if (rowCount <= 0 || row < 0 || row >= rowCount) {
		return false;
	}

	if (generic && !GenericRowValid(index, bytes, row)) {
		return false;
	}

	if (index == STATUSMAP_GENERIC_INDEX) {
		if (bytes[8] == 3) {
			// The area list skips empty slots and wraps, -1 is one of them.
			if (row > 15 || ReadBytesField(bytes + 0xBDF0 + row * 4, 4) == -1) {
				return false;
			}
		} else if (bytes[8] == 4) {
			const int area = ReadBytesField(bytes + 0xBD1A, 2) - ReadBytesField(bytes + 0xBD1C, 2) + (row - 16);
			if (row < 16 || row > 21 || area < 0 || area >= 20) {
				return false;
			}
			if (ReadBytesField(bytes + 0xBE30 + area * 4, 4) == -1) {
				return false;
			}
		} else {
			return false;
		}
	}

	if (row == current) {
		s_stepScreen = -1;
		return true;
	}

	if (s_stepScreen != screen || s_stepTarget != row) {
		s_stepScreen  = screen;
		s_stepTarget  = row;
		s_stepLastRow = -1;
		s_stepCount   = 0;
		s_stepHorizontal = generic ? (index == MISSIONSTART_GENERIC_INDEX) : (screen == MENU_SCREEN_TITLE);
	}
	return false;
}

// FileSec recycles its row models, so ask the model's table entry which slot it sits on right now.
int FileSecHoveredFile(int screen, void* object, int row) {
	struct Table {
		int entries;
		int base;
		int count;
		int visible;
		int cursor;
	};
	constexpr Table TABLES[] = {
		{ 0xD088, 0x36C0, 6, 5, 0xD110 },  // list
		{ 0xD0B2, 0x63C0, 12, 9, 0xD111 }, // grid
	};

	const auto bytes = static_cast<uint8*>(object);
	for (int p = 0; p < s_panelPickCounts[screen]; p++) {
		const PanelPick& pick = s_panelPicks[screen][p];
		if (!pick.mesh || pick.role != PANEL_ROLE_ROW || pick.row != row) {
			continue;
		}

		for (const Table& table : TABLES) {
			const int rel = static_cast<int>(pick.meshOffset) - table.base;
			if (rel < 0 || rel % 0x780 != 0) {
				continue;
			}
			const int model = rel / 0x780;
			if (model >= table.count) {
				continue;
			}

			// Entry layout is 7 bytes, +1 model index, +4 visible slot.
			int slot = -1;
			for (int e = 0; e < table.count; e++) {
				const uint8* entry = bytes + table.entries + e * 7;
				if (static_cast<signed char>(entry[1]) == model) {
					slot = static_cast<signed char>(entry[4]);
					break;
				}
			}
			if (slot < 0 || slot >= table.visible) {
				return -1;
			}

			const int file = static_cast<int>(bytes[0xD10E]) + slot - static_cast<signed char>(bytes[table.cursor]);
			return (file < 0) ? -1 : file;
		}
	}
	return -1;
}

bool WriteRow(int screen, void* object, int row) {
	if (IsGenericScreen(screen)) {
		const int index = GenericIndex(screen);
		if (index == STATUSFILESEC_GENERIC_INDEX || index == STATUSMAP_GENERIC_INDEX
			|| index == CUSTOMGUN_GENERIC_INDEX || index == CUSTOMINDEX_GENERIC_INDEX || index == CUSTOMINDEXV_GENERIC_INDEX
			|| index == CUSTOMITEM_GENERIC_INDEX || index == CUSTOMSKILL_GENERIC_INDEX
			|| index == CUSTOMWEAPON_GENERIC_INDEX || index == MISSIONSTART_GENERIC_INDEX) {
			// The shop and Mission Start play their own SE and redraw the highlights and models from the new cursor.
			return StepRow(screen, object, row);
		}

		if (index == GOLDORB_GENERIC_INDEX) {
			const auto orb = static_cast<uint8*>(object);
			if (!GoldOrbInputOpen(orb)) {
				return false;
			}
			if (orb[0x1908] == 1) {
				if (row < 3 || row > 4) {
					return false;
				}
				orb[0x1906] = static_cast<uint8>(row - 3);
				return true;
			}
			if (row < 0 || row > 2 || (orb[0x1907] & (1 << row)) == 0) {
				return false;
			}
			orb[0x1905] = static_cast<uint8>(row);
			return true;
		}

		if (index == GALLERY_GENERIC_INDEX) {
			const auto gallery = static_cast<uint8*>(object);
			if (!GenericGateOpen(index, gallery) || row < 0 || row > 4) {
				return false;
			}
			// Row is a screen slot, the item is the slot plus the scroll top the game keeps in +0x478C - +0x4780.
			const int target = ReadBytesField(gallery + 0x478C, 4) - ReadBytesField(gallery + 0x4780, 4) + row;
			if (target < 0 || target > 9) {
				return false;
			}
			WriteBytesField(gallery + 0x478C, 4, target);
			WriteBytesField(gallery + 0x4780, 4, row);
			return true;
		}

		if (index == BRIGHT_GENERIC_INDEX) {
			return GenericGateOpen(index, static_cast<const uint8*>(object)) && row == 0;
		}

		if (!GenericGateOpen(index, static_cast<const uint8*>(object))) {
			return false;
		}

		if (index == STYLESELECT_GENERIC_INDEX
			&& !GenericRowValid(index, static_cast<const uint8*>(object), row)) {
			return false;
		}

		const RowField& field = s_rowFields[index];
		if (!field.valid) {
			return false;
		}

		const GenericScreenDef& def = GENERIC_SCREENS[index];
		const int rowCount = MaxPickedRow(screen) + 1;
		const int limit = def.fixedRows ? def.fixedRows : rowCount;
		const int current = ReadFieldValue(object, field) - field.bias;
		if (current < 0 || current >= limit || row < 0 || row >= limit) {
			return false;
		}

		auto bytes = static_cast<uint8*>(object);
		if (index == MISSELECT_GENERIC_INDEX) {
			if (bytes[8] != 4 || bytes[9] != 1) {
				return false;
			}
			if (row == 12 || (*reinterpret_cast<uint16*>(bytes + 0x629A) & (1 << row)) == 0) {
				return false;
			}
		}

		WriteFieldValue(object, field, row + field.bias);
		if (index == MISSELECT_GENERIC_INDEX) {
			// The game only refreshes the selected mode when it sees the cursor change itself.
			*reinterpret_cast<int32*>(bytes + 0x6284) = *reinterpret_cast<int32*>(appBaseAddr + 0x598914 + row * 8);
		}
		if (index == RESULT_GENERIC_INDEX) {
			// Same as a game move, the highlight pulse at +0x729C/+0x88E8 restarts from 90.
			*reinterpret_cast<float*>(bytes + 0x729C) = 90.0f;
		}
		if (index == RESULTBP_GENERIC_INDEX) {
			*reinterpret_cast<float*>(bytes + 0x88E8) = 90.0f;
		}
		return true;
	}

	const auto bytes = static_cast<uint8*>(object);

	switch (screen) {
	case MENU_SCREEN_YESNO:
		bytes[0x1441] = static_cast<uint8>(row);
		break;
	case MENU_SCREEN_TITLE: {
		const int base = TitleRowBase(bytes[0x09]);
		if (base == 0) {
			if (row < 0 || row > 2) {
				return false;
			}
			bytes[0x4563] = static_cast<uint8>(row);
			break;
		}
		if (base < 0 || row < base || row > base + 1) {
			return false;
		}
		return StepRow(screen, object, row);
	}
	case MENU_SCREEN_OPTIONS:
		bytes[0x1782] = static_cast<uint8>(row);
		break;
	case MENU_SCREEN_PAUSE:
		*reinterpret_cast<int32*>(bytes + 0xCC) = row;
		break;
	case MENU_SCREEN_PAUSE_CONFIRM:
		*reinterpret_cast<int32*>(bytes + 0xD0) = row;
		break;
	case MENU_SCREEN_MEMCARD_YESNO: {
		auto mc = reinterpret_cast<CMcAppli*>(appBaseAddr + 0xCF3310);
		const int current = mc->yesNo;
		if (current < 0 || current > 1) {
			return false;
		}
		mc->yesNo = row;
		break;
	}
	default:
		return false;
	}
	return true;
}

void ClearArrowHold(int screen) {
	if (s_arrowHoldScreen == screen) {
		s_arrowHoldScreen = -1;
		s_arrowHoldBit    = 0;
		s_arrowHoldNext   = {};
	}
}

void StartArrowHold(int screen, int row, int role, uint32 bit) {
	s_arrowHoldScreen = screen;
	s_arrowHoldRow    = row;
	s_arrowHoldRole   = role;
	s_arrowHoldBit    = bit;
	s_arrowHoldNext   = std::chrono::steady_clock::now() + ARROW_REPEAT_FIRST;
	if (bit != 0) {
		s_arrowPulse       = bit;
		s_arrowPulseScreen = screen;
	}
}

void TickArrowHold(int screen) {
	if (s_arrowHoldBit == 0) {
		return;
	}
	const auto now = std::chrono::steady_clock::now();
	if (now < s_arrowHoldNext) {
		return;
	}
	s_arrowRepeatPulse  = s_arrowHoldBit;
	s_arrowRepeatScreen = screen;
	s_arrowHoldNext += ARROW_REPEAT_EVERY;
	if (s_arrowHoldNext <= now) {
		s_arrowHoldNext = now + ARROW_REPEAT_EVERY;
	}
}

bool UpdateScreenSelection(int screen, void* object) {
	RefreshPanelPicks();

	int rowCount = 0;
	const int row = ReadRow(screen, object, rowCount);
	const bool generic = IsGenericScreen(screen);
	if (rowCount <= 0 && !generic) {
		ClearArrowHold(screen);
		return false;
	}

	// Recorded even while the Crimson GUI is up, so the picker still knows which screen is behind it.
	if (!IsScreenActive(screen)) {
		s_recentScreen = screen;
	}
	s_screenSeenFrame[screen] = static_cast<int64>(s_frameCounter);
	s_screenSeenEver[screen]  = true;
	s_screenObject[screen]    = object;
	s_screenRowCount[screen]  = rowCount;

	if (IsPromptSuppressed(screen)) {
		ClearArrowHold(screen);
		if (s_stepScreen == screen) {
			ClearStep();
		}
		if (s_tabStepScreen == screen) {
			ClearTabStep();
		}
		return false;
	}

	// Shoulder tabs, before the row guard since screens like StatusWeapon have no rows at all.
	const uint32 shoulder = ScreenShoulderBits(screen);
	if (shoulder != 0 && MenuInputAllowed()) {
		if (s_sideTab != 0) {
			uint32 bit = 0;
			if (s_sideTab == 1) {
				bit = (shoulder & PAD_L1_BIT) ? PAD_L1_BIT : ((shoulder & PAD_L2_BIT) ? PAD_L2_BIT : 0);
			} else {
				bit = (shoulder & PAD_R1_BIT) ? PAD_R1_BIT : ((shoulder & PAD_R2_BIT) ? PAD_R2_BIT : 0);
			}
			if (bit != 0) {
				s_tabPulse       = bit;
				s_tabPulseScreen = screen;
			}
			s_sideTab = 0;
		}

		const ImVec2 tabMouse = ImGui::GetIO().MousePos;

		bool fileSecTabHandled = false;
		if (generic && GenericIndex(screen) == STATUSFILESEC_GENERIC_INDEX) {
			const auto bytes = static_cast<uint8*>(object);
			const int clickedTab = FileSecTabAtMouse(screen, tabMouse);
			if (clickedTab >= 0) {
				const bool confirmPressed = (PressedMask() & Mask(CONFIRM_MASK_OFFSET)) != 0;
				const bool confirmHeld    = (HeldMask() & Mask(CONFIRM_MASK_OFFSET)) != 0;
				if (confirmPressed) {
					fileSecTabHandled = true;
					ClearTabStep();
					if (clickedTab != bytes[0xD10F]) {
						s_tabStepScreen   = screen;
						s_tabStepTarget   = clickedTab;
						s_tabStepLastSlot = -1;
						s_tabStepCount    = 0;
					} else {
						// Clicking the highlighted tab moves to the next category if there is one, the left tab goes back instead.
						const int category = static_cast<signed char>(bytes[0xD10D]);
						const int categoryCount = *reinterpret_cast<int32*>(bytes + 0xD12C + 4 * static_cast<signed char>(bytes[0xD10C]));
						if (clickedTab == 0) {
							if (category > 0) {
								s_tabPulse       = PAD_L1_BIT;
								s_tabPulseScreen = screen;
							}
						} else if (category + 1 < categoryCount) {
							s_tabPulse       = PAD_R1_BIT;
							s_tabPulseScreen = screen;
						}
					}
				} else if (confirmHeld) {
					fileSecTabHandled = true;
				}
			}

			// +0xD10F only moves while state 5 reads the shoulder buttons, state 7 animates back to 5.
			if (s_tabStepScreen == screen && bytes[8] == 5) {
				const int slot = bytes[0xD10F];
				if (slot == s_tabStepTarget || slot == s_tabStepLastSlot || ++s_tabStepCount > 8) {
					ClearTabStep();
				} else {
					s_tabPulse        = (s_tabStepTarget > slot) ? PAD_R1_BIT : PAD_L1_BIT;
					s_tabPulseScreen  = screen;
					s_tabStepLastSlot = slot;
				}
			}

			if (fileSecTabHandled) {
				ClearArrowHold(screen);
				return true;
			}
		}

		IndexedRect tabs[MENU_HIT_RECT_MAX] = {};
		const int tabCount = CollectTabRects(screen, tabs);
		for (int i = 0; i < tabCount; i++) {
			const uint32 bit = TabRoleBit(tabs[i].role);
			if ((bit & shoulder) == 0 || !ContainsScreenPoint(tabs[i].rect, tabMouse)) {
				continue;
			}
			if ((PressedMask() & Mask(CONFIRM_MASK_OFFSET)) != 0) {
				s_tabPulse       = bit;
				s_tabPulseScreen = screen;
				ClearArrowHold(screen);
				return true;
			}
			if ((HeldMask() & Mask(CONFIRM_MASK_OFFSET)) != 0) {
				ClearArrowHold(screen);
				return true;
			}
			break;
		}
	}

	if (rowCount <= 0) {
		ClearArrowHold(screen);
		return false;
	}

	if (!MenuInputAllowed()) {
		ClearArrowHold(screen);
		if (s_stepScreen == screen) {
			ClearStep();
		}
		if (s_tabStepScreen == screen) {
			ClearTabStep();
		}
		return false;
	}

	IndexedRect arrows[MENU_HIT_RECT_MAX] = {};
	const int arrowCount = CollectTabRects(screen, arrows);
	const ImVec2 arrowMouse = ImGui::GetIO().MousePos;
	for (int i = 0; i < arrowCount; i++) {
		if (arrows[i].role != PANEL_ROLE_UP && arrows[i].role != PANEL_ROLE_DOWN) {
			continue;
		}
		if (!ContainsScreenPoint(arrows[i].rect, arrowMouse)) {
			continue;
		}

		if (s_stepScreen == screen) {
			ClearStep();
		}

		const uint32 bit = (arrows[i].role == PANEL_ROLE_UP) ? PAD_UP_BIT : PAD_DOWN_BIT;
		const bool sameHold = (s_arrowHoldScreen == screen
			&& s_arrowHoldRow == -1
			&& s_arrowHoldRole == static_cast<int>(arrows[i].role));

		const bool confirmPressed = (PressedMask() & Mask(CONFIRM_MASK_OFFSET)) != 0;
		const bool confirmHeld    = (HeldMask() & Mask(CONFIRM_MASK_OFFSET)) != 0;
		if (confirmPressed) {
			StartArrowHold(screen, -1, static_cast<int>(arrows[i].role), bit);
		} else if (confirmHeld && sameHold) {
			TickArrowHold(screen);
		} else {
			ClearArrowHold(screen);
		}
		return confirmPressed || confirmHeld;
	}

	IndexedRect rects[MENU_HIT_RECT_MAX] = {};
	const int rectCount = CollectHitRects(screen, rowCount, rects);

	const ImVec2 mouse = ImGui::GetIO().MousePos;

	// Arrows beat the middle text and that beats the row. Horizontal lists overlap, the right-most panel takes ties.
	int hovered = -1;
	int hoveredX = 0;
	int hoveredPriority = -1;
	PanelRole hoveredRole = PANEL_ROLE_ROW;
	for (int i = 0; i < rectCount; i++) {
		if (!ContainsScreenPoint(rects[i].rect, mouse)) {
			continue;
		}
		const int priority = RolePriority(rects[i].role);
		if (hovered < 0 || priority > hoveredPriority || (priority == hoveredPriority && rects[i].rect.x > hoveredX)) {
			hovered         = rects[i].index;
			hoveredX        = rects[i].rect.x;
			hoveredPriority = priority;
			hoveredRole     = rects[i].role;
		}
	}

	if (hovered >= 0 && hoveredRole == PANEL_ROLE_ROW
		&& IsGenericScreen(screen) && GenericIndex(screen) == STATUSFILESEC_GENERIC_INDEX) {
		hovered = FileSecHoveredFile(screen, object, hovered);
	}

	const bool mouseMoved = !s_screenMouseSeen[screen] || mouse.x != s_lastScreenMouse[screen].x || mouse.y != s_lastScreenMouse[screen].y;
	s_lastScreenMouse[screen] = mouse;
	s_screenMouseSeen[screen] = true;

	const bool syncFresh = s_syncSeen[screen] && (static_cast<int64>(s_frameCounter) - s_syncSeenFrame[screen]) <= 2;
	if (!syncFresh) {
		s_rowDesync[screen]     = false;
		s_prevHovered[screen]   = -1;
		s_mouseWriteRow[screen] = -1;
	} else if (row != s_prevRow[screen] && s_stepScreen != screen) {
		if (row == s_mouseWriteRow[screen]) {
			s_mouseWriteRow[screen] = -1;
		} else {
			s_rowDesync[screen] = true;
		}
	}
	if (mouseMoved && hovered >= 0 && hovered != s_prevHovered[screen]) {
		s_rowDesync[screen] = false;
	}
	s_prevRow[screen]       = row;
	s_prevHovered[screen]   = hovered;
	s_syncSeenFrame[screen] = static_cast<int64>(s_frameCounter);
	s_syncSeen[screen]      = true;

	if (mouseMoved && hovered >= 0 && hovered < rowCount && hovered != row && !s_rowDesync[screen]) {
		if (WriteRow(screen, object, hovered)) {
			s_mouseWriteRow[screen] = hovered;
			CrimsonReversedCalls::PlaySe_sub_1403391C0(reinterpret_cast<uintptr_t>(appBaseAddr) + 0xD6DC90, 0, 2, 0, 0);
		}
	}

	if (mouseMoved && hovered == row && s_stepScreen == screen) {
		ClearStep();
	}

	if (s_stepScreen == screen) {
		if (row == s_stepTarget || row == s_stepLastRow || ++s_stepCount > 32) {
			ClearStep();
		} else {
			s_arrowPulse = s_stepHorizontal
				? ((s_stepTarget > row) ? PAD_RIGHT_BIT : PAD_LEFT_BIT)
				: ((s_stepTarget > row) ? PAD_DOWN_BIT : PAD_UP_BIT);
			s_arrowPulseScreen = screen;
			s_stepLastRow      = row;
		}
	}

	const uint32 confirmMask = Mask(CONFIRM_MASK_OFFSET);
	const bool confirmPressed = (PressedMask() & confirmMask) != 0;
	const bool confirmHeld = (HeldMask() & confirmMask) != 0;

	const bool arrowHovered = (hovered >= 0 && hovered < rowCount
		&& (hoveredRole == PANEL_ROLE_LEFT || hoveredRole == PANEL_ROLE_RIGHT));

	if (arrowHovered && confirmHeld) {
		const bool starting = (s_arrowHoldScreen != screen
			|| s_arrowHoldRow != hovered
			|| s_arrowHoldRole != static_cast<int>(hoveredRole));

		if (starting) {
			const bool written = WriteRow(screen, object, hovered);
			if (written) {
				s_mouseWriteRow[screen] = hovered;
				s_rowDesync[screen]     = false;
			}
			const uint32 bit = written
				? ((hoveredRole == PANEL_ROLE_RIGHT) ? PAD_RIGHT_BIT : PAD_LEFT_BIT)
				: 0;
			StartArrowHold(screen, hovered, static_cast<int>(hoveredRole), bit);
		} else {
			TickArrowHold(screen);
		}

		return true;
	}

	ClearArrowHold(screen);

	if (generic && GenericIndex(screen) == VERGILWEAPON_GENERIC_INDEX && s_leftPressed) {
		const bool useMenuRow = s_rowDesync[screen] || hovered < 0;
		if (useMenuRow) {
			s_infoPulse = Mask(INFO_MASK_OFFSET);
			s_infoPulseScreen = screen;
			return true;
		}
		if (hoveredRole == PANEL_ROLE_ROW && hovered < rowCount && WriteRow(screen, object, hovered)) {
			s_mouseWriteRow[screen] = hovered;
			s_infoPulse = Mask(INFO_MASK_OFFSET);
			s_infoPulseScreen = screen;
			return true;
		}
	}

	if (!confirmPressed) {
		return false;
	}

	if (s_rowDesync[screen] || hovered < 0 || hovered >= rowCount) {
		// A miss or a stale hover confirms the current row, like right click backs out anywhere.
		return false;
	}

	if (WriteRow(screen, object, hovered)) {
		s_mouseWriteRow[screen] = hovered;
		return false;
	}

	return true;
}

// Only the pulse of the screen whose trampoline just finished is cleared here.
// A nested update must leave its parent's pulse alone.
void EndDirectionPulse() {
	if (s_arrowPulseScreen == s_currentUpdateScreen) {
		s_arrowPulse       = 0;
		s_arrowPulseScreen = -1;
	}
	if (s_arrowRepeatScreen == s_currentUpdateScreen) {
		s_arrowRepeatPulse  = 0;
		s_arrowRepeatScreen = -1;
	}
	if (s_arrowWheelScreen == s_currentUpdateScreen) {
		s_arrowWheelPulse  = 0;
		s_arrowWheelScreen = -1;
	}
	if (s_tabPulseScreen == s_currentUpdateScreen) {
		s_tabPulse       = 0;
		s_tabPulseScreen = -1;
	}
	if (s_infoPulseScreen == s_currentUpdateScreen) {
		s_infoPulse       = 0;
		s_infoPulseScreen = -1;
	}
}

int BeginUpdateScreen(int screen) {
	const int previous = s_currentUpdateScreen;
	s_currentUpdateScreen = screen;
	return previous;
}

void EndUpdateScreen(int previous) {
	s_currentUpdateScreen = previous;
}

bool McAppliPromptOpen() {
	const auto mc = reinterpret_cast<CMcAppli*>(appBaseAddr + 0xCF3310);
	return (mc->flags & 0x80000000) != 0;
}

using ScreenUpdateFn = void(__fastcall*)(void*);
using YesNoUpdateFn  = int(__fastcall*)(void*);
using McSlotInputFn  = bool(__fastcall*)(void*);
using McYesNoInputFn = int64(__fastcall*)(void*);

bool UpdateGenericScreen(int index, void* object) {
	return UpdateScreenSelection(MENU_SCREEN_COUNT + index, object);
}

int VergilGenericIndex(int index) {
	if (index == CUSTOMINDEX_GENERIC_INDEX) {
		return CUSTOMINDEXV_GENERIC_INDEX;
	}
	if (index == STATUSFILE_GENERIC_INDEX) {
		return STATUSFILEV_GENERIC_INDEX;
	}
	return -1;
}

template <int I>
void __fastcall GenericScreenUpdateHook(void* object) {
	const bool matchedScreen = (*reinterpret_cast<uintptr_t*>(object) == reinterpret_cast<uintptr_t>(appBaseAddr) + GENERIC_SCREENS[I].vtableRva);
	int index = I;
	const int vergilIndex = VergilGenericIndex(I);
	if (matchedScreen && vergilIndex >= 0) {
		index = (*reinterpret_cast<const uint8*>(appBaseAddr + 0xC8F264) == 3)
			? vergilIndex : I;
		const int other = (index == I) ? vergilIndex : I;
		s_screenSeenEver[MENU_SCREEN_COUNT + other] = false;
	}
	bool block = false;
	if (matchedScreen) {
		if (I == MEMCARD_GENERIC_INDEX) {
			const bool promptBlock = UpdateScreenSelection(MENU_SCREEN_MEMCARD_YESNO, object);
			const bool screenBlock = UpdateGenericScreen(I, object);
			block = promptBlock || screenBlock;
		} else {
			block = UpdateGenericScreen(index, object);
		}
	}
	if (matchedScreen && I == MEMCARD_GENERIC_INDEX) {
		s_memcardBlock = block;
	}

	int updateScreen = MENU_SCREEN_TOTAL;
	if (matchedScreen) {
		updateScreen = (I == MEMCARD_GENERIC_INDEX && McAppliPromptOpen()) ? MENU_SCREEN_MEMCARD_YESNO : MENU_SCREEN_COUNT + index;
	}

	const bool previous = s_blockConfirm;
	s_blockConfirm = block || (matchedScreen && index == VERGILWEAPON_GENERIC_INDEX
		&& static_cast<const uint8*>(object)[8] == 2 && MenuInputAllowed());
	const int previousScreen = BeginUpdateScreen(updateScreen);
	s_genericHooks[I]->GetTrampoline<ScreenUpdateFn>()(object);
	if (I != MEMCARD_GENERIC_INDEX) {
		EndDirectionPulse();
	}
	EndUpdateScreen(previousScreen);
	s_blockConfirm = previous;
}

template <size_t... I>
constexpr auto MakeGenericHooks(std::index_sequence<I...>) {
	return std::array<ScreenUpdateFn, sizeof...(I)>{ &GenericScreenUpdateHook<static_cast<int>(I)>... };
}

constexpr auto GENERIC_HOOKS = MakeGenericHooks(std::make_index_sequence<GENERIC_SCREEN_COUNT>{});

int __fastcall YesNoUpdateHook(void* object) {
	const bool previous = s_blockConfirm;
	const bool block = UpdateScreenSelection(MENU_SCREEN_YESNO, object);
	s_blockConfirm = block;
	const int previousScreen = BeginUpdateScreen(MENU_SCREEN_YESNO);
	const int result = s_yesNoHook->GetTrampoline<YesNoUpdateFn>()(object);
	EndDirectionPulse();
	EndUpdateScreen(previousScreen);
	s_blockConfirm = previous;
	return result;
}

// The memory card reads its pad from the CMcAppli update, not CUIDMemoryCard_Update_sub_140299390, so the pulses have to land here.
bool __fastcall McSlotInputHook(void* object) {
	const bool previous = s_blockConfirm;
	s_blockConfirm = s_memcardBlock;
	const int previousScreen = BeginUpdateScreen(MENU_SCREEN_COUNT + MEMCARD_GENERIC_INDEX);
	const bool result = s_mcSlotInputHook->GetTrampoline<McSlotInputFn>()(object);
	EndDirectionPulse();
	EndUpdateScreen(previousScreen);
	s_blockConfirm = previous;
	return result;
}

int64 __fastcall McYesNoInputHook(void* object) {
	const bool previous = s_blockConfirm;
	s_blockConfirm = s_memcardBlock;
	const int previousScreen = BeginUpdateScreen(MENU_SCREEN_MEMCARD_YESNO);
	const int64 result = s_mcYesNoInputHook->GetTrampoline<McYesNoInputFn>()(object);
	EndDirectionPulse();
	EndUpdateScreen(previousScreen);
	s_blockConfirm = previous;
	return result;
}

void __fastcall TitleUpdateHook(void* object) {
	const bool previous = s_blockConfirm;
	const bool block = !CrimsonTitleScreen::IsQuitPromptOpen() && UpdateScreenSelection(MENU_SCREEN_TITLE, object);
	s_blockConfirm = block;
	const int previousScreen = BeginUpdateScreen(MENU_SCREEN_TITLE);
	if (!CrimsonTitleScreen::OnTitleMenuUpdate(static_cast<byte8*>(object))) {
		s_titleHook->GetTrampoline<ScreenUpdateFn>()(object);
	}
	EndDirectionPulse();
	EndUpdateScreen(previousScreen);
	s_blockConfirm = previous;
}

void __fastcall OptionsUpdateHook(void* object) {
	const bool previous = s_blockConfirm;
	const bool block = UpdateScreenSelection(MENU_SCREEN_OPTIONS, object);
	s_blockConfirm = block;
	const int previousScreen = BeginUpdateScreen(MENU_SCREEN_OPTIONS);
	s_optionsHook->GetTrampoline<ScreenUpdateFn>()(object);
	EndDirectionPulse();
	EndUpdateScreen(previousScreen);
	s_blockConfirm = previous;
}

void __fastcall PauseUpdateHook(void* object) {
	const auto bytes = static_cast<uint8*>(object);
	const uint8 mode = bytes[0x0A];

	MenuScreen screen;
	if (mode == 0) {
		screen = MENU_SCREEN_PAUSE;
	} else if (mode == 1 || mode == 2) {
		screen = MENU_SCREEN_PAUSE_CONFIRM;
	} else {
		const int previousScreen = BeginUpdateScreen(MENU_SCREEN_TOTAL);
		s_pauseHook->GetTrampoline<ScreenUpdateFn>()(object);
		EndDirectionPulse();
		EndUpdateScreen(previousScreen);
		return;
	}

	const bool previous = s_blockConfirm;
	const bool block = UpdateScreenSelection(screen, object);
	s_blockConfirm = block;
	const int previousScreen = BeginUpdateScreen(screen);
	s_pauseHook->GetTrampoline<ScreenUpdateFn>()(object);
	EndDirectionPulse();
	EndUpdateScreen(previousScreen);
	s_blockConfirm = previous;
}

void DrawScreenRectOverlay(const ImVec2& min, const ImVec2& max, const ImVec2& mouse, ImU32 colour, float thickness, const char* label) {
	const bool hovered = mouse.x >= min.x && mouse.x < max.x && mouse.y >= min.y && mouse.y < max.y;
	auto* drawList = ImGui::GetForegroundDrawList();
	drawList->AddRect(min, max, hovered ? IM_COL32(255, 128, 0, 255) : colour, 0.0f, 0, thickness);
	if (label) {
		drawList->AddText(ImVec2(min.x, min.y), IM_COL32(255, 255, 0, 255), label);
	}
}

void DrawRowFieldEditor(int screen) {
	const int index = GenericIndex(screen);
	if (IsFixedField(GENERIC_SCREENS[index])) {
		const GenericScreenDef& def = GENERIC_SCREENS[index];
		if (def.fieldRva != 0) {
			ImGui::Text("fixed global dmc3.exe+%X", def.fieldRva);
		} else {
			ImGui::Text("fixed field +%X", static_cast<unsigned>(def.fixedOffset));
		}
		return;
	}

	RowField& field = s_rowFields[index];

	if (field.valid) {
		int row = 0;
		if (s_screenObject[screen]) {
			row = ReadFieldValue(s_screenObject[screen], field) - field.bias;
		}
		ImGui::Text("field +%X size %d bias %+d, row %d", static_cast<unsigned>(field.offset), field.size, field.bias, row);
	} else if (DistinctSampleRows(index) < 2) {
		ImGui::TextUnformatted("place picks on at least three rows");
	} else {
		const auto& candidates = s_rowCandidates[index];
		if (candidates.empty()) {
			ImGui::TextUnformatted("no field matches, re-check the rows");
		} else {
			ImGui::Text("field candidates: %d", static_cast<int>(candidates.size()));
		}
		for (int c = 0; c < static_cast<int>(candidates.size()) && c < ROW_CANDIDATE_MAX; c++) {
			const RowField& candidate = candidates[c];
			int row = 0;
			if (s_screenObject[screen]) {
				row = ReadFieldValue(s_screenObject[screen], candidate) - candidate.bias;
			}
			ImGui::PushID(c);
			ImGui::Text("+%X size %d bias %+d, row %d", static_cast<unsigned>(candidate.offset), candidate.size, candidate.bias, row);
			ImGui::SameLine();
			if (ImGui::Button("Use")) {
				s_rowFields[index] = candidate;
			}
			ImGui::PopID();
		}
	}

	if (ImGui::Button("Relearn")) {
		s_rowSamples[index].clear();
		s_rowCandidates[index].clear();
		SeedRowField(index);
	}
}

void DrawRectEditor() {
	if (!g_show) {
		return;
	}

	RefreshPanelPicks();

	ImGui::SetNextWindowSize(ImVec2(560.0f, 560.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Menu Rects", &g_showMenuRectsWindow)) {
		ImGui::End();
		return;
	}

	ImGui::Checkbox("Show meshes", &g_showMenuMeshes);

	const auto& io = ImGui::GetIO();

	int activeIds[MENU_SCREEN_TOTAL];
	const char* activeNames[MENU_SCREEN_TOTAL];
	int activeCount = 0;
	for (int id = 0; id < MENU_SCREEN_TOTAL; id++) {
		if (IsScreenActive(id)) {
			activeIds[activeCount] = id;
			activeNames[activeCount] = ScreenName(id);
			activeCount++;
		}
	}

	int screen = s_pickScreenId;
	if (screen < 0 || !IsScreenActive(screen)) {
		s_pickScreenId = -1;
		screen = IsScreenActive(s_recentScreen) ? s_recentScreen : ((activeCount > 0) ? activeIds[0] : -1);
		if (screen >= 0) {
			s_pickScreenId = screen;
		}
	}

	ImGui::TextUnformatted("Panels");
	ImGui::Separator();

	if (activeCount > 0) {
		int current = 0;
		for (int i = 0; i < activeCount; i++) {
			if (activeIds[i] == screen) {
				current = i;
				break;
			}
		}
		if (ImGui::Combo("Active screen", &current, activeNames, activeCount)) {
			s_pickScreenId = activeIds[current];
			screen = s_pickScreenId;
			s_pickRow = 0;
		}
	} else {
		ImGui::TextUnformatted("No hooked menu screen active");
		s_pickPanels = false;
	}

	const bool screenActive = (screen >= 0);
	const bool genericScreen = screenActive && IsGenericScreen(screen);
	const int rowLimit = !screenActive ? 0 : (genericScreen ? MENU_ROW_MAX : s_screenRowCount[screen]);

	if (screenActive) {
		const int displayRows = genericScreen ? HitRowCount(screen) : s_screenRowCount[screen];
		ImGui::Text("Screen: %s, %d rows", ScreenName(screen), displayRows);
	}

	if (screenActive && rowLimit > 0) {
		if (s_pickRow >= rowLimit) {
			s_pickRow = rowLimit - 1;
		}
		if (s_pickRow < 0) {
			s_pickRow = 0;
		}

		static const char* const ROW_LABELS[MENU_ROW_MAX] = {
			"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11",
			"12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23"
		};
		static const char* const ROLE_LABELS[] = { "Row", "Left", "Right", "Middle", "L1", "R1", "L2", "R2", "Up", "Down", "Scroll" };
		ImGui::SetNextItemWidth(ImGui::GetFontSize() * 4.0f);
		ImGui::Combo("Row", &s_pickRow, ROW_LABELS, rowLimit);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5.5f);
		ImGui::Combo("Role", &s_pickRole, ROLE_LABELS, PANEL_ROLE_COUNT);
		ImGui::SameLine();
		ImGui::Checkbox("Pick panels", &s_pickPanels);
		if (s_panelPickCounts[screen] >= PANEL_PICK_MAX) {
			ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.2f, 1.0f), "Pick limit reached (%d), new picks are ignored", PANEL_PICK_MAX);
		}
	}

	if (screenActive) {
		static const char* const WHEEL_LABELS[] = { "Auto", "Vertical", "Horizontal", "Off" };
		int axis = static_cast<int>(s_wheelAxis[screen]);
		ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
		if (ImGui::Combo("Wheel", &axis, WHEEL_LABELS, 4)) {
			s_wheelAxis[screen] = static_cast<WheelAxis>(axis);
		}
		if (s_wheelAxis[screen] == WHEEL_AXIS_AUTO) {
			const WheelAxis autoAxis = AutoWheelAxis(screen);
			ImGui::SameLine();
			ImGui::TextDisabled("(%s)", autoAxis == WHEEL_AXIS_VERTICAL ? "vertical"
				: (autoAxis == WHEEL_AXIS_HORIZONTAL) ? "horizontal" : "off");
		}
	}

	if (genericScreen) {
		DrawRowFieldEditor(screen);
	}

	if (screenActive && s_pickPanels && rowLimit > 0 && !io.WantCaptureMouse) {
		struct PickCandidate {
			int packetIndex;
			float area;
		};

		PickCandidate candidates[16];
		int candidateCount = 0;

		for (int i = 0; i < s_packetDrawnCount; i++) {
			const auto& drawn = s_packetDrawn[i];
			if (io.MousePos.x < drawn.minX || io.MousePos.x >= drawn.maxX || io.MousePos.y < drawn.minY || io.MousePos.y >= drawn.maxY) {
				continue;
			}
			const float area = (drawn.maxX - drawn.minX) * (drawn.maxY - drawn.minY);
			if (candidateCount < 16) {
				candidates[candidateCount].packetIndex = i;
				candidates[candidateCount].area        = area;
				candidateCount++;
				continue;
			}
			int largest = 0;
			for (int c = 1; c < candidateCount; c++) {
				if (candidates[c].area > candidates[largest].area) {
					largest = c;
				}
			}
			if (area < candidates[largest].area) {
				candidates[largest].packetIndex = i;
				candidates[largest].area        = area;
			}
		}

		std::sort(candidates, candidates + candidateCount, [](const PickCandidate& a, const PickCandidate& b) {
			return a.area < b.area;
		});

		if (candidateCount > 0) {
			if (io.MouseWheel > 0.0f) {
				s_pickCandidate--;
			}
			if (io.MouseWheel < 0.0f) {
				s_pickCandidate++;
			}
			s_pickCandidate = ((s_pickCandidate % candidateCount) + candidateCount) % candidateCount;
		} else {
			s_pickCandidate = 0;
		}

		if (candidateCount > 0) {
			const auto& candidate = candidates[s_pickCandidate];
			const auto& drawn = s_packetDrawn[candidate.packetIndex];
			auto* drawList = ImGui::GetForegroundDrawList();
			drawList->AddRect(ImVec2(drawn.minX, drawn.minY), ImVec2(drawn.maxX, drawn.maxY), IM_COL32(255, 128, 0, 255), 0.0f, 0, 3.0f);

			PanelPick key = MakePanelKey(screen, drawn);
			key.role = static_cast<PanelRole>(s_pickRole);
			const std::string keyText = PanelKey(key);
			ImGui::SetTooltip("%s area %.0f, candidate %d/%d", keyText.c_str(), candidate.area, s_pickCandidate + 1, candidateCount);

			if (ImGui::IsMouseClicked(0)) {
				TogglePanelPick(screen, s_pickRow, key);
			}
		}
	}

	if (screenActive) {
		for (int row = 0; row < rowLimit; row++) {
			for (int i = 0; i < s_panelPickCounts[screen]; i++) {
				const auto& pick = s_panelPicks[screen][i];
				if (pick.row != row) {
					continue;
				}
				const std::string keyText = PanelKey(pick);
				const char* roleName = RoleSpacedName(pick.role);
				ImGui::PushID(row * PANEL_PICK_MAX + i);
				ImGui::Text("row %d%s: %s", row, roleName, keyText.c_str());
				ImGui::SameLine();
				if (ImGui::SmallButton("x")) {
					RemovePanelPick(screen, i);
					ImGui::PopID();
					break;
				}
				ImGui::PopID();
			}
		}

		if (ImGui::Button("Clear screen")) {
			s_panelPickCounts[screen] = 0;
		}
		ImGui::SameLine();
		if (ImGui::Button("Copy as code")) {
			const std::string group = SerializeScreenPicks(screen);
			ImGui::SetClipboardText(group.c_str());
		}
		ImGui::SameLine();
		if (ImGui::Button("Copy all as code")) {
			std::string text;
			for (int i = 0; i < MENU_SCREEN_TOTAL; i++) {
				const std::string group = SerializeScreenPicks(i);
				if (group.empty()) {
					continue;
				}
				text += "\t\"";
				text += group;
				text += "\",\n";
			}
			ImGui::SetClipboardText(text.c_str());
		}
	}

	ImGui::End();
}

} // namespace

ImVec2 PenToScreen(float x, float y, bool& ok) {
	FrameProjection projection;
	if (!ReadFrameProjection(projection)) {
		ok = false;
		return ImVec2(0.0f, 0.0f);
	}
	ok = true;
	return FrameToScreen(projection, x, y);
}

namespace {

struct MenuActionState {
	bool down  = false;
	bool mouse = false;
};

// Mouse slots go through the refocus suppression, keys through the raw state.
MenuActionState ReadAction(int menuBind) {
	MenuActionState state;
	const CrimsonInput::BindPair& bind = GetRuntimeProfile(activeCrimsonInput).menuBinds[menuBind];

	for (int slot = 0; slot < 2; slot++) {
		const uint32 value = (slot == 0) ? bind.slotA : bind.slotB;
		if (value == 0) {
			continue;
		}
		if (CrimsonInput::IsMouseBind(value)) {
			const uint32 button = value - CrimsonInput::MOUSE_BIND;
			if (button >= 5 || !s_buttonHeld[button] || s_buttonSuppressed[button]) {
				continue;
			}
			state.down  = true;
			state.mouse = true;
		} else if (CrimsonMouse::RawBindDown(value)) {
			state.down = true;
		}
	}

	return state;
}

} // namespace

void Update() {
	const bool menuSeen  = CrimsonMenuInput::ConsumeMenuActivity();
	const bool focused   = (appWindow && (GetForegroundWindow() == appWindow));
	const bool refocused = (focused && !s_wasFocused);
	const bool hintOnly  = g_scene == SCENE::GAME && CrimsonMenuInput::IsWrongWeaponHintActive() && !ScreenActiveRecently();
	const bool eligible  = (!ImGuiMouseOpen() && focused && InMenuScene(menuSeen) && !hintOnly);

	s_wasFocused = focused;
	s_menuActive = eligible;

	ImGui::GetIO().MouseDrawCursor = eligible;

	UpdateWheel(focused && !hintOnly);

	// Tracked even when ineligible, so a button held across a transition doesn't click.
	// A click that lands on an ImGui window belongs to ImGui, never the game menu.
	const bool imguiMouse = ImGui::GetIO().WantCaptureMouse;
	for (int i = 0; i < 5; i++) {
		const bool down = (mouse.state.rgbButtons[i] != 0);
		if (refocused) {
			s_buttonSuppressed[i] = down;
		} else if (down && !s_buttonHeld[i]) {
			s_buttonSuppressed[i] = imguiMouse;
		} else {
			s_buttonSuppressed[i] = (s_buttonSuppressed[i] && down);
		}
		s_buttonHeld[i] = down;
	}

	// Edges are found every frame, a hold across a screen change never fires.
	bool actionDown[MENU_ACTION_COUNT]      = {};
	bool actionEdge[MENU_ACTION_COUNT]      = {};
	bool actionFromMouse[MENU_ACTION_COUNT] = {};
	for (int i = 0; i < MENU_ACTION_COUNT; i++) {
		const MenuActionState state = ReadAction(MENU_ACTIONS[i]);
		actionDown[i]      = state.down;
		actionEdge[i]      = state.down && !s_actionWas[MENU_ACTIONS[i]];
		actionFromMouse[i] = actionEdge[i] && state.mouse;
		s_actionWas[MENU_ACTIONS[i]] = state.down;
	}

	// Message boxes, the boot save/load prompt and the opening video read the pad outside InMenuScene, so this one ignores eligibility.
	const bool textAllowed = (focused && !ImGuiMouseOpen());
	s_confirmEdge = textAllowed && actionEdge[ACTION_CONFIRM];
	s_textCancel  = textAllowed && actionEdge[ACTION_BACK];

	s_held    = 0;
	s_pressed = 0;
	s_cancelHeld = 0;
	s_cancelPressed = 0;
	s_leftPressed = false;
	s_sideTab = 0;

	if (!eligible) {
		return;
	}

	const uint32_t confirm = Mask(CONFIRM_MASK_OFFSET);
	const uint32_t cancel  = Mask(CANCEL_MASK_OFFSET);

	if (actionDown[ACTION_CONFIRM]) {
		s_held |= confirm;
	}
	if (actionDown[ACTION_BACK]) {
		s_held |= cancel;
		s_cancelHeld = cancel;
	}
	if (actionEdge[ACTION_CONFIRM]) {
		s_pressed |= confirm;
		s_leftPressed = actionFromMouse[ACTION_CONFIRM];
	}
	if (actionEdge[ACTION_BACK]) {
		s_pressed |= cancel;
		s_cancelPressed = cancel;
	}

	if (actionEdge[ACTION_TAB_L1]) {
		s_sideTab = 1;
	}
	if (actionEdge[ACTION_TAB_R1]) {
		s_sideTab = 2;
	}

	if (actionDown[ACTION_INFO]) {
		s_held |= Mask(INFO_MASK_OFFSET);
	}
	if (actionEdge[ACTION_INFO]) {
		s_pressed |= Mask(INFO_MASK_OFFSET);
	}
}

int ScreenCount() {
	return MENU_SCREEN_TOTAL;
}

const char* ScreenName(int screen) {
	if (screen >= 0 && screen < MENU_SCREEN_COUNT) {
		return SCREEN_NAMES[screen];
	}
	if (screen >= MENU_SCREEN_COUNT && screen < MENU_SCREEN_TOTAL) {
		return GENERIC_SCREENS[screen - MENU_SCREEN_COUNT].name;
	}
	return "none";
}

uint8 ScreenShoulderBits(int screen) {
	if (!IsGenericScreen(screen)) {
		return 0;
	}
	return GENERIC_SCREENS[GenericIndex(screen)].shoulderBits;
}

ActiveFooterScreens GetActiveFooterScreens() {
	ActiveFooterScreens active;
	if (ImGuiMouseOpen()) {
		return active;
	}

	if (IsScreenActive(MENU_SCREEN_MEMCARD_YESNO)) {
		active.popup = MENU_SCREEN_MEMCARD_YESNO;
	} else if (IsScreenActive(MENU_SCREEN_YESNO)) {
		active.popup = MENU_SCREEN_YESNO;
	}

	auto pick = [&](int screen) {
		if (active.screen >= 0 || !IsScreenActive(screen)) {
			return;
		}
		if (active.popup < 0 && IsPromptSuppressed(screen)) {
			return;
		}
		active.screen = screen;
	};

	// The options menu sits over the title screen, Options first like the old footer allowlist.
	pick(MENU_SCREEN_OPTIONS);
	pick(MENU_SCREEN_TITLE);
	pick(MENU_SCREEN_PAUSE);
	pick(MENU_SCREEN_PAUSE_CONFIRM);
	for (int i = 0; i < GENERIC_SCREEN_COUNT; i++) {
		pick(MENU_SCREEN_COUNT + i);
	}

	// The memory card popup owns its own prompts, not the screen's
	if (active.popup == MENU_SCREEN_MEMCARD_YESNO && active.screen == MENU_SCREEN_COUNT + MEMCARD_GENERIC_INDEX) {
		active.screen = -1;
	}
	return active;
}

int GetActiveRoleMeshes(RoleMeshInfo* out, int cap) {
	RefreshPanelPicks();

	if (!out || cap <= 0) {
		return 0;
	}

	int count = 0;
	for (int screen = 0; screen < MENU_SCREEN_TOTAL && count < cap; screen++) {
		if (!IsScreenActive(screen)) {
			continue;
		}
		const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(s_screenObject[screen]);
		for (int p = 0; p < s_panelPickCounts[screen] && count < cap; p++) {
			const PanelPick& pick = s_panelPicks[screen][p];
			if (!pick.mesh || !IsTabRole(pick.role)) {
				continue;
			}
			RoleMeshInfo& info = out[count++];
			info.screen     = ScreenName(screen);
			info.role       = ROLE_SUFFIX[pick.role];
			info.meshOffset = pick.meshOffset;
			info.meshIndex  = pick.meshIndex;
			info.drawn      = false;
			for (int i = 0; i < 4; i++) {
				info.rect[i] = 0.0f;
			}
			for (int i = 0; i < s_packetDrawnCount; i++) {
				const DrawnPacket& drawn = s_packetDrawn[i];
				if (!PickMatchesDrawn(pick, drawn, objectAddr)) {
					continue;
				}
				info.drawn   = true;
				info.rect[0] = drawn.minX;
				info.rect[1] = drawn.minY;
				info.rect[2] = drawn.maxX;
				info.rect[3] = drawn.maxY;
				break;
			}
		}
	}
	return count;
}

uint64_t HeldMask() {
	if (!s_blockConfirm) {
		return s_held;
	}
	const uint64_t held = s_held & ~static_cast<uint64_t>(Mask(CONFIRM_MASK_OFFSET));
	return (s_currentUpdateScreen == MENU_SCREEN_COUNT + VERGILWEAPON_GENERIC_INDEX) ? held | s_cancelHeld : held;
}

uint64_t PressedMask() {
	if (!s_blockConfirm) {
		return s_pressed;
	}
	const uint64_t pressed = s_pressed & ~static_cast<uint64_t>(Mask(CONFIRM_MASK_OFFSET));
	return (s_currentUpdateScreen == MENU_SCREEN_COUNT + VERGILWEAPON_GENERIC_INDEX) ? pressed | s_cancelPressed : pressed;
}

bool ConfirmPressed() {
	return s_confirmEdge;
}

uint32_t ConfirmPressedMask() {
	return ConfirmPressed() ? Mask(CONFIRM_MASK_OFFSET) : 0;
}

uint32_t TextAdvanceMask() {
	uint32_t mask = ConfirmPressedMask();
	if (s_textCancel) {
		mask |= Mask(CANCEL_MASK_OFFSET);
	}
	return mask;
}

uint32_t DirectionHeldMask() {
	if (s_currentUpdateScreen < 0 || IsPromptSuppressed(s_currentUpdateScreen) || !MenuInputAllowed()) {
		return 0;
	}

	uint32 mask = 0;
	if (s_arrowPulseScreen == s_currentUpdateScreen) {
		mask |= s_arrowPulse;
	}
	if (s_arrowHoldScreen == s_currentUpdateScreen) {
		mask |= s_arrowHoldBit;
	}

	return mask;
}

uint32_t DirectionPressedMask() {
	if (s_currentUpdateScreen < 0 || IsPromptSuppressed(s_currentUpdateScreen)) {
		return 0;
	}

	uint32 mask = 0;
	if (s_arrowPulseScreen == s_currentUpdateScreen) {
		mask |= s_arrowPulse;
	}
	if (s_arrowWheelScreen == s_currentUpdateScreen) {
		mask |= s_arrowWheelPulse;
	}
	if (s_tabPulseScreen == s_currentUpdateScreen) {
		mask |= s_tabPulse;
	}
	if (s_infoPulseScreen == s_currentUpdateScreen) {
		mask |= s_infoPulse;
	}

	return mask;
}

uint32_t DirectionRepeatMask() {
	if (s_currentUpdateScreen < 0 || IsPromptSuppressed(s_currentUpdateScreen)) {
		return 0;
	}

	if (s_arrowRepeatScreen == s_currentUpdateScreen) {
		return s_arrowRepeatPulse;
	}

	return 0;
}

int OptionsWheelPulse() {
	return s_wheelPulse;
}

void OnMenuTextSegment(int32_t startX, int32_t y, uintptr_t caller) {
	CrimsonButtonPrompts::OnMenuTextSegmentDrawn(startX, y);

	const auto font = reinterpret_cast<GameFontObject*>(appBaseAddr + 0xCAC970);
	if (font->drawEnabled != 1 || font->measureOnly != 0) {
		return;
	}

	const int32 width = font->penX - startX;
	if (width <= 0) {
		return;
	}
	CrimsonButtonPrompts::OnMenuTextWords();

	int32 height = (font->altSize != 0) ? font->altSizeY : font->sizeY;
	if (font->fontType == 8) {
		height = (height * 12) / 10;
	}
	if (height <= 0) {
		return;
	}

	if (const uintptr_t real = CrimsonButtonPrompts::MenuTextCaller()) {
		caller = real;
	}
	const auto base = reinterpret_cast<uintptr_t>(appBaseAddr);
	if (caller < base) {
		return;
	}

	if (s_capturedCount >= RECT_CAPACITY) {
		return;
	}

	auto& rect  = s_captured[s_capturedCount++];
	rect.x      = startX;
	rect.y      = y;
	rect.width  = width;
	rect.height = height;
	rect.caller = static_cast<uint32>(caller - base);
}

void DrawDebugRects() {
	++s_frameCounter;

	const uint32 skippedMode    = s_packetSkippedMode;
	const uint32 skippedStride  = s_packetSkippedStride;
	const uint32 skippedPalette = s_packetSkippedPalette;
	const uint32 skippedClip    = s_packetSkippedClip;

	s_packetDrawnCount = s_packetBuildingCount;
	for (int i = 0; i < s_packetBuildingCount; i++) {
		DrawnPacket& drawn = s_packetDrawn[i];
		drawn = s_packetBuilding[i];
		drawn.occurrence = 0;
		for (int earlier = 0; earlier < i; earlier++) {
			if (s_packetDrawn[earlier].signature == drawn.signature) {
				drawn.occurrence++;
			}
		}
	}
	s_packetBuildingCount = 0;

	s_packetSkippedMode    = 0;
	s_packetSkippedStride  = 0;
	s_packetSkippedPalette = 0;
	s_packetSkippedClip    = 0;


	s_drawnCount = s_capturedCount;
	for (int i = 0; i < s_capturedCount; i++) {
		s_drawn[i] = s_captured[i];
	}
	s_capturedCount = 0;

	RefreshPanelPicks();

	if (!g_showMenuRectsWindow && !g_showMenuMeshes) {
		return;
	}

	FrameProjection projection;
	if (g_showMenuMeshes && ReadFrameProjection(projection)) {
		const auto& io = ImGui::GetIO();
		const ImVec2 mouse = io.MousePos;
		auto* drawList = ImGui::GetForegroundDrawList();

		const char* screenName = IsScreenActive(s_recentScreen) ? ScreenName(s_recentScreen) : "none";

		char info[192];
		snprintf(info, sizeof(info), "frame %dx%d ws %d uw %.2f rects %d %s packets %d skip m%u s%u p%u c%u",
			projection.frameWidth, projection.frameHeight, projection.widescreen ? 1 : 0, projection.ultrawide,
			s_drawnCount, screenName, s_packetDrawnCount,
			skippedMode, skippedStride, skippedPalette, skippedClip);
		drawList->AddText(ImVec2(8.0f, 8.0f), IM_COL32(255, 255, 0, 255), info);

		for (int i = 0; i < s_packetDrawnCount; i++) {
			const auto& drawn = s_packetDrawn[i];
			drawList->AddRect(ImVec2(drawn.minX, drawn.minY), ImVec2(drawn.maxX, drawn.maxY), IM_COL32(160, 160, 160, 90), 0.0f, 0, 1.0f);
		}

		for (int i = 0; i < s_drawnCount; i++) {
			const auto& rect = s_drawn[i];
			const PromptTextCallers* callers = nullptr;
			for (const auto& entry : PROMPT_TEXT_CALLERS) {
				if (rect.caller == entry.yesCaller || rect.caller == entry.noCaller) {
					callers = &entry;
					break;
				}
			}
			if (!callers) {
				continue;
			}
			const ImVec2 min = FrameToScreen(projection, static_cast<float>(rect.x), static_cast<float>(rect.y));
			const ImVec2 max = FrameToScreen(projection, static_cast<float>(rect.x + rect.width), static_cast<float>(rect.y + rect.height));
			DrawScreenRectOverlay(min, max, mouse, IM_COL32(0, 255, 0, 180), 1.0f, (rect.caller == callers->yesCaller) ? "yes" : "no");
		}

		for (int screen = 0; screen < MENU_SCREEN_TOTAL; screen++) {
			if (!IsScreenActive(screen)) {
				continue;
			}
			const int pickCount = s_panelPickCounts[screen];
			if (pickCount <= 0) {
				continue;
			}

			const uintptr_t objectAddr = reinterpret_cast<uintptr_t>(s_screenObject[screen]);
			for (int i = 0; i < s_packetDrawnCount; i++) {
				const auto& drawn = s_packetDrawn[i];
				for (int p = 0; p < pickCount; p++) {
					const auto& pick = s_panelPicks[screen][p];
					if (pick.mesh) {
						if (!objectAddr || drawn.meshIndex < 0) {
							continue;
						}
						const uintptr_t modelAddr = static_cast<uintptr_t>(drawn.model);
						if (modelAddr < objectAddr || modelAddr >= objectAddr + 0x10000) {
							continue;
						}
						if (static_cast<uint32>(modelAddr - objectAddr) != pick.meshOffset || drawn.meshIndex != pick.meshIndex) {
							continue;
						}
					} else if (drawn.signature != pick.signature || drawn.occurrence != pick.occurrence) {
						continue;
					}
					char label[40];
					const char* roleName = ROLE_SUFFIX[pick.role];
					if (pick.mesh) {
						snprintf(label, sizeof(label), "r%d%s %s", pick.row, roleName, PanelKey(pick).c_str());
					} else {
						snprintf(label, sizeof(label), "r%d%s", pick.row, roleName);
					}
					const ImU32 colour = (pick.role == PANEL_ROLE_ROW) ? IM_COL32(255, 255, 0, 220) : IM_COL32(0, 160, 255, 220);
					DrawScreenRectOverlay(
						ImVec2(drawn.minX, drawn.minY), ImVec2(drawn.maxX, drawn.maxY),
						mouse, colour, 2.0f, label);
				}
			}

			IndexedRect rows[MENU_HIT_RECT_MAX] = {};
			const int rowCount = CollectHitRects(screen, HitRowCount(screen), rows);
			for (int i = 0; i < rowCount; i++) {
				char label[24];
				const char* roleName = RoleSpacedName(rows[i].role);
				snprintf(label, sizeof(label), "row %d%s", rows[i].index, roleName);
				const ImU32 colour = (rows[i].role == PANEL_ROLE_ROW) ? IM_COL32(0, 255, 128, 200) : IM_COL32(0, 160, 255, 200);
				DrawScreenRectOverlay(
					ImVec2(static_cast<float>(rows[i].rect.x), static_cast<float>(rows[i].rect.y)),
					ImVec2(static_cast<float>(rows[i].rect.x + rows[i].rect.w), static_cast<float>(rows[i].rect.y + rows[i].rect.h)),
					mouse, colour, 1.5f, label);
			}
		}
	}

	if (g_showMenuRectsWindow) {
		DrawRectEditor();
	}
}

void InitHooks() {
	static bool run = false;
	if (run) {
		return;
	}
	run = true;

	SeedRowFields();

	s_yesNoHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x4FED0, &YesNoUpdateHook);
	s_yesNoHook->Toggle(true);
	s_mcSlotInputHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x32AB60, &McSlotInputHook);
	s_mcSlotInputHook->Toggle(true);
	s_mcYesNoInputHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x32ADD0, &McYesNoInputHook);
	s_mcYesNoInputHook->Toggle(true);
	s_titleHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x2BBEC0, &TitleUpdateHook);
	s_titleHook->Toggle(true);
	s_optionsHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x291270, &OptionsUpdateHook);
	s_optionsHook->Toggle(true);
	s_pauseHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x29FCE0, &PauseUpdateHook);
	s_pauseHook->Toggle(true);
	s_drawMeshPacketHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x44310, &DrawMeshPacketHook);
	s_drawMeshPacketHook->Toggle(true);
	s_linkMeshPacketsHook = std::make_unique<Utility::Detour_t>(reinterpret_cast<uintptr_t>(appBaseAddr) + 0x303460, &LinkMeshPacketsHook);
	s_linkMeshPacketsHook->Toggle(true);

	for (int i = 0; i < GENERIC_SCREEN_COUNT; i++) {
		if (i == CUSTOMINDEXV_GENERIC_INDEX || i == STATUSFILEV_GENERIC_INDEX) {
			continue;
		}
		s_genericHooks[i] = std::make_unique<Utility::Detour_t>(
			reinterpret_cast<uintptr_t>(appBaseAddr) + GENERIC_SCREENS[i].updateRva, GENERIC_HOOKS[i]);
		s_genericHooks[i]->Toggle(true);
	}
}
}

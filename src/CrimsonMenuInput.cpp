#include "CrimsonMenuInput.hpp"

#include <algorithm>
#include <cstdint>
#include <intrin.h>
#include <memory>

#include "Core/Core.hpp"
#include "Utility/Detour.hpp"
#include "Global.hpp"
#include "Config.hpp"
#include "DMC3Input.hpp"
#include "Vars.hpp"
#include "CrimsonMouseMenu.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonTitleScreen.hpp"

// Every UI reader asks the pad block for pad 0 (GetPad* accessors at dmc3.exe+32CC10..32CCF0, ENGINE_GAMEPAD
// array at PadInputHandle_140D54A10+0x550, 0x2C each). For callers outside gameplay code the accessors answer
// with all players' pads combined, so any player can advance messages, skip cutscenes and drive menus.
// The gameplay side is excluded by broad RVA ranges (camera, player actors, lock-on) plus the pause check,
// not an exact UI/gameplay split, so a gameplay read outside those ranges still gets the combined pads.

namespace CrimsonMenuInput {

namespace {

constexpr uintptr_t IMAGE_SIZE = 0xDAC000;

struct Range {
	uintptr_t begin;
	uintptr_t end;
};

// Pause check, sub_14023B060: START opens the menu, but its d-pad shortcuts must stay with player 1
// Alt Players having pause will disable the TeleportToPlayer Air Trick so I'm being mindful of this
constexpr Range PAUSE_RANGE = { 0x23B060, 0x23B220 };
constexpr uint64_t PAD_START = 0x800;
constexpr uint64_t ALL_BITS   = ~0ull;

// UpdateOptionsPageToggles_sub_140291270 reads the pressed word twice, up at +291307 and
// down at +291354. Wheel notches answer those two reads only, no other menu accessor.
constexpr uintptr_t OPTIONS_TOGGLES_UP_RETURN   = 0x291307;
constexpr uintptr_t OPTIONS_TOGGLES_DOWN_RETURN = 0x291354;
constexpr uint64_t PAD_UP   = 0x1000;
constexpr uint64_t PAD_DOWN = 0x4000;

// CSceneBoot_LoadGameData_sub_1402386C0 calls GetPadPressedCombined_sub_14032CCD0 for pad 0 at +23871F
// (return 0x238724) and tests the result against the live confirm mask.
constexpr uintptr_t BOOT_PROMPT_CONFIRM_RETURN = 0x238724;

// UpdateYesNoPrompt_sub_14004FED0 reads cancel with GetPadButtonsPressed_sub_14032CC90 at +4FFAF (return 0x4FFB4)
constexpr uintptr_t YESNO_PROMPT_CANCEL_RETURN = 0x4FFB4;
constexpr uintptr_t CANCEL_MASK_RVA = 0x55303C;

// CSceneOpening_Update_sub_1402416F0 calls GetPadButtonsPressed_sub_14032CC90 for pad 0 at +241757
// (return 0x24175C) and tests START (0x800).
constexpr uintptr_t OPENING_VIDEO_SKIP_RETURN = 0x24175C;

// The pressed reads in the in-game message boxes, RVA of the call after each one. They wait on the
// confirm or cancel masks (or any button), so the menu binds advance the text like the pad does.
constexpr uintptr_t TEXT_ADVANCE_RETURNS[] = {
	0x1ABAA9, 0x1ABBEE,
	0x1B4864,
	0x1B515F,
	0x1B541F,
	0x2415DD,
	0x27913D,
};

constexpr uintptr_t TYPEWRITER_TEXT_ADVANCE_RETURNS[] = {
	0x2F0492, 0x2F0527, 0x2F0666,
};

constexpr uintptr_t MENU_TEXT_CTX_RVA = 0xCB89A0;
constexpr uintptr_t MENU_TEXT_MESSAGE_ID_OFFSET = 0xC;
constexpr int32 TYPEWRITER_STATE_FIRST = 1;
constexpr int32 TYPEWRITER_STATE_LAST  = 5;
constexpr uint32 WRONG_WEAPON_HINT_FIRST_ID = 0x7918;
constexpr uint32 WRONG_WEAPON_HINT_LAST_ID  = 0x791F;

// Not merged: gameplay code that is tied to one player.
constexpr Range GAMEPLAY_RANGES[] = {
	{ 0x0501F0, 0x058000 }, // camera (the Yes/No prompt right below it, sub_14004FED0, must be merged)
	{ 0x1E0000, 0x230000 }, // player actors: input update, controller, interact check
	{ 0x296DB0, 0x296E93 }, // lock-on cursor
};

using WordFn   = uint64_t(__fastcall*)(uintptr_t, int);
using StickFn  = uint64_t(__fastcall*)(uintptr_t, int, int);

enum Accessor { POSITION, DIRECTION, RADIUS, HELD, PREVIOUS, PRESSED, RELEASED_OR_REPEAT_A, COMBINED_A, COMBINED_B, COMBINED_C, COUNT };

struct Target {
	uintptr_t offset;
	const char* name;
};

constexpr Target TARGETS[COUNT] = {
	{ 0x32CC10, "GetPadStickPosition_sub_14032CC10" },
	{ 0x32CC30, "GetPadStickDirection_sub_14032CC30" },
	{ 0x32CC50, "GetPadStickRadius_sub_14032CC50" },
	{ 0x32CC70, "GetPadButtonsHeld_sub_14032CC70" },
	{ 0x32CC80, "GetPadButtonsPrevious_sub_14032CC80" },
	{ 0x32CC90, "GetPadButtonsPressed_sub_14032CC90" },
	{ 0x32CCA0, "GetPadButtonsRepeat_sub_14032CCA0" },
	{ 0x32CCB0, "GetPadHeldOrLeftStick_sub_14032CCB0" },
	{ 0x32CCD0, "GetPadPressedCombined_sub_14032CCD0" },
	{ 0x32CCF0, "GetPadRepeatCombined_sub_14032CCF0" },
};

constexpr uintptr_t UPDATE_CAMERA_CTRL_OFFSET = 0x55B90;

using CameraCtrlFn = int64_t(__fastcall*)(void*);

std::unique_ptr<Utility::Detour_t> s_hooks[COUNT];
std::unique_ptr<Utility::Detour_t> s_updateCameraCtrlHook;

// True while the shared camera updates: its pad reads (including the Camera.cpp code caves) answer for all pads.
bool s_sharedCameraUpdating = false;

// Set while a pad read outside the excluded ranges runs, CrimsonMouseMenu consumes it every present.
bool s_menuActivity = false;

// Set by the options toggles page reads, CrimsonMouseMenu consumes it every present.
bool s_optionsPageActive = false;

// A pad holding a weapon switch button uses its right stick for the wheel, not the camera.
bool PadDrivesCamera(int pad) {
	if (!s_sharedCameraUpdating) {
		return true;
	}
	return pad >= PLAYER_COUNT || !g_weaponWheelCameraLock[pad];
}

// Number of pads to combine, 0 when the call must keep answering for pad 0 only.
int MergeCount(uintptr_t returnAddress, int pad, uint64_t& mask) {
	mask = ALL_BITS;
	if (pad != 0 || !activeConfig.Actor.enable || activeConfig.Actor.playerCount < 2) {
		return 0;
	}
	if (s_sharedCameraUpdating) {
		return (std::min)(static_cast<int>(activeConfig.Actor.playerCount), static_cast<int>(PLAYER_COUNT));
	}
	const uintptr_t rva = returnAddress - reinterpret_cast<uintptr_t>(appBaseAddr);
	if (rva >= IMAGE_SIZE) {
		return 0;
	}
	for (const auto& range : GAMEPLAY_RANGES) {
		if (rva >= range.begin && rva < range.end) {
			return 0;
		}
	}
	if (rva >= PAUSE_RANGE.begin && rva < PAUSE_RANGE.end) {
		mask = PAD_START;
	}
	return (std::min)(static_cast<int>(activeConfig.Actor.playerCount), static_cast<int>(PLAYER_COUNT));
}

bool InPauseRange(uintptr_t returnAddress) {
	const uintptr_t rva = returnAddress - reinterpret_cast<uintptr_t>(appBaseAddr);
	return rva < IMAGE_SIZE && rva >= PAUSE_RANGE.begin && rva < PAUSE_RANGE.end;
}

template <new_size_t count> bool InReturnList(const uintptr_t (&returns)[count], uintptr_t rva) {
	for (const uintptr_t candidate : returns) {
		if (rva == candidate) {
			return true;
		}
	}
	return false;
}

// Mouse clicks are kept out of the pause shortcut and the broad gameplay ranges above, not
// an exact caller map, so a gameplay read outside those ranges can still receive them.
bool MenuCaller(uintptr_t returnAddress, int pad) {
	if (pad != 0) {
		return false;
	}
	const uintptr_t rva = returnAddress - reinterpret_cast<uintptr_t>(appBaseAddr);
	if (rva >= IMAGE_SIZE || (rva >= PAUSE_RANGE.begin && rva < PAUSE_RANGE.end)) {
		return false;
	}
	for (const auto& range : GAMEPLAY_RANGES) {
		if (rva >= range.begin && rva < range.end) {
			return false;
		}
	}
	// The wrong weapon hint isn't a menu, don't let its typewriter reads mark menu activity.
	if (InReturnList(TYPEWRITER_TEXT_ADVANCE_RETURNS, rva) && IsWrongWeaponHintActive()) {
		return false;
	}
	s_menuActivity = true;
	return true;
}

// Wheel notches only ever answer the options toggles page reads, never another menu accessor.
uint64_t OptionsTogglesWheel(uintptr_t returnAddress, int pad) {
	const uintptr_t base = reinterpret_cast<uintptr_t>(appBaseAddr);
	if (returnAddress < base) {
		return 0;
	}

	const uintptr_t rva = returnAddress - base;
	if (rva != OPTIONS_TOGGLES_UP_RETURN && rva != OPTIONS_TOGGLES_DOWN_RETURN) {
		return 0;
	}

	s_optionsPageActive = true;

	// Checked on the read itself, a notch queued before focus or the GUI changed must not fire.
	if (pad != 0 || !CrimsonMouseMenu::MenuInputAllowed()) {
		return 0;
	}

	const int pulse = CrimsonMouseMenu::OptionsWheelPulse();
	if (rva == OPTIONS_TOGGLES_UP_RETURN && pulse > 0) {
		return PAD_UP;
	}
	if (rva == OPTIONS_TOGGLES_DOWN_RETURN && pulse < 0) {
		return PAD_DOWN;
	}

	return 0;
}

// Menu bind edges take the place of the pad presses the message boxes are waiting for.
uint64_t TextAdvance(uintptr_t returnAddress, int pad) {
	const uintptr_t base = reinterpret_cast<uintptr_t>(appBaseAddr);
	if (returnAddress < base) {
		return 0;
	}

	const uintptr_t rva = returnAddress - base;
	const bool typewriter = InReturnList(TYPEWRITER_TEXT_ADVANCE_RETURNS, rva);
	const bool listed = typewriter || InReturnList(TEXT_ADVANCE_RETURNS, rva);
	if (!listed || pad != 0 || !CrimsonMouseMenu::MenuInputAllowed()) {
		return 0;
	}
	if (typewriter && IsWrongWeaponHintActive()) {
		return 0;
	}

	return CrimsonMouseMenu::TextAdvanceMask();
}

template <Accessor A> uint64_t __fastcall WordHook(uintptr_t pads, int pad) {
	const auto original = s_hooks[A]->GetTrampoline<WordFn>();
	uint64_t result = original(pads, pad);
	uint64_t mask;
	const uintptr_t returnAddress = reinterpret_cast<uintptr_t>(_ReturnAddress());
	const uintptr_t rva = returnAddress - reinterpret_cast<uintptr_t>(appBaseAddr);
	const int count = MergeCount(returnAddress, pad, mask);
	const bool pauseRange = InPauseRange(returnAddress);
	if (pauseRange && CrimsonGameplay::ShouldBlockPauseStart(static_cast<uint8>(pad))) {
		result &= ~PAD_START;
	}
	for (int other = 1; other < count; other++) {
		if (PadDrivesCamera(other) && !(pauseRange && CrimsonGameplay::ShouldBlockPauseStart(static_cast<uint8>(other)))) {
			result |= original(pads, other) & mask;
		}
	}
	if (MenuCaller(returnAddress, pad) && CrimsonMouseMenu::MenuInputAllowed()) {
		if constexpr (A == HELD || A == COMBINED_A) {
			result |= CrimsonMouseMenu::HeldMask();
			result |= CrimsonMouseMenu::DirectionHeldMask();
		} else if constexpr (A == PRESSED || A == COMBINED_B) {
			result |= CrimsonMouseMenu::PressedMask();
			result |= CrimsonMouseMenu::DirectionPressedMask();
		} else if constexpr (A == COMBINED_C) {
			result |= CrimsonMouseMenu::DirectionPressedMask();
			result |= CrimsonMouseMenu::DirectionRepeatMask();
		} else if constexpr (A == RELEASED_OR_REPEAT_A) {
			result |= CrimsonMouseMenu::DirectionRepeatMask();
		}
	}

	if constexpr (A == COMBINED_B) {
		result |= OptionsTogglesWheel(returnAddress, pad);
		if (rva == BOOT_PROMPT_CONFIRM_RETURN && pad == 0 && CrimsonMouseMenu::MenuInputAllowed()) {
			result |= CrimsonMouseMenu::ConfirmPressedMask();
		}
	}

	if constexpr (A == PRESSED) {
		result |= TextAdvance(returnAddress, pad);
		if (rva == OPENING_VIDEO_SKIP_RETURN && pad == 0 && CrimsonMouseMenu::MenuInputAllowed()
			&& CrimsonMouseMenu::ConfirmPressed()) {
			result |= PAD_START;
		}
		if (pad == 0 && rva == YESNO_PROMPT_CANCEL_RETURN && CrimsonTitleScreen::ShouldSuppressQuitPromptBack()) {
			const uint64_t cancelMask = *reinterpret_cast<const uint32_t*>(appBaseAddr + CANCEL_MASK_RVA);
			result &= ~static_cast<uint64_t>(cancelMask);
		}
	}

	return result;
}

uint64_t __fastcall DirectionHook(uintptr_t pads, int pad, int kind) {
	const auto original = s_hooks[DIRECTION]->GetTrampoline<StickFn>();
	uint64_t result = original(pads, pad, kind);
	uint64_t mask;
	const int count = MergeCount(reinterpret_cast<uintptr_t>(_ReturnAddress()), pad, mask);
	for (int other = 1; other < count; other++) {
		if (PadDrivesCamera(other)) {
			result |= original(pads, other, kind) & mask;
		}
	}
	return result;
}

// The stick that is pushed furthest wins; position (angle) and radius come from the same pad.
int StrongestStick(uintptr_t pads, int kind, int count, uint64_t& radius) {
	const auto radiusOf = s_hooks[RADIUS]->GetTrampoline<StickFn>();
	int best = 0;
	radius = radiusOf(pads, 0, kind);
	for (int other = 1; other < count; other++) {
		const uint64_t candidate = radiusOf(pads, other, kind);
		if (candidate > radius) {
			radius = candidate;
			best = other;
		}
	}
	return best;
}

// Sticks are merged everywhere except the pause check.
int StickMergeCount(uintptr_t returnAddress, int pad) {
	uint64_t mask;
	const int count = MergeCount(returnAddress, pad, mask);
	return mask == ALL_BITS ? count : 0;
}

uint64_t __fastcall RadiusHook(uintptr_t pads, int pad, int kind) {
	const int count = StickMergeCount(reinterpret_cast<uintptr_t>(_ReturnAddress()), pad);
	uint64_t radius = s_hooks[RADIUS]->GetTrampoline<StickFn>()(pads, pad, kind);
	if (count > 1) {
		StrongestStick(pads, kind, count, radius);
	}
	return radius;
}

uint64_t __fastcall PositionHook(uintptr_t pads, int pad, int kind) {
	const int count = StickMergeCount(reinterpret_cast<uintptr_t>(_ReturnAddress()), pad);
	int source = pad;
	if (count > 1) {
		uint64_t radius = 0;
		source = StrongestStick(pads, kind, count, radius);
	}
	return s_hooks[POSITION]->GetTrampoline<StickFn>()(pads, source, kind);
}

template <Accessor A, typename Hook> void Install(Hook hook) {
	s_hooks[A] = std::make_unique<Utility::Detour_t>(
		reinterpret_cast<uintptr_t>(appBaseAddr) + TARGETS[A].offset, hook, 0, TARGETS[A].name);
	s_hooks[A]->Toggle(true);
}

// UpdateCameraCtrl_sub_140055B90: runs the active camera, which reads the right stick from pad 0 only.
int64_t __fastcall UpdateCameraCtrlHook(void* cameraCtrl) {
	const auto original = s_updateCameraCtrlHook->GetTrampoline<CameraCtrlFn>();
	s_sharedCameraUpdating = g_multiplayerCameraMode == MULTIPLAYERCAMERA::SHARED_CAM;
	const int64_t result = original(cameraCtrl);
	s_sharedCameraUpdating = false;
	return result;
}

} // namespace

bool IsWrongWeaponHintActive() {
	const byte8* ctx = appBaseAddr + MENU_TEXT_CTX_RVA;
	const int32 state = *reinterpret_cast<const int32*>(ctx);
	if (state < TYPEWRITER_STATE_FIRST || state > TYPEWRITER_STATE_LAST) {
		return false;
	}
	const uint32 messageId = *reinterpret_cast<const uint32*>(ctx + MENU_TEXT_MESSAGE_ID_OFFSET);
	return messageId >= WRONG_WEAPON_HINT_FIRST_ID && messageId <= WRONG_WEAPON_HINT_LAST_ID;
}

// True when a menu reader asked for a pad word since the last call, gameplay reads never mark.
bool ConsumeMenuActivity() {
	const bool activity = s_menuActivity;
	s_menuActivity = false;
	return activity;
}

bool ConsumeOptionsPageActivity() {
	const bool active = s_optionsPageActive;
	s_optionsPageActive = false;
	return active;
}

void InitHooks() {
	static bool run = false;
	if (run) {
		return;
	}
	run = true;

	s_updateCameraCtrlHook = std::make_unique<Utility::Detour_t>(
		reinterpret_cast<uintptr_t>(appBaseAddr) + UPDATE_CAMERA_CTRL_OFFSET, &UpdateCameraCtrlHook, 0, "UpdateCameraCtrl_sub_140055B90");
	s_updateCameraCtrlHook->Toggle(true);

	Install<POSITION>(&PositionHook);
	Install<DIRECTION>(&DirectionHook);
	Install<RADIUS>(&RadiusHook);
	Install<HELD>(&WordHook<HELD>);
	Install<PREVIOUS>(&WordHook<PREVIOUS>);
	Install<PRESSED>(&WordHook<PRESSED>);
	Install<RELEASED_OR_REPEAT_A>(&WordHook<RELEASED_OR_REPEAT_A>);
	Install<COMBINED_A>(&WordHook<COMBINED_A>);
	Install<COMBINED_B>(&WordHook<COMBINED_B>);
	Install<COMBINED_C>(&WordHook<COMBINED_C>);
}

} // namespace CrimsonMenuInput

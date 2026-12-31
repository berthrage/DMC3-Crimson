#include <atomic>
#include <filesystem>
#include <string>
#include <vector>

#include "Core/Core.hpp"
#include "Vars.hpp"
#include "CrimsonTitleScreen.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonMouseMenu.hpp"
#include "CrimsonReversedCalls.hpp"

namespace fs = std::filesystem;

namespace CrimsonTitleScreen {

// The title is menu resource 0x384, its pac path sits in a table with one entry per language. Every
// entry gets pointed at a copy of ours in the loose folder, the game opens those by basename only.

std::vector<std::string> names = {"Crimson", "Classic"};

constexpr uintptr_t TITLE_RESOURCE_TABLE = 0xC99D30;
constexpr uintptr_t TITLE_FILE_ENTRIES   = 0x5BD450;
constexpr uint32 TITLE_RESOURCE_ID       = 0x384;
constexpr uint32 LANGUAGE_COUNT          = 8;
constexpr uint32 LANGUAGE_STRIDE         = 0x10;
constexpr uint32 PATH_OFFSET             = 8;

// CUIDTitle offsets
constexpr uint32 TITLE_SETUP_STATE  = 0x8;
constexpr uint32 TITLE_SUBSTATE     = 0x9;
constexpr uint32 TITLE_LEAVING      = 0x4561;
constexpr uint32 TITLE_RESULT       = 0x4564;
constexpr uint32 TITLE_ROW_MODELS[] = { 0x880, 0x1000, 0x1780 };

// Quit prompt pen coords
constexpr int32 QUIT_CENTER_X       = 0x100;
constexpr int32 QUIT_QUESTION_Y     = 0x68;
constexpr int32 QUIT_YES_X          = QUIT_CENTER_X - 0x21;
constexpr int32 QUIT_YES_Y          = 0x80;
constexpr uint32 QUIT_TEXT_COLOR    = 0x80FFFFFF;
constexpr uint32 QUIT_TEXT_SIZE     = 0x10;
constexpr uint32 QUIT_TEXT_SHADOW   = 0xFFFFF2;
constexpr char QUIT_TEXT_FLAG       = 1;
constexpr const char* QUIT_QUESTION = "Quit the Game?";

// Stock quit prompt backdrop, Dante's menu pac entry 23 (resource 0x1388)
constexpr uint32 QUIT_PANEL_RESOURCE_ID = 0x1388;
constexpr uint32 QUIT_PANEL_ENTRY       = 23;
constexpr uintptr_t QUIT_PANEL_LIST     = 0x5CF990;
constexpr uintptr_t QUIT_PANEL_TEXTURES = 0xD5FB70;
constexpr int32 QUIT_PANEL_MIN_WIDTH    = 0x80;
constexpr int32 QUIT_PANEL_Z            = 0xFFFFF1;
constexpr uint32 QUIT_PANEL_TINT        = 0x80404040;

constexpr uintptr_t SESSION_ADDR     = 0xC8F970;
constexpr uintptr_t TEXT_CTX_ADDR    = 0xCB89A0;
constexpr uintptr_t PAD_HANDLE_ADDR  = 0xD54A10;
constexpr uintptr_t CANCEL_MASK_ADDR = 0x55303C;
constexpr uintptr_t CODE_POPUP_ADDR  = 0xCA7890;
constexpr uint32 SESSION_PROMPT_OPEN = 0x1440;

constexpr const char* CRIMSON_FILE = "crimsonTitle_id900.pac";
constexpr const char* CLASSIC_FILE = "classicTitle_id900.pac";
constexpr const char* CRIMSON_PATH = "id\\id900\\crimsonTitle_id900.pac";
constexpr const char* CLASSIC_PATH = "id\\id900\\classicTitle_id900.pac";

enum class State {
	Idle,
	WaitDestroy,
	Loading,
};

enum class BackdropState {
	Idle,
	Loading,
	Ready,
	Failed,
	Leaving,
};

static std::string s_applied;
static std::string s_titleVariant;
static std::string s_requestedVariant;
static State s_state = State::Idle;
static uint32 s_wait = 0;
static std::atomic_bool s_quitOpen{false};
static bool s_quitClosing = false;
static bool s_quitBackLatched = false;
// Only raised around the native prompt update, read from CrimsonMenuInput's pressed hook
static thread_local bool s_suppressQuitPromptBack = false;
static ResourceRequest_t* s_backdropRequest = nullptr;
static uintptr_t s_backdropTexture = 0;
static BackdropState s_backdropState = BackdropState::Idle;
static bool s_backdropSawStep2 = false;
static bool s_backdropLeaveFailed = false;
static bool s_backdropLoggedFailure = false;
static bool s_backdropReleaseFailureLogged = false;

static const char** EntryPath(uint32 language) {
	return reinterpret_cast<const char**>(appBaseAddr + TITLE_FILE_ENTRIES + language * LANGUAGE_STRIDE + PATH_OFFSET);
}

static void CopyFile(const fs::path& source, const fs::path& destination) {
	std::error_code error;
	if (!fs::is_regular_file(source, error)) {
		return;
	}

	try {
		fs::copy_file(source, destination, fs::copy_options::overwrite_existing);
	} catch (const fs::filesystem_error& e) {
		Log("Title screen: couldn't copy %s. %s", source.filename().string().c_str(), e.what());
	}
}

void CopyFiles() {
	auto root = fs::path(Paths::titlescreens);
	auto folder = fs::path(Paths::gameMods);

	// Clean installs don't have the loose folder until File_Init runs later
	std::error_code error;
	fs::create_directories(folder, error);
	if (error) {
		Log("Title screen: couldn't create %s. %s", Paths::gameMods, error.message().c_str());
		return;
	}

	CopyFile(root / "crimson" / "id900.pac", folder / CRIMSON_FILE);
	CopyFile(root / "classic" / "id900.pac", folder / CLASSIC_FILE);
}

bool Apply(const std::string& name) {
	const char* path = nullptr;
	const char* file = nullptr;
	if (name == "Crimson") {
		path = CRIMSON_PATH;
		file = CRIMSON_FILE;
	} else if (name == "Classic") {
		path = CLASSIC_PATH;
		file = CLASSIC_FILE;
	} else {
		Log("Title screen: unknown selection %s", name.c_str());
		return false;
	}

	auto copied = fs::path(Paths::gameMods) / file;
	std::error_code error;
	if (!fs::is_regular_file(copied, error)) {
		Log("Title screen: %s isn't in %s", file, Paths::gameMods);
		return false;
	}

	for (uint32 i = 0; i < LANGUAGE_COUNT; i++) {
		*EntryPath(i) = path;
	}
	s_applied = name;
	return true;
}

static void FailBackdrop(const char* reason) {
	if (s_backdropLoggedFailure) {
		return;
	}
	s_backdropLoggedFailure = true;
	Log("Title screen: quit panel backdrop unavailable, %s", reason);
}

// Only free a request once the async read has settled, state 1/2 is still in flight
static bool ReleaseBackdropRequestIfDone(uintptr_t table) {
	if (!s_backdropRequest) {
		return true;
	}

	const uint32 state = s_backdropRequest->state;
	if (state != 0 && state != 3) {
		return false;
	}
	if (state == 3) {
		if (!CrimsonReversedCalls::ReleaseResourceRequest_sub_1401B9530(table, s_backdropRequest)) {
			if (!s_backdropReleaseFailureLogged) {
				s_backdropReleaseFailureLogged = true;
				Log("Title screen: ReleaseResourceRequest failed for quit panel backdrop");
			}
			return false;
		}
	} else {
		FailBackdrop("resource load failed");
	}
	s_backdropRequest = nullptr;
	return true;
}

static void ReleaseBackdropTexture() {
	if (!s_backdropTexture) {
		return;
	}

	CrimsonReversedCalls::ReleaseTextureHandle_sub_140331420(
		reinterpret_cast<uintptr_t>(appBaseAddr) + QUIT_PANEL_TEXTURES, s_backdropTexture);
	s_backdropTexture = 0;
}

static bool IsTitleFadeDone() {
	const auto& fade = *reinterpret_cast<CFadeControl*>(appBaseAddr + 0x5CFA90);
	return fade.done;
}

static void RetireFailedBackdropRequest(uintptr_t table) {
	if (ReleaseBackdropRequestIfDone(table)) {
		s_backdropState = BackdropState::Failed;
	} else {
		s_backdropLeaveFailed = true;
		s_backdropState = BackdropState::Leaving;
	}
}

static void UpdateBackdropLoading(uintptr_t table) {
	if (!s_backdropRequest) {
		FailBackdrop("resource request lost");
		s_backdropState = BackdropState::Failed;
		return;
	}

	const uint32 state = s_backdropRequest->state;
	if (state == 0) {
		s_backdropRequest = nullptr;
		s_backdropState = BackdropState::Failed;
		FailBackdrop("resource load failed");
		return;
	}
	if (state != 3) {
		return;
	}

	const uint16* entry = s_backdropRequest->entry;
	byte8* data = s_backdropRequest->data;
	byte8* tm2 = nullptr;
	if (!entry || !data) {
		FailBackdrop("missing resource data");
	} else if (*entry != 0) {
		tm2 = data; // native raw resource, whole buffer is the tm2
	} else {
		auto metadata = reinterpret_cast<NewArchiveMetadata*>(data);
		if (metadata->signature[0] != 'P' || metadata->signature[1] != 'A' ||
			metadata->signature[2] != 'C' || metadata->signature[3] != 0) {
			FailBackdrop("unexpected archive signature");
		} else if (metadata->fileCount <= QUIT_PANEL_ENTRY || metadata->fileOffs[QUIT_PANEL_ENTRY] == 0) {
			FailBackdrop("id5000 entry 23 unavailable");
		} else {
			tm2 = (*metadata)[QUIT_PANEL_ENTRY];
			if (!tm2) {
				FailBackdrop("id5000 entry 23 unavailable");
			}
		}
	}

	if (!tm2) {
		RetireFailedBackdropRequest(table);
		return;
	}

	const uintptr_t texture = CrimsonReversedCalls::CreateTexturesFromTm2_sub_1403369A0(tm2);
	if (!texture) {
		FailBackdrop("texture creation failed");
		RetireFailedBackdropRequest(table);
		return;
	}

	s_backdropTexture = texture;
	s_backdropState = BackdropState::Ready;
}

static void BeginBackdropLeaving() {
	ReleaseBackdropTexture();
	s_backdropSawStep2 = false;
	s_backdropLeaveFailed = false;
	if (s_backdropState == BackdropState::Loading || s_backdropState == BackdropState::Ready) {
		s_backdropState = BackdropState::Leaving;
	} else if (s_backdropState == BackdropState::Failed) {
		s_backdropState = BackdropState::Idle;
	}
}

static void UpdateBackdropLeaving(uintptr_t table) {
	if (!IsTitleFadeDone()) {
		return;
	}
	if (!ReleaseBackdropRequestIfDone(table)) {
		return;
	}

	const bool failed = s_backdropLeaveFailed;
	s_backdropLeaveFailed = false;
	s_backdropState = failed ? BackdropState::Failed : BackdropState::Idle;
}

static void UpdateBackdrop(const CSceneStartMenuTitleStep& step, uintptr_t table) {
	const bool titleLeaving = step.step == 3 ||
		(step.step == 2 && step.title && step.title[TITLE_LEAVING]);
	const bool abruptReset = s_backdropSawStep2 && step.step != 2 && step.step != 3;
	if (s_backdropState == BackdropState::Leaving) {
		if (titleLeaving || abruptReset) {
			s_backdropLeaveFailed = false;
			s_backdropSawStep2 = false;
		}
		UpdateBackdropLeaving(table);
		return;
	}
	if (titleLeaving || abruptReset) {
		BeginBackdropLeaving();
		return;
	}
	if (step.step == 2) {
		s_backdropSawStep2 = true;
	}

	if (s_backdropState == BackdropState::Loading) {
		UpdateBackdropLoading(table);
	}
}

static void StartBackdropLoad(uintptr_t table) {
	s_backdropRequest = CrimsonReversedCalls::RequestMenuResource_sub_1401B8EA0(
		table, QUIT_PANEL_RESOURCE_ID, 0, 8);
	if (!s_backdropRequest) {
		s_backdropState = BackdropState::Failed;
		FailBackdrop("resource request failed");
		return;
	}
	s_backdropReleaseFailureLogged = false;
	s_backdropState = BackdropState::Loading;
}

bool OnTitleStep(void* titleStep) {
	if (!titleStep) {
		return false;
	}
	auto& step = *reinterpret_cast<CSceneStartMenuTitleStep*>(titleStep);
	auto table = reinterpret_cast<uintptr_t>(appBaseAddr + TITLE_RESOURCE_TABLE);

	UpdateBackdrop(step, table);

	// Steps 0 and 1 build the request, it carries whichever path was set by then
	if (step.step <= 1) {
		s_titleVariant = s_applied;
	}

	if (s_state == State::WaitDestroy) {
		// Destroy is deferred, wait a few frames before freeing the pac, same as the game does on the way out
		if (--s_wait) {
			return true;
		}
		CrimsonReversedCalls::ReleaseResourceRequest_sub_1401B9530(table, step.request);
		step.request = CrimsonReversedCalls::RequestMenuResource_sub_1401B8EA0(table, TITLE_RESOURCE_ID, 0, 8);
		s_requestedVariant = s_applied;
		s_state = State::Loading;
		return true;
	}

	if (s_state == State::Loading) {
		if (!step.request) {
			step.request = CrimsonReversedCalls::RequestMenuResource_sub_1401B8EA0(table, TITLE_RESOURCE_ID, 0, 8);
			s_requestedVariant = s_applied;
		}
		if (!step.request || !CrimsonReversedCalls::IsResourceTableLoaded_sub_1401B84B0(table)) {
			return true;
		}
		auto title = CrimsonReversedCalls::CreateCUIDTitle_sub_1402BB720(step.request);
		if (!title) {
			return true;
		}
		step.title = title;
		s_titleVariant = s_requestedVariant;
		s_state = State::Idle;
		return false;
	}

	if (step.step == 2 && step.title && step.title[TITLE_SETUP_STATE] == 1 &&
		!step.title[TITLE_LEAVING] && s_titleVariant != s_applied) {
		CrimsonReversedCalls::Destroy_sub_1403261E0(step.title);
		step.title = nullptr;
		s_wait = 3;
		s_state = State::WaitDestroy;
		return true;
	}

	if (step.step == 2 && step.title && !step.title[TITLE_LEAVING] && s_backdropState == BackdropState::Idle) {
		StartBackdropLoad(table);
	}

	return false;
}

static void PlaySe(uint32 index) {
	CrimsonReversedCalls::PlaySe_sub_1403391C0(CrimsonReversedCalls::GetSFXContext(), 0, index, 0, 0);
}

static void DrawQuitQuestion() {
	const auto ctx = reinterpret_cast<uintptr_t>(appBaseAddr) + TEXT_CTX_ADDR;
	const uint32 extent = CrimsonReversedCalls::MeasureMenuText_sub_1402F1020(ctx, QUIT_QUESTION, 0);
	const int32 width = static_cast<int32>(extent >> 16);
	CrimsonReversedCalls::DrawMenuText_sub_1402F0B20(ctx, QUIT_QUESTION, QUIT_CENTER_X - width / 2, QUIT_QUESTION_Y,
		QUIT_TEXT_COLOR, QUIT_TEXT_SIZE, QUIT_TEXT_SHADOW, QUIT_TEXT_FLAG);

	if (!s_backdropTexture) {
		return;
	}
	const int32 panelWidth = width > QUIT_PANEL_MIN_WIDTH ? width : QUIT_PANEL_MIN_WIDTH;
	const int32 panelHeight = QUIT_YES_Y - QUIT_QUESTION_Y + static_cast<int32>(QUIT_TEXT_SIZE);
	CrimsonReversedCalls::DrawMenuPanel_sub_1402E1140(
		reinterpret_cast<uintptr_t>(appBaseAddr) + QUIT_PANEL_LIST,
		static_cast<int16>(QUIT_CENTER_X - panelWidth / 2), static_cast<int16>(QUIT_QUESTION_Y),
		QUIT_PANEL_Z, static_cast<int16>(panelWidth), static_cast<int16>(panelHeight),
		QUIT_PANEL_TINT, s_backdropTexture);
}

static void HideTitleRows(byte8* title) {
	for (const uint32 offset : TITLE_ROW_MODELS) {
		const uintptr_t model = CrimsonReversedCalls::CDraw_GetInternal_sub_140089DE0(reinterpret_cast<uintptr_t>(title) + offset);
		if (model) {
			CrimsonReversedCalls::ModelHideAllJoints_sub_1402F73A0(model);
		}
	}
}

bool IsQuitPromptOpen() {
	return s_quitOpen.load(std::memory_order_relaxed);
}

bool ShouldSuppressQuitPromptBack() {
	return s_suppressQuitPromptBack;
}

// Back on the title rows brings up the game's Yes/No prompt, which we own and tick from here.
// True swallows the title update, so the press that closes the prompt never reaches the row logic.
bool OnTitleMenuUpdate(byte8* title) {
	if (!title) {
		return false;
	}
	const auto backdropTable = reinterpret_cast<uintptr_t>(appBaseAddr + TITLE_RESOURCE_TABLE);
	const bool titleLeaving = title[TITLE_LEAVING] != 0;
	bool beganLeaving = false;
	if (titleLeaving) {
		if (s_backdropState == BackdropState::Leaving) {
			s_backdropLeaveFailed = false;
			s_backdropSawStep2 = false;
		} else if (s_backdropState != BackdropState::Idle) {
			BeginBackdropLeaving();
			beganLeaving = true;
		}
	}
	if (!beganLeaving && s_backdropState == BackdropState::Leaving) {
		UpdateBackdropLeaving(backdropTable);
	}
	if (titleLeaving || *reinterpret_cast<const uint8*>(appBaseAddr + CODE_POPUP_ADDR)) {
		s_quitOpen.store(false, std::memory_order_relaxed);
		s_quitClosing = false;
		s_quitBackLatched = false;
		return false;
	}

	const uintptr_t padHandle = reinterpret_cast<uintptr_t>(appBaseAddr) + PAD_HANDLE_ADDR;
	const uint64 cancelMask = *reinterpret_cast<const uint16*>(appBaseAddr + CANCEL_MASK_ADDR);
	const uint64 pressed = CrimsonReversedCalls::GetPadButtonsPressed_sub_14032CC90(padHandle, 0)
		| CrimsonMouseMenu::PressedMask();
	const bool backPressed = (pressed & cancelMask) != 0;
	if (s_quitBackLatched) {
		const uint64 held = CrimsonReversedCalls::GetPadButtonsHeld_sub_14032CC70(padHandle, 0)
			| CrimsonMouseMenu::HeldMask();
		if ((held & cancelMask) == 0 && !backPressed) {
			s_quitBackLatched = false;
		}
	}

	const uintptr_t session = reinterpret_cast<uintptr_t>(appBaseAddr) + SESSION_ADDR;
	bool opening = false;
	if (!s_quitOpen.load(std::memory_order_relaxed)) {
		if (title[TITLE_SUBSTATE] != 0) {
			return false;
		}
		if (!backPressed || s_quitBackLatched) {
			return false;
		}
		CrimsonReversedCalls::OpenYesNoPrompt_sub_1400500F0(session, QUIT_YES_X, QUIT_YES_Y, 0);
		PlaySe(4);
		s_quitOpen.store(true, std::memory_order_relaxed);
		s_quitBackLatched = true;
		opening = true;
	} else {
		if (s_quitClosing) {
			return true;
		}
		if (*reinterpret_cast<const uint8*>(session + SESSION_PROMPT_OPEN) == 0) {
			s_quitOpen.store(false, std::memory_order_relaxed);
			return false;
		}
	}

	// The original update re-shows the rows every frame, so hide them while we swallow it
	HideTitleRows(title);
	DrawQuitQuestion();
	title[TITLE_RESULT] = 0xFE;
	if (opening) {
		return true;
	}

	// Native prompt reads cancel from the same pad bit, keep the latched Back from dismissing it
	s_suppressQuitPromptBack = s_quitBackLatched;
	const int32 result = CrimsonReversedCalls::UpdateYesNoPrompt_sub_14004FED0(session);
	s_suppressQuitPromptBack = false;
	if (result == 1) {
		PlaySe(4);
		if (PostMessageW(appWindow, WM_CLOSE, 0, 0)) {
			s_quitClosing = true;
		} else {
			Log("Title screen: PostMessageW(WM_CLOSE) failed. %lu", GetLastError());
			s_quitOpen.store(false, std::memory_order_relaxed);
		}
	} else if (result != 0) {
		// Re-latch a dismissal press until release so a duplicate sample can't reopen the prompt
		if (result == -1) {
			s_quitBackLatched = true;
		}
		PlaySe(3);
		s_quitOpen.store(false, std::memory_order_relaxed);
		s_quitClosing = false;
	}
	return true;
}

}

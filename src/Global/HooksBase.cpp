// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "HooksBase.hpp"
#include <Unknwn.h>
#include "../Core/Input.hpp"
#include "../Core/Core_ImGui.hpp"
#include "../DMC3Input.hpp"
#include "../Global.hpp"
#include "../Vars.hpp"
#include "../CrimsonConfig.hpp"

#include "../Core/Macros.h"

#include "../Core/DebugSwitch.hpp"
#include "../CrimsonGUI.hpp"
#include "../CrimsonEfk.hpp"
#include "../CrimsonEfkPreload.hpp"
#include "../CrimsonHUD.hpp"
#include "../CrimsonMouseMenu.hpp"
#include "../CrimsonMouse.hpp"
#include "../CrimsonMouseCamera.hpp"
#include "../CrimsonResolution.hpp"
#include "../CrimsonVibration.hpp"
#include <dxgi1_3.h>
#include <timeapi.h>
#include <utility>
#pragma comment(lib, "winmm.lib")

void UpdateMousePositionMultiplier() {
    using namespace CoreImGui::DI8;

    if ((g_clientSize.x < 1) || (g_clientSize.y < 1) || (g_uiSize.x < 1) || (g_uiSize.y < 1)) {
        mousePositionMultiplier.x = 1;
        mousePositionMultiplier.y = 1;
    } else {
        mousePositionMultiplier.x = (g_uiSize.x / g_clientSize.x);
        mousePositionMultiplier.y = (g_uiSize.y / g_clientSize.y);
    }

    Log("%s %g %g", FUNC_NAME, mousePositionMultiplier.x, mousePositionMultiplier.y);
}

// namespace DI8 {

void CreateKeyboard() {
    LogFunction();

    if (!keyboard.Create()) {
        Log("keyboard.Create failed.");

        return;
    }
}

UpdateKeyboard_func_t UpdateKeyboard_func = 0;
UpdateGamepad_func_t UpdateGamepad_func   = 0;

#if debug

void WindowSize1() {
    LogFunction();

    SetWindowPos(appWindow, 0, 0, 0, 640, 360, 0);
}

void WindowSize2() {
    LogFunction();

    SetWindowPos(appWindow, 0, 0, 0, 1920, 1080, 0);
}

void WindowSize3() {
    LogFunction();

    SetWindowPos(appWindow, 0, 1920, 0, 1920, 1080, 0);
}

#endif

// @Update

void UpdateKeyboard() {
    keyboard.Update();

    // Only update ImGui keyboard state from DirectInput if ImGui doesn't want keyboard capture
    // When WantCaptureKeyboard is true, ImGui_ImplWin32_WndProcHandler handles input via Windows messages
    if (!ImGui::GetIO().WantCaptureKeyboard) {
        CoreImGui::DI8::UpdateKeyboard(&keyboard.state);
    }

    auto& state = keyboard.state;

    UpdateBindCapture(state.keys);

    // Block game input when ImGui wants keyboard input
    if (ImGui::GetIO().WantCaptureKeyboard) {
        return;
    }


    for_all(index, keyBindings.size()) {
        auto& keyBinding = keyBindings[index];

        keyBinding.UpdateKeyData(state.keys);
        keyBinding.Check(state.keys);
    }


    // @Move

    [&]() {
        auto func = UpdateKeyboard_func;
        if (!func) {
            return;
        }

        func(&keyboard.state);
    }();

#if debug

    static KeyData keyData[] = {
        {{
             ::DI8::KEY::LEFT_CONTROL,
             ::DI8::KEY::ONE,
         },
            2, false, false, WindowSize1},
        {{
             ::DI8::KEY::LEFT_CONTROL,
             ::DI8::KEY::TWO,
         },
            2, false, false, WindowSize2},
        {{
             ::DI8::KEY::LEFT_CONTROL,
             ::DI8::KEY::THREE,
         },
            2, false, false, WindowSize3},
    };

    for_all(index, countof(keyData)) {
        keyData[index].Check(keyboard.state.keys);
    }

#endif
}

void CreateMouse() {
    LogFunction();

    if (!mouse.Create()) {
        Log("mouse.Create failed.");

        return;
    }
}

void UpdateMouse() {
    mouse.Update();

    SyncRuntimeInputProfile();

    CrimsonMouse::Update();

    CrimsonMouseCamera::Update();

    CrimsonMouseMenu::Update();

    CoreImGui::DI8::UpdateMouse(appWindow, &mouse.state);

    // ImGui gets no clicks while the mouse drives gameplay, a held click there holds WantCaptureKeyboard and eats WASD
    if (CrimsonMouse::GameplayAllowed()) {
        auto& io = ImGui::GetIO();

        for_all(index, countof(io.MouseDown)) {
            io.MouseDown[index] = false;
        }
    }
}

BOOL CreateGamepad_EnumFunction(LPCDIDEVICEINSTANCEA deviceInstanceAddr, LPVOID pvRef) {
    DebugLogFunction();

    if (!deviceInstanceAddr) {
        Log("!deviceInstanceAddr");

        return DIENUM_CONTINUE;
    }

    auto& deviceInstance = *deviceInstanceAddr;


    // Log    ("dwSize          %X", deviceInstance.dwSize                  );
    // LogGUID("guidInstance    "  , deviceInstance.guidInstance            );
    // LogGUID("guidProduct     "  , deviceInstance.guidProduct             );
    // Log    ("dwDevType       %X", deviceInstance.dwDevType               );
    // Log    ("dwDevType[0]    %X", (deviceInstance.dwDevType & 0xFF));
    // Log    ("dwDevType[1]    %X", ((deviceInstance.dwDevType >> 8) & 0xFF));


    // Log    ("tszInstanceName %s", deviceInstance.tszInstanceName         );
    // Log    ("tszProductName  %s", deviceInstance.tszProductName          );
    // LogGUID("guidFFDriver    "  , deviceInstance.guidFFDriver            );
    // Log    ("wUsagePage      %X", deviceInstance.wUsagePage              );
    // Log    ("wUsage          %X", deviceInstance.wUsage                  );

    // Log<false>("");


    CopyMemory(&gamepad.deviceInstance, &deviceInstance, sizeof(gamepad.deviceInstance));

    gamepad.match = true;

    return DIENUM_STOP;
}

void CreateGamepad() {
    LogFunction();

    gamepad.enumFunc = CreateGamepad_EnumFunction;

    if (!gamepad.Create()) {
        Log("gamepad.Create failed.");

        return;
    }
}

void UpdateGamepad() {
    if ((GetForegroundWindow() != appWindow) && !activeConfig.forceWindowFocus) {
        return;
    }

    gamepad.Update();

    auto& state = gamepad.state;

    [&]() {
        auto func = UpdateGamepad_func;
        if (!func) {
            return;
        }

        func(&gamepad.state);
    }();
}

//};

namespace XI {
void UpdateGamepad() {
    // @Merge
    if ((GetForegroundWindow() != appWindow) && !activeConfig.forceWindowFocus) {
        return;
    }

    if (!g_show) {
        return;
    }

    new_XInputGetState(0, &state);


    ::CoreImGui::XI::UpdateGamepad(&state);
}
}; // namespace XI

#pragma region Windows

static double g_targetFrameTime = 0.0; // seconds (0 = uncapped)
static LARGE_INTEGER g_qpcFreq = {};
static LARGE_INTEGER g_lastPresentTime = {};
static bool g_fpsLimiterInitialized = false;
static bool g_timerPeriodActive = false;
static HANDLE g_limiterTimer = nullptr;
static bool g_limiterTimerHighRes = false;

// Only the last stretch of a frame is spun, the rest is a timer wait so the core isn't pinned
// (matters under Wine/Proton where a hot spin thread gets throttled over time).
static constexpr double kLimiterSpinMargin = 0.001;

static void FPSLimiter_EnsureTimer() {
	if (g_limiterTimer)
		return;

	g_limiterTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	g_limiterTimerHighRes = (g_limiterTimer != nullptr);

	if (!g_limiterTimer)
		g_limiterTimer = CreateWaitableTimerW(nullptr, TRUE, nullptr);
}

void FPSLimiter_Init(double fps) {
	if (fps <= 0.0) {
		g_targetFrameTime = 0.0;
		g_fpsLimiterInitialized = false;
		if (g_timerPeriodActive) {
			timeEndPeriod(1);
			g_timerPeriodActive = false;
		}
		return;
	}

	QueryPerformanceFrequency(&g_qpcFreq);
	QueryPerformanceCounter(&g_lastPresentTime);

	g_targetFrameTime = 1.0 / fps;
	g_fpsLimiterInitialized = true;

	FPSLimiter_EnsureTimer();

	// Init runs on every cap change, so the period is only requested once.
	if (!g_timerPeriodActive) {
		timeBeginPeriod(1);
		g_timerPeriodActive = true;
	}
}


void FPSLimiter_Apply() {
	if (!g_fpsLimiterInitialized || g_targetFrameTime <= 0.0)
		return;

	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);

	double elapsed = double(now.QuadPart - g_lastPresentTime.QuadPart) / double(g_qpcFreq.QuadPart);

	// Clamp elapsed: if we've been away (alt-tab, pause, etc.), reset the baseline
	// instead of letting a huge elapsed time burst through uncapped frames.
	if (elapsed > g_targetFrameTime * 2.0) {
		g_lastPresentTime = now;
		g_lastPresentTime.QuadPart -= (LONGLONG)(g_targetFrameTime * g_qpcFreq.QuadPart);
		return;
	}

	double remaining = g_targetFrameTime - elapsed;

	if (remaining > 0.0) {
		// Wait on the timer until just before the deadline, then spin the rest for accuracy.
		const double sleepTime = remaining - kLimiterSpinMargin;
		if (sleepTime > 0.0) {
			bool waited = false;

			if (g_limiterTimer) {
				LARGE_INTEGER due;
				due.QuadPart = -(LONGLONG)(sleepTime * 10000000.0);

				if (SetWaitableTimer(g_limiterTimer, &due, 0, nullptr, nullptr, FALSE)) {
					WaitForSingleObject(g_limiterTimer, INFINITE);
					waited = true;
				}
			}

			// Without a high resolution timer the wait can overshoot, so only sleep whole ms and leave extra margin.
			if (!waited && sleepTime > 0.002)
				Sleep((DWORD)((sleepTime - 0.001) * 1000.0));
		}

		do {
			_mm_pause();
			QueryPerformanceCounter(&now);
			elapsed = double(now.QuadPart - g_lastPresentTime.QuadPart) / double(g_qpcFreq.QuadPart);
		} while (elapsed < g_targetFrameTime);
	}

	g_lastPresentTime = now;
}



namespace Base::Windows {
::Windows::WindowProc_t WindowProc             = 0;
::Windows::RegisterClassExW_t RegisterClassExW = 0;
::Windows::CreateWindowExW_t CreateWindowExW   = 0;
::Windows::CreateFileA_t CreateFileA           = 0;
::Windows::CreateFileW_t CreateFileW           = 0;
}; // namespace Base::Windows

CrimsonWindow g_window;

// Low-latency flip model optimization globals
HANDLE g_frameLatencyWaitableObject = nullptr;
bool g_flipModelLatencyOptimized = false;

// Perf probe, reported from SwapChainWrapper::Present
volatile long long g_perfSubmitTicks = 0;
volatile long g_perfSubmitCount = 0;
volatile long long g_perfUploadTicks = 0;
volatile long g_perfDrawCount = 0;
volatile long long g_perfDiscardTicks = 0;
volatile long long g_perfPeakBytes = 0;
volatile long long g_perfVerts = 0;
volatile long long g_perfRingUnits = 0;

// Mirrors g_window.active for compat with external code.
bool g_appInactive = false;

static void ReleaseStuckKeys() {
    INPUT inputs[256] = {};
    int   numInputs   = 0;

    for (SHORT vKey = VK_CANCEL; vKey <= 255; ++vKey) {
        if (std::exchange(g_window.lastKeyState[vKey], FALSE) != FALSE) {
            if ((GetAsyncKeyState(vKey) & 0x8000) != 0x0) {
                const UINT   scanCode = MapVirtualKey(vKey, MAPVK_VK_TO_VSC);
                const DWORD  flags    = ((scanCode & 0xE100) != 0 ? KEYEVENTF_EXTENDEDKEY : 0)
                                      | KEYEVENTF_SCANCODE
                                      | KEYEVENTF_KEYUP;

                inputs[numInputs++] = INPUT{
                    .type = INPUT_KEYBOARD,
                    .ki   = KEYBDINPUT{
                        .wVk         = (WORD)vKey,
                        .wScan       = (WORD)scanCode,
                        .dwFlags     = flags,
                        .time        = 0,
                        .dwExtraInfo = 0}};
            }
        }
        if (vKey == VK_CANCEL)
            vKey = VK_BACK - 1;
    }

    if (numInputs > 0)
        SendInput(numInputs, inputs, sizeof(INPUT));
}


static void ActivateWindow(HWND hWnd, bool active) {
    if (g_window.active == active)
        return;

    g_window.active = active;
    g_appInactive   = !active;   // mirror for compat
    CrimsonVibration::OnFocusChanged(active);

    if (active) {
        // Reset FPS limiter baseline so we don't burst frames after focus regain.
        g_lastPresentTime.QuadPart = 0;

        // Release any keys that were held when focus was lost (Alt, Tab, etc.).
        ReleaseStuckKeys();
    } else {
        // Snapshot currently held keys so we can release them on regain.
        for (SHORT vKey = VK_CANCEL; vKey <= 255; ++vKey) {
            if ((GetAsyncKeyState(vKey) & 0x8000) != 0x0)
                g_window.lastKeyState[vKey] = TRUE;
            if (vKey == VK_CANCEL)
                vKey = VK_BACK - 1;
        }

        // Unconfine cursor so the user can interact with other windows.
        ClipCursor(nullptr);
        CrimsonMouseCamera::OnFocusLost();
    }
}

// Forward declaration for ImGui Win32 backend handler
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static bool IsMouseButtonMessage(UINT message) {
    switch (message) {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
    case WM_MBUTTONUP:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONDBLCLK:
    case WM_XBUTTONUP:
        return true;
    default:
        return false;
    }
}

namespace Hook::Windows {
LRESULT WindowProc(HWND windowHandle, UINT message, WPARAM wParameter, LPARAM lParameter) {
    if (message == WM_DESTROY || (message == WM_ENDSESSION && wParameter)) {
        CrimsonVibration::Shutdown();
        CrimsonMouseCamera::OnFocusLost();
    }

    // Let ImGui's Win32 backend handle the message first - this is CRITICAL for proper text input
    // This handles WM_CHAR, WM_KEYDOWN, WM_KEYUP, WM_MOUSEMOVE, etc. internally
    // The wheel goes to ImGui while one of its mouse windows is up, or whenever the menu mouse
    // layer is off and it keeps its old behavior. Otherwise the game's menus use it.
    // Clicks stay out of ImGui during gameplay, a held click there sets WantCaptureKeyboard
    // and the DI8 hook below would eat WASD.
    if ((!(CrimsonMouse::GameplayAllowed() && IsMouseButtonMessage(message))) &&
        (message != WM_MOUSEWHEEL || CrimsonMouseMenu::ImGuiGetsWheel()) &&
        ImGui_ImplWin32_WndProcHandler(windowHandle, message, wParameter, lParameter)) {
        // ImGui handled the message and consumed it - don't pass it to the game
        return true;
    }

    // Alt+Enter switches between Borderless Fullscreen and Windowed unless the game started in Exclusive Fullscreen
    if (CrimsonResolution::UsesFlipModel()) {
        // Handle Alt+Enter 
        if (message == WM_SYSKEYDOWN && wParameter == VK_RETURN && (lParameter & (1 << 29))) {
            if (GetForegroundWindow() == windowHandle && !g_window.borderless.altPressed) {
                // Key pressed down for the first time
                g_window.borderless.altPressed = true;
                Log("Alt+Enter pressed via WindowProc - triggering fullscreen toggle");
                CrimsonResolution::ToggleBorderless();
                return 0; // Consume the keydown message completely
            }
        } else if (message == WM_SYSKEYUP && wParameter == VK_RETURN && (lParameter & (1 << 29))) {
            if (g_window.borderless.altPressed) {
                g_window.borderless.altPressed = false;

            }
            // Don't return 0 here - let the keyup message pass through to the base handler
        }
    }

    // Handle focus messages before the game sees them
    switch (message) {
    case WM_ACTIVATEAPP: {
        ActivateWindow(windowHandle, wParameter != FALSE);
        break;
    }
    case WM_ACTIVATE: {
        // WA_ACTIVE/WA_CLICKACTIVE = we're gaining focus.
        // WA_INACTIVE = we're losing it. Handled alongside ACTIVATEAPP.
        bool becomingActive = LOWORD(wParameter) != WA_INACTIVE;
        if (becomingActive != g_window.active)
            ActivateWindow(windowHandle, becomingActive);
        break;
    }
    case WM_NCACTIVATE: {
        // Non-client activation, window frame is being clicked.
        ActivateWindow(windowHandle, wParameter != FALSE);
        break;
    }
    case WM_SETFOCUS: {
        ActivateWindow(windowHandle, true);
        break;
    }
    case WM_KILLFOCUS: {
        ActivateWindow(windowHandle, false);
        break;
    }
    case WM_MOUSEACTIVATE: {
        // User clicked the window while it was in the background.
        // Activate and eat the message so the game doesn't get a
        // stray mouse click on regain.
        if (!g_window.active) {
            ActivateWindow(windowHandle, true);
            return MA_ACTIVATE;
        }
        break;
    }
    }

    auto result = ::Base::Windows::WindowProc(windowHandle, message, wParameter, lParameter);

    auto error = GetLastError();


    static bool run = false;
    if (!run) {
        run = true;

        Log(
#ifdef _WIN64
            "%s "
            "%llX "
            "%X "
            "%llX "
            "%llX",
#else
            "%s "
            "%X "
            "%X "
            "%X "
            "%X",
#endif
            FUNC_NAME, windowHandle, message, wParameter, lParameter);
    }


    switch (message) {
    case WM_SIZE: {
        if (!appWindow) {
            break;
        }

        auto width  = static_cast<uint16>(lParameter);
        auto height = static_cast<uint16>(lParameter >> 16);

        Log("WM_SIZE %u %u", width, height);

        UpdateGlobalWindowSize();
        UpdateGlobalClientSize();
        UpdateMousePositionMultiplier();

        break;
    }
    case WM_STYLECHANGED: {
        if (!appWindow) {
            break;
        }

        auto style = GetWindowLongA(appWindow, GWL_STYLE);

        Log("WM_STYLECHANGED %X", style);

        UpdateGlobalWindowSize();
        UpdateGlobalClientSize();
        UpdateMousePositionMultiplier();

        break;
    }
    case WM_SETCURSOR: {
        CoreImGui::UpdateMouseCursor(windowHandle);

        break;
    }
    }


    SetLastError(error);

    return result;
}

ATOM RegisterClassExW(const WNDCLASSEXW* windowClassAddr) {
    Log(
#ifdef _WIN64
        "%s "
        "%llX",
#else
        "%s "
        "%X",
#endif
        FUNC_NAME, windowClassAddr);


    if (!windowClassAddr) {
        goto Return;
    }


    {
        auto& windowClass = *const_cast<WNDCLASSEXW*>(windowClassAddr);

        static bool run = false;
        if (!run) {
            run = true;

            ImGui::CreateContext();

            auto& io = ImGui::GetIO();

            io.IniFilename = 0;


            io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

            io.BackendFlags |= ImGuiBackendFlags_HasGamepad;


            CoreImGui::DI8::Init();

            GUI_Init();


            ::Base::Windows::WindowProc = windowClass.lpfnWndProc;

            windowClass.lpfnWndProc = ::Hook::Windows::WindowProc;

            // Display mode, monitor and resolution go into the game's config before it creates its window.
            CrimsonResolution::InitStartup();
        }
    }


Return:;
    { return ::Base::Windows::RegisterClassExW(windowClassAddr); }
}

HWND CreateWindowExW(DWORD dwExStyle, LPCWSTR lpClassName, LPCWSTR lpWindowName, DWORD dwStyle, int X, int Y, int nWidth, int nHeight,
    HWND hWndParent, HMENU hMenu, HINSTANCE hInstance, LPVOID lpParam) {
    X = activeConfig.windowPosX;
    Y = activeConfig.windowPosY;


    Log(
#ifdef _WIN64
        "%s "
        "%X "
        "%llX "
        "%llX "
        "%X "
        "%d "
        "%d "
        "%d "
        "%d "
        "%llX "
        "%llX "
        "%llX "
        "%llX",
#else
        "%s "
        "%X "
        "%X "
        "%X "
        "%X "
        "%d "
        "%d "
        "%d "
        "%d "
        "%X "
        "%X "
        "%X "
        "%X",
#endif
        FUNC_NAME, dwExStyle, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam);

    ToggleCursor(); // CreateWindowExW

    return ::Base::Windows::CreateWindowExW(
        dwExStyle, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam);
}

CreateFileA_func_t CreateFileA_func = 0;

HANDLE CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes,
    DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
    [&]() {
        auto func = CreateFileA_func;
        if (!func) {
            return;
        }

        func(lpFileName);
    }();


    return ::Base::Windows::CreateFileA(
        lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}

HANDLE CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes,
    DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
    return ::Base::Windows::CreateFileW(
        lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}

}; // namespace Hook::Windows

#pragma endregion

void UpdateShow() {
    g_show = (
        // activeConfig.welcome ||
        g_showMain || g_showShop);

    if (g_lastShow != g_show) {
        g_lastShow = g_show;

        ToggleCursor(); // g_show
    }
}

void Timestep() {
    static uint64 frequency   = 0;
    static uint64 mainCounter = 0;
    static bool run           = false;

    uint64 currentCounter = 0;

    if (!run) {
        run = true;

        QueryPerformanceFrequency(reinterpret_cast<LARGE_INTEGER*>(&frequency));
        QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*>(&mainCounter));
    }

    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*>(&currentCounter));

    float dt = (static_cast<float>(currentCounter - mainCounter) / static_cast<float>(frequency));
    if (ImGui::GetCurrentContext()) ImGui::GetIO().DeltaTime = dt;
    CrimsonClock::Tick();

    mainCounter = currentCounter;
}

#pragma region DXGI

// Legacy Present callback — called at end of SwapChainWrapper::Present.
Present_func_t Present_func = nullptr;

#pragma endregion


#pragma region D3D11
namespace Base::D3D11 {

::D3D11::D3D11CreateDeviceAndSwapChain_t D3D11CreateDeviceAndSwapChain = 0;

};


namespace Hook::D3D11 {

D3D11CreateDeviceAndSwapChain_func_t D3D11CreateDeviceAndSwapChain_func = 0;

HRESULT D3D11CreateDeviceAndSwapChain(IDXGIAdapter* pAdapter, D3D_DRIVER_TYPE DriverType, HMODULE Software, UINT Flags,
    const D3D_FEATURE_LEVEL* pFeatureLevels, UINT FeatureLevels, UINT SDKVersion, const DXGI_SWAP_CHAIN_DESC* pSwapChainDesc,
    IDXGISwapChain** ppSwapChain, ID3D11Device** ppDevice, D3D_FEATURE_LEVEL* pFeatureLevel, ID3D11DeviceContext** ppImmediateContext) {
    Log(
#ifdef _WIN64
        "%s "
        "%llX "
        "%X "
        "%llX "
        "%X "
        "%llX "
        "%X "
        "%X "
        "%llX "
        "%llX "
        "%llX "
        "%llX "
        "%llX",
#else
        "%s "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X "
        "%X",
#endif
        FUNC_NAME, pAdapter, DriverType, Software, Flags, pFeatureLevels, FeatureLevels, SDKVersion, pSwapChainDesc, ppSwapChain, ppDevice,
        pFeatureLevel, ppImmediateContext);

	// Create a modifiable copy of the swap chain description
	DXGI_SWAP_CHAIN_DESC modifiedSwapChainDesc = *pSwapChainDesc;
	bool flipModelEnabled = false;

	// Applies the selected GPU, D3D11 only takes an adapter together with D3D_DRIVER_TYPE_UNKNOWN.
	IDXGIAdapter* adapter = pAdapter;
	D3D_DRIVER_TYPE driverType = DriverType;
	IDXGIAdapter1* gpuAdapter = nullptr;

	auto& gpuSetting = activeCrimsonConfig.System.gpu;

	if (!gpuSetting.empty()) {
		gpuAdapter = CrimsonResolution::FindGpu(gpuSetting);

		if (gpuAdapter) {
			adapter    = gpuAdapter;
			driverType = D3D_DRIVER_TYPE_UNKNOWN;
			Log("%s using GPU \"%s\"", FUNC_NAME, gpuSetting.c_str());
		} else {
			Log("%s GPU \"%s\" not found, using the game's adapter", FUNC_NAME, gpuSetting.c_str());
		}
	}

	// The window exists now: put it on the selected monitor before the swap chain (and exclusive fullscreen) picks its output.
	CrimsonResolution::PlaceWindowAtStartup(pSwapChainDesc->OutputWindow);

	if (CrimsonResolution::UsesFlipModel() && 
		modifiedSwapChainDesc.SampleDesc.Count == 1 && modifiedSwapChainDesc.SampleDesc.Quality == 0) {
		flipModelEnabled = true;
		SetProcessDPIAware();
		Log("SetProcessDPIAware() called for consistent DPI scaling");
	} else if (!CrimsonResolution::UsesFlipModel()) {
		Log("Exclusive Fullscreen selected - using original swap chain settings");
	} else {
		Log("Cannot enable flip model - MSAA detected (Count: %u, Quality: %u)", 
			modifiedSwapChainDesc.SampleDesc.Count, modifiedSwapChainDesc.SampleDesc.Quality);
	}

	HRESULT result = S_OK;
	bool fallbackUsed = false;

	// Use DXGI 1.2 SwapChain upgrade strictly for Flip Model scaling support.
	if (flipModelEnabled && ppSwapChain) {
		Log("Flip Model requested: Executing DXGI 1.2 CreateSwapChainForHwnd upgrade...");

		ID3D11Device* localDevice = nullptr;
		ID3D11DeviceContext* localContext = nullptr;

		// 1. Create Device ONLY (pass nullptr for SwapChain details)
		result = ::Base::D3D11::D3D11CreateDeviceAndSwapChain(adapter, driverType, Software, Flags, pFeatureLevels, FeatureLevels,
			SDKVersion, nullptr, nullptr, &localDevice, pFeatureLevel, &localContext);

		if (FAILED(result) && gpuAdapter) {
			Log("%s create on the selected GPU failed: %X, retrying on the game's adapter", FUNC_NAME, result);
			result = ::Base::D3D11::D3D11CreateDeviceAndSwapChain(pAdapter, DriverType, Software, Flags, pFeatureLevels, FeatureLevels,
				SDKVersion, nullptr, nullptr, &localDevice, pFeatureLevel, &localContext);
		}

		HRESULT flipResult = result;
		bool flipCreated   = false;

		if (SUCCEEDED(flipResult) && localDevice && localContext) {
			// 2. Extract factories and build DXGI 1.2 chain
			IDXGIDevice* dxgiDevice = nullptr;
			HRESULT hr = localDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice);

			IDXGIAdapter* dxgiAdapter = nullptr;
			if (SUCCEEDED(hr) && dxgiDevice) {
				hr = dxgiDevice->GetAdapter(&dxgiAdapter);
			} else if (SUCCEEDED(hr)) {
				hr = E_FAIL;
			}

			IDXGIFactory2* factory2 = nullptr;
			if (SUCCEEDED(hr) && dxgiAdapter) {
				hr = dxgiAdapter->GetParent(__uuidof(IDXGIFactory2), (void**)&factory2);
			} else if (SUCCEEDED(hr)) {
				hr = E_FAIL;
			}

			if (SUCCEEDED(hr) && factory2) {
				DXGI_SWAP_CHAIN_DESC1 desc1 = {};
				desc1.Width = modifiedSwapChainDesc.BufferDesc.Width;
				desc1.Height = modifiedSwapChainDesc.BufferDesc.Height;
				desc1.Format = modifiedSwapChainDesc.BufferDesc.Format;
				desc1.SampleDesc = modifiedSwapChainDesc.SampleDesc;
				desc1.BufferUsage = modifiedSwapChainDesc.BufferUsage;
				desc1.BufferCount = kFlipModelFrameLatency + 1; // flip model needs BufferCount > MaximumFrameLatency
				desc1.Scaling = DXGI_SCALING_STRETCH; // Enables decoupled window/render resolution
				desc1.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
				desc1.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
				desc1.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING | DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;

				DXGI_SWAP_CHAIN_FULLSCREEN_DESC fsDesc = {};
				fsDesc.Windowed = TRUE;

				IDXGISwapChain1* swapChain1 = nullptr;
				hr = factory2->CreateSwapChainForHwnd(
					localDevice, pSwapChainDesc->OutputWindow,
					&desc1, &fsDesc, nullptr, &swapChain1);

				if (SUCCEEDED(hr) && swapChain1) {
					*ppSwapChain = swapChain1;
					flipCreated = true;
					Log("Successfully created DXGI 1.2 SwapChain with STRETCH scaling.");
				} else {
					if (SUCCEEDED(hr)) {
						hr = E_FAIL;
					}
					if (swapChain1) {
						swapChain1->Release();
					}
					Log("Failed to create DXGI 1.2 SwapChain: %X", hr);
				}
			} else if (SUCCEEDED(hr)) {
				hr = E_FAIL;
			}

			if (factory2) {
				factory2->Release();
			}
			if (dxgiAdapter) {
				dxgiAdapter->Release();
			}
			if (dxgiDevice) {
				dxgiDevice->Release();
			}

			if (!flipCreated) {
				flipResult = FAILED(hr) ? hr : E_FAIL;
			}
		} else if (SUCCEEDED(flipResult)) {
			flipResult = E_FAIL;
		}

		if (flipCreated) {
			if (ppDevice) {
				*ppDevice = localDevice;
			} else {
				localDevice->Release();
			}
			if (ppImmediateContext) {
				*ppImmediateContext = localContext;
			} else {
				localContext->Release();
			}
		} else {
			Log("%s flip model creation failed: %X, falling back to the game's swap chain", FUNC_NAME, flipResult);
			fallbackUsed = true;

			if (localDevice) {
				localDevice->Release();
			}
			if (localContext) {
				localContext->Release();
			}

			Log("Enabling Standard D3D11 SwapChain presentation");
			result = ::Base::D3D11::D3D11CreateDeviceAndSwapChain(adapter, driverType, Software, Flags, pFeatureLevels, FeatureLevels,
				SDKVersion, pSwapChainDesc, ppSwapChain, ppDevice, pFeatureLevel, ppImmediateContext);

			if (FAILED(result) && gpuAdapter) {
				Log("%s create on the selected GPU failed: %X, retrying on the game's adapter", FUNC_NAME, result);
				result = ::Base::D3D11::D3D11CreateDeviceAndSwapChain(pAdapter, DriverType, Software, Flags, pFeatureLevels, FeatureLevels,
					SDKVersion, pSwapChainDesc, ppSwapChain, ppDevice, pFeatureLevel, ppImmediateContext);
			}

			if (SUCCEEDED(result)) {
				flipModelEnabled = false;
			}
		}

	} else {
		Log("Enabling Standard D3D11 SwapChain presentation");
		result = ::Base::D3D11::D3D11CreateDeviceAndSwapChain(adapter, driverType, Software, Flags, pFeatureLevels, FeatureLevels,
			SDKVersion, pSwapChainDesc, ppSwapChain, ppDevice, pFeatureLevel, ppImmediateContext);

		if (FAILED(result) && gpuAdapter) {
			Log("%s create on the selected GPU failed: %X, retrying on the game's adapter", FUNC_NAME, result);
			result = ::Base::D3D11::D3D11CreateDeviceAndSwapChain(pAdapter, DriverType, Software, Flags, pFeatureLevels, FeatureLevels,
				SDKVersion, pSwapChainDesc, ppSwapChain, ppDevice, pFeatureLevel, ppImmediateContext);
		}
	}

	if (gpuAdapter) {
		gpuAdapter->Release();
		gpuAdapter = nullptr;
	}

	auto error = GetLastError();

	if (FAILED(result)) {
		Log("%s %s failed: %X", FUNC_NAME, fallbackUsed ? "legacy fallback swap chain creation" : "swap chain creation", result);
		return result;
	}

	if (!ppSwapChain || !*ppSwapChain || !ppDevice || !*ppDevice || !ppImmediateContext || !*ppImmediateContext) {
		Log("%s swap chain creation returned missing outputs", FUNC_NAME);
		return E_FAIL;
	}

	::D3D11::device        = *ppDevice;
	::D3D11::deviceContext = *ppImmediateContext;
	::DXGI::swapChain      = *ppSwapChain;

	appWindow = pSwapChainDesc->OutputWindow;
	g_window.hWnd = appWindow;

	UpdateGlobalWindowSize();
	UpdateGlobalClientSize();
	// The overlay is laid out in the unscaled size, not the internal resolution:
	CrimsonResolution::UpdateUiSize(modifiedSwapChainDesc.BufferDesc.Width, modifiedSwapChainDesc.BufferDesc.Height);

	UpdateMousePositionMultiplier();

	DXGI_SWAP_CHAIN_DESC swapDesc{};
	::DXGI::swapChain->GetDesc(&swapDesc);

	if (fallbackUsed) {
		CrimsonResolution::SyncFallbackSwapChain(swapDesc.Windowed != FALSE);
	}

	if (!ImGui_ImplWin32_Init(swapDesc.OutputWindow)) {
		Log("%s Failed to initialize ImGui on D3D11 -> ImGui_ImplWin32_Init.", FUNC_NAME);
		return result;
	}

	// ImGui DX11 init is deferred to first Present() — see SwapChainWrapper.

    // Render target, Effekseer, HUD, debug draw, and ImGui DX11 are
    // all deferred to the first Present() inside SwapChainWrapper.
    // No point doing it here when the device context might not be ready.

    [&]() {
        auto func = D3D11CreateDeviceAndSwapChain_func;
        if (!func) {
            return;
        }

        func();
    }();


    // Give the game our wrapper instead of the real swap chain.
    // No VTABLE patching — Present interception lives inside the wrapper.
    [&]() {
        // Success codes other than S_OK are still a usable swap chain, for example DXGI statuses while entering fullscreen on another monitor.
        if (FAILED(result) || !ppSwapChain || !*ppSwapChain) {
            Log("SwapChainWrapper skipped, result %X", result);
            return;
        }

        if (result != S_OK) {
            Log("D3D11CreateDeviceAndSwapChain returned status %X", result);
        }

        auto* wrapper = new SwapChainWrapper(*ppSwapChain, *ppDevice, *ppImmediateContext, appWindow);
        if (wrapper) {
            *ppSwapChain = wrapper;
            ::DXGI::swapChain = wrapper;
            Log("SwapChainWrapper created — game will use wrapped Present");
        }
    }();

    // Keep DXGI from messing with our window on alt-tab.
    if (::DXGI::swapChain) {
        IDXGIFactory* factory = nullptr;
        if (SUCCEEDED(::DXGI::swapChain->GetParent(IID_PPV_ARGS(&factory)))) {
            factory->MakeWindowAssociation(appWindow,
                DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
            factory->Release();
            Log("Disabled DXGI Alt+Enter & Window Change handling");
        }
    }

    if (flipModelEnabled) {
        // Low-latency flip model goodies.
        IDXGISwapChain2* swapChain2 = nullptr;
        HRESULT hr = ::DXGI::swapChain->QueryInterface(__uuidof(IDXGISwapChain2), (void**)&swapChain2);
        if (SUCCEEDED(hr) && swapChain2) {
            hr = swapChain2->SetMaximumFrameLatency(kFlipModelFrameLatency);
            if (SUCCEEDED(hr)) {
                Log("Set swap chain maximum frame latency to %u so submission overlaps the GPU", kFlipModelFrameLatency);

                HANDLE waitableObject = swapChain2->GetFrameLatencyWaitableObject();
                if (waitableObject != nullptr) {
                    g_frameLatencyWaitableObject = waitableObject;
                    g_flipModelLatencyOptimized = true;
                    Log("Frame latency waitable object obtained and stored for ultra-low latency rendering");
                } else {
                    Log("Warning: Failed to obtain frame latency waitable object");
                }
            } else {
                Log("Warning: Failed to set swap chain maximum frame latency (HRESULT: 0x%X)", hr);
            }
            swapChain2->Release();
        } else {
            Log("DXGI 1.2+ not available - using basic latency optimization");
        }

        // Set device-level maximum frame latency for additional latency reduction.
        IDXGIDevice1* dxgiDevice = nullptr;
        if (SUCCEEDED((*ppDevice)->QueryInterface(IID_PPV_ARGS(&dxgiDevice)))) {
            hr = dxgiDevice->SetMaximumFrameLatency(kFlipModelFrameLatency);
            if (SUCCEEDED(hr)) {
                Log("Set device maximum frame latency to 1");
            } else {
                Log("Warning: Failed to set device maximum frame latency (HRESULT: 0x%X)", hr);
            }
            dxgiDevice->Release();
        }
    }


    CreateKeyboard();
    CreateMouse();
    CreateGamepad();

    FPSLimiter_Init(500.0);


    SetLastError(error);

    return result;
}

}; // namespace Hook::D3D11

#pragma endregion


#pragma region DI8
namespace Base::DI8 {

::DI8::GetDeviceStateA_t GetDeviceStateA = 0;

};

namespace Hook::DI8 {

HRESULT GetDeviceStateA(IDirectInputDevice8A* pDevice, DWORD BufferSize, LPVOID Buffer) {
    HRESULT result = ::Base::DI8::GetDeviceStateA ? ::Base::DI8::GetDeviceStateA(pDevice, BufferSize, Buffer) : S_OK;
    
    // Only intercept Alt+Enter if flip model presentation is enabled
    if (BufferSize == 256 && Buffer && result == S_OK && CrimsonResolution::UsesFlipModel()) {
        BYTE* keys = static_cast<BYTE*>(Buffer);
        
        // DirectInput scan codes 
        #define DIK_LMENU 0x38   // Left Alt
        #define DIK_RMENU 0xB8   // Right Alt 
        #define DIK_RETURN 0x1C  // Enter
        
        // Check for Alt+Enter combination and clear the keys to prevent game from seeing them
        // Note: We don't trigger the toggle here anymore - Windows message handler does that
        bool leftAltPressed = (keys[DIK_LMENU] & 0x80) != 0;
        bool rightAltPressed = (keys[DIK_RMENU] & 0x80) != 0;
        bool enterPressed = (keys[DIK_RETURN] & 0x80) != 0;
        bool altEnterCurrentlyPressed = (leftAltPressed || rightAltPressed) && enterPressed;
        
        // Clear the Alt and Enter keys to prevent the game from seeing them if they were pressed
        if (altEnterCurrentlyPressed) {
            keys[DIK_LMENU] = 0;
            keys[DIK_RMENU] = 0; 
            keys[DIK_RETURN] = 0;
        }
    }

    // Blocks DI8 Keyboard Input while GUI is Open or ImGui wants keyboard input
    if (g_show || ImGui::GetIO().WantCaptureKeyboard || GetForegroundWindow() != appWindow) {
        SetMemory(Buffer, 0, BufferSize);
        return S_OK;
    }

    return result;
}

}; // namespace Hook::DI8
#pragma endregion


#pragma region XI
namespace Base::XI {

::XI::XInputGetState_t XInputGetState = 0;

};


namespace Hook::XI {

namespace {

DWORD ApplyXInputSuppression(DWORD dwUserIndex, XINPUT_STATE* pState) {
	static bool s_wasShown[4] = {};
	static WORD s_heldButtons[4] = {};
	static bool s_heldTriggers[4][2] = {};
	static ULONGLONG s_thumbSince[4] = {};
	static bool s_thumbSwallow[4] = {};
	static WORD s_thumbPassed[4] = {};
	const bool tracked = dwUserIndex < 4;

	// Blocks XInput Gamepad Input while GUI is Open
	if (g_show) {
		SetMemory(pState, 0, sizeof(XINPUT_STATE));
		if (tracked) {
			s_wasShown[dwUserIndex] = true;
		}
		return 0;
	}

	if (tracked) {
		XINPUT_GAMEPAD& pad = pState->Gamepad;

		// Buttons held when the overlay closes stay hidden from the game until released, so the B that closed it doesn't Style.
		if (s_wasShown[dwUserIndex]) {
			s_heldButtons[dwUserIndex] = pad.wButtons;
			s_heldTriggers[dwUserIndex][0] = pad.bLeftTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
			s_heldTriggers[dwUserIndex][1] = pad.bRightTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
			s_wasShown[dwUserIndex] = false;
		} else {
			s_heldButtons[dwUserIndex] &= pad.wButtons;
		}

		pad.wButtons &= ~s_heldButtons[dwUserIndex];

		auto latchTrigger = [](bool& latched, BYTE& value) {
			if (!latched) {
				return;
			}
			if (value < XINPUT_GAMEPAD_TRIGGER_THRESHOLD) {
				latched = false;
			} else {
				value = 0;
			}
		};

		latchTrigger(s_heldTriggers[dwUserIndex][0], pad.bLeftTrigger);
		latchTrigger(s_heldTriggers[dwUserIndex][1], pad.bRightTrigger);

		if (!activeCrimsonConfig.GUI.disableGamepadShortcut) {
			constexpr WORD THUMBS = XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;
			const WORD thumbs = static_cast<WORD>(pad.wButtons & THUMBS);

			// Lone L3/R3 waits 33ms in case it's the L3+R3 overlay combo, so the combo doesn't also hit the game.
			if (s_thumbSwallow[dwUserIndex]) {
				if (thumbs == 0) {
					s_thumbSwallow[dwUserIndex] = false;
				} else {
					pad.wButtons = static_cast<WORD>(pad.wButtons & ~THUMBS);
				}
			} else if (thumbs == THUMBS) {
				s_thumbSwallow[dwUserIndex] = true;
				pad.wButtons = static_cast<WORD>(pad.wButtons & ~THUMBS);
			} else {
				s_thumbPassed[dwUserIndex] = static_cast<WORD>(s_thumbPassed[dwUserIndex] & thumbs);

				if (thumbs == 0) {
					s_thumbSince[dwUserIndex] = 0;
				} else {
					if (s_thumbSince[dwUserIndex] == 0) {
						s_thumbSince[dwUserIndex] = GetTickCount64();
					}

					const WORD waiting = static_cast<WORD>(thumbs & ~s_thumbPassed[dwUserIndex]);
					if (GetTickCount64() - s_thumbSince[dwUserIndex] < 33) {
						pad.wButtons = static_cast<WORD>(pad.wButtons & ~waiting);
					} else {
						s_thumbPassed[dwUserIndex] = static_cast<WORD>(s_thumbPassed[dwUserIndex] | waiting);
					}
				}
			}
		}
	}

	return 0;
}

} // namespace

DWORD XInputGetState(DWORD dwUserIndex, XINPUT_STATE* pState) {
	SwapXInputButtonsCoop(dwUserIndex, pState);
	return ApplyXInputSuppression(dwUserIndex, pState);
}

DWORD XInputGetStateForPadRecord(DWORD dwUserIndex, XINPUT_STATE* pState) {
	const bool independent = dwUserIndex == 0
		&& InGame()
		&& !InCutscene()
		&& !g_inGameCutscene
		&& !CrimsonMouseMenu::MenuActive()
		&& !IsControlUIOpen();

	const bool polled = SwapXInputButtonsCoop(dwUserIndex, pState, !independent);
	ApplyXInputSuppression(dwUserIndex, pState);

	if (dwUserIndex == 0) {
		if (independent) {
			const bool allowTouchpad = polled && !CrimsonMouseMenu::ImGuiMouseOpen();
			NormalizePlayerOneController(pState, allowTouchpad);
		}
		else {
			ResetIndependentPlayerOneInput();
		}
	}

	return 0;
}

}; // namespace Hook::XI

#pragma endregion

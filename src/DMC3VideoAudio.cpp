#include "DMC3VideoAudio.hpp"

#include <atomic>
#include <exception>
#include <mutex>
#include <new>
#include <unordered_map>

#include <windows.h>

#include "Core/Core.hpp"

namespace DMC3VideoAudio {

namespace {

// IXAudio2 2.7 vtable; the SDK's xaudio2.h is 2.8+ and lays it out differently.
constexpr uintptr_t XAUDIO2_RELEASE                = 0x10;
constexpr uintptr_t XAUDIO2_GET_DEVICE_COUNT       = 0x18;
constexpr uintptr_t XAUDIO2_GET_DEVICE_DETAILS     = 0x20;
constexpr uintptr_t XAUDIO2_CREATE_MASTERING_VOICE = 0x50;
constexpr uintptr_t XAUDIO2_DESTROY_VOICE          = 0x90;

// XAUDIO2_DEVICE_DETAILS: WCHAR DeviceID[256], WCHAR DisplayName[256], role, WAVEFORMATEXTENSIBLE.
constexpr size_t DEVICE_DETAILS_SIZE         = 0x800;
constexpr size_t DEVICE_DETAILS_DISPLAY_NAME = 0x200;

template <typename Ret, typename... Args>
Ret CallVirtual(void* object, uintptr_t offset, Args... args) {
    auto func = *reinterpret_cast<Ret(__fastcall**)(void*, Args...)>(*reinterpret_cast<byte8**>(object) + offset);
    return func(object, args...);
}

HRESULT TryDevice(void* xaudio2, void** voice, uint32 deviceIndex) {
    *voice = nullptr;
    HRESULT result = CallVirtual<HRESULT>(xaudio2, XAUDIO2_CREATE_MASTERING_VOICE, voice, uint32(0), uint32(0), uint32(0),
        deviceIndex, static_cast<void*>(nullptr));
    if (SUCCEEDED(result) && !*voice) {
        result = E_FAIL;
    }
    return result;
}

void LogFallbackDevice(void* xaudio2, uint32 deviceIndex, HRESULT defaultResult) {
    alignas(8) byte8 details[DEVICE_DETAILS_SIZE] = {};
    const wchar_t* name = L"?";
    if (SUCCEEDED(CallVirtual<HRESULT>(xaudio2, XAUDIO2_GET_DEVICE_DETAILS, deviceIndex, static_cast<void*>(details)))) {
        name = reinterpret_cast<const wchar_t*>(details + DEVICE_DETAILS_DISPLAY_NAME);
    }
    Log("Video audio: default output device failed (0x%08X), using device %u (%ls)", defaultResult, deviceIndex, name);
}

std::mutex s_workerMutex;
std::unordered_map<PCFullMotionVideo*, HANDLE> s_workerHandles;

void ReleaseVideoAudio(PCFullMotionVideo& video, bool sourceCreated) {
    if (sourceCreated && video.sourceVoice) {
        CallVirtual<void>(video.sourceVoice, XAUDIO2_DESTROY_VOICE);
    }
    video.sourceVoice = nullptr;

    if (video.masteringVoice) {
        CallVirtual<void>(video.masteringVoice, XAUDIO2_DESTROY_VOICE);
    }
    video.masteringVoice = nullptr;

    if (video.xaudio2) {
        CallVirtual<ULONG>(video.xaudio2, XAUDIO2_RELEASE);
    }
    video.xaudio2 = nullptr;

    video.finished = true;
}

} // namespace

bool CreateMasteringVoice(PCFullMotionVideo& video) {
    void* xaudio2 = video.xaudio2;

    HRESULT defaultResult = TryDevice(xaudio2, &video.masteringVoice, 0);
    if (SUCCEEDED(defaultResult)) {
        return true;
    }

    // Device 0 is the default endpoint; the rest are every other active output.
    uint32 deviceCount = 0;
    CallVirtual<HRESULT>(xaudio2, XAUDIO2_GET_DEVICE_COUNT, &deviceCount);
    for (uint32 deviceIndex = 1; deviceIndex < deviceCount; ++deviceIndex) {
        if (SUCCEEDED(TryDevice(xaudio2, &video.masteringVoice, deviceIndex))) {
            LogFallbackDevice(xaudio2, deviceIndex, defaultResult);
            return true;
        }
    }

    Log("Video audio: no output device could be opened (0x%08X), skipping the video", defaultResult);
    CallVirtual<ULONG>(xaudio2, XAUDIO2_RELEASE);
    video.finished = true;
    return false;
}

// Track the worker HANDLE per video; the game shares one global handle across PCFullMotionVideo objects.
bool StartAudioWorker(PCFullMotionVideo& video, void* threadEntry, int32 sourceResult) {
    const HRESULT sourceHr = static_cast<HRESULT>(sourceResult);
    if (FAILED(sourceHr) || !video.sourceVoice) {
        Log("Video audio: source voice creation failed (0x%08X, voice %p), skipping the video",
            static_cast<unsigned>(sourceResult), video.sourceVoice);
        ReleaseVideoAudio(video, SUCCEEDED(sourceHr));
        return false;
    }

    HANDLE worker = nullptr;
    {
        std::lock_guard<std::mutex> lock(s_workerMutex);
        if (s_workerHandles.find(&video) != s_workerHandles.end()) {
            Log("Video audio: worker already registered for video %p", static_cast<void*>(&video));
            std::terminate();
        }

        try {
            s_workerHandles.reserve(s_workerHandles.size() + 1);
            auto [it, inserted] = s_workerHandles.try_emplace(&video, nullptr);
            if (!inserted) {
                Log("Video audio: worker already registered for video %p", static_cast<void*>(&video));
                std::terminate();
            }

            worker = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(threadEntry), &video, 0, nullptr);
            if (worker) {
                it->second = worker;
            } else {
                Log("Video audio: CreateThread failed (%lu), skipping the video", GetLastError());
                s_workerHandles.erase(it);
            }
        } catch (const std::bad_alloc&) {
            Log("Video audio: out of memory registering audio worker, skipping the video");
        }
    }

    if (!worker) {
        ReleaseVideoAudio(video, true);
        return false;
    }
    return true;
}

void StopAudioWorker(PCFullMotionVideo& video) {
    std::lock_guard<std::mutex> lock(s_workerMutex);
    const auto it = s_workerHandles.find(&video);
    if (it == s_workerHandles.end()) {
        return;
    }

    // The native worker polls audioPending before and after sleeping on bufferEndEvent.
    std::atomic_ref<uint32> audioPending(video.audioPending);
    audioPending.store(1, std::memory_order_seq_cst);

    if (!SetEvent(video.bufferEndEvent)) {
        Log("Video audio: failed to signal buffer end event (%lu)", GetLastError());
    }

    const DWORD waitResult = WaitForSingleObject(it->second, INFINITE);
    if (waitResult != WAIT_OBJECT_0) {
        Log("Video audio: audio worker wait failed (%lu, error %lu)", waitResult, GetLastError());
        std::terminate();
    }

    if (!CloseHandle(it->second)) {
        Log("Video audio: CloseHandle failed (%lu)", GetLastError());
    }
    s_workerHandles.erase(it);
}

} // namespace DMC3VideoAudio

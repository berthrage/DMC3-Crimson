#pragma once

#include "Vars.hpp"

namespace DMC3VideoAudio {

// Replaces the mastering voice creation in VideoAudioInit_sub_14003C7E0, which ignores failure and crashes in
// CreateSourceVoice when the default output device can't be opened. Falls back to the other XAudio2 devices;
// returns false (IXAudio2 released, video marked finished) when none of them works.
bool CreateMasteringVoice(PCFullMotionVideo& video);

// Owns the native audio worker HANDLE per PCFullMotionVideo; stop joins it before the game frees voices/event.
bool StartAudioWorker(PCFullMotionVideo& video, void* threadEntry, int32 sourceResult);
void StopAudioWorker(PCFullMotionVideo& video);

} // namespace DMC3VideoAudio

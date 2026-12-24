#pragma once
// STL and SDL3 headers are now provided by the precompiled header (pch.hpp).

// Forward-declare XINPUT_STATE so we can reference it without pulling in Xinput.h
typedef struct _XINPUT_STATE XINPUT_STATE;

namespace CrimsonSDL {

extern std::string SDL3Initialization;
extern std::string MixerInitialization;
extern std::string MixerInitialization2;
extern bool SDL3Init;
extern bool cacheAudioFiles;
extern SDL_Gamepad* mainController;
extern std::vector<SDL_Gamepad*> controllers;
extern SDL_Gamepad* sdlGamepadByXiSlot[4];
extern std::vector<SDL_Gamepad*> sdlGamepadsExtra;

void InitSDL();
bool IsGamepadButtonDown(SDL_Gamepad* gamepad, int button);
bool IsControllerButtonDown(int controllerIndex, int button);
uint32_t GetTouchpadZone(SDL_Gamepad* gamepad);
bool IsTouchpadBindingActive(int playerIndex, uint32_t slotA, uint32_t slotB);
void CheckAndOpenControllers();
void UpdateJoysticks();
bool IsGameVibrationEnabled();
void VibrateController(int controllerIndex, Uint16 rumbleStrengthLowFreq, Uint16 rumbleStrengthHighFreq, int rumbleDuration);
SDL_JoystickID GetRumbleDeviceForPlayer(int playerIndex);
bool RumbleDevice(SDL_JoystickID instanceId, Uint16 low, Uint16 high, Uint32 durationMs);
void RemapSdlControllers();
SDL_Gamepad* GetControllerForPlayer(int playerIndex);
int ActiveGamepadType();
SDL_Gamepad* GetControllerByPhysicalSlot(int xiSlot);
const char* GetControllerNameForXInputSlot(int xiSlot);
bool IsNativeControllerConnected();
bool IsNativeControllerButtonDown(int button);
bool PopulateXInputStateFromSdlSlot(int xiSlot, XINPUT_STATE* pState);
bool PopulateXInputStateFromSDL(SDL_Gamepad* pad, XINPUT_STATE* pState);
void PlayChangeDevilArm();
void PlayChangeGun();
void PlayChangeDevilArmMP();
void PlayChangeGunMP();
void PlayChangeWeaponDMC3MP();
void PlayStyleChange(int playerIndex);
void PlayStyleChangeVO(int playerIndex, int style, bool doppActive);
void PlaySnap(byte8* actorBaseAddr);
void PlayEcstasyHit(uintptr_t shlActorAddr, bool hitAnActor);
void PlayShootingStar(uintptr_t playerActorAddr, float volume);

enum class DARKSLAYER_MOVE_SFX {
    COMBO_3_RAVE_1,
    UPPER_SLASH_RAVE_2,
    STINGER,
    YAMATO_FADE_OUT,
};
// 3D, spawned from Dante's right hand bone unless worldPos is given.
void PlayDarkslayerMoveSfx(byte8* actorBaseAddr, DARKSLAYER_MOVE_SFX sfx, const float* worldPos = nullptr, float volumeMultiplier = 1.0f);

struct DimensionSlashCastAudio {
    bool fireEnabled = true;
    float fireVolume = 1.0f;
    float fireSpeed = 1.0f;
    bool fxEnabled = true;
    float fxVolume = 1.0f;
    float fxSpeed = 1.0f;
    float fxStartFrame = 0.0f;
    bool endFxEnabled = true;
    float endFxVolume = 1.0f;
    float endFxSpeed = 1.0f;
    float endFxStartFrame = 35.0f;
};

// Per-cast Dimension Slash audio on the visual timeline. Tuning and pans are snapshotted by value,
// and pending cues survive shell despawn.
bool RegisterDimensionSlashCast(uintptr_t shellBase, const DimensionSlashCastAudio& audio);
void ArmDimensionSlashTimeline(uintptr_t shellBase, const float* shellPos, float visualSpeed);
void StartDimensionSlashFire(uintptr_t shellBase, const float* firePos, const float* cutPos);
void AdvanceDimensionSlashAudio(double deltaFrames);
void DiscardPendingDimensionSlashCasts();
void SetAllSFXDistance(int playerIndex, int angle, int distance);
void StyleRankAnnouncerController(int playerIndex, int rank);
void PlaySprint(int playerIndex);
void PlayDevilTriggerIn(int playerIndex);
void PlayDevilTriggerOut(int playerIndex);
void PlayDevilTriggerLoop(int playerIndex);
void StopDevilTriggerLoop(int playerIndex);
void PlayDoppelgangerIn(int playerIndex);
void PlayDoppelgangerOut(int playerIndex);
void PlayQuicksilverIn();
void PlayQuicksilverOut();
void PlayJDC(int playerIndex, bool justFrame, float delay);
void PlayJDCCharge(int playerIndex, float volume);
void PlayJDCChargeStartup(int playerIndex, int entityIndex, float volume);
void PlayJDCChargeLoop(int playerIndex, int entityIndex, float volume, int loopStartMs, int loopEndMs);
void StopJDCChargeStartup(int playerIndex, int entityIndex, int fadeMs);
void StopJDCChargeLoop(int playerIndex, int entityIndex, int fadeMs);
void PlayDevilTriggerReady(int playerIndex);
void PlayDelayedCombo1(int playerIndex);
void PlayDelayedCombo2(int playerIndex);
bool DTEStartIsPlaying(int playerIndex);
void PlayDTExplosionStart(int playerIndex);
void PlayDTExplosionLoop(int playerIndex);
void PlayDTExplosionFinish(int playerIndex);
void PlayDTEExplosionRelease(int playerIndex, float multiplier);
void InterruptDTExplosionSFX(int playerIndex);
void PauseDTExplosionSFX(int playerIndex);
void ResumeDTExplosionSFX(int playerIndex);
void PauseJDCChargeSFX(int playerIndex);
void ResumeJDCChargeSFX(int playerIndex);
void PlayGuard(int playerIndex);
void PlayRoyalBlock(int playerIndex);
void PlayNormalBlock(int playerIndex);
void PlayDriveLoop(int playerIndex, int entityIndex);
void PlayDriveStart(int playerIndex, int entityIndex);
void PlayDriveLevelUp(int playerIndex, int entityIndex);
void InterruptDriveSFX(int playerIndex, int entityIndex);
bool DriveStartIsPlaying(int playerIndex, int entityIndex);
void PlayNewMissionClearSong();
void PlayDivinityStatueSong();
void FadeOutMusic(int delayMs = 500);
void PlayBattleOfBrothersSong();
void CrossfadeCustomMusic(const char* relativePath, int volume, int fadeInMs = 500, int fadeOutMs = 500);
void ReduceMusicVolumeInPause();
int IsMusicPlaying();
// Length of a music file straight from the decoder; false when unknown.
bool ProbeMusicDurationMs(const char* absolutePath, int32& outMs);

// Music switcher playback. Plays looping from `startMs`, fading in, on a track
// reserved for the switcher; a previous switcher track is stopped as it starts.
// `gainScale` is the file's loudness correction, applied on top of the slider.
// `loop` false plays the file once, for lists that walk to the next song.
bool PlaySwitcherMusic(const char* absolutePath, int32 startMs, int32 fadeInMs, int32 volume,
    float gainScale = 1.0f, bool loop = true);
void StopSwitcherMusic(int32 fadeOutMs);
bool IsSwitcherMusicPlaying();
void SetSwitcherMusicVolume(int32 volume);
const char* SwitcherMusicPath();

// Pauses or resumes the switcher tracks where they are, keeping the playback
// cursor frozen. Unlike the pause-menu duck, this is not a gain change.
void SetSwitcherMusicPaused(bool paused);

// Pause duck, as a factor of the track's own gain. The correction itself is
// fixed when a track starts; only the level slider and this duck move it.
void SetSwitcherMusicDuck(float duck);

// Applies a new level correction to the song already playing, so the slider can
// be heard without waiting for the next battle.
void SetSwitcherMusicLevel(float gainScale);

// Song preview used by the playlist editor. Its own track, played once from
// `startMs` and cut at `maxMs`, so it never disturbs the switcher's own tracks.
bool PlayPreviewMusic(const char* absolutePath, int32 startMs, int32 maxMs, int32 fadeInMs,
    int32 volume, float gainScale = 1.0f);
void StopPreviewMusic(int32 fadeOutMs);

// Position of the switcher's current song, in milliseconds into the file.
int32 SwitcherMusicPositionMs();

// Reloops the song that is already playing, without restarting it.
void SetSwitcherMusicLoop(bool loop);

// Integrated loudness of a file, decoded without a device or playback. Safe to
// call from a worker thread.
bool MeasureMusicLoudness(const char* absolutePath, float& outLufs, float& outPeakDbfs);

}

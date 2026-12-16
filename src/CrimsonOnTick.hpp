#pragma once

namespace CrimsonOnTick {
	extern bool inputtingFPS;
	void LevelFullyLoadedDelay();
	void FrameResponsiveGameSpeed();
	void GameTrackDetection();
	void InCreditsDetection();
	void PreparePlayersDataBeforeSpawn();
	void FixWeaponUnlocksDante();
	void CrimsonMissionClearSong();
	void DivinityStatueSong();
	void DisableBlendingEffectsController();
	void UpdateMainPlayerMotionArchives();
	void TrackMultiplayerStylishPts();
	void ApplyMultiplayerStylishPtsAverage();
	float GetPlayerStylishPts(uint8 playerIndex);
	bool CheckAllDead();
	void DetermineActiveEntitiesCount();
	void MultiplayerCameraPositioningController();
	void SplitscreenCameraPositioningController();
	void CameraShakeController();
	void ForceThirdPersonCameraController();
	void GeneralCameraOptionsController();
	void AirTauntDetoursController();
	void PauseSFXWhenPaused();
	void TrackMissionStyleLevels();
	void OverrideEnemyTargetPosition();
	void WeaponProgressionTracking();
	void FixM7DevilTriggerUnlocking();
	void ToggleOnTickFuncs(bool enable);
	// Render thread, from GUI_Render at the first ready title.
	void ReconcileVergilUnlockAtTitle();
}
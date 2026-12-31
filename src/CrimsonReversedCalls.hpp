#pragma once
#include <cstdint>
#include <type_traits>
#include "Core/Core.hpp"
#include "Core/DataTypes.hpp"
#include "Vars.hpp"

// Null-safe call to a __fastcall game function at an offset from appBaseAddr.
// Usage: GAME_CALL_SAFE(0x32CFE0, int16, uintptr_t, int, unsigned int)(a, b, c)
#define GAME_CALL_SAFE(offset, retType, ...) \
	[](auto&&... args) { \
		auto fn = reinterpret_cast<retType(__fastcall*)(__VA_ARGS__)>(appBaseAddr + (offset)); \
		if constexpr (std::is_void_v<retType>) { \
			if (fn) { fn(args...); } \
		} else { \
			return fn ? fn(args...) : retType{}; \
		} \
	}

namespace CrimsonReversedCalls {

	extern float CalcDistanceVec4_sub_14032E5F0(vec4* a, vec4* b);
	extern uintptr_t FindClosestActorInRange_sub_1401A5070(uintptr_t actorSet, vec4* pos, float maxDist);
	// Adds points unless key is still in the repetition list, handles rank-up
	extern void StyleAwardMoveKey_sub_140279D30(uintptr_t styleData, uint64 key, float keyTime, float points);
	extern void CPlAddDTGauge_sub_1401EC2E0(uintptr_t playerActorAddr, float value);
	extern int16 InputsUpdate_sub_14032CFE0(uintptr_t inputAddr, int playerIndex, unsigned int a3);
	extern uint16 GetPadButtonsHeld_sub_14032CC70(uintptr_t padHandle, int32 pad);
	extern uint16 GetPadButtonsPressed_sub_14032CC90(uintptr_t padHandle, int32 pad);
	extern uintptr_t SpawnCollision_sub_14005C320(uintptr_t collisionDataStruct, uint8 a2);
	// Returns the slot's metadata, 0 when there's no free slot. lifetime -1 holds it until we expire it ourselves.
	extern uintptr_t CollisionSpawnSlotJoints_sub_14005C630(uintptr_t collisionDataStruct, int record, int lifetime, uintptr_t joints);
	extern void CollisionSlotExpire_sub_14005C3F0(uintptr_t collisionDataStruct, int slot);
	extern void CollisionSelectDamageData_sub_14005C840(uintptr_t collisionDataStruct, int index);
	extern void CollisionRegisterGroup_sub_14005C870(uintptr_t collisionDataStruct);
	// Clips end in place to the first polygon on the way from origin; both 16-byte aligned float[4], w = 1.
	extern bool CollisionRaycastSegment_sub_14005FEC0(uintptr_t collision, float* endInOut, float* origin);
	extern bool CollisionClipSegmentToShapeList_sub_14005BCF0(
		uintptr_t lists, const float* start, const float* end, float* outHit, int listIndex);
	extern void CollisionSetLayer_sub_14005EBC0(uintptr_t collision, int layer);
	extern uint8 CStageSetCombo_IsWeaponMatch_sub_14024F920(const void* statue);
	extern uintptr_t SetJDCPosition_sub_1401DC1A0(uintptr_t posPtr, uintptr_t matrixPtr, uintptr_t playerActorAddr, uint8 a4);
	extern uintptr_t SpawnJDCShl_sub_1401DC320(uintptr_t shlAddr);
	extern uintptr_t SummonedSwordSpawn_sub_1401DA910(uintptr_t playerActorAddr, int formation, int slot, uint8 levelByte);
	extern void SummonedSwordEndTravel_sub_1401DB1B0(uintptr_t shlActorAddr);
	extern uintptr_t PlayVFX_sub_1402E7CA0(int group, uint16 index, uintptr_t matrixPtr, int a4);
	extern uintptr_t PlaySFXWithPos_ByType_sub_140339930(uintptr_t fileAddr, uint32 index, uintptr_t posPtr, uint32 type);
	extern void EnemyPlaySe_sub_1402C6D90(uint32 packedId, const vec4* position, int enemyType, int flags, int playCommonOverlay);
	// Menu / UI SE. The function is also detoured in CrimsonMenuAnimation, calling the address goes through it.
	extern void PlaySe_sub_1403391C0(uintptr_t manager, int32 group, uint32 index, int32 a4, int32 a5);
	extern void PlayStepSound_sub_1403389B0(uintptr_t fileAddr, uint32 stepSet, int groundMaterial, uintptr_t posPtr);
	extern uint32 TriggerCPlayerEvent_sub_1401E0800(uintptr_t playerAddr, int eventIndex, int a3, int a4);
	extern uint8 CPlayerSetSwordFormationTargetIndex_sub_140224180(uintptr_t playerActorAddr);
	// loopMode / blendFlag / blendFrames: 0xFF = the clip's own setting. blendFlag != 0 blends over blendFrames.
	extern void PlayAnimation_sub_1401EFB90(uintptr_t actorAddr, uint32 group, int index, float initialFrame, uint8 loopMode, uint8 blendFlag, uint8 blendFrames);
	// Leaves any action: clears velocity, plays the character / weapon idle and sets the idle event.
	extern void CPlReturnToNeutral_sub_1401E0030(uintptr_t playerActorAddr, uint8 blendFrames);
	// 4 = current clip finished. Event handlers check part 0.
	extern uint32 CPlGetMotionStatus_sub_1401EEF00(uintptr_t playerActorAddr, uint32 part);
	// Advances both body part motion players one frame, returns 4 when the clip finished
	extern uint32 CPlUpdateMotion_sub_1401EF8E0(uintptr_t playerActorAddr);
	// Same call the game uses to queue JUMP_CANCEL (0x21) after a successful enemy step
	extern void CPlRequestEvent_sub_1401E09D0(uintptr_t playerActorAddr, uint32 event);
	extern void CPlSetEvent_sub_1401E0A20(uintptr_t playerActorAddr, uint32 event);
	extern void TriggerCPlayerGravity_sub_1401FB300(uintptr_t playerActorAddr, uint16 angle, float a3 = 0.0f);
	extern uintptr_t CPlApplyActionTravel_sub_1401FB540(uintptr_t playerActorAddr, int mode);
	extern void ApplyNewYInertiaCPl_sub_1401FD110(uintptr_t playerActorAddr, int index, float newYinertia, float newYInertiaMult);
	extern void ApplyNewXInertiaCPl_sub_1401FD050(uintptr_t playerActorAddr, float newXInertia, float newXInertiaMult);
	extern bool IsCPlGrounded_sub_1401E8470(uintptr_t playerActorAddr, float yInertia);
	// Floor raycast used by IsCPlGrounded_sub_1401E8470, outHit.y is the floor height
	extern bool FloorRaycast_sub_14005E370(uintptr_t stageColl, vec4* rayStart, vec4* outHit, void* scratch, int mode);
	extern uintptr_t LandCPlayer_sub_1401E04A0(uintptr_t playerActorAddr);
	extern uintptr_t CPlFetchBoneMatrix_sub_1401FAA90(uintptr_t playerActorAddr, int boneIndex);
	extern uint32 CPlGetActiveModelIndex_sub_1401FAA50(uintptr_t playerActorAddr);
	extern void MatrixRotateY_sub_140030FC0(float* outMatrix, float* inMatrix, float yawRadians);
	extern void MatrixRotateEulerXYZ_sub_140330450(float* outMatrix, float* inMatrix, const float* eulerRadians);
	extern void ExecuteYamatoRaveCPl_sub_14021BDE0(uintptr_t playerActorAddr);
	extern void ExecuteJDCMove_sub_14021C8A0(uintptr_t playerActorAddr);
	extern void ShotgunFire_sub_140217FF0(PlayerActorData& actorData, uint8 mode = 8, uint32 unk3 = 0);
	extern void ShotgunShlFire_sub_1401CA390(PlayerActorData& actorData, vec4& pos, vec4& pos2, uint8 mode = 0, uint16 shotType = 8);
	// true uses Gold Orb recovery without spending an orb.
	extern void RevivePlayerActor_sub_1401E1510(PlayerActorData& actorData, bool isGoldOrb);
	extern void RigidnessCPlPlayerCoat_sub_1402C9DC0(PhysicsData* physicsData, ModelData* modelData, byte8* boneMatrix, byte8* prevMatrix);
	extern void ClothSnapToPose_sub_1402CA0A0(PhysicsData* physicsData, ModelData* modelData, byte8* boneMatrix, byte8* prevMatrixOut, int32 steps);
	extern void CDrawEffectBlock_SetQuicksilverMatrix_sub_140302150(byte8* drawBlock);
	extern void CDrawEffectBlock_ClearColorMatrix_sub_140302370(byte8* drawBlock);
	extern uintptr_t UpdateCamera_sub_140056F20(CameraData* cameraData, float yaw);
	// Copies the view matrix to camera +0x100 and rebuilds the combined matrices (+0x140 = +0x40 * view, +0x180 = +0x80 * view).
	extern void CameraSetView_sub_140325810(byte8* camera, byte8* viewMatrix);
	extern void UpdateScreenShake_sub_140325270(uintptr_t sceneState);
	extern void WeaponScreenShake_sub_140325970(uintptr_t sceneState, uint8 preset);

	extern void CPlAddPermissions_sub_1401E0B60(uintptr_t playerActorAddr, uint32 permissions);
	// framesToTurn: how long the move keeps snapping to the target.
	extern void CPlSetFacing_sub_1401FAD70(uintptr_t playerActorAddr, uint32 turnSpeed, float framesToTurn, uint8 a4, uint8 a5);
	extern void CPlUpdateFacing_sub_1401FA450(uintptr_t playerActorAddr);
	extern void CPlSetMoveFromRootMotion_sub_1401FC4F0(uintptr_t playerActorAddr, uint16 angle, float scale);
	extern void CPlClearMoveVelocity_sub_1401FA9E0(uintptr_t playerActorAddr);
	extern void CPlFallTransition_sub_1401DFDA0(uintptr_t playerActorAddr, uint32 group, uint32 index, float initialFrame,
		float blendFrames, uint8 loopMode);
	extern void SetMotion_sub_14005A290(uintptr_t motionPlayerAddr, uint32 group, uint32 index, int16 startFrame, uint8 loopMode,
		uint8 blendFlag, uint8 blendFrames);
	extern uintptr_t PlayVFX2_sub_14008BF30(uint32 effectId, uintptr_t matrixPtr, uintptr_t playerActorAddr);
	extern void CEfcPub_Init_sub_14008DBB0(CEfcPub_t* pub);

	// The weapon object owns its models, motion player and attach table; the game ticks and draws it from the
	// work manager. Not added to the actor's weapon slots, so nothing treats it as equipped.
	extern uintptr_t CPlWpNewVergilSword_Create_sub_14022D960(uintptr_t playerActorAddr, uint32 weaponId);
	// Registers an effect archive (PNST, script + data subfiles) into the effect tables, mode 1 is the weapon mode.
	extern void EffectArchiveLoadFile_sub_1402C04C0(byte8* archive, uint32 mode);
	extern bool CPlayerWeapon_IsEquipped_sub_1401FD610(uintptr_t weaponAddr);
	// Builds the attach matrix for one part (0 blade, 1 sheath) from the table at weapon+0x128, pose index.
	extern void CPlayerWeapon_BuildAttachMatrix2_sub_1401FD8F0(uintptr_t weaponAddr, uintptr_t matrixPtr, uint8 pose, uint8 part);
	extern void CPlayerWeapon_MarkDrawn_sub_1401FDE10(uintptr_t weaponAddr);
	// Removes a work object from sCWorkManager (dmc3.exe+CF2520) so the game stops updating and drawing it.
	extern void UnlinkUIObject_sub_140326800(uintptr_t managerAddr, uintptr_t objectAddr);
	// Marks the object visible (+0x5D) and returns 1 when accepted.
	extern char MarkUIObjectVisible_sub_140326C80(byte8* visibilityList, byte8* object);

	// Deferred, the object stays alive until a later frame
	extern char Destroy_sub_1403261E0(void* work);
	extern bool IsResourceTableLoaded_sub_1401B84B0(uintptr_t table);
	extern char ReleaseResourceRequest_sub_1401B9530(uintptr_t table, ResourceRequest_t* slot);
	// language 8 = the current one
	extern ResourceRequest_t* RequestMenuResource_sub_1401B8EA0(uintptr_t table, uint32 resourceId, uint8 flag, uint32 language);
	extern byte8* CreateCUIDTitle_sub_1402BB720(ResourceRequest_t* request);
	// textId 0 leaves the question to the caller. x/y is where Yes goes, No sits at x+0x32, No selected by default.
	extern void OpenYesNoPrompt_sub_1400500F0(uintptr_t session, int32 x, int32 y, uint32 textId);
	// 0 still open, 1 Yes, 2 No, -1 cancel
	extern int32 UpdateYesNoPrompt_sub_14004FED0(uintptr_t session);
	// Returns (width << 16) | height
	extern uint32 MeasureMenuText_sub_1402F1020(uintptr_t textCtx, const char* str, int32 a3);
	extern int64 DrawMenuText_sub_1402F0B20(uintptr_t textCtx, const char* str, int32 x, int32 y, uint32 color,
		uint32 fontSize, uint32 shadow, char flag);
	// Sizes a decorated panel around x/y/width/height, textureHandle must be non-zero
	extern int64 DrawMenuPanel_sub_1402E1140(uintptr_t list, int16 x, int16 y, int32 z, int16 width, int16 height,
		uint32 tint, uintptr_t textureHandle);
	// Builds the texture entries from a tm2 image, returns the first handle
	extern uintptr_t CreateTexturesFromTm2_sub_1403369A0(const byte8* data);
	// textureTable is dmc3.exe+0xD5FB70
	extern void ReleaseTextureHandle_sub_140331420(uintptr_t textureTable, uintptr_t handle);

	extern uintptr_t CDraw_GetInternal_sub_140089DE0(uintptr_t drawAddr);
	extern void CDraw_FreeBlock_sub_1400897B0(uintptr_t cdraw);
	// Returns false when the model or texture subfile couldn't be loaded.
	extern bool CDraw_LoadModel_sub_140089960(uintptr_t cdraw, byte8* modelFile, byte8* textureFile);
	extern void CDraw_AttachMotion_sub_14008A000(uintptr_t cdraw, byte8* motion, uintptr_t jointPool);
	extern bool CDrawShadow_Register_sub_14008BC60(uintptr_t shadow, uintptr_t drawInternal, byte8* shadowFile);
	extern void CDrawShadow_Free_sub_14008BC50(uintptr_t shadow);
	extern void CDrawInternal_EnableShadow_sub_140305D80(uintptr_t drawInternal);
	extern void ClothLoadChain_sub_1402CA1D0(uintptr_t chain, uintptr_t jointPool, byte8* clothFile, uint32 index);
	extern void ClothSetBodyLinks_sub_1402CA2F0(uintptr_t chain, uintptr_t jointPool, uintptr_t linkTable, uintptr_t modelMetadata, uint32 count);
	extern uint64 CPlSetModelEffectMode_sub_1401FCB10(byte8* actor, uint32 mode, int32 color, float param);
	extern void ModelEffect_SetOverlayColor_sub_1402F6730(CDrawEffectBlock* block, uint32 rgba, float step);
	extern void ModelEffect_CommitOverlay_sub_1402F6DA0(CDrawEffectBlock* block);
	extern void ModelEffect_Clear_sub_1402F66C0(CDrawEffectBlock* block);
	extern void ModelHideAllJoints_sub_1402F73A0(uintptr_t modelAddr);
	extern void ModelShowJoint_sub_1402F74E0(uintptr_t modelAddr, uint32 joint);
	extern void ModelHideJoint_sub_1402F7350(uintptr_t modelAddr, uint32 joint);

	// vtable +0x20, returns 1 once the draw's resources are loaded.
	extern bool CDraw_IsLive(byte8* draw);
	// vtable +0xE0 of entry+0x60, entries from FindClosestActorInRange
	extern void ActorSetEntry_GetPosition(uintptr_t entry, vec4* out);
	// vtable +0xC8/+0xD0 of owner+0x60, what CUIDLockOnCursor_UpdateTargetReticle_sub_140297320 reads for any lock-on target
	extern bool LockOnTarget_GetHitPoints(uintptr_t owner, float& hp, float& maxHp);
	// actor+0x60 interface vtable +0xB8.
	using HitStyleCallback_t = void(__fastcall*)(byte8* actorInterface, const DamageData* damageData,
		float computedDamage, float styleWeight, float styleMultiplier, uint8 doubled);
	extern void CallActorHitStyleCallback(byte8* actorAddr, const DamageData* damageData,
		float computedDamage, float styleWeight, float styleMultiplier, uint8 doubled);
	// receiver vtable +0x10
	extern void CallCollisionReceiverDamage(uintptr_t receiver, DamageData* damageData, uintptr_t actorAddr60, vec4* hitPos);
	extern byte8* GetKnownProjectileHitStyleOwner(byte8* actorAddr);
	extern uint8 CollisionTestShape_sub_14005A980(void* ctx, const CollisionDataMetadata* attack,
		const CollisionDataMetadata* sphere, vec4* hitPos);
	// vtable +0x10 of a work object; frees its resources but leaves it linked in sCWorkManager.
	extern void WorkObject_Destroy(byte8* object);

	// dmc3.exe+C90E28, [8] is the actor set FindClosestActorInRange walks.
	extern uintptr_t* GetActorPool();
	extern float GetSheathStyleSearchRange();
	// dmc3.exe+CF2330, WeaponScreenShake's target
	extern uintptr_t GetSceneState();
	// dmc3.exe+D6DC90, first arg of PlaySFXWithPos_ByType
	extern uintptr_t GetSFXContext();
	// sUserConfig+0x644, the game's own Vibration option. 1 = on.
	extern uint8 UserConfigGetVibration_sub_140037D80();

	extern byte8* sCWorkManager();
	extern MoveRecord* DanteMoveTable_1405905B0();
	extern YamatoAttachDef** YamatoAttachTable_14058F770();
	// [character][group] -> the DamageData array a motion's chunk 6/7 picks from.
	extern byte8*** CPlMotionGroupTable_14058A2D0();

	// gfxTexture vtable +0x10 and +0x18, the GPU side of a loaded texture
	extern char GfxTextureCreate_sub_140046AF0(GfxTexture* texture);
	extern void GfxTextureRelease_sub_1400465E0(GfxTexture* texture);

	extern uintptr_t GetSavePayload_sub_14033D740(uint32 slot);
	extern uintptr_t CItemKey_Create_sub_1401B55E0(uintptr_t parentMatrix, const ItemPlacementEntry* entry);
}

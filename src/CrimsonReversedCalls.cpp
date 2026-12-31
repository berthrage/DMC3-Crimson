#include "CrimsonReversedCalls.hpp"


namespace CrimsonReversedCalls {

// old declaration example
// 	static constexpr uintptr_t INPUTSUPDATE_OFFSET() { return 0x32CFE0; }
// 	using InputsUpdate_t = int16(__fastcall*)(uintptr_t inputAddr, int playerIndex, unsigned int a3);
// 	int16 InputsUpdate_sub_14032CFE0(uintptr_t inputAddr, int playerIndex, unsigned int a3) {
// 		InputsUpdate_t InputsUpdateFunc = reinterpret_cast<InputsUpdate_t>(appBaseAddr + INPUTSUPDATE_OFFSET());
// 		if (!InputsUpdateFunc) {
// 			return NULL;
// 		}
// 
// 		return InputsUpdateFunc(inputAddr, playerIndex, a3);
// 	}

	float CalcDistanceVec4_sub_14032E5F0(vec4* a, vec4* b) {
		return GAME_CALL_SAFE(0x32E5F0, float, vec4*, vec4*)(a, b);
	}

	uintptr_t FindClosestActorInRange_sub_1401A5070(uintptr_t actorSet, vec4* pos, float maxDist) {
		return GAME_CALL_SAFE(0x1A5070, uintptr_t, uintptr_t, vec4*, float)(actorSet, pos, maxDist);
	}

	void StyleAwardMoveKey_sub_140279D30(uintptr_t styleData, uint64 key, float keyTime, float points) {
		GAME_CALL_SAFE(0x279D30, void, uintptr_t, uint64, float, float)(styleData, key, keyTime, points);
	}

	void CPlAddDTGauge_sub_1401EC2E0(uintptr_t playerActorAddr, float value) {
		GAME_CALL_SAFE(0x1EC2E0, void, uintptr_t, float)(playerActorAddr, value);
	}

	int16 InputsUpdate_sub_14032CFE0(uintptr_t inputAddr, int playerIndex, unsigned int a3) {
		return GAME_CALL_SAFE(0x32CFE0, int16, uintptr_t, int, unsigned int)(inputAddr, playerIndex, a3);
	}

	uint16 GetPadButtonsHeld_sub_14032CC70(uintptr_t padHandle, int32 pad) {
		return GAME_CALL_SAFE(0x32CC70, uint16, uintptr_t, int32)(padHandle, pad);
	}

	uint16 GetPadButtonsPressed_sub_14032CC90(uintptr_t padHandle, int32 pad) {
		return GAME_CALL_SAFE(0x32CC90, uint16, uintptr_t, int32)(padHandle, pad);
	}

	uintptr_t SpawnCollision_sub_14005C320(uintptr_t collisionDataStruct, uint8 a2) {
		return GAME_CALL_SAFE(0x5C320, uintptr_t, uintptr_t, uint8)(collisionDataStruct, a2);
	}

	uintptr_t CollisionSpawnSlotJoints_sub_14005C630(uintptr_t collisionDataStruct, int record, int lifetime, uintptr_t joints) {
		return GAME_CALL_SAFE(0x5C630, uintptr_t, uintptr_t, int, int, uintptr_t)(collisionDataStruct, record, lifetime, joints);
	}

	void CollisionSlotExpire_sub_14005C3F0(uintptr_t collisionDataStruct, int slot) {
		GAME_CALL_SAFE(0x5C3F0, void, uintptr_t, int)(collisionDataStruct, slot);
	}

	void CollisionSelectDamageData_sub_14005C840(uintptr_t collisionDataStruct, int index) {
		GAME_CALL_SAFE(0x5C840, void, uintptr_t, int)(collisionDataStruct, index);
	}

	void CollisionRegisterGroup_sub_14005C870(uintptr_t collisionDataStruct) {
		GAME_CALL_SAFE(0x5C870, void, uintptr_t)(collisionDataStruct);
	}

	bool CollisionRaycastSegment_sub_14005FEC0(uintptr_t collision, float* endInOut, float* origin) {
		return GAME_CALL_SAFE(0x5FEC0, bool, uintptr_t, float*, float*)(collision, endInOut, origin);
	}

	bool CollisionClipSegmentToShapeList_sub_14005BCF0(
		uintptr_t lists, const float* start, const float* end, float* outHit, int listIndex) {
		return GAME_CALL_SAFE(0x5BCF0, uint8, uintptr_t, const float*, const float*, float*, void*, int, int, uint8)(
			lists, start, end, outHit, nullptr, listIndex, 0, 0) != 0;
	}

	void CollisionSetLayer_sub_14005EBC0(uintptr_t collision, int layer) {
		GAME_CALL_SAFE(0x5EBC0, void, uintptr_t, int)(collision, layer);
	}

	uint8 CStageSetCombo_IsWeaponMatch_sub_14024F920(const void* statue) {
		return GAME_CALL_SAFE(0x24F920, uint8, const void*)(statue);
	}

	void ApplyDamageCalc_sub_140088190(
		uintptr_t CDamageCalcAddr,
		DamageData* dmgData,
		uintptr_t playerActorAddr60,
		uintptr_t floatArray) {
		GAME_CALL_SAFE(0x88190, void, uintptr_t, DamageData*, uintptr_t, uintptr_t)(CDamageCalcAddr, dmgData, playerActorAddr60, floatArray);
	}

	void ApplyCollisionDamageLight_sub_1400612C0(
		uintptr_t CComEmAddr,
		DamageData* dmgData,
		uintptr_t playerActorAddr60) {
		GAME_CALL_SAFE(0x612C0, void, uintptr_t, DamageData*, uintptr_t)(CComEmAddr, dmgData, playerActorAddr60);
	}
	// There's ApplyCollisionDamageNoStun as well, but with several different versions of it for each enemy type. 
	// All of these are called by ApplyDamageCalc through CComEm Vftable +0x40 (Heavy), +0x48 (Light), +0x50 (NoStun), 
	// so we can detour that function instead of all the individual ApplyCollisionDamageNoStun versions if we want to modify the 
	// NoStun behavior for all enemy types at once. -- Berthrage
	
	uintptr_t SetJDCPosition_sub_1401DC1A0(uintptr_t posPtr, uintptr_t matrixPtr, uintptr_t playerActorAddr, uint8 a4) {
		return GAME_CALL_SAFE(0x1DC1A0, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint8)(posPtr, matrixPtr, playerActorAddr, a4);
	}

	uintptr_t SpawnJDCShl_sub_1401DC320(uintptr_t shlAddr) {
		return GAME_CALL_SAFE(0x1DC320, uintptr_t, uintptr_t)(shlAddr);
	}

	uintptr_t SummonedSwordSpawn_sub_1401DA910(uintptr_t playerActorAddr, int formation, int slot, uint8 levelByte) {
		return GAME_CALL_SAFE(0x1DA910, uintptr_t, uintptr_t, int, int, uint8)(playerActorAddr, formation, slot, levelByte);
	}

	void SummonedSwordEndTravel_sub_1401DB1B0(uintptr_t shlActorAddr) {
		GAME_CALL_SAFE(0x1DB1B0, void, uintptr_t)(shlActorAddr);
	}

	uintptr_t PlayVFX_sub_1402E7CA0(int group, uint16 index, uintptr_t matrixPtr, int a4) {
		return GAME_CALL_SAFE(0x2E7CA0, uintptr_t, int, uint16, uintptr_t, int)(group, index, matrixPtr, a4);
	}

	uintptr_t PlaySFXWithPos_ByType_sub_140339930(uintptr_t fileAddr, uint32 index, uintptr_t posPtr, uint32 type) {
		return GAME_CALL_SAFE(0x339930, uintptr_t, uintptr_t, uint32, uintptr_t, uint32)(fileAddr, index, posPtr, type);
	}

	void EnemyPlaySe_sub_1402C6D90(uint32 packedId, const vec4* position, int enemyType, int flags, int playCommonOverlay) {
		GAME_CALL_SAFE(0x2C6D90, void, uint32, const vec4*, int, int, int)(packedId, position, enemyType, flags, playCommonOverlay);
	}

	void PlaySe_sub_1403391C0(uintptr_t manager, int32 group, uint32 index, int32 a4, int32 a5) {
		GAME_CALL_SAFE(0x3391C0, void, uintptr_t, int32, uint32, int32, int32)(manager, group, index, a4, a5);
	}

	void PlayStepSound_sub_1403389B0(uintptr_t fileAddr, uint32 stepSet, int groundMaterial, uintptr_t posPtr) {
		GAME_CALL_SAFE(0x3389B0, void, uintptr_t, uint32, int, uintptr_t)(fileAddr, stepSet, groundMaterial, posPtr);
	}

	uint32 TriggerCPlayerEvent_sub_1401E0800(uintptr_t playerAddr, int eventIndex, int a3, int a4) {
		return GAME_CALL_SAFE(0x1E0800, uint32, uintptr_t, int, int, int)(playerAddr, eventIndex, a3, a4);
	}

	uint8 CPlayerSetSwordFormationTargetIndex_sub_140224180(uintptr_t playerActorAddr) {
		return GAME_CALL_SAFE(0x224180, uint8, uintptr_t)(playerActorAddr);
	}

	void PlayAnimation_sub_1401EFB90(uintptr_t actorAddr, uint32 group, int index, float initialFrame, uint8 loopMode, uint8 blendFlag, uint8 blendFrames) {
		GAME_CALL_SAFE(0x1EFB90, void, uintptr_t, uint32, int, float, uint8, uint8, uint8)(actorAddr, group, index, initialFrame, loopMode, blendFlag, blendFrames);
	}

	void CPlReturnToNeutral_sub_1401E0030(uintptr_t playerActorAddr, uint8 blendFrames) {
		GAME_CALL_SAFE(0x1E0030, void, uintptr_t, uint8)(playerActorAddr, blendFrames);
	}

	uint32 CPlGetMotionStatus_sub_1401EEF00(uintptr_t playerActorAddr, uint32 part) {
		return GAME_CALL_SAFE(0x1EEF00, uint32, uintptr_t, uint32)(playerActorAddr, part);
	}

	uint32 CPlUpdateMotion_sub_1401EF8E0(uintptr_t playerActorAddr) {
		return GAME_CALL_SAFE(0x1EF8E0, uint32, uintptr_t)(playerActorAddr);
	}

	void CPlRequestEvent_sub_1401E09D0(uintptr_t playerActorAddr, uint32 event) {
		GAME_CALL_SAFE(0x1E09D0, void, uintptr_t, uint32)(playerActorAddr, event);
	}

	void CPlSetEvent_sub_1401E0A20(uintptr_t playerActorAddr, uint32 event) {
		GAME_CALL_SAFE(0x1E0A20, void, uintptr_t, uint32)(playerActorAddr, event);
	}

	void TriggerCPlayerGravity_sub_1401FB300(uintptr_t playerActorAddr, uint16 angle, float a3) {
		GAME_CALL_SAFE(0x1FB300, void, uintptr_t, uint16, float)(playerActorAddr, angle, a3);
	}

	uintptr_t CPlApplyActionTravel_sub_1401FB540(uintptr_t playerActorAddr, int mode) {
		return GAME_CALL_SAFE(0x1FB540, uintptr_t, uintptr_t, int)(playerActorAddr, mode);
	}

	void ApplyNewYInertiaCPl_sub_1401FD110(uintptr_t playerActorAddr, int index, float newYinertia, float newYinertiaMult) {
		GAME_CALL_SAFE(0x1FD110, void, uintptr_t, int, float, float)(playerActorAddr, index, newYinertia, newYinertiaMult);
	}

	void ApplyNewXInertiaCPl_sub_1401FD050(uintptr_t playerActorAddr, float newXInertia,float newXInertiaMult) {
		GAME_CALL_SAFE(0x1FD050, void, uintptr_t, float, float)(playerActorAddr, newXInertia, newXInertiaMult);
	}

	bool IsCPlGrounded_sub_1401E8470(uintptr_t playerActorAddr, float yInertia) {
		return GAME_CALL_SAFE(0x1E8470, bool, uintptr_t, float)(playerActorAddr, yInertia);
	}

	bool FloorRaycast_sub_14005E370(uintptr_t stageColl, vec4* rayStart, vec4* outHit, void* scratch, int mode) {
		return GAME_CALL_SAFE(0x5E370, bool, uintptr_t, vec4*, vec4*, void*, int)(stageColl, rayStart, outHit, scratch, mode);
	}

	uintptr_t LandCPlayer_sub_1401E04A0(uintptr_t playerActorAddr) {
		return GAME_CALL_SAFE(0x1E04A0, uintptr_t, uintptr_t)(playerActorAddr);
	}

	uintptr_t CPlFetchBoneMatrix_sub_1401FAA90(uintptr_t playerActorAddr, int boneIndex) {
		return GAME_CALL_SAFE(0x1FAA90, uintptr_t, uintptr_t, int)(playerActorAddr, boneIndex);
	}

	uint32 CPlGetActiveModelIndex_sub_1401FAA50(uintptr_t playerActorAddr) {
		return GAME_CALL_SAFE(0x1FAA50, uint32, uintptr_t)(playerActorAddr);
	}

	void MatrixRotateY_sub_140030FC0(float* outMatrix, float* inMatrix, float yawRadians) {
		GAME_CALL_SAFE(0x30FC0, void, float*, float*, float)(outMatrix, inMatrix, yawRadians);
	}

	void MatrixRotateEulerXYZ_sub_140330450(float* outMatrix, float* inMatrix, const float* eulerRadians) {
		GAME_CALL_SAFE(0x330450, void, float*, float*, const float*)(outMatrix, inMatrix, eulerRadians);
	}

	void ExecuteYamatoRaveCPl_sub_14021BDE0(uintptr_t playerActorAddr) {
		GAME_CALL_SAFE(0x21BDE0, void, uintptr_t)(playerActorAddr);
	}	

	void ExecuteJDCMove_sub_14021C8A0(uintptr_t playerActorAddr) {
		GAME_CALL_SAFE(0x21C8A0, void, uintptr_t)(playerActorAddr);
	}

	void ShotgunShlFire_sub_1401CA390(PlayerActorData& actorData, vec4& pos, vec4& pos2, uint8 mode, uint16 shotType) {
		GAME_CALL_SAFE(0x1CA390, void, PlayerActorData&, vec4&, vec4&, uint8, uint16)(actorData, pos, pos2, mode, shotType);
	}

	void ShotgunFire_sub_140217FF0(PlayerActorData& actorData, uint8 mode, uint32 unk3) {
		GAME_CALL_SAFE(0x217FF0, void, PlayerActorData&, uint8, uint32)(actorData, mode, unk3);
	}

	void RevivePlayerActor_sub_1401E1510(PlayerActorData& actorData, bool isGoldOrb) {
		GAME_CALL_SAFE(0x1E1510, void, PlayerActorData&, bool)(actorData, isGoldOrb);
	}

	void RigidnessCPlPlayerCoat_sub_1402C9DC0(PhysicsData* physicsData, ModelData* modelData, byte8* boneMatrix, byte8* prevMatrix) {
		GAME_CALL_SAFE(0x2C9DC0, void, PhysicsData*, ModelData*, byte8*, byte8*)(physicsData, modelData, boneMatrix, prevMatrix);
	}

	void ClothSnapToPose_sub_1402CA0A0(PhysicsData* physicsData, ModelData* modelData, byte8* boneMatrix, byte8* prevMatrixOut, int32 steps) {
		GAME_CALL_SAFE(0x2CA0A0, void, PhysicsData*, ModelData*, byte8*, byte8*, int32)(physicsData, modelData, boneMatrix, prevMatrixOut, steps);
	}

	void CDrawEffectBlock_SetQuicksilverMatrix_sub_140302150(byte8* drawBlock) {
		GAME_CALL_SAFE(0x302150, void, byte8*)(drawBlock);
	}

	void CDrawEffectBlock_ClearColorMatrix_sub_140302370(byte8* drawBlock) {
		GAME_CALL_SAFE(0x302370, void, byte8*)(drawBlock);
	}

	uintptr_t UpdateCamera_sub_140056F20(CameraData* cameraData, float yaw) {
		return GAME_CALL_SAFE(0x56F20, uintptr_t, CameraData*, float)(cameraData, yaw);
	}

	void CameraSetView_sub_140325810(byte8* camera, byte8* viewMatrix) {
		GAME_CALL_SAFE(0x325810, void, byte8*, byte8*)(camera, viewMatrix);
	}

	void UpdateScreenShake_sub_140325270(uintptr_t sceneState) {
		GAME_CALL_SAFE(0x325270, void, uintptr_t)(sceneState);
	}

	void WeaponScreenShake_sub_140325970(uintptr_t sceneState, uint8 preset) {
		GAME_CALL_SAFE(0x325970, void, uintptr_t, uint8)(sceneState, preset);
	}

	void CPlAddPermissions_sub_1401E0B60(uintptr_t playerActorAddr, uint32 permissions) {
		GAME_CALL_SAFE(0x1E0B60, void, uintptr_t, uint32)(playerActorAddr, permissions);
	}

	void CPlSetFacing_sub_1401FAD70(uintptr_t playerActorAddr, uint32 turnSpeed, float framesToTurn, uint8 a4, uint8 a5) {
		GAME_CALL_SAFE(0x1FAD70, void, uintptr_t, uint32, float, uint8, uint8)(playerActorAddr, turnSpeed, framesToTurn, a4, a5);
	}

	void CPlUpdateFacing_sub_1401FA450(uintptr_t playerActorAddr) {
		GAME_CALL_SAFE(0x1FA450, void, uintptr_t)(playerActorAddr);
	}

	void CPlSetMoveFromRootMotion_sub_1401FC4F0(uintptr_t playerActorAddr, uint16 angle, float scale) {
		GAME_CALL_SAFE(0x1FC4F0, void, uintptr_t, uint16, float)(playerActorAddr, angle, scale);
	}

	void CPlClearMoveVelocity_sub_1401FA9E0(uintptr_t playerActorAddr) {
		GAME_CALL_SAFE(0x1FA9E0, void, uintptr_t)(playerActorAddr);
	}

	void CPlFallTransition_sub_1401DFDA0(uintptr_t playerActorAddr, uint32 group, uint32 index, float initialFrame,
		float blendFrames, uint8 loopMode) {
		GAME_CALL_SAFE(0x1DFDA0, void, uintptr_t, uint32, uint32, float, float, uint8)(
			playerActorAddr, group, index, initialFrame, blendFrames, loopMode);
	}

	void SetMotion_sub_14005A290(uintptr_t motionPlayerAddr, uint32 group, uint32 index, int16 startFrame, uint8 loopMode,
		uint8 blendFlag, uint8 blendFrames) {
		GAME_CALL_SAFE(0x5A290, void, uintptr_t, uint32, uint32, int16, uint8, uint8, uint8)(
			motionPlayerAddr, group, index, startFrame, loopMode, blendFlag, blendFrames);
	}

	uintptr_t PlayVFX2_sub_14008BF30(uint32 effectId, uintptr_t matrixPtr, uintptr_t playerActorAddr) {
		return GAME_CALL_SAFE(0x8BF30, uintptr_t, uint32, uintptr_t, uintptr_t)(effectId, matrixPtr, playerActorAddr);
	}

	void CEfcPub_Init_sub_14008DBB0(CEfcPub_t* pub) {
		GAME_CALL_SAFE(0x8DBB0, void, CEfcPub_t*)(pub);
	}

	uintptr_t CPlWpNewVergilSword_Create_sub_14022D960(uintptr_t playerActorAddr, uint32 weaponId) {
		return GAME_CALL_SAFE(0x22D960, uintptr_t, uintptr_t, uint32)(playerActorAddr, weaponId);
	}

	void EffectArchiveLoadFile_sub_1402C04C0(byte8* archive, uint32 mode) {
		GAME_CALL_SAFE(0x2C04C0, void, byte8*, uint32)(archive, mode);
	}

	void UnlinkUIObject_sub_140326800(uintptr_t managerAddr, uintptr_t objectAddr) {
		GAME_CALL_SAFE(0x326800, void, uintptr_t, uintptr_t)(managerAddr, objectAddr);
	}

	char MarkUIObjectVisible_sub_140326C80(byte8* visibilityList, byte8* object) {
		return GAME_CALL_SAFE(0x326C80, char, byte8*, byte8*)(visibilityList, object);
	}

	bool CPlayerWeapon_IsEquipped_sub_1401FD610(uintptr_t weaponAddr) {
		return GAME_CALL_SAFE(0x1FD610, bool, uintptr_t)(weaponAddr);
	}

	void CPlayerWeapon_BuildAttachMatrix2_sub_1401FD8F0(uintptr_t weaponAddr, uintptr_t matrixPtr, uint8 pose, uint8 part) {
		GAME_CALL_SAFE(0x1FD8F0, void, uintptr_t, uintptr_t, uint8, uint8)(weaponAddr, matrixPtr, pose, part);
	}

	void CPlayerWeapon_MarkDrawn_sub_1401FDE10(uintptr_t weaponAddr) {
		GAME_CALL_SAFE(0x1FDE10, void, uintptr_t)(weaponAddr);
	}

	uintptr_t CDraw_GetInternal_sub_140089DE0(uintptr_t drawAddr) {
		return GAME_CALL_SAFE(0x89DE0, uintptr_t, uintptr_t)(drawAddr);
	}

	void CDraw_FreeBlock_sub_1400897B0(uintptr_t cdraw) {
		GAME_CALL_SAFE(0x897B0, void, uintptr_t)(cdraw);
	}

	bool CDraw_LoadModel_sub_140089960(uintptr_t cdraw, byte8* modelFile, byte8* textureFile) {
		return GAME_CALL_SAFE(0x89960, char, uintptr_t, byte8*, byte8*)(cdraw, modelFile, textureFile) != 0;
	}

	void CDraw_AttachMotion_sub_14008A000(uintptr_t cdraw, byte8* motion, uintptr_t jointPool) {
		GAME_CALL_SAFE(0x8A000, void, uintptr_t, byte8*, uintptr_t)(cdraw, motion, jointPool);
	}

	bool CDrawShadow_Register_sub_14008BC60(uintptr_t shadow, uintptr_t drawInternal, byte8* shadowFile) {
		return GAME_CALL_SAFE(0x8BC60, char, uintptr_t, uintptr_t, byte8*)(shadow, drawInternal, shadowFile) != 0;
	}

	void CDrawShadow_Free_sub_14008BC50(uintptr_t shadow) {
		GAME_CALL_SAFE(0x8BC50, void, uintptr_t)(shadow);
	}

	void CDrawInternal_EnableShadow_sub_140305D80(uintptr_t drawInternal) {
		GAME_CALL_SAFE(0x305D80, void, uintptr_t)(drawInternal);
	}

	void ClothLoadChain_sub_1402CA1D0(uintptr_t chain, uintptr_t jointPool, byte8* clothFile, uint32 index) {
		GAME_CALL_SAFE(0x2CA1D0, uint64, uintptr_t, uintptr_t, byte8*, uint32)(chain, jointPool, clothFile, index);
	}

	void ClothSetBodyLinks_sub_1402CA2F0(uintptr_t chain, uintptr_t jointPool, uintptr_t linkTable, uintptr_t modelMetadata, uint32 count) {
		GAME_CALL_SAFE(0x2CA2F0, uint64, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32)(chain, jointPool, linkTable, modelMetadata, count);
	}

	uint64 CPlSetModelEffectMode_sub_1401FCB10(byte8* actor, uint32 mode, int32 color, float param) {
		return GAME_CALL_SAFE(0x1FCB10, uint64, byte8*, uint32, int32, float)(actor, mode, color, param);
	}

	void ModelEffect_SetOverlayColor_sub_1402F6730(CDrawEffectBlock* block, uint32 rgba, float step) {
		GAME_CALL_SAFE(0x2F6730, void, CDrawEffectBlock*, uint32, float)(block, rgba, step);
	}

	void ModelEffect_CommitOverlay_sub_1402F6DA0(CDrawEffectBlock* block) {
		GAME_CALL_SAFE(0x2F6DA0, void, CDrawEffectBlock*)(block);
	}

	void ModelEffect_Clear_sub_1402F66C0(CDrawEffectBlock* block) {
		GAME_CALL_SAFE(0x2F66C0, void, CDrawEffectBlock*)(block);
	}

	void ModelHideAllJoints_sub_1402F73A0(uintptr_t modelAddr) {
		GAME_CALL_SAFE(0x2F73A0, void, uintptr_t)(modelAddr);
	}

	void ModelShowJoint_sub_1402F74E0(uintptr_t modelAddr, uint32 joint) {
		GAME_CALL_SAFE(0x2F74E0, void, uintptr_t, uint32)(modelAddr, joint);
	}

	void ModelHideJoint_sub_1402F7350(uintptr_t modelAddr, uint32 joint) {
		GAME_CALL_SAFE(0x2F7350, void, uintptr_t, uint32)(modelAddr, joint);
	}

	bool CDraw_IsLive(byte8* draw) {
		if (!draw) {
			return false;
		}
		auto vtable = *reinterpret_cast<uintptr_t*>(draw);
		if (!vtable) {
			return false;
		}
		auto fn = *reinterpret_cast<uintptr_t*>(vtable + 0x20);
		return fn && reinterpret_cast<uint8(__fastcall*)(byte8*)>(fn)(draw) == 1;
	}

	void ActorSetEntry_GetPosition(uintptr_t entry, vec4* out) {
		if (!entry) {
			return;
		}
		uintptr_t obj = entry + 0x60;
		auto vtbl = *reinterpret_cast<uintptr_t**>(obj);
		if (!vtbl) {
			return;
		}
		reinterpret_cast<void(__fastcall*)(uintptr_t, vec4*)>(vtbl[0xE0 / 8])(obj, out);
	}

	bool LockOnTarget_GetHitPoints(uintptr_t owner, float& hp, float& maxHp) {
		if (!owner) {
			return false;
		}
		bool ok = false;
		__try {
			uintptr_t obj = owner + 0x60;
			auto vtbl = *reinterpret_cast<uintptr_t**>(obj);
			if (vtbl) {
				reinterpret_cast<void(__fastcall*)(uintptr_t, float*)>(vtbl[0xC8 / 8])(obj, &hp);
				reinterpret_cast<void(__fastcall*)(uintptr_t, float*)>(vtbl[0xD0 / 8])(obj, &maxHp);
				ok = true;
			}
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			ok = false;
		}
		return ok;
	}

	void CallActorHitStyleCallback(byte8* actorAddr, const DamageData* damageData, float computedDamage, float styleWeight, float styleMultiplier, uint8 doubled) {
		if (!actorAddr || !damageData) {
			return;
		}
		uintptr_t interfaceAddr = reinterpret_cast<uintptr_t>(actorAddr) + 0x60;
		auto vtbl = *reinterpret_cast<uintptr_t**>(interfaceAddr);
		if (!vtbl) {
			return;
		}
		auto fn = reinterpret_cast<HitStyleCallback_t>(vtbl[0xB8 / 8]);
		if (fn) {
			fn(reinterpret_cast<byte8*>(interfaceAddr), damageData, computedDamage, styleWeight, styleMultiplier, doubled);
		}
	}

	void CallCollisionReceiverDamage(uintptr_t receiver, DamageData* damageData, uintptr_t actorAddr60, vec4* hitPos) {
		auto vtbl = *reinterpret_cast<uintptr_t**>(receiver);
		reinterpret_cast<void(__fastcall*)(uintptr_t, DamageData*, uintptr_t, vec4*)>(vtbl[0x10 / 8])(receiver, damageData, actorAddr60, hitPos);
	}

	byte8* GetKnownProjectileHitStyleOwner(byte8* actorAddr) {
		if (!actorAddr) {
			return nullptr;
		}
		uintptr_t interfaceAddr = reinterpret_cast<uintptr_t>(actorAddr) + 0x60;
		auto vtbl = *reinterpret_cast<uintptr_t**>(interfaceAddr);
		if (!vtbl) {
			return nullptr;
		}
		uintptr_t ownerOffset = 0;
		switch (reinterpret_cast<uintptr_t>(vtbl) - reinterpret_cast<uintptr_t>(appBaseAddr)) {
		case 0x4DCE98: ownerOffset = 0x468; break; // CPl000Shl00
		case 0x4DD048: ownerOffset = 0x948; break; // CPl000Shl01
		case 0x4DD2A0: ownerOffset = 0x4E0; break; // CPl000Shl02
		case 0x4DD480: ownerOffset = 0xDA0; break; // CPl000Shl03
		case 0x4DD640: ownerOffset = 0x160; break; // CPl000Shl04
		case 0x4DD7F8: ownerOffset = 0x4B0; break; // CPl000Shl05
		case 0x4DD9A8: ownerOffset = 0x4C8; break; // CPl000Shl06
		case 0x4DDB58: ownerOffset = 0x150; break; // CPl000Shl07
		case 0x4DDD10: ownerOffset = 0x3F0; break; // CPl000Shl08
		case 0x4DDEC0: ownerOffset = 0x450; break; // CPl000Shl09
		case 0x4DE070: ownerOffset = 0x470; break; // CPl000Shl0a
		case 0x4DE240: ownerOffset = 0x458; break; // CPl000Shl0b
		case 0x4DE5A0: ownerOffset = 0x418; break; // CPl000Shl0cICE
		case 0x4DE750: ownerOffset = 0x450; break; // CPl000Shl0d
		case 0x4DE910: ownerOffset = 0x460; break; // CPl000Shl0e
		case 0x4DEAC8: ownerOffset = 0x160; break; // CPl000Shl0f
		case 0x4DEC78: ownerOffset = 0x4C8; break; // CPl000Shl10
		case 0x4DEE28: ownerOffset = 0x540; break; // CPl021Shl00
		case 0x4DF028: ownerOffset = 0x500; break; // CPl021Shl01
		case 0x4DF1D8: ownerOffset = 0x4D0; break; // CPl021Shl02
		case 0x4DF388: ownerOffset = 0x448; break; // CPl021Shl03
		default:
			// CPl000Shl0c (0x4DE440) has a trivial/no-op style slot and is intentionally skipped.
			return nullptr;
		}
		return *reinterpret_cast<byte8**>(interfaceAddr + ownerOffset);
	}

	uint8 CollisionTestShape_sub_14005A980(void* ctx, const CollisionDataMetadata* attack, const CollisionDataMetadata* sphere, vec4* hitPos) {
		return GAME_CALL_SAFE(0x5A980, uint8, void*, const CollisionDataMetadata*, const CollisionDataMetadata*, vec4*)(ctx, attack, sphere, hitPos);
	}

	void WorkObject_Destroy(byte8* object) {
		if (!object) {
			return;
		}
		auto vtable = *reinterpret_cast<uintptr_t*>(object);
		if (!vtable) {
			return;
		}
		auto fn = *reinterpret_cast<void(__fastcall**)(byte8*)>(vtable + 0x10);
		if (fn) {
			fn(object);
		}
	}

	byte8* sCWorkManager() {
		return reinterpret_cast<byte8*>(appBaseAddr + 0xCF2520);
	}

	MoveRecord* DanteMoveTable_1405905B0() {
		return reinterpret_cast<MoveRecord*>(appBaseAddr + 0x5905B0);
	}

	YamatoAttachDef** YamatoAttachTable_14058F770() {
		return reinterpret_cast<YamatoAttachDef**>(appBaseAddr + 0x58F770);
	}

	byte8*** CPlMotionGroupTable_14058A2D0() {
		return reinterpret_cast<byte8***>(appBaseAddr + 0x58A2D0);
	}

	uintptr_t* GetActorPool() {
		return *reinterpret_cast<uintptr_t**>(appBaseAddr + 0xC90E28);
	}

	float GetSheathStyleSearchRange() {
		return *reinterpret_cast<float*>(appBaseAddr + 0x4C72D0);
	}

	uintptr_t GetSceneState() {
		return *reinterpret_cast<uintptr_t*>(appBaseAddr + 0xCF2330);
	}

	uintptr_t GetSFXContext() {
		return (uintptr_t)appBaseAddr + 0xD6DC90;
	}

	uint8 UserConfigGetVibration_sub_140037D80() {
		return GAME_CALL_SAFE(0x37D80, uint8, uintptr_t)((uintptr_t)appBaseAddr + 0x5EA130);
	}

	char GfxTextureCreate_sub_140046AF0(GfxTexture* texture) {
		return GAME_CALL_SAFE(0x46AF0, char, GfxTexture*)(texture);
	}

	void GfxTextureRelease_sub_1400465E0(GfxTexture* texture) {
		GAME_CALL_SAFE(0x465E0, void, GfxTexture*)(texture);
	}
	char Destroy_sub_1403261E0(void* work) {
		return GAME_CALL_SAFE(0x3261E0, char, void*)(work);
	}

	bool IsResourceTableLoaded_sub_1401B84B0(uintptr_t table) {
		return GAME_CALL_SAFE(0x1B84B0, bool, uintptr_t)(table);
	}

	char ReleaseResourceRequest_sub_1401B9530(uintptr_t table, ResourceRequest_t* slot) {
		return GAME_CALL_SAFE(0x1B9530, char, uintptr_t, ResourceRequest_t*)(table, slot);
	}

	using ResourceRequestPtr = ResourceRequest_t*;

	ResourceRequest_t* RequestMenuResource_sub_1401B8EA0(uintptr_t table, uint32 resourceId, uint8 flag, uint32 language) {
		return GAME_CALL_SAFE(0x1B8EA0, ResourceRequestPtr, uintptr_t, uint32, uint8, uint32)(table, resourceId, flag, language);
	}

	using Byte8Ptr = byte8*;

	byte8* CreateCUIDTitle_sub_1402BB720(ResourceRequest_t* request) {
		return GAME_CALL_SAFE(0x2BB720, Byte8Ptr, ResourceRequest_t*)(request);
	}

	void OpenYesNoPrompt_sub_1400500F0(uintptr_t session, int32 x, int32 y, uint32 textId) {
		GAME_CALL_SAFE(0x500F0, void, uintptr_t, int32, int32, uint32)(session, x, y, textId);
	}

	int32 UpdateYesNoPrompt_sub_14004FED0(uintptr_t session) {
		return GAME_CALL_SAFE(0x4FED0, int32, uintptr_t)(session);
	}

	uint32 MeasureMenuText_sub_1402F1020(uintptr_t textCtx, const char* str, int32 a3) {
		return GAME_CALL_SAFE(0x2F1020, uint32, uintptr_t, const char*, int32)(textCtx, str, a3);
	}

	int64 DrawMenuText_sub_1402F0B20(uintptr_t textCtx, const char* str, int32 x, int32 y, uint32 color,
		uint32 fontSize, uint32 shadow, char flag) {
		return GAME_CALL_SAFE(0x2F0B20, int64, uintptr_t, const char*, int32, int32, uint32, uint32, uint32, char)(
			textCtx, str, x, y, color, fontSize, shadow, flag);
	}

	int64 DrawMenuPanel_sub_1402E1140(uintptr_t list, int16 x, int16 y, int32 z, int16 width, int16 height,
		uint32 tint, uintptr_t textureHandle) {
		return GAME_CALL_SAFE(0x2E1140, int64, uintptr_t, int16, int16, int32, int16, int16, uint32, uintptr_t)(
			list, x, y, z, width, height, tint, textureHandle);
	}

	uintptr_t CreateTexturesFromTm2_sub_1403369A0(const byte8* data) {
		return GAME_CALL_SAFE(0x3369A0, uintptr_t, const byte8*)(data);
	}

	void ReleaseTextureHandle_sub_140331420(uintptr_t textureTable, uintptr_t handle) {
		GAME_CALL_SAFE(0x331420, void, uintptr_t, uintptr_t)(textureTable, handle);
	}

	uintptr_t GetSavePayload_sub_14033D740(uint32 slot) {
		return GAME_CALL_SAFE(0x33D740, uintptr_t, uint32)(slot);
	}

	uintptr_t CItemKey_Create_sub_1401B55E0(uintptr_t parentMatrix, const ItemPlacementEntry* entry) {
		return GAME_CALL_SAFE(0x1B55E0, uintptr_t, uintptr_t, const ItemPlacementEntry*)(parentMatrix, entry);
	}

}

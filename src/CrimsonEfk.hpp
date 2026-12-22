#pragma once

#include "Effekseer.h"

typedef int EffekseerHandle;
typedef unsigned long long EffekseerRefHandle;
struct ID3D11Device;
struct ID3D11DeviceContext;

namespace CrimsonEfk {
	bool EffekInit(ID3D11Device* pDevice, ID3D11DeviceContext* pContext, int windowWidth, int windowHeight);
	void EffekTerminate();
	void EffekSetRenderSize(int width, int height);

	void EffekInitRenderHook();
	void EffekDrawImgui();

	EffekseerRefHandle LoadEffect(const wchar_t* path, float scale = 1.0f);
	EffekseerRefHandle LoadEffectFromMemory(const void* data, int size, float scale = 1.0f);
	EffekseerRefHandle ReloadEffect(EffekseerRefHandle hEffect, const wchar_t* path, float scale = 1.0f);
	EffekseerRefHandle LoadEffectAutoReload(EffekseerRefHandle hEffect, const wchar_t* path, float scale = 1.0f, int checkIntervalMs = 500);

	EffekseerHandle PlayEffect(EffekseerRefHandle pEffect, float* vec3, void* player = nullptr);
	EffekseerHandle PlayEffect(EffekseerRefHandle pEffect, float x, float y, float z, void* player = nullptr, int startFrame = 0);
	EffekseerHandle PlayEffectAtMatrix(EffekseerRefHandle pEffect, float* mat44, void* player = nullptr, int startFrame = 0);
	EffekseerHandle PlayEffectWithBaseMatrix(EffekseerRefHandle pEffect, float* mat44, void* player = nullptr, int startFrame = 0, const float* localMat44 = nullptr);
	EffekseerHandle PlayEffectAtPos(EffekseerRefHandle pEffect, float* vec3, void* player = nullptr);

	// Plays a primary and alternate asset together on one timeline, switched by visibility.
	// -1 means no handle (0 is valid), TimingHandle() prefers primary regardless of visibility.
	struct EffectVariantPair {
		EffekseerHandle primary = -1;
		EffekseerHandle alternate = -1;

		bool HasHandles() const {
			return primary >= 0 || alternate >= 0;
		}

		EffekseerHandle TimingHandle() const {
			return primary >= 0 ? primary : alternate;
		}
	};

	EffectVariantPair PlayEffectVariantsAtMatrix(EffekseerRefHandle primaryRef, EffekseerRefHandle alternateRef, float* mat44, void* player = nullptr, int startFrame = 0);
	EffectVariantPair PlayEffectVariantsWithBaseMatrix(EffekseerRefHandle primaryRef, EffekseerRefHandle alternateRef, float* mat44, void* player = nullptr, int startFrame = 0, const float* localMat44 = nullptr);
	// Visibility only. Never replays, resets or pauses either variant, and hides both if either ended.
	void SetEffectVariant(const EffectVariantPair& pair, bool useAlternate, bool visible = true);
	// False once empty or any spawned member ended (both are stopped and cleared then).
	bool PruneEffectVariantPair(EffectVariantPair& pair);
	void StopEffectVariantPair(EffectVariantPair& pair);

	void SetDynamicPos(EffekseerHandle handle, float x, float y, float z);
	void SetDynamicPos(EffekseerHandle handle, float* vec3);
	void StopEffect(EffekseerHandle handle);
	void StopAllEffects();
	bool IsPlaying(EffekseerHandle handle);
	float GetEffectFrame(EffekseerHandle handle);
	void MoveEffect(EffekseerHandle handle, float x, float y, float z);
	void MoveEffect(EffekseerHandle handle, float* vec3);
	void SetMatrix(EffekseerHandle handle, Effekseer::Matrix43 mat43);
	void SetMatrix(EffekseerHandle handle, float* mat43);
	void SetMatrix(const EffectVariantPair& pair, float* mat44);
	void SetBaseMatrix(EffekseerHandle handle, float* mat44, const float* localMat44 = nullptr);
	void SetBaseMatrix(const EffectVariantPair& pair, float* mat44, const float* localMat44 = nullptr);
	void ClearEffectFollow(EffekseerHandle handle);
	void ClearEffectFollow(const EffectVariantPair& pair);
	// Constant effect authored as a one-shot with a startup fade. First play keeps the fade, restarts jump to loopStartFrame.
	// restartFrame 0 = restart when it ends, otherwise restart at that frame and let the old one fade out underneath (tail).
	struct LoopedEffect {
		EffekseerHandle current = 0;
		EffekseerHandle tail = 0;
	};
	// Call every frame while wanted. Follows mat44 rigidly through the base matrix.
	void UpdateLoopedEffect(LoopedEffect& loop, EffekseerRefHandle hEffect, float* mat44, void* player, float loopStartFrame, float restartFrame = 0.0f, const float* localMat44 = nullptr);
	void SetLoopedEffectVisible(LoopedEffect& loop, bool visible);
	void StopLoopedEffect(LoopedEffect& loop);
	void FadeOutEffect(EffekseerHandle handle, float ms);
	void FadeOutEffect(const EffectVariantPair& pair, float ms);
	void FadeOutLoopedEffect(LoopedEffect& loop, float ms);
	void SetAllColor(EffekseerHandle handle, uint32_t color);
  void SetVisible(EffekseerHandle handle, bool visible);
	void SetPlaybackSpeed(EffekseerHandle handle, float speed);
	void CaptureDepthStencilForPresent(ID3D11DeviceContext* pContext);

	void EffekRender(ID3D11DeviceContext* pContext, float deltaTime = 1.0f / 60.0f);
  void EffekRenderOnPresent(ID3D11DeviceContext* pContext);
	void EffekIncFrames();
}

//void EffekseerDrawImGui();


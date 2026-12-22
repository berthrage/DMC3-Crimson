#include "CrimsonEfk.hpp"
#include <filesystem>
#include "../Core/Core.hpp"
#include "Global.hpp"
#include "Utility/Detour.hpp"

#include <array>
#include <cassert>
#include <chrono>
#include <exception>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "EffekseerRendererDX11.h"
#include <d3d11.h>
#include <wrl/client.h>

#include "CrimsonDetours.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonSDL.hpp"
#include "Config.hpp"
#include "Speed.hpp"

// ============================================================================
// GLOBALS
// ============================================================================

static constexpr auto EFK_INSTANCES_MAX = 1000;

static float EFK_Z_NEAR = 9000.0f;
static float EFK_Z_FAR  = 1.0f;

static const float EFK_Z_NEAR_RENDER = 1.0f;
static const float EFK_Z_FAR_RENDER = 0.0f;

static int g_frame_counter_current = 0;
static int g_frame_counter_last = 0;

static std::vector<Effekseer::EffectRef> g_effects;

static std::unique_ptr<Utility::Detour_t> s_renderProcHook;
static float g_windowDimensions[2];

static int g_rt_index;

// Frame timing for consistent playback speed
static auto g_lastFrameTime = std::chrono::high_resolution_clock::now();
static float g_deltaTime = 0.0f;

// like 4th set of vector math types in the project yay
static ::Effekseer::ManagerRef g_efkManager = nullptr;
static ::EffekseerRendererDX11::RendererRef g_efkRenderer = nullptr;

static ::Effekseer::Matrix44 g_projectionMatrix;
static ::Effekseer::Matrix44 g_cameraMatrix;
static std::unordered_map<EffekseerHandle, float*> g_followMatrixPtrs;
static std::unordered_map<EffekseerHandle, float*> g_followBaseMatrixPtrs;
static std::unordered_map<EffekseerHandle, std::array<float, 16>> g_followBaseLocals;
static std::unordered_map<EffekseerHandle, float*> g_followPosPtrs;
static std::unordered_set<EffekseerRefHandle> g_warmedEffects;
static std::unordered_set<EffekseerHandle> g_activeEffectHandles;
static std::unordered_map<EffekseerHandle, float> g_handleFrames;
static std::unordered_map<EffekseerHandle, std::pair<float, float>> g_fadeOuts; // msLeft, msTotal

struct EffekHotReloadState {
    std::wstring path;
    float scale = 1.0f;
    std::filesystem::file_time_type lastWriteTime{};
    bool hasLastWriteTime = false;
    std::chrono::steady_clock::time_point nextCheckTime = (std::chrono::steady_clock::time_point::min)();
};

static std::unordered_map<EffekseerRefHandle, EffekHotReloadState> g_hotReloadStates;

// ============================================================================
// RECLASS
// ============================================================================
namespace Devil3 {

    struct Vector3 {
        float x, y, z;
        float unused;
    };
    struct Vector4 {
        float x, y, z, w;
    };

    struct Matrix4x4 {
        Vector4 col0;
        Vector4 col1;
        Vector4 col2;
        Vector4 col3;
    };

    // Created with ReClass.NET 1.2 by KN4CK3R
#pragma pack(push, r1, 1)
    class cCameraControl {
    public:
        char pad_0008[8];  // 0x0008
        Vector3 up;        // 0x0010
        float FOV;         // 0x0020
        float roll;        // 0x0024
        float unused0;     // 0x0028
        uint32_t unused1;  // 0x002C
        Matrix4x4 transform; // 0x0030
        Vector4 eye;       // 0x0070
        Vector4 lookat;    // 0x0080
        char pad_0090[32]; // 0x0090

        virtual void Function0();
        virtual void Function1();
        virtual void Function2();
        virtual void Function3();
        virtual void Function4();
        virtual void Function5();
        virtual void Function6();
        virtual void Function7();
        virtual void Function8();
        virtual void Function9();
    }; // Size: 0x00B0
    static_assert(offsetof(cCameraControl, up) == 0x0010);
    static_assert(offsetof(cCameraControl, FOV) == 0x0020);
    static_assert(offsetof(cCameraControl, roll) == 0x0024);
    static_assert(offsetof(cCameraControl, transform) == 0x0030);
    static_assert(offsetof(cCameraControl, eye) == 0x0070);
    static_assert(offsetof(cCameraControl, lookat) == 0x0080);

    class sCameraCtrlPtr {
    public:
        class cCameraControl* pCameraControl; // 0x0000
        char pad_0008[56];                    // 0x0008
    };                                        // Size: 0x0040

    class PCRenderTarget
    {
    public:
        char pad_0000[16]; //0x0000
        void* notSure1; //0x0010
        char pad_0018[16]; //0x0018
        ID3D11Texture2D* texture; //0x0028
        ID3D11ShaderResourceView* srv; //0x0030
        char pad_0038[56]; //0x0038
        class gfxTexture* gfxTexturePtr; //0x0070
        ID3D11RenderTargetView* renderTargetView; //0x0078
        ID3D11DepthStencilView* depthStencilView; //0x0080
        char pad_0088[8]; //0x0088
        uint32_t N0000008E; //0x0090
        float width; //0x0094
        float height; //0x0098
        float idk; //0x009C
        float someFloat; //0x00A0
        char pad_00A4[4]; //0x00A4
    }; //Size: 0x00A8

    class sRender
    {
    public:
        char pad_0000[8]; //0x0000
        ID3D11Device* device; //0x0008
        ID3D11DeviceContext* deviceContext; //0x0010
        IDXGISwapChain* swapChain; //0x0018
        class PCRenderTarget renderTargets[28]; //0x0020
        char pad_1280[1048]; //0x1280
    }; //Size: 0x1698

    class gfxTexture
    {
    public:
        char pad_0000[8]; //0x0000
    }; //Size: 0x0008

#pragma pack(pop, r1)
} // namespace Devil3

// ============================================================================
// INITIALIZATION
// ============================================================================

namespace CrimsonEfk {
    // NOTE(deep): not sure why we need to inherit from DistortingCallback cause
    // setting it in g_efkRenderer breaks rendering of distortion effects :shrug:
    static class Devil3DistortingCallback* g_d3DistortingCallback = nullptr;

    class Devil3DistortingCallback : public EffekseerRenderer::DistortingCallback
{
        ID3D11Device* d3dDevice {};
        ID3D11DeviceContext* d3dContext {};
        Devil3::sRender* d3Render {};

	template <typename T>
	using ComPtr = Microsoft::WRL::ComPtr<T>;
	ComPtr<ID3D11Texture2D> backgroundTexture;
	ComPtr<ID3D11ShaderResourceView> backgroundTextureView;

public:
	Devil3DistortingCallback(ID3D11Device* device, ID3D11DeviceContext* ctx)
		: d3dDevice(device), d3dContext(ctx)
	{
        assert(device);
        assert(ctx);
        d3Render = (Devil3::sRender*)(appBaseAddr + 0xC0B410);

		HRESULT hr = S_OK;

		D3D11_TEXTURE2D_DESC texture2dDesc{};
		texture2dDesc.Width  = (UINT)g_windowDimensions[0];
		texture2dDesc.Height = (UINT)g_windowDimensions[1];
		texture2dDesc.MipLevels = 1;
		texture2dDesc.ArraySize = 1;
		texture2dDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		texture2dDesc.Usage = D3D11_USAGE_DEFAULT;
		texture2dDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
		texture2dDesc.SampleDesc.Count = 1;
		texture2dDesc.SampleDesc.Quality = 0;
		hr = d3dDevice->CreateTexture2D(&texture2dDesc, nullptr, backgroundTexture.GetAddressOf());
		assert(hr == S_OK);

		D3D11_SHADER_RESOURCE_VIEW_DESC texviewDesc{};
		texviewDesc.Format = texture2dDesc.Format;
		texviewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		texviewDesc.Texture2D.MostDetailedMip = 0;
		texviewDesc.Texture2D.MipLevels = 1;
		hr = d3dDevice->CreateShaderResourceView(backgroundTexture.Get(), &texviewDesc, backgroundTextureView.GetAddressOf());
		assert(hr == S_OK);
	}

	virtual ~Devil3DistortingCallback()
	{
	}

	bool OnDistorting()
	{
        if(CopyRenderTargetToBackground(d3Render->renderTargets[0].texture)) {
			g_efkRenderer->SetBackground(backgroundTextureView.Get());
			return true;
        }
        return false;
	}

public:
	bool CopyRenderTargetToBackground(ID3D11Resource* src)
	{
        assert(d3dContext);
        assert(src);

		d3dContext->CopyResource(backgroundTexture.Get(), src);

		return true;
	}
};

    static inline Effekseer::Matrix43 Matrix43FromFloat44(float* mat44, const float* localMat44 = nullptr) {
        float combined[16];
        if (localMat44) {
            for (int row = 0; row < 4; ++row) {
                for (int col = 0; col < 4; ++col) {
                    float sum = 0.0f;
                    for (int k = 0; k < 4; ++k) {
                        sum += localMat44[row * 4 + k] * mat44[k * 4 + col];
                    }
                    combined[row * 4 + col] = sum;
                }
            }
            mat44 = combined;
        }

        Effekseer::Matrix43 mat;

        mat.Value[0][0] = mat44[0];  mat.Value[0][1] = mat44[1];  mat.Value[0][2] = mat44[2];
        mat.Value[1][0] = mat44[4];  mat.Value[1][1] = mat44[5];  mat.Value[1][2] = mat44[6];
        mat.Value[2][0] = mat44[8];  mat.Value[2][1] = mat44[9];  mat.Value[2][2] = mat44[10];

        mat.Value[3][0] = mat44[12]; mat.Value[3][1] = mat44[13]; mat.Value[3][2] = mat44[14];

        return mat;
    }

    void CaptureDepthStencilForPresent(ID3D11DeviceContext* pContext) {
        (void)pContext;
    }

    static inline void ClearTrackedMatrixPtr(EffekseerHandle handle) {
        if (handle >= 0) {
            g_followMatrixPtrs.erase(handle);
        }
    }

    static inline void ClearTrackedBaseMatrixPtr(EffekseerHandle handle) {
        if (handle >= 0) {
            g_followBaseMatrixPtrs.erase(handle);
            g_followBaseLocals.erase(handle);
        }
    }

    static inline void ClearTrackedPosPtr(EffekseerHandle handle) {
        if (handle >= 0) {
            g_followPosPtrs.erase(handle);
        }
    }

    void ClearEffectFollow(EffekseerHandle handle) {
        ClearTrackedMatrixPtr(handle);
        ClearTrackedBaseMatrixPtr(handle);
        ClearTrackedPosPtr(handle);
    }

    void ClearEffectFollow(const EffectVariantPair& pair) {
        if (pair.primary >= 0) {
            ClearEffectFollow(pair.primary);
        }
        if (pair.alternate >= 0) {
            ClearEffectFollow(pair.alternate);
        }
    }

    static inline void ApplyTrackedMatricesAtPresent() {
        if (g_efkManager == nullptr) {
            return;
        }

        for (auto it = g_followMatrixPtrs.begin(); it != g_followMatrixPtrs.end();) {
            const auto handle = it->first;
            auto mat44 = it->second;
            if (!mat44) {
                it = g_followMatrixPtrs.erase(it);
                continue;
            }

            if (!g_efkManager->Exists(handle)) {
                it = g_followMatrixPtrs.erase(it);
                continue;
            }

            Effekseer::Matrix43 mat;
            mat.Value[0][0] = mat44[0];  mat.Value[0][1] = mat44[1];  mat.Value[0][2] = mat44[2];
            mat.Value[1][0] = mat44[4];  mat.Value[1][1] = mat44[5];  mat.Value[1][2] = mat44[6];
            mat.Value[2][0] = mat44[8];  mat.Value[2][1] = mat44[9];  mat.Value[2][2] = mat44[10];
            mat.Value[3][0] = mat44[12]; mat.Value[3][1] = mat44[13]; mat.Value[3][2] = mat44[14];

            g_efkManager->SetMatrix(handle, mat);
            g_efkManager->UpdateHandle(handle, 0.0f);
            ++it;
        }

        for (auto it = g_followBaseMatrixPtrs.begin(); it != g_followBaseMatrixPtrs.end();) {
            const auto handle = it->first;
            auto mat44 = it->second;
            if (!mat44) {
                g_followBaseLocals.erase(handle);
                it = g_followBaseMatrixPtrs.erase(it);
                continue;
            }

            if (!g_efkManager->Exists(handle)) {
                g_followBaseLocals.erase(handle);
                it = g_followBaseMatrixPtrs.erase(it);
                continue;
            }

            const float* localMat44 = nullptr;
            auto local = g_followBaseLocals.find(handle);
            if (local != g_followBaseLocals.end()) {
                localMat44 = local->second.data();
            }

            g_efkManager->SetBaseMatrix(handle, Matrix43FromFloat44(mat44, localMat44));
            g_efkManager->UpdateHandle(handle, 0.0f);
            ++it;
        }

        for (auto it = g_followPosPtrs.begin(); it != g_followPosPtrs.end();) {
            const auto handle = it->first;
            if (g_followMatrixPtrs.find(handle) != g_followMatrixPtrs.end()) {
                ++it;
                continue;
            }

            auto vec3 = it->second;
            if (!vec3) {
                it = g_followPosPtrs.erase(it);
                continue;
            }

            if (!g_efkManager->Exists(handle)) {
                it = g_followPosPtrs.erase(it);
                continue;
            }

            g_efkManager->SetLocation(handle, Effekseer::Vector3D(vec3[0], vec3[1], vec3[2]));
            g_efkManager->UpdateHandle(handle, 0.0f);
            ++it;
        }
    }

    static inline void TryImmediateHandleTransformUpdate(EffekseerHandle handle) {
        if (g_efkManager == nullptr || handle < 0) {
            return;
        }

        g_efkManager->UpdateHandle(handle, 0.0f);
    }

    static inline bool IsValidEffectHandle(EffekseerRefHandle hEffect) {
        return hEffect < g_effects.size() && g_effects[hEffect] != nullptr;
    }

    bool EffekInit(ID3D11Device* pDevice, ID3D11DeviceContext* pContext, int windowWidth, int windowHeight)
    {
        if (pDevice == nullptr || pContext == nullptr)
            return false;

        g_efkManager = ::Effekseer::Manager::Create(EFK_INSTANCES_MAX);
        if (g_efkManager == nullptr)
            return false;

        auto graphicsDevice = ::EffekseerRendererDX11::CreateGraphicsDevice(pDevice, pContext);
        if (graphicsDevice == nullptr)
            return false;

        g_efkRenderer = ::EffekseerRendererDX11::Renderer::Create(graphicsDevice, EFK_INSTANCES_MAX, D3D11_COMPARISON_GREATER_EQUAL);
        if (g_efkRenderer == nullptr)
            return false;

        g_efkManager->SetSpriteRenderer(g_efkRenderer->CreateSpriteRenderer());
        g_efkManager->SetRibbonRenderer(g_efkRenderer->CreateRibbonRenderer());
        g_efkManager->SetRingRenderer(g_efkRenderer->CreateRingRenderer());
        g_efkManager->SetTrackRenderer(g_efkRenderer->CreateTrackRenderer());
        g_efkManager->SetModelRenderer(g_efkRenderer->CreateModelRenderer());

        g_efkManager->SetTextureLoader(g_efkRenderer->CreateTextureLoader());
        g_efkManager->SetModelLoader(g_efkRenderer->CreateModelLoader());
        g_efkManager->SetMaterialLoader(g_efkRenderer->CreateMaterialLoader());
        g_efkManager->SetCurveLoader(Effekseer::MakeRefPtr<Effekseer::CurveLoader>());

        g_windowDimensions[0] = windowWidth;
        g_windowDimensions[1] = windowHeight;

        auto viewerPosition = ::Effekseer::Vector3D(10.0f, 5.0f, 20.0f);
        float aspectRatio = (float)windowWidth / (float)windowHeight;

        g_projectionMatrix.PerspectiveFovRH(90.0f / 180.0f * 3.14159f, aspectRatio, 1.0f, 1000.0f);

        g_cameraMatrix.LookAtRH(viewerPosition, ::Effekseer::Vector3D(0.0f, 0.0f, 0.0f), ::Effekseer::Vector3D(0.0f, 1.0f, 0.0f));
        // for distortion
        g_d3DistortingCallback = new Devil3DistortingCallback(pDevice, pContext);
        // NOTE(deep): example has this commented out i cannot decipher what it doest
        //g_efkRenderer->SetDistortingCallback(g_d3DistortingCallback);
        return true;
    }

    void EffekSetRenderSize(int width, int height)
    {
        g_windowDimensions[0] = static_cast<float>(width);
        g_windowDimensions[1] = static_cast<float>(height);
    }

    void EffekTerminate()
    {
        CrimsonEfk::StopAllEffects();

        if (g_efkManager != nullptr) g_efkManager.Reset();
        if (g_efkRenderer != nullptr) g_efkRenderer.Reset();

        g_efkManager = nullptr;
        g_efkRenderer = nullptr;

        g_effects.clear();

        g_followMatrixPtrs.clear();
        g_followBaseMatrixPtrs.clear();
        g_followBaseLocals.clear();
        g_followPosPtrs.clear();

        g_warmedEffects.clear();
        g_hotReloadStates.clear();

        delete g_d3DistortingCallback;
    }

    // ============================================================================
    // EFFECT LOADING
    // ============================================================================

    // Effekseer uses UTF-16 :sob:
    EffekseerRefHandle LoadEffect(const wchar_t* path, float scale)
    {
        if (g_efkManager == nullptr || path == nullptr)
            return -1;

        try {
            auto effect = Effekseer::Effect::Create(g_efkManager, (const char16_t*)(path), scale);
            if (effect == nullptr) {
                Log("LoadEffect: Effect::Create returned null for '%ls'", path);
                return -1;
            }
            g_effects.push_back(std::move(effect));
            return g_effects.size() - 1;
        } catch (const std::exception& e) {
            Log("LoadEffect: exception '%s' while loading '%ls'", e.what(), path);
            return -1;
        }
    }

    EffekseerRefHandle LoadEffectFromMemory(const void* data, int size, float scale)
    {
        if (g_efkManager == nullptr || data == nullptr || size == 0)
            return -1;

        try {
            auto effect = Effekseer::Effect::Create(g_efkManager, data, size, scale);
            if (effect == nullptr) {
                Log("LoadEffectFromMemory: Effect::Create returned null");
                return -1;
            }
            g_effects.push_back(std::move(effect));
            return g_effects.size() - 1;
        } catch (const std::exception& e) {
            Log("LoadEffectFromMemory: exception '%s'", e.what());
            return -1;
        }
    }

    EffekseerRefHandle ReloadEffect(EffekseerRefHandle hEffect, const wchar_t* path, float scale)
    {
        if (g_efkManager == nullptr || path == nullptr || hEffect < 0 || hEffect >= g_effects.size()) {
            return -1;
        }

        Effekseer::EffectRef reloaded;
        try {
            reloaded = Effekseer::Effect::Create(g_efkManager, (const char16_t*)(path), scale);
        } catch (const std::exception& e) {
            Log("ReloadEffect: exception '%s' while reloading '%ls'", e.what(), path);
            return hEffect;
        }

        if (reloaded == nullptr) {
            return hEffect;
        }

        g_effects[hEffect] = reloaded;
        g_warmedEffects.erase(hEffect);

        return hEffect;
    }

    EffekseerRefHandle LoadEffectAutoReload(EffekseerRefHandle hEffect, const wchar_t* path, float scale, int checkIntervalMs)
    {
        if (g_efkManager == nullptr || path == nullptr) {
            return -1;
        }

        const auto now = std::chrono::steady_clock::now();
        const auto interval = std::chrono::milliseconds(checkIntervalMs < 0 ? 0 : checkIntervalMs);

        if (hEffect < 0 || hEffect >= g_effects.size()) {
            hEffect = LoadEffect(path, scale);
            if (hEffect < 0) {
                return -1;
            }

            EffekHotReloadState state{};
            state.path = path;
            state.scale = scale;
            state.nextCheckTime = now;

            std::error_code errorCode;
            const auto currentWriteTime = std::filesystem::last_write_time(path, errorCode);
            if (!errorCode) {
                state.lastWriteTime = currentWriteTime;
                state.hasLastWriteTime = true;
            }

            g_hotReloadStates[hEffect] = state;
            return hEffect;
        }

        auto& state = g_hotReloadStates[hEffect];
        if (state.path.empty() || state.path != path || state.scale != scale) {
            state.path = path;
            state.scale = scale;
            state.hasLastWriteTime = false;
            state.nextCheckTime = now;
        }

        // Only check for file changes if we're past the check interval
        if (now >= state.nextCheckTime) {
            state.nextCheckTime = now + interval;

            std::error_code errorCode;
            const auto currentWriteTime = std::filesystem::last_write_time(path, errorCode);
            if (!errorCode) {
                if (!state.hasLastWriteTime) {
                    state.lastWriteTime = currentWriteTime;
                    state.hasLastWriteTime = true;
                }
                else if (currentWriteTime != state.lastWriteTime) {
                    const auto reloadedHandle = ReloadEffect(hEffect, path, scale);
                    if (reloadedHandle >= 0) {
                        hEffect = reloadedHandle;
                    }
                    state.lastWriteTime = currentWriteTime;
                }
            }
        }

        return hEffect;
    }

    // ============================================================================
    // EFFECT PLAYBACK
    // ============================================================================

    EffekseerHandle PlayEffect(EffekseerRefHandle hEffect, float x, float y, float z, void* player, int startFrame) {
        (void)player;

        if (g_efkManager == nullptr || !IsValidEffectHandle(hEffect)) {
            return -1;
        }

        const auto handle = g_efkManager->Play(g_effects[hEffect], Effekseer::Vector3D(x, y, z), startFrame);
        if (handle >= 0) {
            ClearTrackedMatrixPtr(handle);
            ClearTrackedBaseMatrixPtr(handle);
            ClearTrackedPosPtr(handle);
            g_activeEffectHandles.insert(handle);
            g_handleFrames[handle] = (float)startFrame;
        }
        return handle;
    }

    EffekseerHandle PlayEffect(EffekseerRefHandle hEffect, float* vec3, void* player) {
        return PlayEffect(hEffect, vec3[0], vec3[1], vec3[2], player);
    }

    EffekseerHandle PlayEffectAtMatrix(EffekseerRefHandle hEffect, float* mat44, void* player, int startFrame) {
        if (g_efkManager == nullptr || !IsValidEffectHandle(hEffect) || mat44 == nullptr) {
            return -1;
        }

        auto mat = Matrix43FromFloat44(mat44);

        // One-time warmup to avoid first-use transform oddities.
        if (g_warmedEffects.find(hEffect) == g_warmedEffects.end()) {
            auto warmHandle = PlayEffect(hEffect, mat44[12], mat44[13], mat44[14], player);
            if (warmHandle >= 0) {
                g_efkManager->SetMatrix(warmHandle, mat);
                g_efkManager->UpdateHandle(warmHandle, 0.0f);
                g_efkManager->StopEffect(warmHandle);
            }
            g_warmedEffects.insert(hEffect);
        }

        auto handle = PlayEffect(hEffect, mat44[12], mat44[13], mat44[14], player, startFrame);
        if (handle < 0) {
            return handle;
        }

        g_efkManager->SetMatrix(handle, mat);

        g_followMatrixPtrs[handle] = mat44;
        g_followBaseMatrixPtrs.erase(handle);
        g_followBaseLocals.erase(handle);
        g_followPosPtrs.erase(handle);

        // Apply immediately so first visible frame has the intended transform.
        g_efkManager->UpdateHandle(handle, 0.0f);

        return handle;
    }

    EffekseerHandle PlayEffectWithBaseMatrix(EffekseerRefHandle hEffect, float* mat44, void* player, int startFrame, const float* localMat44) {
        if (g_efkManager == nullptr || !IsValidEffectHandle(hEffect) || mat44 == nullptr) {
            return -1;
        }

        // Plays at the origin and moves the whole effect, so pre-rolled/world-space particles don't get left behind.
        auto handle = PlayEffect(hEffect, 0.0f, 0.0f, 0.0f, player, startFrame);
        if (handle < 0) {
            return handle;
        }

        g_efkManager->SetBaseMatrix(handle, Matrix43FromFloat44(mat44, localMat44));

        g_followBaseMatrixPtrs[handle] = mat44;
        if (localMat44) {
            std::array<float, 16> local{};
            for (int i = 0; i < 16; ++i) {
                local[i] = localMat44[i];
            }
            g_followBaseLocals[handle] = local;
        } else {
            g_followBaseLocals.erase(handle);
        }
        g_followMatrixPtrs.erase(handle);
        g_followPosPtrs.erase(handle);

        g_efkManager->UpdateHandle(handle, 0.0f);

        return handle;
    }

    EffekseerHandle PlayEffectAtPos(EffekseerRefHandle hEffect, float* vec3, void* player) {
        if (g_efkManager == nullptr || !IsValidEffectHandle(hEffect) || vec3 == nullptr) {
            return -1;
        }

        auto handle = PlayEffect(hEffect, vec3[0], vec3[1], vec3[2], player);
        if (handle < 0) {
            return handle;
        }

        g_efkManager->SetLocation(handle, Effekseer::Vector3D(vec3[0], vec3[1], vec3[2]));

        g_followMatrixPtrs.erase(handle);
        g_followBaseMatrixPtrs.erase(handle);
        g_followBaseLocals.erase(handle);
        g_followPosPtrs[handle] = vec3;

        g_efkManager->UpdateHandle(handle, 0.0f);

        return handle;
    }

    static inline bool IsEffectVariantPairExpired(const EffectVariantPair& pair) {
        return (pair.primary >= 0 && !IsPlaying(pair.primary)) ||
            (pair.alternate >= 0 && !IsPlaying(pair.alternate));
    }

    static EffectVariantPair PlayEffectVariants(EffekseerRefHandle primaryRef, EffekseerRefHandle alternateRef, bool baseMatrix,
        float* mat44, void* player, int startFrame, const float* localMat44) {
        EffectVariantPair pair;
        if (g_efkManager == nullptr || mat44 == nullptr) {
            return pair;
        }

        const bool primaryValid = IsValidEffectHandle(primaryRef);
        const bool alternateValid = IsValidEffectHandle(alternateRef);
        if (primaryValid) {
            pair.primary = baseMatrix
                ? PlayEffectWithBaseMatrix(primaryRef, mat44, player, startFrame, localMat44)
                : PlayEffectAtMatrix(primaryRef, mat44, player, startFrame);
        }
        if (alternateValid) {
            pair.alternate = baseMatrix
                ? PlayEffectWithBaseMatrix(alternateRef, mat44, player, startFrame, localMat44)
                : PlayEffectAtMatrix(alternateRef, mat44, player, startFrame);
        }

        if (primaryValid && pair.primary < 0) {
            Log("PlayEffectVariants: primary asset %llX failed to spawn", static_cast<unsigned long long>(primaryRef));
        }
        if (alternateValid && pair.alternate < 0) {
            Log("PlayEffectVariants: alternate asset %llX failed to spawn", static_cast<unsigned long long>(alternateRef));
        }

        // Both run hidden until SetEffectVariant picks the visible one.
        if (pair.primary >= 0) {
            SetVisible(pair.primary, false);
        }
        if (pair.alternate >= 0) {
            SetVisible(pair.alternate, false);
        }
        return pair;
    }

    EffectVariantPair PlayEffectVariantsAtMatrix(EffekseerRefHandle primaryRef, EffekseerRefHandle alternateRef, float* mat44, void* player, int startFrame) {
        return PlayEffectVariants(primaryRef, alternateRef, false, mat44, player, startFrame, nullptr);
    }

    EffectVariantPair PlayEffectVariantsWithBaseMatrix(EffekseerRefHandle primaryRef, EffekseerRefHandle alternateRef, float* mat44, void* player, int startFrame, const float* localMat44) {
        return PlayEffectVariants(primaryRef, alternateRef, true, mat44, player, startFrame, localMat44);
    }

    void SetEffectVariant(const EffectVariantPair& pair, bool useAlternate, bool visible) {
        const bool show = visible && !IsEffectVariantPairExpired(pair);
        if (pair.primary >= 0) {
            SetVisible(pair.primary, show && (pair.alternate < 0 || !useAlternate));
        }
        if (pair.alternate >= 0) {
            SetVisible(pair.alternate, show && (pair.primary < 0 || useAlternate));
        }
    }

    void StopEffectVariantPair(EffectVariantPair& pair) {
        if (pair.primary >= 0) {
            StopEffect(pair.primary);
            pair.primary = -1;
        }
        if (pair.alternate >= 0) {
            StopEffect(pair.alternate);
            pair.alternate = -1;
        }
    }

    bool PruneEffectVariantPair(EffectVariantPair& pair) {
        if (!pair.HasHandles()) {
            return false;
        }
        if (IsEffectVariantPairExpired(pair)) {
            StopEffectVariantPair(pair);
            return false;
        }
        return true;
    }

    void SetDynamicPos(EffekseerHandle handle, float x, float y, float z) {
        if (g_efkManager != nullptr && handle >= 0) {
            g_efkManager->SetDynamicInput(handle, 0, x);
            g_efkManager->SetDynamicInput(handle, 1, y);
            g_efkManager->SetDynamicInput(handle, 2, z);
            TryImmediateHandleTransformUpdate(handle);
        }
    }

    void SetDynamicPos(EffekseerHandle handle, float* vec3) {
        SetDynamicPos(handle, vec3[0], vec3[1], vec3[2]);
    }

    void StopEffect(EffekseerHandle handle) {
        if (g_efkManager != nullptr && handle >= 0) {
            // Immediately hide the effect so it disappears visually,
            // even though the manager's GoingToStop/IsRemoving flags
            // won't be processed until the next Flip() -> ExecuteEvents().
            SetVisible(handle, false);

            g_efkManager->StopEffect(handle);
            ClearEffectFollow(handle);
            g_activeEffectHandles.erase(handle);
            g_handleFrames.erase(handle);
            g_fadeOuts.erase(handle);
        }
    }

    void StopAllEffects() {
        if (g_efkManager != nullptr) {
            g_efkManager->StopAllEffects();
        }

        g_followMatrixPtrs.clear();
        g_followBaseMatrixPtrs.clear();
        g_followBaseLocals.clear();
        g_followPosPtrs.clear();
        g_activeEffectHandles.clear();
        g_handleFrames.clear();
        g_fadeOuts.clear();
    }

    bool IsPlaying(EffekseerHandle handle) {
        if (g_efkManager == nullptr || handle < 0) {
            return false;
        }

        return g_efkManager->Exists(handle);
    }

    float GetEffectFrame(EffekseerHandle handle) {
        auto it = g_handleFrames.find(handle);
        return (it != g_handleFrames.end()) ? it->second : -1.0f;
    }

    void MoveEffect(EffekseerHandle handle, float x, float y, float z) {
        if (g_efkManager != nullptr && handle >= 0) {
            g_efkManager->SetLocation(handle, Effekseer::Vector3D(x, y, z));
            ClearTrackedMatrixPtr(handle);
            ClearTrackedBaseMatrixPtr(handle);
            ClearTrackedPosPtr(handle);
            TryImmediateHandleTransformUpdate(handle);
        }
    }

    void MoveEffect(EffekseerHandle handle, float* vec3) {
        if (g_efkManager != nullptr && handle >= 0) {
            g_efkManager->SetLocation(handle, Effekseer::Vector3D(vec3[0], vec3[1], vec3[2]));
            ClearTrackedMatrixPtr(handle);
            ClearTrackedBaseMatrixPtr(handle);
            g_followPosPtrs[handle] = vec3;
            TryImmediateHandleTransformUpdate(handle);
        }
    }

    void SetMatrix(EffekseerHandle handle, Effekseer::Matrix43 mat43) {
        if (g_efkManager != nullptr && handle >= 0) {
            g_efkManager->SetMatrix(handle, mat43);
            ClearTrackedMatrixPtr(handle);
            ClearTrackedBaseMatrixPtr(handle);
            ClearTrackedPosPtr(handle);
            TryImmediateHandleTransformUpdate(handle);
        }
    }

	void SetMatrix(EffekseerHandle handle, float* mat44) {
		if (g_efkManager == nullptr || handle < 0 || mat44 == nullptr) {
			return;
		}

		if (!g_efkManager->Exists(handle)) {
			ClearTrackedMatrixPtr(handle);
			ClearTrackedBaseMatrixPtr(handle);
			ClearTrackedPosPtr(handle);
			return;
		}

		Effekseer::Matrix43 mat = Matrix43FromFloat44(mat44);
		g_efkManager->SetMatrix(handle, mat);

		// Persistent follow at present-time.
		g_followMatrixPtrs[handle] = mat44;
		g_followBaseMatrixPtrs.erase(handle);
		g_followBaseLocals.erase(handle);
		g_followPosPtrs.erase(handle);

		TryImmediateHandleTransformUpdate(handle);
	}

	void SetMatrix(const EffectVariantPair& pair, float* mat44) {
		if (pair.primary >= 0) {
			SetMatrix(pair.primary, mat44);
		}
		if (pair.alternate >= 0) {
			SetMatrix(pair.alternate, mat44);
		}
	}

	void SetBaseMatrix(EffekseerHandle handle, float* mat44, const float* localMat44) {
		if (g_efkManager == nullptr || handle < 0 || mat44 == nullptr) {
			return;
		}

		if (!g_efkManager->Exists(handle)) {
			ClearTrackedMatrixPtr(handle);
			ClearTrackedBaseMatrixPtr(handle);
			ClearTrackedPosPtr(handle);
			return;
		}

		Effekseer::Matrix43 mat = Matrix43FromFloat44(mat44, localMat44);
		g_efkManager->SetBaseMatrix(handle, mat);

		// Persistent follow at present-time.
		g_followBaseMatrixPtrs[handle] = mat44;
		if (localMat44) {
			std::array<float, 16> local{};
			for (int i = 0; i < 16; ++i) {
				local[i] = localMat44[i];
			}
			g_followBaseLocals[handle] = local;
		} else {
			g_followBaseLocals.erase(handle);
		}
		g_followMatrixPtrs.erase(handle);
		g_followPosPtrs.erase(handle);

		TryImmediateHandleTransformUpdate(handle);
	}

	void SetBaseMatrix(const EffectVariantPair& pair, float* mat44, const float* localMat44) {
		if (pair.primary >= 0) {
			SetBaseMatrix(pair.primary, mat44, localMat44);
		}
		if (pair.alternate >= 0) {
			SetBaseMatrix(pair.alternate, mat44, localMat44);
		}
	}

    static void StopAndClear(EffekseerHandle& h) {
        if (h) {
            StopEffect(h);
            h = 0;
        }
    }

    void UpdateLoopedEffect(LoopedEffect& loop, EffekseerRefHandle hEffect, float* mat44, void* player, float loopStartFrame, float restartFrame, const float* localMat44) {
        const bool hasEffect = IsValidEffectHandle(hEffect);
        if (!loop.current) {
            if (mat44 && hasEffect) {
                auto h = PlayEffectWithBaseMatrix(hEffect, mat44, player, 0, localMat44);
                loop.current = h >= 0 ? h : 0;
            }
        } else {
            const bool ended = !IsPlaying(loop.current);
            const bool restart = ended || (restartFrame > 0.0f && GetEffectFrame(loop.current) >= restartFrame);
            if (restart && mat44 && hasEffect) {
                StopAndClear(loop.tail);
                if (ended) {
                    StopAndClear(loop.current);
                } else {
                    loop.tail = loop.current; // old one keeps fading out underneath
                    loop.current = 0;
                }
                auto h = PlayEffectWithBaseMatrix(hEffect, mat44, player, (int)loopStartFrame, localMat44);
                loop.current = h >= 0 ? h : 0;
            }
        }

        if (loop.tail && !IsPlaying(loop.tail)) {
            loop.tail = 0;
        }
        if (mat44) {
            if (loop.current) {
                SetBaseMatrix(loop.current, mat44, localMat44);
            }
            if (loop.tail) {
                SetBaseMatrix(loop.tail, mat44, localMat44);
            }
        }
    }

    void SetLoopedEffectVisible(LoopedEffect& loop, bool visible) {
        if (loop.current) {
            SetVisible(loop.current, visible);
        }
        if (loop.tail) {
            SetVisible(loop.tail, visible);
        }
    }

    void StopLoopedEffect(LoopedEffect& loop) {
        StopAndClear(loop.current);
        StopAndClear(loop.tail);
    }

    void FadeOutEffect(EffekseerHandle handle, float ms) {
        if (g_efkManager == nullptr || handle < 0 || !g_efkManager->Exists(handle)) {
            return;
        }
        if (ms <= 0.0f) {
            StopEffect(handle);
            return;
        }
        g_fadeOuts.emplace(handle, std::make_pair(ms, ms));
    }

    void FadeOutEffect(const EffectVariantPair& pair, float ms) {
        if (pair.primary >= 0) {
            FadeOutEffect(pair.primary, ms);
        }
        if (pair.alternate >= 0) {
            FadeOutEffect(pair.alternate, ms);
        }
    }

    void FadeOutLoopedEffect(LoopedEffect& loop, float ms) {
        if (loop.current) {
            FadeOutEffect(loop.current, ms);
        }
        if (loop.tail) {
            FadeOutEffect(loop.tail, ms);
        }
        loop.current = 0;
        loop.tail = 0;
    }

    void SetAllColor(EffekseerHandle handle, uint32_t color) {
        if (g_efkManager != nullptr && handle >= 0) {
            uint8_t r = color & 0xFF;
            uint8_t g = (color >> 8) & 0xFF;
            uint8_t b = (color >> 16) & 0xFF;
            uint8_t a = (color >> 24) & 0xFF;
            g_efkManager->SetAllColor(handle, Effekseer::Color(r, g, b, a));
        }
    }

    void SetVisible(EffekseerHandle handle, bool visible) {
        if (g_efkManager != nullptr && handle >= 0) {
            g_efkManager->SetShown(handle, visible);
        }
    }

    void SetPlaybackSpeed(EffekseerHandle handle, float speed) {
        if (g_efkManager != nullptr && handle >= 0) {
            g_efkManager->SetSpeed(handle, speed);
        }
    }

    // ============================================================================
    // CAMERA SETUP
    // ============================================================================

	void EffekseerSetDevil3Camera(Devil3::cCameraControl* devil3cam) {
		auto& cameraData = *reinterpret_cast<CameraData*>(devil3cam);
		const float fovY = devil3cam->FOV;

		float aspectRatio = (float)g_windowDimensions[0] / (float)g_windowDimensions[1];

		// Calculate camera distance from lookat point
		float dx = devil3cam->eye.x - devil3cam->lookat.x;
		float dy = devil3cam->eye.y - devil3cam->lookat.y;
		float dz = devil3cam->eye.z - devil3cam->lookat.z;
		float camDistance = sqrtf(dx * dx + dy * dy + dz * dz);

		// Adjust near/far based on camera distance
		float dynamicNear = camDistance * 30.0f;  // Estimated multiplier
		float dynamicFar = 1.0f;

		g_projectionMatrix.PerspectiveFovRH(fovY, aspectRatio, dynamicNear, dynamicFar);

		auto viewerPosition = ::Effekseer::Vector3D(devil3cam->eye.x, devil3cam->eye.y, devil3cam->eye.z);
		auto targetPosition = ::Effekseer::Vector3D(devil3cam->lookat.x, devil3cam->lookat.y, devil3cam->lookat.z);
		auto cameraUp = ::Effekseer::Vector3D(devil3cam->up.x, devil3cam->up.y, devil3cam->up.z);
		g_cameraMatrix.LookAtRH(viewerPosition, targetPosition, cameraUp);
	}

    // ============================================================================
    // RENDERING
    // ============================================================================

    void EffekRender(ID3D11DeviceContext* pContext, float deltaTime)
    {
        if (g_efkManager == nullptr || g_efkRenderer == nullptr) {
            return;
        }

        static Devil3::sCameraCtrlPtr* staticCameraCtrlPtr = (Devil3::sCameraCtrlPtr*)(appBaseAddr + 0xC8FBD0);
        if (staticCameraCtrlPtr->pCameraControl) {
            EffekseerSetDevil3Camera(staticCameraCtrlPtr->pCameraControl);
        }
        //THIS WAS THE CODE ADDED BY HITCH TO STOP A CRASH REMOVE IT IF YOU WANT TO FIX THIS SHIT PROPERLY OR WHATEVER
        if (staticCameraCtrlPtr->pCameraControl == nullptr)
            return;
        //I LITERALLY JUST ADDED A NULLPTR CHECK THAT WAS IT NORMAL CODE RESUMES

#if 0
        Devil3::sRender* render = (Devil3::sRender*)0x140C0B410;
        ID3D11RenderTargetView* pRTV = nullptr;
        ID3D11DepthStencilView* pDSV = nullptr;
        pDSV = render->renderTargets[g_rt_index].depthStencilView;
        pRTV = render->renderTargets[g_rt_index].renderTargetView;

        if (pRTV == nullptr || pDSV == nullptr)
        {
            if (pRTV) pRTV->Release();
            if (pDSV) pDSV->Release();
            return;
        }
        pDSV->AddRef();
        pRTV->AddRef();

        pContext->OMSetRenderTargets(1, &pRTV, NULL);

        ID3D11DepthStencilView* pGameDSV = pDSV;
        ID3D11DepthStencilState* pDepthState = nullptr;
        D3D11_DEPTH_STENCIL_DESC dsDesc = {};
        dsDesc.DepthEnable = TRUE;
        dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        dsDesc.DepthFunc = D3D11_COMPARISON_GREATER_EQUAL;
        dsDesc.StencilEnable = FALSE;
        render->device->CreateDepthStencilState(&dsDesc, &pDepthState);
        render->deviceContext->OMSetDepthStencilState(pDepthState, 0);
#endif
        // NOTE(deep): copypasted from Efk Distortion example - not sure if this is required
        Effekseer::Manager::LayerParameter layerParameter;
        layerParameter.ViewerPosition.X = staticCameraCtrlPtr->pCameraControl->eye.x;
        layerParameter.ViewerPosition.Y = staticCameraCtrlPtr->pCameraControl->eye.y;
        layerParameter.ViewerPosition.Z = staticCameraCtrlPtr->pCameraControl->eye.z;
        g_efkManager->SetLayerParameter(0, layerParameter);

      float gameSpeed = (g_scene != SCENE::CUTSCENE)
            ? (IsTurbo() ? activeCrimsonGameplay.Cheats.Speed.turboGame : activeCrimsonGameplay.Cheats.Speed.defaultGame)
            : activeCrimsonGameplay.Cheats.Speed.defaultGame;
        float adjustedSpeed = gameSpeed;

		Effekseer::Manager::UpdateParameter updateParam;
		updateParam.DeltaFrame = (deltaTime * 60.0f) * adjustedSpeed;
		updateParam.SyncUpdate = true;
		g_efkManager->Update(updateParam);
        for (auto handle : g_activeEffectHandles) {
            if (!g_efkManager->GetPaused(handle)) {
                g_handleFrames[handle] += updateParam.DeltaFrame * g_efkManager->GetSpeed(handle);
            }
        }
        // Fading handles keep their present-time matrix follow, the fade ticks here so callers can bail early.
        std::vector<EffekseerHandle> fadeStops;
        for (auto it = g_fadeOuts.begin(); it != g_fadeOuts.end();) {
            const auto handle = it->first;
            if (!g_efkManager->Exists(handle)) {
                it = g_fadeOuts.erase(it);
                continue;
            }
            if (!g_efkManager->GetPaused(handle)) {
                it->second.first -= updateParam.DeltaFrame * (1000.0f / 60.0f);
            }
            if (it->second.first <= 0.0f) {
                fadeStops.push_back(handle);
                it = g_fadeOuts.erase(it);
                continue;
            }
            const uint32_t alpha = (uint32_t)(255.0f * it->second.first / it->second.second);
            SetAllColor(handle, 0x00FFFFFFu | (alpha << 24));
            ++it;
        }
        for (auto handle : fadeStops) {
            StopEffect(handle);
        }
		CrimsonSDL::AdvanceDimensionSlashAudio(updateParam.DeltaFrame);

        for (auto it = g_activeEffectHandles.begin(); it != g_activeEffectHandles.end();) {
            if (!g_efkManager->Exists(*it)) {
                g_handleFrames.erase(*it);
                it = g_activeEffectHandles.erase(it);
            }
            else {
                ++it;
            }
        }

		static float g_time = 0.0f;
		g_time += deltaTime * (adjustedSpeed);
		g_efkRenderer->SetTime(g_time);

        g_efkRenderer->SetProjectionMatrix(g_projectionMatrix);
        g_efkRenderer->SetCameraMatrix(g_cameraMatrix);
        // NOTE(deep): rendering with distortion needs to split rendering in two steps
        // render back
        {
            g_efkRenderer->BeginRendering();

            Effekseer::Manager::DrawParameter drawParam;
            drawParam.ZNear = EFK_Z_NEAR_RENDER;
            drawParam.ZFar = EFK_Z_FAR_RENDER;
            drawParam.ViewProjectionMatrix = g_efkRenderer->GetCameraProjectionMatrix();

            g_efkManager->DrawBack(drawParam);

            g_efkRenderer->EndRendering();
        }
        // distort
        {
            g_d3DistortingCallback->OnDistorting();
        }
        // draw front
        {
            g_efkRenderer->BeginRendering();

            Effekseer::Manager::DrawParameter drawParam;
            drawParam.ZNear = EFK_Z_NEAR_RENDER;
            drawParam.ZFar = EFK_Z_FAR_RENDER;
            drawParam.ViewProjectionMatrix = g_efkRenderer->GetCameraProjectionMatrix();

            g_efkManager->DrawFront(drawParam);

            g_efkRenderer->EndRendering();
        }

#if 0
        pContext->OMSetRenderTargets(1, &pRTV, pGameDSV);

        if (pRTV) pRTV->Release();
        if (pDSV) pDSV->Release();
#endif
    }


    void EffekseerTestSpawn(EffekseerRefHandle hEffect, float x, float y, float z) {
        Effekseer::Handle h = CrimsonEfk::PlayEffect(hEffect, x, y, z);
    }


    class cDraw
    {
    public:
        char pad_0000[16]; //0x0000
        bool b0; //0x0010
        char pad_0011[7]; //0x0011
        bool b1; //0x0018
        bool b2; //0x0019
        char pad_001A[14]; //0x001A
        uint32_t ass; //0x0028
        char pad_002C[2068]; //0x002C
    }; //Size: 0x0840

    std::vector<cDraw*> g_rtities;
    char imgoo_buffer[9999];
    static int effect_id = 4;
    void EffekDrawImgui()
    {
        static bool pressed = false;
        //static EffekseerEffect* ass = EffekseerLoadEffect(L"Sample\\01_Pierre01\\Lightning.efkefc", 6.0f);
        static EffekseerRefHandle ass = LoadEffect(L"Sample\\00_Basic\\Simple_Distortion.efkefc", 40.0f);

		if (ImGui::CollapsingHeader("Camera Debug")) {
			static Devil3::sCameraCtrlPtr* staticCameraCtrlPtr = (Devil3::sCameraCtrlPtr*)(appBaseAddr + 0xC8FBD0);
			if (staticCameraCtrlPtr->pCameraControl) {
				auto cam = staticCameraCtrlPtr->pCameraControl;
				ImGui::Text("Eye: %.2f, %.2f, %.2f", cam->eye.x, cam->eye.y, cam->eye.z);
				ImGui::Text("LookAt: %.2f, %.2f, %.2f", cam->lookat.x, cam->lookat.y, cam->lookat.z);
				ImGui::Text("Up: %.2f, %.2f, %.2f", cam->up.x, cam->up.y, cam->up.z);
				ImGui::Text("FOV: %.2f, Roll: %.2f", cam->FOV, cam->roll);

				if (ImGui::TreeNode("Transform Matrix")) {
					auto& t = cam->transform;
					ImGui::Text("%.2f %.2f %.2f %.2f", t.col0.x, t.col0.y, t.col0.z, t.col0.w);
					ImGui::Text("%.2f %.2f %.2f %.2f", t.col1.x, t.col1.y, t.col1.z, t.col1.w);
					ImGui::Text("%.2f %.2f %.2f %.2f", t.col2.x, t.col2.y, t.col2.z, t.col2.w);
					ImGui::Text("%.2f %.2f %.2f %.2f", t.col3.x, t.col3.y, t.col3.z, t.col3.w);
					ImGui::TreePop();
				}
			}
		}
        //static EffekseerEffect* ass = EffekseerLoadEffect(L"Sample\\00_Basic\\Laser01.efkefc");
        if (ImGui::Button("Load test effect")) {

            pressed = true;
        }
        if (pressed && (g_frame_counter_current % 120 == 0)) {
            vec3 position{};
            auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
            if (!pool_10222 || !pool_10222[3]) {
                position.x = 0.0f; position.y = 0.1f, position.z = 0.0f;
            }
            if (pool_10222) {
                auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
                if (mainActorData) {
                    position.x = mainActorData.position.x;
                    position.y = mainActorData.position.y;
                    position.z = mainActorData.position.z;
                }
            }

            EffekseerTestSpawn(ass, position.x, position.y, position.z - 80.0f);

        }
//         ImGui::SliderInt("RtIndex:", &g_rt_index, 0, 28);
//         ImGui::SliderInt("effect_id", &effect_id, 0, 255);
//         // Capture current render target and depth buffer from game
//         Devil3::sRender* render = reinterpret_cast<Devil3::sRender*>(0x140C0B410);
//         if (render) {
//             ID3D11RenderTargetView* pRTV = nullptr;
//             ID3D11DepthStencilView* pDSV = nullptr;
//             pDSV = render->renderTargets[g_rt_index].depthStencilView;
//             pRTV = render->renderTargets[g_rt_index].renderTargetView;
// 
//             ImGui::Text("pDSV: %p", pDSV);
//             ImGui::Text("pRTV: %p", pRTV);
//         }
//      ImGui::InputFloat("znear:", &EFK_Z_NEAR, -1000.0f, 40000.0f, "%.3f");
//      ImGui::InputFloat("zfar:", &EFK_Z_FAR, -1000.0f, 1000.0f, "%.3f");
//      ImGui::SliderFloat("znear_render:", &EFK_Z_NEAR_RENDER, -1000.0f, 1000.0f, "%.3f");
//      ImGui::SliderFloat("zfar_render:", &EFK_Z_FAR_RENDER, -1000.0f, 1000.0f, "%.3f");

        ImGui::InputTextMultiline("ass", imgoo_buffer, sizeof(imgoo_buffer));
        if (ImGui::Button("parse rttit")) {
            char* line = strtok((char*)imgoo_buffer, "\n");

            while (line != NULL)
            {
                // Skip "0x" prefix if present
                char* hexStr = line;
                if (strncmp(line, "0x", 2) == 0)
                    hexStr = line + 2;

                // Parse hex value
                unsigned long long value = strtoull(hexStr, NULL, 16);

                //printf("Parsed: 0x%lX = %lu\n", value, value);

                g_rtities.push_back((cDraw*)value);

                line = strtok(NULL, "\n");
            }
        }
        for (auto& rtit : g_rtities) {
            ImGui::PushID(&rtit->ass);
            ImGui::Text("%p", rtit);
            ImGui::Checkbox("b0", &rtit->b0); ImGui::SameLine();
            ImGui::Checkbox("b1", &rtit->b1); ImGui::SameLine();
            ImGui::Checkbox("b2", &rtit->b2); ImGui::SameLine();
            ImGui::PopID();
        }
    }


    void EffekIncFrames() {
        g_frame_counter_current += 1;
    }

    void EffekRenderOnPresent(ID3D11DeviceContext* pContext) {
        (void)pContext;
    }



    // Wraps the REF-tag call in ExecuteDisplayList_sub_140029880. PtclLinkLayerEndPacket_sub_140312CF0 links a
    // ZBUF reset packet into the last particle depth bucket every frame, so its data block marks the end of the
    // particle layer even when the game draws no particles.
    static void __fastcall RenderPassDriverHook(unsigned int qwc, byte8* data) {
        typedef void(__fastcall* RenderPassDriver_t)(unsigned int, byte8*);
        static auto original = (RenderPassDriver_t)(appBaseAddr + 0x32CD0); // RenderPassDriver_sub_140032CD0
        original(qwc, data);

        auto particleLayerEndPacket = *reinterpret_cast<byte8**>(appBaseAddr + 0x5D9EA0); // pPtclLayerEndPacket_1405D9EA0
        if (data != particleLayerEndPacket || g_frame_counter_current == g_frame_counter_last) {
            return;
        }

        CrimsonGameplay::RefreshJdcScabbardEffects();
        ApplyTrackedMatricesAtPresent();

        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float> elapsed = currentTime - g_lastFrameTime;
        g_deltaTime = elapsed.count();
        g_lastFrameTime = currentTime;
        auto render = reinterpret_cast<Devil3::sRender*>(appBaseAddr + 0xC0B410);
        CrimsonEfk::EffekRender(render->deviceContext, g_deltaTime);
        g_frame_counter_last = g_frame_counter_current;
    }

#if 0
    static __int64 __fastcall D3D11_DrawIndexed_sub_1400425B0(
        Devil3::sRender* render,
        unsigned int a2,
        unsigned int a3,
        __int64 a4,
        void* Src,
        unsigned int a6) {

        typedef __int64(__fastcall* D3D11_DrawIndexed_sub_1400425B0)(Devil3::sRender* render,
            unsigned int a2,
            unsigned int a3,
            __int64 a4,
            void* Src,
            unsigned int a6);
        uintptr_t trampoline_raw = s_renderProcHook->GetTrampoline();
        D3D11_DrawIndexed_sub_1400425B0 trampoline = (D3D11_DrawIndexed_sub_1400425B0)trampoline_raw;
        //render->deviceContext->OMSetRenderTargets(1, nullptr, nullptr);
        ID3D11DepthStencilState* dsv;
        UINT dsvStencil;
        render->deviceContext->OMGetDepthStencilState(&dsv, &dsvStencil);
        D3D11_DEPTH_STENCIL_DESC dsvDesc;
        dsv->GetDesc(&dsvDesc);
        printf("Frame: %d", g_frame_counter_current);
        printf("DepthStencilState: %p", dsv);
        char buffer[256];
        int offset = 0;
        print_uint8_array(buffer, offset, "src:", (uint8_t*)Src, 64);
        printf("%s", buffer);
        if ((dsvDesc.DepthWriteMask == D3D11_DEPTH_WRITE_MASK_ZERO) &&
            (dsvDesc.DepthFunc == D3D11_COMPARISON_GREATER_EQUAL)) {
            printf("D3D11_DEPTH_WRITE_MASK_ZERO && D3D11_COMPARISON_GREATER_EQUAL\n");
            if (g_frame_counter_current != g_frame_counter_last) {
                EffekseerRender(render->deviceContext);
                g_frame_counter_last = g_frame_counter_current;
            }
        }
        else {
            printf("\n");
        }

        return trampoline(render, a2, a3, a4, Src, a6);
    }
#endif

    void EffekInitRenderHook() {
        // dmc3.exe+29976 - E8 55930000 - call RenderPassDriver_sub_140032CD0 (ExecuteDisplayList REF tag)
        auto hookAddr = (appBaseAddr + 0x29976);
        auto jumpAddr = (appBaseAddr + 0x2997B);

        constexpr new_size_t size = 5;
#if 0
        static constexpr ptrdiff_t RENDER_OFFSET = 0x425B0;
        s_renderProcHook = std::make_unique<Utility::Detour_t>(
            (uintptr_t)appBaseAddr + RENDER_OFFSET,
            D3D11_DrawIndexed_sub_1400425B0, NULL,
            "srender_draw_stuff_maybe");
        bool res = s_renderProcHook->Toggle();
        assert(res);
#endif
#if 1
        static Function func = CreateFunction(RenderPassDriverHook, jumpAddr, 0, 0);
        WriteJump(hookAddr, func.addr, size - 5);
#endif
#if 0
        static constexpr ptrdiff_t RENDER_OFFSET = 0x425B0;
        s_renderProcHook = std::make_unique<Utility::Detour_t>(
            (uintptr_t)0x14032D8C0,
            sub_14032D8C0, NULL,
            "srender_draw_stuff_maybe");
        bool res = s_renderProcHook->Toggle();
        assert(res);
#endif
    }
}


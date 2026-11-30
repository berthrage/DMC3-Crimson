#include "Texture2DArrayD3D11.hpp"

#include <algorithm>
#include <atomic>
#include <format>
#include <thread>
#include <utility>
#include <comdef.h>

#include "stb_image.h"

namespace Graphics
{
    Texture2DArrayD3D11::Texture2DArrayD3D11(const std::vector<std::string>& filePaths, ID3D11Device* pD3D11Device)
    {
        m_ImageDataPtrs.assign(filePaths.size(), nullptr);

        // Decode from disk into raw RGBA buffers in parallel (stbi_load keeps no shared state).
        // Avoids <execution>: it conflicts with the for_each macro in Core/Macros.h.
        std::vector<std::pair<int, int>> sizes(filePaths.size());
        std::atomic<size_t> nextIndex{ 0 };

        auto worker = [&]()
        {
            for (size_t i = nextIndex++; i < filePaths.size(); i = nextIndex++)
                m_ImageDataPtrs[i] = stbi_load(filePaths[i].c_str(), &sizes[i].first, &sizes[i].second, nullptr, 4);
        };

        const size_t threadCount = std::min<size_t>(std::max(1u, std::thread::hardware_concurrency()), filePaths.size());
        std::vector<std::thread> threads;
        threads.reserve(threadCount);
        for (size_t t = 1; t < threadCount; t++)
            threads.emplace_back(worker);
        worker();
        for (auto& thread : threads)
            thread.join();

        // All slices share the same size
        for (size_t i = 0; i < sizes.size(); i++)
        {
            if (m_ImageDataPtrs[i])
            {
                m_Width = sizes[i].first;
                m_Height = sizes[i].second;
            }
        }

        m_IsLoaded = Commit(pD3D11Device);

        for (auto& imageDataPtr : m_ImageDataPtrs)
            stbi_image_free(imageDataPtr);
    }

    Texture2DArrayD3D11::Texture2DArrayD3D11(const std::string& filePath, ID3D11Device* pD3D11Device)
    {
        m_ImageDataPtrs.reserve(1);

        // Load from disk into raw RGBA buffers
        m_ImageDataPtrs.push_back(stbi_load(filePath.c_str(), &m_Width, &m_Height, nullptr, 4));

        m_IsLoaded = Commit(pD3D11Device);

        stbi_image_free(m_ImageDataPtrs[0]);
    }

    bool Texture2DArrayD3D11::Commit(ID3D11Device* pD3D11Device)
    {
        HRESULT hr = S_OK;

        // Create the texture
        D3D11_TEXTURE2D_DESC desc;
        ZeroMemory(&desc, sizeof(desc));
        desc.Width = m_Width;
        desc.Height = m_Height;
        desc.MipLevels = 1;
        desc.ArraySize = m_Count = (UINT)m_ImageDataPtrs.size();
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = 0;

        ComPtr<ID3D11Texture2D> pTextureArray;
        std::vector<D3D11_SUBRESOURCE_DATA> subResources(m_ImageDataPtrs.size());

        for (size_t i = 0; i < subResources.size(); i++)
        {
            ZeroMemory(&subResources[i], sizeof(subResources[i]));
            subResources[i].pSysMem = m_ImageDataPtrs[i];
            subResources[i].SysMemPitch = desc.Width * 4;
            subResources[i].SysMemSlicePitch = 0;
        }

        hr = pD3D11Device->CreateTexture2D(&desc, subResources.data(), &pTextureArray);

        if (!ErrorCheck(hr, __FILE__, __FUNCTION__, __LINE__))
            return false;

        // Create shader resource view
        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
        ZeroMemory(&srvDesc, sizeof(srvDesc));
        srvDesc.Format = desc.Format;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        srvDesc.Texture2DArray.MipLevels = desc.MipLevels;
        srvDesc.Texture2DArray.MostDetailedMip = 0;
        srvDesc.Texture2DArray.FirstArraySlice = 0;
        srvDesc.Texture2DArray.ArraySize = desc.ArraySize;

        hr = pD3D11Device->CreateShaderResourceView(pTextureArray.Get(), &srvDesc, &m_SRV);

        if (!ErrorCheck(hr, __FILE__, __FUNCTION__, __LINE__))
            return false;

        return true;
    }
}

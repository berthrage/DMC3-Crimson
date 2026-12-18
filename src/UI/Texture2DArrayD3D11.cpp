#include "Texture2DArrayD3D11.hpp"
#include "Texture2DD3D11.hpp"

#include "../Core/Core.hpp"

#include <algorithm>
#include <atomic>
#include <format>
#include <thread>
#include <utility>
#include <comdef.h>

#include "stb_image.h"

namespace Graphics
{
    Texture2DArrayD3D11::Texture2DArrayD3D11(const std::vector<std::string>& filePaths, ID3D11Device* pD3D11Device, unsigned int mipLevels)
        : m_MipLevels(mipLevels)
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
        bool valid = !filePaths.empty();
        int expectedWidth = 0;
        int expectedHeight = 0;

        if (!valid)
            Log("Texture2DArrayD3D11: No texture paths provided");

        for (size_t i = 0; i < sizes.size(); i++)
        {
            const int width  = sizes[i].first;
            const int height = sizes[i].second;

            if (!m_ImageDataPtrs[i])
            {
                Log("Texture2DArrayD3D11: Failed to load texture '%s'", filePaths[i].c_str());
                valid = false;
                continue;
            }

            if (width <= 0 || height <= 0)
            {
                Log("Texture2DArrayD3D11: Invalid size %dx%d for texture '%s'", width, height, filePaths[i].c_str());
                valid = false;
                continue;
            }

            if (expectedWidth == 0 && expectedHeight == 0)
            {
                expectedWidth = width;
                expectedHeight = height;
            }
            else if (width != expectedWidth || height != expectedHeight)
            {
                Log("Texture2DArrayD3D11: Size mismatch for texture '%s': %dx%d, expected %dx%d",
                    filePaths[i].c_str(), width, height, expectedWidth, expectedHeight);
                valid = false;
            }
        }

        if (valid)
        {
            m_Width  = expectedWidth;
            m_Height = expectedHeight;
            m_IsLoaded = Commit(pD3D11Device);
        }

        for (auto& imageDataPtr : m_ImageDataPtrs)
        {
            if (imageDataPtr)
            {
                stbi_image_free(imageDataPtr);
                imageDataPtr = nullptr;
            }
        }
    }

    Texture2DArrayD3D11::Texture2DArrayD3D11(const std::string& filePath, ID3D11Device* pD3D11Device)
    {
        m_ImageDataPtrs.reserve(1);

        // Load from disk into raw RGBA buffers
        m_ImageDataPtrs.push_back(stbi_load(filePath.c_str(), &m_Width, &m_Height, nullptr, 4));

        if (!m_ImageDataPtrs[0])
        {
            const char* reason = stbi_failure_reason();
            Log("Texture2DArrayD3D11: Failed to load texture '%s': %s", filePath.c_str(), reason ? reason : "unknown");
            return;
        }

        m_IsLoaded = Commit(pD3D11Device);

        stbi_image_free(m_ImageDataPtrs[0]);
        m_ImageDataPtrs[0] = nullptr;
    }

    bool Texture2DArrayD3D11::Commit(ID3D11Device* pD3D11Device)
    {
        if (!pD3D11Device)
        {
            Log("Texture2DArrayD3D11: Invalid device");
            return false;
        }

        if (m_Width <= 0 || m_Height <= 0)
        {
            Log("Texture2DArrayD3D11: Invalid texture array size %dx%d", m_Width, m_Height);
            return false;
        }

        if (m_ImageDataPtrs.empty())
        {
            Log("Texture2DArrayD3D11: No texture slices");
            return false;
        }

        for (size_t i = 0; i < m_ImageDataPtrs.size(); i++)
        {
            if (!m_ImageDataPtrs[i])
            {
                Log("Texture2DArrayD3D11: Missing image data for slice %zu", i);
                return false;
            }
        }

        HRESULT hr = S_OK;

        // Create the texture
        D3D11_TEXTURE2D_DESC desc;
        ZeroMemory(&desc, sizeof(desc));
        desc.Width = m_Width;
        desc.Height = m_Height;
        desc.MipLevels = 1;
        for (int width = m_Width, height = m_Height;
            desc.MipLevels < m_MipLevels && (width > 1 || height > 1); ++desc.MipLevels)
        {
            width = (std::max)(1, width / 2);
            height = (std::max)(1, height / 2);
        }
        m_MipLevels = desc.MipLevels;
        desc.ArraySize = m_Count = (UINT)m_ImageDataPtrs.size();
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = 0;

        ComPtr<ID3D11Texture2D> pTextureArray;
        std::vector<std::vector<std::vector<unsigned char>>> mipData(m_ImageDataPtrs.size());
        std::vector<D3D11_SUBRESOURCE_DATA> subResources(m_ImageDataPtrs.size() * desc.MipLevels);

        for (size_t i = 0; i < m_ImageDataPtrs.size(); i++)
        {
            const unsigned char* source = m_ImageDataPtrs[i];
            int width = m_Width;
            int height = m_Height;
            auto& levels = mipData[i];
            levels.reserve(desc.MipLevels - 1);
            for (UINT level = 0; level < desc.MipLevels; ++level)
            {
                auto& subResource = subResources[i * desc.MipLevels + level];
                subResource = { source, static_cast<UINT>(width) * 4, 0 };
                if (level + 1 < desc.MipLevels)
                {
                    const int nextWidth = (std::max)(1, width / 2);
                    const int nextHeight = (std::max)(1, height / 2);
                    auto& pixels = levels.emplace_back(static_cast<size_t>(nextWidth) * nextHeight * 4);
                    Texture2DD3D11::DownsampleRGBA(source, width, height, pixels.data(), nextWidth, nextHeight);
                    source = pixels.data();
                    width = nextWidth;
                    height = nextHeight;
                }
            }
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

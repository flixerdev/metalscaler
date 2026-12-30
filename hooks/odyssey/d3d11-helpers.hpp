#pragma once

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using Microsoft::WRL::ComPtr;

static void check(HRESULT result, const char *label) {
    if (FAILED(result)) {
        char error[128];
        std::snprintf(error, sizeof(error), "%s: HRESULT %08lx", label, static_cast<unsigned long>(result));
        throw std::runtime_error(error);
    }
}

static D3D11_TEXTURE2D_DESC textureDesc(UINT width, UINT height, DXGI_FORMAT format, UINT bind) {
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
    desc.Format = format;
    desc.BindFlags = bind;
    return desc;
}

struct Output {
    ComPtr<ID3D11Texture2D> tex, staging;
    ComPtr<ID3D11UnorderedAccessView> uav;
    const char *role;
    UINT bytesPerPixel;

    void create(ID3D11Device *device, UINT width, UINT height, DXGI_FORMAT format, UINT extraBind = 0) {
        auto desc = textureDesc(width, height, format, D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE | extraBind);
        check(device->CreateTexture2D(&desc, nullptr, &tex), "output texture");
        check(device->CreateUnorderedAccessView(tex.Get(), nullptr, &uav), "output UAV");
        desc.Usage = D3D11_USAGE_STAGING;
        desc.BindFlags = 0;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        check(device->CreateTexture2D(&desc, nullptr, &staging), "staging texture");
    }

};

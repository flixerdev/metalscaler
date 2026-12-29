#pragma once
#include <d3d11.h>
#include <wrl/client.h>

namespace metalscaler {

// Record in the deferred list at the point where all three PS inputs are live.
// The caller validates their identities and ranges. The last three SRVs and
// all UAVs are private, non-aliasing resources owned by the active stream.
inline bool recordEarly(ID3D11DeviceContext *ctx, ID3D11ComputeShader *shader,
                        ID3D11ShaderResourceView *const (&src)[6],
                        ID3D11UnorderedAccessView *const (&dst)[3],
                        UINT width, UINT height) {
    if (!ctx || !shader || ctx->GetType() != D3D11_DEVICE_CONTEXT_DEFERRED ||
        width != 1128 || height != 640) return false;
    for (auto *v : src) if (!v) return false;
    for (auto *u : dst) if (!u) return false;

    Microsoft::WRL::ComPtr<ID3D11ComputeShader> old;
    UINT classes = 0;
    ctx->CSGetShader(&old, nullptr, &classes);
    if (classes) return false;

    ID3D11ShaderResourceView *views[6]{};
    ID3D11UnorderedAccessView *outputs[3]{};
    ctx->CSGetShaderResources(0, 6, views);
    ctx->CSGetUnorderedAccessViews(0, 3, outputs);
    ctx->CSSetShader(shader, nullptr, 0);
    ctx->CSSetShaderResources(0, 6, src);
    ctx->CSSetUnorderedAccessViews(0, 3, dst, nullptr);
    ctx->Dispatch((width + 15) / 16, (height + 7) / 8, 1);

    // Keep application UAV counters and release every reference from Get.
    ctx->CSSetUnorderedAccessViews(0, 3, outputs, nullptr);
    ctx->CSSetShaderResources(0, 6, views);
    ctx->CSSetShader(old.Get(), nullptr, 0);
    for (auto *v : views) if (v) v->Release();
    for (auto *u : outputs) if (u) u->Release();
    return true;
}

} // namespace metalscaler

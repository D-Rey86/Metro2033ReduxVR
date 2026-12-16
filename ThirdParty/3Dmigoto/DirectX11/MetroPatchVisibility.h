#pragma once
#include <wrl/client.h>

namespace MetroPatchVisibility {
constexpr GUID BoundedHull = {
    0x67ad1079, 0x73b3, 0x4bb9, {0xa3, 0x5d, 0x8b, 0xd2, 0x82, 0xf1, 0xaf, 0x77}
};
constexpr GUID NativeDomain = {
    0xbadb72b0, 0xca72, 0x4b2e, {0x85, 0x17, 0xc0, 0x6d, 0x19, 0x69, 0xe5, 0x21}
};
constexpr UINT64 HullHash = 0x417FAF80A8D0F9D5ull;
constexpr UINT64 DomainHash = 0x0981A1BAE722A32Bull;

// Installed immediately around one actual eye draw, after the stereo path
// selects that eye's buffers. Never modify the tracked game bindings.
class EyeDraw {
    ID3D11DeviceContext1* context_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D11HullShader> original_;
    ID3D11Buffer* previous_[2] = {};
    UINT first_[2] = {}, count_[2] = {};

public:
    void Begin(ID3D11DeviceContext1* ctx, ID3D11HullShader* hull, ID3D11DomainShader* domain)
    {
        using Microsoft::WRL::ComPtr;
        if (!hull || !domain) return;
        ComPtr<ID3D11HullShader> bounded;
        UINT bytes = sizeof(ID3D11HullShader*);
        if (FAILED(hull->GetPrivateData(BoundedHull, &bytes, bounded.GetAddressOf())) || !bounded) return;
        UINT native = 0;
        bytes = sizeof(native);
        if (FAILED(domain->GetPrivateData(NativeDomain, &bytes, &native)) || !native) return;
        UINT classes = 0;
        ctx->HSGetShader(original_.GetAddressOf(), nullptr, &classes);
        if (classes || original_.Get() != hull) return;
        ComPtr<ID3D11DomainShader> actual;
        ctx->DSGetShader(actual.GetAddressOf(), nullptr, &classes);
        if (classes || actual.Get() != domain) return;
        ComPtr<ID3D11GeometryShader> geometry;
        ctx->GSGetShader(geometry.GetAddressOf(), nullptr, nullptr);
        if (geometry) return;

        // Both displacement taps must be bounded to [0,1], including when
        // the UVs wrap. Do not apply the bound to a replaced texture format.
        for (UINT i = 0; i < 2; ++i) {
            ComPtr<ID3D11ShaderResourceView> view;
            ctx->DSGetShaderResources(i, 1, view.GetAddressOf());
            if (!view) return;
            D3D11_SHADER_RESOURCE_VIEW_DESC d;
            view->GetDesc(&d);
            if (d.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D ||
                d.Format != (i ? DXGI_FORMAT_BC1_UNORM : DXGI_FORMAT_BC3_UNORM)) return;
        }
        ComPtr<ID3D11SamplerState> sampler;
        ctx->DSGetSamplers(1, 1, sampler.GetAddressOf());
        if (!sampler) return;
        D3D11_SAMPLER_DESC sd;
        sampler->GetDesc(&sd);
        if (sd.AddressU != D3D11_TEXTURE_ADDRESS_WRAP || sd.AddressV != D3D11_TEXTURE_ADDRESS_WRAP) return;

        ComPtr<ID3D11Buffer> projection, surface;
        UINT first = 0, count = 0;
        ctx->DSGetConstantBuffers1(1, 1, projection.GetAddressOf(), &first, &count);
        if (!projection || first || count < 10) return;
        ctx->DSGetConstantBuffers1(5, 1, surface.GetAddressOf(), &first, &count);
        if (!surface || first || count < 3) return;
        ID3D11Buffer* buffers[] = {projection.Get(), surface.Get()};
        ctx->HSGetConstantBuffers1(0, 2, previous_, first_, count_);
        ctx->HSSetConstantBuffers(0, 2, buffers);
        ctx->HSSetShader(bounded.Get(), nullptr, 0);
        context_ = ctx;
    }

    ~EyeDraw()
    {
        if (!context_) return;
        context_->HSSetShader(original_.Get(), nullptr, 0);
        context_->HSSetConstantBuffers1(0, 2, previous_, first_, count_);
        for (auto* b : previous_) if (b) b->Release();
    }
};
}

#include "../ThirdParty/3Dmigoto/DirectX11/VRSceneAntialiasing.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>

using Microsoft::WRL::ComPtr;

int main()
{
    using VRSceneAA::Mode;
    assert(VRSceneAA::FromValue(-1) == Mode::Off);
    assert(VRSceneAA::FromValue(static_cast<int>(Mode::Count)) == Mode::Off);

    assert(VRSceneAA::MenuMode(Mode::FXAAQuality) == Mode::FXAAQuality);
    assert(VRSceneAA::NextMenuMode(Mode::Off, true) == Mode::FXAAQuality);
    assert(VRSceneAA::NextMenuMode(Mode::FXAAQuality, true) == Mode::Temporal);
    assert(VRSceneAA::NextMenuMode(Mode::Temporal, true) == Mode::Off);
    assert(VRSceneAA::NextMenuMode(Mode::Off, false) == Mode::Temporal);
    assert(VRSceneAA::NextMenuMode(Mode::Temporal, false) == Mode::FXAAQuality);

    constexpr UINT size = 64;
    using Image = std::array<std::uint32_t, size * size>;
    Image source[2];
    for (UINT y = 0; y < size; ++y) {
        for (UINT x = 0; x < size; ++x) {
            // Staggered diagonals in disjoint color channels expose a wrong
            // slice even if both outputs have otherwise plausible edge AA.
            source[0][y * size + x] = x > y / 2 + 13 ? 0xff0000ff : 0xff000000;
            source[1][y * size + x] = x > y / 2 + 21 ? 0xff00ff00 : 0xff000000;
            // A front-facing surface with alternating texels has local
            // contrast, but no geometric staircase to reconstruct.
            if (x >= 50 && x < 62 && y >= 8 && y < 48) {
                const unsigned detail = x % 2 ? 64 : 92;
                source[0][y * size + x] = 0xff000000 | detail;
                source[1][y * size + x] = 0xff000000 | (detail << 8);
            }
        }
    }
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    assert(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx)));
    constexpr char vertex[] = R"(
        struct Output { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };
        Output main(uint i : SV_VertexID) {
            float2 uv = float2((i << 1) & 2, i & 2);
            Output o; o.uv = uv; o.position = float4(uv * float2(2,-2) + float2(-1,1),0,1);
            return o;
        })";
    auto compile = [](const char* code, const char* target) {
        ComPtr<ID3DBlob> shader, errors;
        const HRESULT hr = D3DCompile(code, strlen(code), nullptr, nullptr, nullptr,
            "main", target, 0, 0, &shader, &errors);
        if (FAILED(hr) && errors)
            std::fputs(static_cast<const char*>(errors->GetBufferPointer()), stderr);
        assert(SUCCEEDED(hr));
        return shader;
    };
    auto vsCode = compile(vertex, "vs_5_0");
    auto psCode = compile(VRSceneAA::PixelShader, "ps_5_0");
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    assert(SUCCEEDED(device->CreateVertexShader(vsCode->GetBufferPointer(), vsCode->GetBufferSize(), nullptr, &vs)));
    assert(SUCCEEDED(device->CreatePixelShader(psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, &ps)));

    D3D11_TEXTURE2D_DESC tex = {};
    tex.Width = tex.Height = size;
    tex.MipLevels = 1;
    tex.ArraySize = 2;
    tex.SampleDesc.Count = 1;
    tex.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    tex.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA initial[] = {{source[0].data(), size * 4, 0},
        {source[1].data(), size * 4, 0}};
    ComPtr<ID3D11Texture2D> input, output, staging;
    assert(SUCCEEDED(device->CreateTexture2D(&tex, initial, &input)));
    ComPtr<ID3D11ShaderResourceView> view;
    assert(SUCCEEDED(device->CreateShaderResourceView(input.Get(), nullptr, &view)));
    tex.ArraySize = 1;
    tex.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    tex.BindFlags = D3D11_BIND_RENDER_TARGET;
    assert(SUCCEEDED(device->CreateTexture2D(&tex, nullptr, &output)));
    ComPtr<ID3D11RenderTargetView> target;
    assert(SUCCEEDED(device->CreateRenderTargetView(output.Get(), nullptr, &target)));
    tex.BindFlags = 0;
    tex.Usage = D3D11_USAGE_STAGING;
    tex.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    assert(SUCCEEDED(device->CreateTexture2D(&tex, nullptr, &staging)));

    D3D11_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
    samplerDesc.AddressU = samplerDesc.AddressV = samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    ComPtr<ID3D11SamplerState> sampler;
    assert(SUCCEEDED(device->CreateSamplerState(&samplerDesc, &sampler)));
    D3D11_BUFFER_DESC buffer = {};
    buffer.ByteWidth = 16;
    buffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3D11Buffer> parameters;
    assert(SUCCEEDED(device->CreateBuffer(&buffer, nullptr, &parameters)));

    const D3D11_VIEWPORT viewport = {0, 0, float(size), float(size), 0, 1};
    ctx->RSSetViewports(1, &viewport);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(vs.Get(), nullptr, 0);
    ctx->PSSetShader(ps.Get(), nullptr, 0);
    ctx->PSSetShaderResources(0, 1, view.GetAddressOf());
    ctx->PSSetSamplers(0, 1, sampler.GetAddressOf());
    ctx->PSSetConstantBuffers(0, 1, parameters.GetAddressOf());
    for (int eye = 0; eye < 2; ++eye) {
        Image filtered[static_cast<int>(Mode::Count)] = {};
        for (int mode = 0; mode < static_cast<int>(Mode::Count); ++mode) {
            ctx->OMSetRenderTargets(1, target.GetAddressOf(), nullptr);
            // Temporal uses its own shader and history. During history
            // invalidation the production spatial pass receives Off.
            const bool temporal = mode == static_cast<int>(Mode::Temporal);
            const float settings[] = {float(eye), temporal ? 0.0f : float(mode), 1.0f / size, 1.0f / size};
            ctx->UpdateSubresource(parameters.Get(), 0, nullptr, settings, 0, 0);
            ctx->Draw(3, 0);
            ctx->OMSetRenderTargets(0, nullptr, nullptr);
            ctx->CopyResource(staging.Get(), output.Get());
            D3D11_MAPPED_SUBRESOURCE map = {};
            assert(SUCCEEDED(ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &map)));
            for (UINT y = 0; y < size; ++y) {
                const auto* row = static_cast<const char*>(map.pData) + map.RowPitch * y;
                memcpy(filtered[mode].data() + y * size, row, size * 4);
            }
            ctx->Unmap(staging.Get(), 0);
            unsigned softened = 0;
            const unsigned channel = eye == 0 ? 0xff : 0xff00;
            for (UINT i = 0; i < size * size; ++i) {
                const auto pixel = filtered[mode][i];
                assert((pixel & ~channel) == 0xff000000);
                const auto edge = pixel & channel;
                if (i % size < 49) {
                    softened += edge != 0 && edge != channel;
                    if (mode == 0 || temporal)
                        assert(pixel == source[eye][i]);
                }
            }
            assert(filtered[mode][0] == source[eye][0]);
            assert(filtered[mode][size - 1] == source[eye][size - 1]);
            if (mode == 0 || temporal)
                assert(softened == 0);
            else
                assert(softened > 25 && softened < 5 * size);
            if (mode == static_cast<int>(Mode::FXAAQuality)) {
                for (UINT y = 20; y < 36; ++y)
                    for (UINT x = 53; x < 59; ++x)
                        assert(filtered[mode][y * size + x] == filtered[0][y * size + x]);

                // Reference coverage for the same diagonal sampled on an
                // 8x8 grid within each output pixel.
                unsigned offError = 0, qualityError = 0;
                const int intercept = eye == 0 ? 13 : 21;
                const unsigned shift = eye == 0 ? 0 : 8;
                for (int y = 8; y < 48; ++y) {
                    for (int x = intercept + y / 2 - 1; x <= intercept + y / 2 + 2; ++x) {
                        unsigned samples = 0;
                        for (int v = -7; v <= 7; v += 2)
                            for (int u = -7; u <= 7; u += 2)
                                samples += 32 * x + 2 * u > 16 * y + v + 32 * intercept + 8;
                        const int coverage = static_cast<int>(samples * 255 / 64);
                        const auto i = y * size + x;
                        offError += abs(int((filtered[0][i] >> shift) & 0xff) - coverage);
                        qualityError += abs(int((filtered[mode][i] >> shift) & 0xff) - coverage);
                    }
                }
                assert(qualityError < offError);
            }
        }
        assert(filtered[static_cast<int>(Mode::Temporal)] == filtered[static_cast<int>(Mode::Off)]);
        for (int a = 0; a < static_cast<int>(Mode::Temporal); ++a)
            for (int b = a + 1; b < static_cast<int>(Mode::Temporal); ++b)
                assert(filtered[a] != filtered[b]);
    }
    std::puts("Custom AA modes preserve flat colors and filter only the selected eye slice.");
}

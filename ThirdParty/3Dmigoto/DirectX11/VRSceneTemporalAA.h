#pragma once

#include <dxgi1_4.h>
#include <wrl/client.h>

namespace VRSceneAA {

// Run in the existing world-colour blit, before the HUD. The second output
// stores history together with view depth for disocclusion rejection.
constexpr char TemporalPixelShader[] = R"hlsl(
Texture2DArray scene : register(t0);
Texture2DArray<float> depth : register(t1);
Texture2D<float4> history : register(t2);
SamplerState linearClamp : register(s0);
cbuffer TemporalParameters : register(b0) {
    row_major float4x4 clipToPreviousClip;
    float4 reciprocalViewDepth;
    float2 pixel;
    uint sceneSlice;
    uint historyValid;
};

struct Output {
    float4 scene : SV_Target0;
    float4 history : SV_Target1;
};

float3 ReadScene(float2 uv) {
    return scene.SampleLevel(linearClamp, float3(uv, sceneSlice), 0).rgb;
}

float Luma(float3 rgb) {
    return sqrt(saturate(dot(rgb, float3(0.2126, 0.7152, 0.0722))));
}

Output main(float4 position : SV_Position, float2 uv : TEXCOORD0) {
    Output result;
    result.scene = scene.SampleLevel(linearClamp, float3(uv, sceneSlice), 0);
    const int2 coord = int2(position.xy);
    const float z = depth.Load(int4(coord, 0, 0));
    const float4 clip = float4(uv * float2(2, -2) + float2(-1, 1), z, 1);
    const float invDepth = dot(reciprocalViewDepth, clip);
    const float distance = (z < 1.0 && invDepth > 0.0001) ? rcp(invDepth) : 0;
    result.history = float4(result.scene.rgb, distance);
    // Tracked hands and viewmodels usually occupy this near range. Sky,
    // depthless effects and foreground objects keep their current colour.
    [branch] if (historyValid == 0 || distance < 0.75)
        return result;
    const float4 previous = mul(clipToPreviousClip, clip);
    [branch] if (previous.w <= 0)
        return result;
    const float2 historyUV = previous.xy / previous.w * float2(0.5, -0.5) + 0.5;
    const float2 motion = (historyUV - uv) / pixel;
    [branch] if (any(historyUV <= pixel) || any(historyUV >= 1 - pixel) ||
                 dot(motion, motion) > 324.0)
        return result;
    const float expectedDepth = previous.w * distance;
    const float oldDepth = history.Load(int3(int2(historyUV / pixel), 0)).a;
    [branch] if (oldDepth < 0.75 ||
                 abs(oldDepth - expectedDepth) > max(0.018, expectedDepth * 0.012))
        return result;
    const float3 oldColor = history.SampleLevel(linearClamp, historyUV, 0).rgb;
    const float difference = abs(Luma(oldColor) - Luma(result.scene.rgb));
    const float weight = 0.62 * (1 - smoothstep(0.035, 0.13, difference));
    [branch] if (weight <= 0.01)
        return result;
    float3 low = result.scene.rgb;
    float3 high = low;
    const float3 n = ReadScene(uv - float2(0, pixel.y));
    const float3 s = ReadScene(uv + float2(0, pixel.y));
    const float3 w = ReadScene(uv - float2(pixel.x, 0));
    const float3 e = ReadScene(uv + float2(pixel.x, 0));
    low = min(low, min(min(n, s), min(w, e)));
    high = max(high, max(max(n, s), max(w, e)));
    result.scene.rgb = lerp(result.scene.rgb, clamp(oldColor, low, high), weight);
    result.history.rgb = result.scene.rgb;
    return result;
}
)hlsl";

class TemporalHistory {
    template<class T> using ComPtr = Microsoft::WRL::ComPtr<T>;

    struct Surface {
        ComPtr<ID3D11RenderTargetView> output;
        ComPtr<ID3D11ShaderResourceView> input;
    };
    struct Eye {
        Surface history;
        ComPtr<ID3D11DepthStencilView> depthSource;
        ComPtr<ID3D11ShaderResourceView> depth;
        float viewProjection[16] = {};
        unsigned frame = ~0u;
    };
    struct Parameters {
        float clipToPreviousClip[16] = {};
        float reciprocalViewDepth[4] = {};
        float pixel[2] = {};
        UINT sceneSlice = 0;
        UINT historyValid = 0;
    };
    static_assert(sizeof(Parameters) == 96);

    Eye eyes_[2];
    Surface scratch_;
    ComPtr<ID3D11PixelShader> shader_;
    ComPtr<ID3D11Buffer> constants_;
    UINT width_ = 0;
    UINT height_ = 0;
    bool unavailable_ = false;

    static bool HasHistoryBudget(ID3D11Device *device, std::uint64_t bytes)
    {
        // The usual render sizes fit a conservative fixed allocation.
        // High-resolution headsets can use larger histories if the adapter
        // has room for the three surfaces and at least one equivalent spare.
        if (bytes <= 256ull * 1024 * 1024)
            return true;
        ComPtr<IDXGIDevice> dxgi;
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIAdapter3> memory;
        DXGI_QUERY_VIDEO_MEMORY_INFO info = {};
        if (FAILED(device->QueryInterface(IID_PPV_ARGS(dxgi.GetAddressOf()))) ||
            FAILED(dxgi->GetAdapter(adapter.GetAddressOf())) ||
            FAILED(adapter.As(&memory)) ||
            FAILED(memory->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
            return false;
        return info.Budget >= info.CurrentUsage &&
            info.Budget - info.CurrentUsage >= bytes + bytes / 3;
    }

    bool CreateSurface(ID3D11Device *device, Surface &surface)
    {
        D3D11_TEXTURE2D_DESC desc = {};
        desc.Width = width_;
        desc.Height = height_;
        desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
        desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> texture;
        return SUCCEEDED(device->CreateTexture2D(&desc, nullptr, texture.GetAddressOf())) &&
            SUCCEEDED(device->CreateRenderTargetView(texture.Get(), nullptr, surface.output.GetAddressOf())) &&
            SUCCEEDED(device->CreateShaderResourceView(texture.Get(), nullptr, surface.input.GetAddressOf()));
    }

    bool BindDepth(ID3D11Device *device, Eye &eye, ID3D11DepthStencilView *source)
    {
        if (eye.depthSource.Get() == source)
            return eye.depth != nullptr;
        eye.depth.Reset();
        eye.depthSource = source;
        eye.frame = ~0u;
        if (!source)
            return false;

        D3D11_DEPTH_STENCIL_VIEW_DESC view = {};
        source->GetDesc(&view);
        if (view.ViewDimension != D3D11_DSV_DIMENSION_TEXTURE2DARRAY ||
            view.Texture2DArray.MipSlice != 0 || view.Texture2DArray.ArraySize != 1)
            return false;
        ComPtr<ID3D11Resource> resource;
        source->GetResource(resource.GetAddressOf());
        ComPtr<ID3D11Texture2D> texture;
        if (!resource || FAILED(resource.As(&texture)))
            return false;
        D3D11_TEXTURE2D_DESC desc = {};
        texture->GetDesc(&desc);
        if (desc.Width != width_ || desc.Height != height_ || desc.SampleDesc.Count != 1 ||
            !(desc.BindFlags & D3D11_BIND_SHADER_RESOURCE))
            return false;
        D3D11_SHADER_RESOURCE_VIEW_DESC readable = {};
        if (desc.Format == DXGI_FORMAT_R24G8_TYPELESS)
            readable.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
        else if (desc.Format == DXGI_FORMAT_R32_TYPELESS)
            readable.Format = DXGI_FORMAT_R32_FLOAT;
        else
            return false;
        readable.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        readable.Texture2DArray.FirstArraySlice = view.Texture2DArray.FirstArraySlice;
        readable.Texture2DArray.ArraySize = readable.Texture2DArray.MipLevels = 1;
        return SUCCEEDED(device->CreateShaderResourceView(texture.Get(), &readable, eye.depth.GetAddressOf()));
    }

public:
    void Invalidate()
    {
        for (auto &eye : eyes_)
            eye.frame = ~0u;
    }

    void ReleaseDepthSources()
    {
        Invalidate();
        for (auto &eye : eyes_) {
            eye.depth.Reset();
            eye.depthSource.Reset();
        }
    }

    bool Prepare(ID3D11Device *device, UINT width, UINT height,
        const VRPose::TemporalSceneSource &source, int firstEye, int endEye)
    {
        if (width != width_ || height != height_) {
            *this = {};
            width_ = width;
            height_ = height;
        }
        // Two eye histories plus one shared destination, with no buffer
        // copies and no allocations for other AA settings.
        if (unavailable_)
            return false;
        if (!shader_ && !HasHistoryBudget(device, std::uint64_t(width) * height * 24)) {
            unavailable_ = true;
            return false;
        }
        for (int eye = firstEye; eye < endEye; ++eye)
            if (!BindDepth(device, eyes_[eye], source.depth[eye]))
                return false;
        if (shader_)
            return true;

        ComPtr<ID3DBlob> bytecode;
        ComPtr<ID3DBlob> errors;
        HRESULT hr = D3DCompile(TemporalPixelShader, sizeof(TemporalPixelShader) - 1,
            "MetroVRTemporalAAPS", nullptr, nullptr, "main", "ps_5_0", 0, 0,
            bytecode.GetAddressOf(), errors.GetAddressOf());
        if (SUCCEEDED(hr))
            hr = device->CreatePixelShader(bytecode->GetBufferPointer(), bytecode->GetBufferSize(),
                nullptr, shader_.GetAddressOf());
        D3D11_BUFFER_DESC cb = {};
        cb.ByteWidth = sizeof(Parameters);
        cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        if (FAILED(hr) || FAILED(device->CreateBuffer(&cb, nullptr, constants_.GetAddressOf())) ||
            !CreateSurface(device, scratch_) || !CreateSurface(device, eyes_[0].history) ||
            !CreateSurface(device, eyes_[1].history)) {
            if (errors)
                LogInfo("Temporal AA shader: %s\n", static_cast<const char *>(errors->GetBufferPointer()));
            *this = {};
            width_ = width;
            height_ = height;
            unavailable_ = true;
            return false;
        }
        return true;
    }

    bool Draw(ID3D11DeviceContext *context, int eyeIndex, UINT sceneSlice, unsigned frame,
        unsigned frameStep, const float viewProjection[16], ID3D11RenderTargetView *output)
    {
        Eye &eye = eyes_[eyeIndex];
        if (eye.frame == frame)
            return true;
        float inverse[16];
        if (!VRPose::Invert4x4(viewProjection, inverse)) {
            eye.frame = ~0u;
            return false;
        }
        Parameters params;
        params.sceneSlice = sceneSlice;
        params.pixel[0] = 1.0f / width_;
        params.pixel[1] = 1.0f / height_;
        memcpy(params.reciprocalViewDepth, inverse + 12, sizeof(params.reciprocalViewDepth));
        params.historyValid = eye.frame != ~0u && frame - eye.frame == frameStep;
        if (params.historyValid)
            VRPose::Multiply4x4(eye.viewProjection, inverse, params.clipToPreviousClip);

        ID3D11ShaderResourceView *inputs[] = { eye.depth.Get(),
            params.historyValid ? eye.history.input.Get() : nullptr };
        ID3D11RenderTargetView *targets[] = { output, scratch_.output.Get() };
        ID3D11Buffer *buffer = constants_.Get();
        context->PSSetShader(shader_.Get(), nullptr, 0);
        context->UpdateSubresource(buffer, 0, nullptr, &params, 0, 0);
        context->PSSetConstantBuffers(0, 1, &buffer);
        context->OMSetRenderTargets(2, targets, nullptr);
        context->PSSetShaderResources(1, 2, inputs);
        context->Draw(3, 0);
        ID3D11ShaderResourceView *unbound[2] = {};
        context->PSSetShaderResources(1, 2, unbound);
        context->OMSetRenderTargets(1, &output, nullptr);
        std::swap(scratch_, eye.history);
        memcpy(eye.viewProjection, viewProjection, sizeof(eye.viewProjection));
        eye.frame = frame;
        return true;
    }
};

} // namespace VRSceneAA

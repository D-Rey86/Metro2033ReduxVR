#pragma once
#include <d3d11_3.h>
#include <wrl/client.h>

constexpr GUID ReflectedViewmodelHullShader = {
    0x1d7c4bf4, 0x9f61, 0x40b8, {0x9c, 0x47, 0x93, 0x4f, 0xc3, 0x48, 0x12, 0x53}
};

// A reflected instance reverses triangle winding and the hull shader's patch
// facing test. Restore the native state at the draw boundary.
class ViewmodelRasterParity {
    using Raster = Microsoft::WRL::ComPtr<ID3D11RasterizerState>;
    using Hull = Microsoft::WRL::ComPtr<ID3D11HullShader>;
    struct Entry { Raster original, flipped; };
    struct HullEntry { Hull original, reflected; };
    Entry cache_[8];
    unsigned replacement_ = 0;
    Raster saved_;
    HullEntry hullCache_[4];
    unsigned hullReplacement_ = 0;
    Hull savedHull_;
    ID3D11HullShader* reflectedHull_ = nullptr;
    bool active_ = false;

    ID3D11HullShader* FindReflectedHull(ID3D11HullShader* original) {
        for (const auto& entry : hullCache_) {
            if (entry.original.Get() == original) return entry.reflected.Get();
        }
        auto& entry = hullCache_[hullReplacement_++ % 4];
        entry.original = original;
        ID3D11HullShader* reflected = nullptr;
        UINT size = sizeof(reflected);
        entry.reflected.Reset();
        if (SUCCEEDED(original->GetPrivateData(ReflectedViewmodelHullShader, &size, &reflected)))
            entry.reflected.Attach(reflected);
        return entry.reflected.Get();
    }

    bool Apply(ID3D11DeviceContext1* context, ID3D11RasterizerState* flipped,
        ID3D11HullShader* nativeHull) {
        context->RSSetState(flipped);
        if (nativeHull) {
            if (auto* reflected = FindReflectedHull(nativeHull)) {
                // A draw override can bind a different shader than the tracked
                // native one. Leave overrides and linked shaders intact.
                UINT classes = 0;
                context->HSGetShader(savedHull_.GetAddressOf(), nullptr, &classes);
                if (savedHull_.Get() == nativeHull && !classes) {
                    context->HSSetShader(reflected, nullptr, 0);
                    reflectedHull_ = reflected;
                } else
                    savedHull_.Reset();
            }
        }
        active_ = true;
        return true;
    }
public:
    // Reload assets can be acquired inside an active reflected weapon draw.
    // Capture authored state so a later replay can select its own parity.
    class NativeCapture {
        ID3D11DeviceContext1* context_ = nullptr;
        Raster raster_;
        Hull hull_;
    public:
        NativeCapture(ID3D11DeviceContext1* context, const ViewmodelRasterParity& parity) {
            if (!parity.active_) return;
            context_ = context;
            context_->RSGetState(raster_.GetAddressOf());
            context_->RSSetState(parity.saved_.Get());
            if (parity.savedHull_) {
                context_->HSGetShader(hull_.GetAddressOf(), nullptr, nullptr);
                if (hull_.Get() == parity.reflectedHull_)
                    context_->HSSetShader(parity.savedHull_.Get(), nullptr, 0);
                else
                    hull_.Reset();
            }
        }
        ~NativeCapture() {
            if (!context_) return;
            if (hull_) context_->HSSetShader(hull_.Get(), nullptr, 0);
            context_->RSSetState(raster_.Get());
        }
        NativeCapture(const NativeCapture&) = delete;
        NativeCapture& operator=(const NativeCapture&) = delete;
    };

    bool Active() const { return active_; }
    bool Begin(ID3D11DeviceContext1* context, ID3D11Device1* device, ID3D11HullShader* nativeHull) {
        if (active_) return false;
        Raster original;
        context->RSGetState(original.GetAddressOf());
        for (const auto& entry : cache_) {
            if (entry.flipped && entry.original.Get() == original.Get()) {
                saved_ = original;
                return Apply(context, entry.flipped.Get(), nativeHull);
            }
        }

        Raster flipped;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState2> state2;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState1> state1;
        if (original && SUCCEEDED(original.As(&state2))) {
            Microsoft::WRL::ComPtr<ID3D11Device3> device3;
            if (FAILED(device->QueryInterface(IID_PPV_ARGS(device3.GetAddressOf())))) return false;
            D3D11_RASTERIZER_DESC2 desc;
            state2->GetDesc2(&desc);
            desc.FrontCounterClockwise = !desc.FrontCounterClockwise;
            state2.Reset();
            if (FAILED(device3->CreateRasterizerState2(&desc, state2.GetAddressOf()))) return false;
            flipped = state2;
        } else if (original && SUCCEEDED(original.As(&state1))) {
            D3D11_RASTERIZER_DESC1 desc;
            state1->GetDesc1(&desc);
            desc.FrontCounterClockwise = !desc.FrontCounterClockwise;
            state1.Reset();
            if (FAILED(device->CreateRasterizerState1(&desc, state1.GetAddressOf()))) return false;
            flipped = state1;
        } else {
            D3D11_RASTERIZER_DESC desc = CD3D11_RASTERIZER_DESC(D3D11_DEFAULT);
            if (original) original->GetDesc(&desc);
            desc.FrontCounterClockwise = !desc.FrontCounterClockwise;
            if (FAILED(device->CreateRasterizerState(&desc, flipped.GetAddressOf()))) return false;
        }
        auto& entry = cache_[replacement_++ % 8];
        entry.original = saved_ = original;
        entry.flipped = flipped;
        return Apply(context, flipped.Get(), nativeHull);
    }

    void End(ID3D11DeviceContext1* context) {
        if (!active_) return;
        if (savedHull_) {
            context->HSSetShader(savedHull_.Get(), nullptr, 0);
            savedHull_.Reset();
            reflectedHull_ = nullptr;
        }
        context->RSSetState(saved_.Get());
        saved_.Reset();
        active_ = false;
    }
};

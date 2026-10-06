#pragma once
#include <d3d11_1.h>
#include <wrl/client.h>

// Ownership primitive for native visual-item replay. It deliberately does not
// capture a live game's context-state pointer as a snapshot. Each pass owns a
// NEW state populated explicitly with independently owned resources.
// No Metro/3Dmigoto trackers or stereo helpers are referenced here.
namespace NativeVisualReplay {
using Microsoft::WRL::ComPtr;

class State {
    ComPtr<ID3DDeviceContextState> state_;
    ComPtr<ID3D11Device1> device_;
public:
    State() = default;
    State(const State&) = delete;
    State& operator=(const State&) = delete;

    HRESULT Create(ID3D11Device1* device) {
        if (!device || state_) return E_INVALIDARG;
        const D3D_FEATURE_LEVEL level = device->GetFeatureLevel();
        const UINT flags = (device->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED)
            ? D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED : 0;
        ComPtr<ID3DDeviceContextState> candidate;
        const HRESULT hr = device->CreateDeviceContextState(flags, &level, 1,
            D3D11_SDK_VERSION, __uuidof(ID3D11Device1), nullptr,
            candidate.GetAddressOf());
        if (FAILED(hr)) return hr;
        state_ = candidate;
        device_ = device;
        return S_OK;
    }
    ID3DDeviceContextState* Get() const { return state_.Get(); }
    ID3D11Device1* Device() const { return device_.Get(); }
};

// Immediate-context scope. Caller binds only owned input buffers into the pass
// state, and the current eye's output targets. Swapping bindings cannot restore
// resource BYTES, so game-owned inputs must never be written inside this scope.
class Scope {
    ComPtr<ID3D11DeviceContext1> context_;
    ComPtr<ID3DDeviceContextState> previous_;
public:
    Scope(ID3D11DeviceContext1* context, const State& state) {
        if (!context || !state.Get() || context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
            return;
        ComPtr<ID3D11Device> contextDevice;
        context->GetDevice(contextDevice.GetAddressOf());
        ComPtr<ID3D11Device> ownerDevice;
        if (FAILED(state.Device()->QueryInterface(IID_PPV_ARGS(ownerDevice.GetAddressOf())))
            || contextDevice.Get() != ownerDevice.Get()) return;
        context->SwapDeviceContextState(state.Get(), previous_.GetAddressOf());
        if (previous_) context_ = context;
    }
    ~Scope() {
        if (context_) context_->SwapDeviceContextState(previous_.Get(), nullptr);
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    bool Active() const { return context_ != nullptr; }
};

// GPU-to-GPU copy at asset acquisition, never at every replay. Copying contents
// instead of retaining a dynamic game buffer is essential: ring-buffer writes
// continue after the native charger has gone away. Preserve the caller's old
// output on failure. UAV/stream-output buffers require a separate proven policy.
inline HRESULT CloneInputBuffer(ID3D11Device1* device, ID3D11DeviceContext1* context,
    ID3D11Buffer* source, ComPtr<ID3D11Buffer>& output) {
    if (!device || !context || !source
        || context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) return E_INVALIDARG;
    ComPtr<ID3D11Device> contextDevice, sourceDevice, ownerDevice;
    context->GetDevice(contextDevice.GetAddressOf());
    source->GetDevice(sourceDevice.GetAddressOf());
    if (FAILED(device->QueryInterface(IID_PPV_ARGS(ownerDevice.GetAddressOf())))
        || contextDevice.Get() != ownerDevice.Get()
        || sourceDevice.Get() != ownerDevice.Get()) return E_INVALIDARG;
    D3D11_BUFFER_DESC desc = {};
    source->GetDesc(&desc);
    const UINT allowed = D3D11_BIND_VERTEX_BUFFER | D3D11_BIND_INDEX_BUFFER
        | D3D11_BIND_CONSTANT_BUFFER;
    if (!desc.ByteWidth || !(desc.BindFlags & allowed)
        || (desc.BindFlags & ~allowed) || desc.MiscFlags
        || desc.ByteWidth > 64u * 1024u * 1024u) return E_INVALIDARG;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.CPUAccessFlags = 0;
    desc.StructureByteStride = 0;
    ComPtr<ID3D11Buffer> candidate;
    const HRESULT hr = device->CreateBuffer(&desc, nullptr, candidate.GetAddressOf());
    if (FAILED(hr)) return hr;
    context->CopyResource(candidate.Get(), source);
    output = candidate;
    return S_OK;
}
}

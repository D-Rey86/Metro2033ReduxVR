// Included after the tracked D3D state and native draw classifiers.
static bool IsAlternateEyeActorShader(UINT64 shader)
{
    // Both verified VS families use slot 1's 64-byte instance and b8's
    // 241 float4 rows, including one prefix row before the bone matrices.
    return shader == 0x79ba9f1ecfaf0ca1ull || shader == 0x03065006306540d5ull;
}

static void AlternateEyeActorWorld(const float view[12], const float parent[12], float world[12])
{
    float rotation[9], translation[3], inverseRotation[9], inverseTranslation[3];
    for (int row = 0; row < 3; ++row) {
        memcpy(rotation + row * 3, view + row * 4, 3 * sizeof(float));
        translation[row] = view[row * 4 + 3];
    }
    VRPose::ComputeRigidInverse(rotation, translation, inverseRotation, inverseTranslation);
    float inverseView[12];
    for (int row = 0; row < 3; ++row) {
        memcpy(inverseView + row * 4, inverseRotation + row * 3, 3 * sizeof(float));
        inverseView[row * 4 + 3] = inverseTranslation[row];
    }
    VRPose::Multiply3x4Affine(inverseView, parent, world);
}

class AlternateEyeActorDraw {
    ID3D11DeviceContext1 *context_ = nullptr;
    ID3D11Buffer *instance_ = nullptr, *palette_ = nullptr;
    UINT stride_ = 0, offset_ = 0, firstConstant_ = 0, numConstants_ = 0;

    static bool Upload(ID3D11DeviceContext1 *context, ID3D11Buffer *buffer,
        const void *data, UINT bytes)
    {
        D3D11_MAPPED_SUBRESOURCE mapped = {};
        if (FAILED(context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return false;
        memcpy(mapped.pData, data, bytes);
        context->Unmap(buffer, 0);
        return true;
    }

    static bool EnsureBuffers(ID3D11Device1 *device)
    {
        if (sAlternateEyeActorInstance && sAlternateEyeActorPalette) return true;
        if (sAlternateEyeActorBufferCreationFailed) return false;
        D3D11_BUFFER_DESC desc = {};
        desc.ByteWidth = 64;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (SUCCEEDED(device->CreateBuffer(&desc, nullptr, &sAlternateEyeActorInstance))) {
            desc.ByteWidth = AlternateEyeActors::kPaletteBytes;
            desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            if (SUCCEEDED(device->CreateBuffer(&desc, nullptr, &sAlternateEyeActorPalette))) return true;
            sAlternateEyeActorInstance->Release();
            sAlternateEyeActorInstance = nullptr;
        }
        sAlternateEyeActorBufferCreationFailed = true;
        return false;
    }

public:
    void Prepare(ID3D11DeviceContext1 *context, ID3D11Device1 *device,
        const void *caller, const void *returnSlot, UINT64 shader, const AlternateEyeActors::Draw &draw)
    {
        using namespace AlternateEyeActors;
        const unsigned frame = G->frame_no;
        unsigned firstFrame = 0;
        if (!VRPose::GetAlternateEyeActorPairFrame(&firstFrame) || sDecalNativeViewFrame != frame ||
            !sIAVertexBuffers[1] || sIAStrides[1] != 64 || !sBoundVSCB[8])
            return;

        Owner owner = {};
        if (!VRPose::FindAlternateEyeActorOwner(caller, returnSlot, draw, &owner)) return;
        const auto *source = ViewDynamicShadowRange(sIAVertexBuffers[1], draw.offset, 64);
        if (!source) return;

        auto *nativePalette = sBoundVSCB[8];
        if (!sAlternateEyeActorPalettes.count(nativePalette)) {
            UINT bytes = 0;
            if (!IsBonePaletteBuffer(nativePalette, &bytes) || bytes != kPaletteBytes) return;
            sAlternateEyeActorPalettes.insert(nativePalette);
        }
        const auto snapshot = sBonePaletteCPUSnapshots.find(nativePalette);
        if (snapshot == sBonePaletteCPUSnapshots.end() || snapshot->second.frame != frame ||
            snapshot->second.data.size() != kPaletteBytes)
            return;

        float parent[16], world[12];
        memcpy(parent, source, sizeof(parent));
        AlternateEyeActorWorld(sDecalNativeView3x4, parent, world);
        for (float value : world)
            if (!std::isfinite(value)) return;

        const PoseKey key = {owner, shader, draw.count, draw.start, draw.base};
        const auto *palette = snapshot->second.data.data();
        if (frame == firstFrame) {
            sAlternateEyeActorHistory.Save(frame, key, world, palette);
            return;
        }

        const Pose *first = sAlternateEyeActorHistory.Find(firstFrame, frame, key);
        if (!first) return;
        const float dx = first->world[3] - world[3], dy = first->world[7] - world[7], dz = first->world[11] - world[11];
        // Keep native poses at teleports or discontinuities. Normal motion
        // during one eye interval stays within the measured one-metre bound.
        if (dx * dx + dy * dy + dz * dz > 1.0f) return;
        const UINT usedBytes = (1 + owner.bones * 3) * 16;
        if (!memcmp(world, first->world, sizeof(world)) && !memcmp(palette, first->palette, usedBytes)) return;

        // The first eye stores the actor in world space. Rebuild the native
        // view-relative transform with this frame's view and keep its metadata.
        VRPose::Multiply3x4Affine(sDecalNativeView3x4, first->world, parent);
        if (!EnsureBuffers(device)) return;
        context->IAGetVertexBuffers(1, 1, &instance_, &stride_, &offset_);
        context->VSGetConstantBuffers1(8, 1, &palette_, &firstConstant_, &numConstants_);
        if (instance_ != sIAVertexBuffers[1] || stride_ != 64 || offset_ != draw.offset ||
            palette_ != nativePalette || firstConstant_ != 0 || numConstants_ < kPaletteBytes / 16)
            return;
        if (!Upload(context, sAlternateEyeActorInstance, parent, sizeof(parent)) ||
            !Upload(context, sAlternateEyeActorPalette, first->palette, kPaletteBytes))
            return;

        const UINT zero = 0;
        context->IASetVertexBuffers(1, 1, &sAlternateEyeActorInstance, &stride_, &zero);
        context->VSSetConstantBuffers(8, 1, &sAlternateEyeActorPalette);
        context_ = context;
    }

    ~AlternateEyeActorDraw()
    {
        if (context_) {
            context_->IASetVertexBuffers(1, 1, &instance_, &stride_, &offset_);
            if (numConstants_ == D3D11_REQ_CONSTANT_BUFFER_ELEMENT_COUNT)
                context_->VSSetConstantBuffers(8, 1, &palette_);
            else
                context_->VSSetConstantBuffers1(8, 1, &palette_, &firstConstant_, &numConstants_);
        }
        if (palette_) palette_->Release();
        if (instance_) instance_->Release();
    }
};

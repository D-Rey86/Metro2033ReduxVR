#pragma once

// Metro2033ReduxVR: picture-in-picture magnifying scopes.
// The headset keeps its normal field of view. The lens uses the narrow
// camera when available, with an eye-image fallback. When Metro
// draws the eyepiece glass (forward transparent pass, after the lit scene and
// the scope's own reticle are in the eye's HDR target), this guard
//   1. copies each eye's current colour target into a 2-slice texture
//      (slice 0 = the bound target, slice 1 = its True Stereo twin),
//   2. binds a mod-owned pixel shader that samples that copy around the
//      point at infinity on the scope axis, projected into the drawing eye
//      (from the VS replacement 61da6143d63dcad3, which outputs it only while
//      row 13 is set), scaled down by the magnification, with an edge
//      vignette, opaque,
//   3. restores Metro's pixel shader, resource and sampler afterwards.
// Both eyes' submissions happen inside the one hooked draw call, like the
// collimated reticle, so one guard covers them.
//
// Rows while active (zero otherwise):
//   row 13: x = 1 enable, y = magnification, z = 1 if slice 1 holds the
//           other eye (True Stereo), w = sharp view blend
//   row 14: x, y = eyepiece centre (mesh-local XY), z = eyepiece radius (m)
//   row 15: x, y = 1 / target width, height; z, w = width, height

#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>

#include "Globals.h"
#include "StereoTwin.h"

namespace PipScope {

	static const int kEnableRow = 13;
	static const int kLensRow = 14;
	static const int kTargetRow = 15;
	// SHARP SCOPE VIEW: x, y = the scope camera's axis in eye 0's target UV,
	// z, w = in eye 1's. Row 14 w selects eye enlargement (0), the scope
	// camera alone (1), native 2x reticle lift (2), or a drawn 4x reticle (3).
	static const int kSharpRow = 16;
	static const UINT kSlot = 118;      // PS resource slot of the eye copy
	static const UINT kSamplerSlot = 15;

	static const UINT64 kGlassVS = 0x61DA6143D63DCAD3ull;
	static const UINT64 kEyepiecePS = 0xA30B9A0F0AB34132ull;
	static const UINT64 kObjectivePS = 0x631AAC8352FD0AEEull;

	// Eyepiece glass draws of the identified optics (Builds/pip-scopes-20261210):
	// exact index count, eyepiece centre and radius in mesh-local metres.
	// The optics' magnification, as the WHOLE VIEW zoom uses it (VRPose).
	static const float k2x = 1.744f, k4x = 3.488f;
	// The lens is magnified whenever it is drawn, not only near the eye.
	struct Eyepiece { UINT64 ps; UINT indexCount; float centreX, centreY, radius, magnification; };
	static const Eyepiece kEyepieces[] = {
		{ kEyepiecePS, 120, 0.0f, 0.0f, 0.0146f, k2x },     // 2X SCOPE (Kalash family), disc at local Z -0.122
		{ kEyepiecePS, 384, 0.0f, 0.028f, 0.0150f, k2x },   // 2X SCOPE (Tikhar)
		// 4X SCOPE rear lens (local Z -0.300) and objective (+0.270). Both
		// carry the image: the rear lens can be clipped by the near plane at
		// the eye, where the view through the tube ends at the objective.
		// Both sample the same per-frame copy (Resources::copiedFrame), so
		// they match pixel for pixel and nothing is magnified twice.
		{ kEyepiecePS, 60, -0.0002f, 0.063f, 0.0165f, k4x },
		{ kObjectivePS, 60, -0.001f, 0.1387f, 0.0161f, k4x },
	};
	// Magnification of a collimated scope crosshair (CollimatedReticle::kSights
	// 3 = 2X, 4 = 4X, 5 = Tikhar 2X).
	inline float SightMagnification(int sight) { return sight == 4 ? k4x : k2x; }

	inline const Eyepiece *Find(UINT64 vs, UINT64 ps, UINT indexCount, UINT instanceCount)
	{
		if (vs != kGlassVS || instanceCount != 1)
			return nullptr;
		for (const Eyepiece &e : kEyepieces)
			if (e.ps == ps && e.indexCount == indexCount)
				return &e;
		return nullptr;
	}

	static const char kPipPSSrc[] = R"(
Texture2DArray<float4> tEye : register(t118);
SamplerState sClamp : register(s15);
Texture1D<float4> IniParams : register(t120);
// Catmull-Rom bicubic from 9 bilinear taps: a sharper upsample than plain
// bilinear for the 1.7-3.5x magnified eye image.
float3 CatmullRom(float2 uv, float slice, float2 size, float2 texel)
{
	float2 p = uv * size;
	float2 t1 = floor(p - 0.5) + 0.5;
	float2 f = p - t1;
	float2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f));
	float2 w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
	float2 w2 = f * (0.5 + f * (2.0 - 1.5 * f));
	float2 w3 = f * f * (-0.5 + 0.5 * f);
	float2 w12 = w1 + w2;
	float2 o12 = w2 / w12;
	float2 u0 = (t1 - 1.0) * texel, u3 = (t1 + 2.0) * texel, u12 = (t1 + o12) * texel;
	float3 c = 0;
	c += tEye.SampleLevel(sClamp, float3(u0.x, u0.y, slice), 0).rgb * w0.x * w0.y;
	c += tEye.SampleLevel(sClamp, float3(u12.x, u0.y, slice), 0).rgb * w12.x * w0.y;
	c += tEye.SampleLevel(sClamp, float3(u3.x, u0.y, slice), 0).rgb * w3.x * w0.y;
	c += tEye.SampleLevel(sClamp, float3(u0.x, u12.y, slice), 0).rgb * w0.x * w12.y;
	c += tEye.SampleLevel(sClamp, float3(u12.x, u12.y, slice), 0).rgb * w12.x * w12.y;
	c += tEye.SampleLevel(sClamp, float3(u3.x, u12.y, slice), 0).rgb * w3.x * w12.y;
	c += tEye.SampleLevel(sClamp, float3(u0.x, u3.y, slice), 0).rgb * w0.x * w3.y;
	c += tEye.SampleLevel(sClamp, float3(u12.x, u3.y, slice), 0).rgb * w12.x * w3.y;
	c += tEye.SampleLevel(sClamp, float3(u3.x, u3.y, slice), 0).rgb * w3.x * w3.y;
	return max(c, 0);
}
float3 DrawDuplexReticle(float3 scene, float2 offsetPixels, float2 radiusPixels)
{
	// A fine intersection with heavier left, right and lower posts.
	float radius = min(radiusPixels.x, radiusPixels.y);
	float fine = clamp(radius * 0.007, 0.8, 2.0);
	float heavy = 3.0 * fine;
	float2 post = saturate(float2(offsetPixels.y, abs(offsetPixels.x)) - 0.6 * radiusPixels.yx + 0.5);
	float2 halfWidth = lerp(fine, heavy, post);
	float distance = min(abs(offsetPixels.x) - halfWidth.x, abs(offsetPixels.y) - halfWidth.y);
	float ink = saturate(0.5 - distance);
	float rim = saturate(1.5 - distance) - ink;
	// A subtle light edge keeps the dark lines readable in a shadow.
	float luminance = dot(scene, float3(0.2126, 0.7152, 0.0722));
	float darkBackground = 1.0 - smoothstep(0.04, 0.18, luminance);
	return lerp(scene, 0.16, rim * darkBackground * 0.65) * (1.0 - ink * 0.94);
}

float4 main(float4 pos : SV_Position, float4 uv : TEXCOORD0, float4 view : TEXCOORD1,
	float4 normal : TEXCOORD2, float4 bore : TEXCOORD3, float4 local : TEXCOORD4) : SV_Target
{
	float4 pip = IniParams.Load(int2(13, 0));
	float4 lens = IniParams.Load(int2(14, 0));
	float4 target = IniParams.Load(int2(15, 0));
	float2 pixel = pos.xy * target.xy;
	// Point at infinity on the scope axis, in this eye's target UV.
	float2 ndc = bore.xy / max(bore.w, 1e-6);
	float2 centre = float2(0.5 + 0.5 * ndc.x, 0.5 - 0.5 * ndc.y);
	float2 sampleUV = centre + (pixel - centre) / max(pip.y, 1.0);
	float slice = pip.z > 0.5 ? bore.z : 0;
	float3 colour;
	if (lens.w > 0.5) {
		// The scope camera looks along the calibrated aim axis. Use that
		// same axis as the centre of the 4x image and the new reticle.
		float4 sharp = IniParams.Load(int2(16, 0));
		float2 axis = bore.z > 0.5 ? sharp.zw : sharp.xy;
		bool duplex = lens.w > 2.5;
		float2 zoomOffset = duplex ? pixel - axis : (sampleUV - axis) * max(pip.y, 1.0);
		float2 sharpUV = 0.5 + zoomOffset;
		colour = CatmullRom(sharpUV, 4, target.zw, target.xy);
		float3 after = CatmullRom(sampleUV, slice, target.zw, target.xy);
		if (duplex) {
			float2 offsetPixels = zoomOffset * target.zw;
			float2 localPerPixel = float2(length(ddx(local.xy)), length(ddy(local.xy)));
			colour = DrawDuplexReticle(colour, offsetPixels, lens.z / max(localPerPixel, 1e-6));
		} else if (lens.w > 1.5) {
			float3 before = CatmullRom(sampleUV, slice + 2, target.zw, target.xy);
			float3 ratio = before > 1e-4 ? saturate(after / max(before, 1e-4)) : 1;
			// Nearby taps distinguish fine reticle marks from the Tikhar's
			// broad green tint. Sample between the axes and diagonals.
			float spread = 0;
			[unroll] for (int k = 0; k < 8; ++k) {
				float a = 0.3927 + 0.7854 * k;
				float2 o = float2(cos(a), sin(a)) * 5.0 * target.xy;
				float3 tb = tEye.SampleLevel(sClamp, float3(sampleUV + o, slice + 2), 0).rgb;
				float3 ta = tEye.SampleLevel(sClamp, float3(sampleUV + o, slice), 0).rgb;
				spread += saturate(dot(abs(ta - tb), 1) / (dot(tb, 1) + 0.03) * 1.5);
			}
			float keep = 1.0 - smoothstep(2.0, 4.0, spread);
			colour = colour * lerp(1, ratio, keep) + keep * max(after - before, 0);
		}
		// Beyond the clear aperture the glass shows what it always did (the
		// enlarged eye image of the scope's own ring), not the scope camera.
		float rhoS = length(local.xy - lens.xy) / max(lens.z, 1e-5);
		colour = lerp(after, colour, pip.w * (1 - smoothstep(0.93, 1.0, rhoS)));
	} else {
		colour = CatmullRom(sampleUV, slice, target.zw, target.xy);
	}
	float rho = length(local.xy - lens.xy) / max(lens.z, 1e-5);
	colour *= 1 - 0.55 * smoothstep(0.7, 1.0, rho);
	return float4(colour, 1);
}
)";

	struct Resources {
		ID3D11Device *device = nullptr;
		ID3D11PixelShader *ps = nullptr;
		ID3D11SamplerState *sampler = nullptr;
		ID3D11Texture2D *copy = nullptr;
		ID3D11ShaderResourceView *srv = nullptr;
		D3D11_TEXTURE2D_DESC copyDesc = {};
		bool failed = false;

		void ReleaseCopy()
		{
			if (srv) srv->Release();
			if (copy) copy->Release();
			srv = nullptr;
			copy = nullptr;
			copyDesc = {};
			copiedTarget = nullptr;
		}

		bool Ensure(ID3D11Device *dev)
		{
			if (dev != device) {
				if (ps) ps->Release();
				if (sampler) sampler->Release();
				ReleaseCopy();
				ps = nullptr;
				sampler = nullptr;
				failed = false;
				device = dev;
			}
			if (!failed && (!ps || !sampler)) {
				ID3DBlob *code = nullptr, *errors = nullptr;
				HRESULT hr = D3DCompile(kPipPSSrc, sizeof(kPipPSSrc) - 1, "vr_pip_scope_ps",
					nullptr, nullptr, "main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
				if (SUCCEEDED(hr) && code)
					hr = dev->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &ps);
				else
					LogInfo("PIP scope: PS compile failed: %s\n",
						errors ? (const char *)errors->GetBufferPointer() : "(no error text)");
				if (code) code->Release();
				if (errors) errors->Release();
				D3D11_SAMPLER_DESC sd = {};
				sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
				sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
				sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
				sd.MaxLOD = D3D11_FLOAT32_MAX;
				if (SUCCEEDED(hr))
					hr = dev->CreateSamplerState(&sd, &sampler);
				if (FAILED(hr) || !ps || !sampler) {
					LogInfo("PIP scope: resources unavailable (%x)\n", hr);
					failed = true;
				}
			}
			return !failed && ps && sampler;
		}

		// A 2-slice copy target matching the eye target's size and format.
		// The eye image copied this frame: every lens draw of the frame reuses
		// it, so a lens seen through another (4X rear lens and objective)
		// is magnified once, not twice, and the copy is paid once per frame.
		const void *copiedTarget = nullptr;
		UINT copiedSub = 0, copiedFrame = 0;
		bool copiedTwin = false;
		bool copiedSharp = false;
		UINT beforeFrame = ~0u;

		// sharp: SHARP SCOPE VIEW needs slices 2-4 as well; without it the
		// copy stays at two slices, as before the option existed.
		bool EnsureCopy(const D3D11_TEXTURE2D_DESC &eye, bool sharp = false)
		{
			if (copy && copyDesc.Width == eye.Width && copyDesc.Height == eye.Height
				&& copyDesc.Format == eye.Format && copyDesc.ArraySize == (sharp ? 5u : 2u))
				return true;
			ReleaseCopy();
			D3D11_TEXTURE2D_DESC d = {};
			d.Width = eye.Width;
			d.Height = eye.Height;
			d.MipLevels = 1;
			// Slices 0-1: each eye at the lens draw. 2-3: each eye just before
			// the scope's reticle was drawn (SHARP SCOPE VIEW lifts the
			// reticle out by comparing the two). 4: the scope camera's image.
			d.ArraySize = sharp ? 5 : 2;
			d.Format = eye.Format;
			d.SampleDesc.Count = 1;
			d.Usage = D3D11_USAGE_DEFAULT;
			d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			if (FAILED(device->CreateTexture2D(&d, nullptr, &copy)) || !copy) {
				LogInfo("PIP scope: copy texture %ux%u format %d failed\n", d.Width, d.Height, (int)d.Format);
				copy = nullptr;
				return false;
			}
			if (FAILED(device->CreateShaderResourceView(copy, nullptr, &srv)) || !srv) {
				ReleaseCopy();
				return false;
			}
			copyDesc = d;
			return true;
		}
	};
	inline Resources &Res() { static Resources r; return r; }

	static bool TargetOf(ID3D11RenderTargetView *rtv, ID3D11Texture2D **tex, UINT *sub, D3D11_TEXTURE2D_DESC *desc,
		UINT *slices);

	// SHARP SCOPE VIEW: called just before a scope's reticle is drawn, to keep
	// each eye's image without it (slices 2-3 of the copy).
	inline void CaptureBeforeReticle(ID3D11DeviceContext1 *context)
	{
		Resources &r = Res();
		if (!context || !r.device)
			return;
		ID3D11RenderTargetView *rtv = nullptr;
		context->OMGetRenderTargets(1, &rtv, nullptr);
		ID3D11Texture2D *eye0 = nullptr, *eye1 = nullptr;
		UINT sub0 = 0, sub1 = 0, slices = 1;
		D3D11_TEXTURE2D_DESC desc0 = {}, desc1 = {};
		const bool have = rtv && TargetOf(rtv, &eye0, &sub0, &desc0, &slices);
		if (have && slices == 1 && StereoTwin::gDoubleDraw && StereoTwin::gHaveTwins) {
			ID3D11RenderTargetView *twin = StereoTwin::TwinRTV(rtv);
			if (twin && (!TargetOf(twin, &eye1, &sub1, &desc1, nullptr) || desc1.Width != desc0.Width
				|| desc1.Height != desc0.Height || desc1.Format != desc0.Format)) {
				if (eye1) eye1->Release();
				eye1 = nullptr;
			}
		}
		if (rtv) rtv->Release();
		if (have && slices == 1 && r.EnsureCopy(desc0, true)) {
			context->CopySubresourceRegion(r.copy, 2, 0, 0, 0, eye0, sub0, nullptr);
			if (eye1)
				context->CopySubresourceRegion(r.copy, 3, 0, 0, 0, eye1, sub1, nullptr);
			r.beforeFrame = G->frame_no;
		}
		if (eye0) eye0->Release();
		if (eye1) eye1->Release();
	}

	// The colour resource and subresource a render target view writes, or
	// false for anything this path does not handle (MSAA, 3D, buffers).
	// slices: 1, or 2 for a single-pass view over both eyes' array slices.
	static bool TargetOf(ID3D11RenderTargetView *rtv, ID3D11Texture2D **tex, UINT *sub, D3D11_TEXTURE2D_DESC *desc,
		UINT *slices = nullptr)
	{
		*tex = nullptr;
		if (slices) *slices = 1;
		if (!rtv)
			return false;
		D3D11_RENDER_TARGET_VIEW_DESC rd;
		rtv->GetDesc(&rd);
		ID3D11Resource *res = nullptr;
		rtv->GetResource(&res);
		if (!res)
			return false;
		ID3D11Texture2D *t = nullptr;
		res->QueryInterface(__uuidof(ID3D11Texture2D), (void **)&t);
		res->Release();
		if (!t)
			return false;
		t->GetDesc(desc);
		UINT mip = 0, slice = 0;
		if (rd.ViewDimension == D3D11_RTV_DIMENSION_TEXTURE2D)
			mip = rd.Texture2D.MipSlice;
		else if (rd.ViewDimension == D3D11_RTV_DIMENSION_TEXTURE2DARRAY
			&& (rd.Texture2DArray.ArraySize == 1 || (slices && rd.Texture2DArray.ArraySize == 2))) {
			mip = rd.Texture2DArray.MipSlice;
			slice = rd.Texture2DArray.FirstArraySlice;
			if (slices) *slices = rd.Texture2DArray.ArraySize;
		} else {
			t->Release();
			return false;
		}
		if (desc->SampleDesc.Count != 1 || mip != 0) {
			t->Release();
			return false;
		}
		*sub = D3D11CalcSubresource(mip, slice, desc->MipLevels);
		*tex = t;
		return true;
	}

	class Guard {
		ID3D11DeviceContext1 *context_ = nullptr;
		ID3D11Resource *iniTexture_ = nullptr;
		ID3D11PixelShader *gamePS_ = nullptr;
		ID3D11ClassInstance *gamePSInstances_[8];
		UINT gamePSInstanceCount_ = 0;
		ID3D11ShaderResourceView *gameSRV_ = nullptr;
		ID3D11SamplerState *gameSampler_ = nullptr;

		static bool Upload(ID3D11DeviceContext1 *context, ID3D11Resource *iniTexture)
		{
			D3D11_MAPPED_SUBRESOURCE m;
			if (FAILED(context->Map(iniTexture, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
				return false;
			memcpy(m.pData, G->iniParams.data(), sizeof(DirectX::XMFLOAT4) * G->iniParams.size());
			context->Unmap(iniTexture, 0);
			return true;
		}

		static void Clear()
		{
			for (int row : {kEnableRow, kLensRow, kTargetRow, kSharpRow})
				G->iniParams[row] = DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
		}

	public:
		// magnification: the identified optic's scale (1.744 / 3.488);
		// nothing happens unless it is above 1.
		// sharpSource / sharpAxis: the SHARP SCOPE VIEW image (the third
		// target of the bound colour target) and its axis in each eye's UV;
		// null to show the enlarged eye image.
		Guard(ID3D11DeviceContext1 *context, ID3D11Resource *iniTexture, const Eyepiece *eyepiece,
			float magnification, ID3D11Resource *sharpSource = nullptr, const float *sharpAxis = nullptr, float sharpWeight = 1.0f)
		{
			if (!eyepiece || !context || !iniTexture || magnification <= 1.01f
				|| G->iniParams.size() <= (size_t)kSharpRow)
				return;
			ID3D11Device *dev = nullptr;
			context->GetDevice(&dev);
			if (!dev)
				return;
			Resources &r = Res();
			const bool ready = r.Ensure(dev);
			dev->Release();
			if (!ready)
				return;

			ID3D11RenderTargetView *rtv = nullptr;
			context->OMGetRenderTargets(1, &rtv, nullptr);
			ID3D11Texture2D *eye0 = nullptr;
			UINT sub0 = 0;
			D3D11_TEXTURE2D_DESC desc0 = {};
			UINT slices = 1;
			const bool haveEye0 = TargetOf(rtv, &eye0, &sub0, &desc0, &slices);
			ID3D11Texture2D *eye1 = nullptr;
			UINT sub1 = 0;
			D3D11_TEXTURE2D_DESC desc1 = {};
			if (haveEye0 && slices == 2) {
				// Single-pass target: the other eye is the next array slice.
				eye0->AddRef();
				eye1 = eye0;
				sub1 = sub0 + desc0.MipLevels;
			} else if (haveEye0 && StereoTwin::gDoubleDraw && StereoTwin::gHaveTwins) {
				ID3D11RenderTargetView *twin = StereoTwin::TwinRTV(rtv);
				if (twin && (!TargetOf(twin, &eye1, &sub1, &desc1)
					|| desc1.Width != desc0.Width || desc1.Height != desc0.Height
					|| desc1.Format != desc0.Format)) {
					if (eye1) eye1->Release();
					eye1 = nullptr;
				}
			}
			if (rtv) rtv->Release();
			if (!haveEye0 || !r.EnsureCopy(desc0, sharpSource != nullptr || r.beforeFrame == G->frame_no)) {
				if (eye0) eye0->Release();
				if (eye1) eye1->Release();
				return;
			}
			const bool twin = eye1 != nullptr;
			bool sharp = false;
			if (sharpSource && sharpAxis) {
				D3D11_RESOURCE_DIMENSION dim = D3D11_RESOURCE_DIMENSION_UNKNOWN;
				sharpSource->GetType(&dim);
				D3D11_TEXTURE2D_DESC sd = {};
				if (dim == D3D11_RESOURCE_DIMENSION_TEXTURE2D)
					static_cast<ID3D11Texture2D *>(sharpSource)->GetDesc(&sd);
				sharp = sd.Width == desc0.Width && sd.Height == desc0.Height && sd.Format == desc0.Format
					&& sd.SampleDesc.Count == 1;
			}
			if (r.copiedTarget != eye0 || r.copiedSub != sub0 || r.copiedFrame != G->frame_no
				|| r.copiedTwin != twin || r.copiedSharp != sharp) {
				if (sharp)
					context->CopySubresourceRegion(r.copy, 4, 0, 0, 0,
						sharpSource, sub0 % desc0.MipLevels, nullptr);
				context->CopySubresourceRegion(r.copy, 0, 0, 0, 0, eye0, sub0, nullptr);
				if (eye1)
					context->CopySubresourceRegion(r.copy, 1, 0, 0, 0, eye1, sub1, nullptr);
				r.copiedTarget = eye0;
				r.copiedSub = sub0;
				r.copiedFrame = G->frame_no;
				r.copiedTwin = twin;
				r.copiedSharp = sharp;
			}
			eye0->Release();
			if (eye1) eye1->Release();

			float sourceMode = 0.0f;
			if (sharp) {
				if (eyepiece->magnification == k4x)
					sourceMode = 3.0f;
				else
					sourceMode = r.beforeFrame == G->frame_no ? 2.0f : 1.0f;
			}
			G->iniParams[kEnableRow] = DirectX::XMFLOAT4(1.0f, magnification, twin ? 1.0f : 0.0f, sharpWeight);
			G->iniParams[kLensRow] = DirectX::XMFLOAT4(eyepiece->centreX, eyepiece->centreY, eyepiece->radius, sourceMode);
			G->iniParams[kSharpRow] = sharp
				? DirectX::XMFLOAT4(sharpAxis[0], sharpAxis[1], sharpAxis[2], sharpAxis[3])
				: DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
			G->iniParams[kTargetRow] = DirectX::XMFLOAT4(1.0f / desc0.Width, 1.0f / desc0.Height,
				float(desc0.Width), float(desc0.Height));
			if (!Upload(context, iniTexture)) {
				Clear();
				return;
			}
			context_ = context;
			iniTexture_ = iniTexture;
			gamePSInstanceCount_ = ARRAYSIZE(gamePSInstances_);
			context->PSGetShader(&gamePS_, gamePSInstances_, &gamePSInstanceCount_);
			context->PSGetShaderResources(kSlot, 1, &gameSRV_);
			context->PSGetSamplers(kSamplerSlot, 1, &gameSampler_);
			context->PSSetShader(r.ps, nullptr, 0);
			context->PSSetShaderResources(kSlot, 1, &r.srv);
			context->PSSetSamplers(kSamplerSlot, 1, &r.sampler);
		}

		~Guard()
		{
			if (!context_)
				return;
			context_->PSSetShader(gamePS_, gamePSInstances_, gamePSInstanceCount_);
			context_->PSSetShaderResources(kSlot, 1, &gameSRV_);
			context_->PSSetSamplers(kSamplerSlot, 1, &gameSampler_);
			if (gamePS_) gamePS_->Release();
			for (UINT i = 0; i < gamePSInstanceCount_; ++i)
				if (gamePSInstances_[i]) gamePSInstances_[i]->Release();
			if (gameSRV_) gameSRV_->Release();
			if (gameSampler_) gameSampler_->Release();
			Clear();
			Upload(context_, iniTexture_);
		}

		bool Active() const { return context_ != nullptr; }

		Guard(const Guard &) = delete;
		Guard &operator=(const Guard &) = delete;
	};
}

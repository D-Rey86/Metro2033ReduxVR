#pragma once

// Metro2033ReduxVR: collimated (parallax-free) reflex/holographic reticles.
//
// Metro draws a reflex reticle as a small flat textured quad or disc near the
// sight glass, using rigid-instance VS 255A848E4649B9DB or (REFLEX SIGHT)
// AE8EE3FAFC5A1C9E. The replacement shaders (ShaderFixes/<hash>-vs_replace.txt)
// move that mesh's
// vertices on their own plane so each eye sees the reticle along a fixed
// gun-relative direction, like a real collimator.
//
// The shader only does that while IniParams rows 6 and 7 describe the sight
// being drawn. A d3dx.ini [ShaderOverride] cannot set them for the held gun:
// viewmodel weapon draws are re-submitted per eye from the mod's private
// instance path, which returns before BeforeDraw runs command lists. This
// guard sets the rows for the duration of one hooked draw call (covering both
// eyes' submissions) and clears them again on every exit path.
//
// Rows (all zero = original behaviour):
//   row 6: x, y = reticle centre in mesh-local XY; z = reticle plane local Z;
//          w = glass (window) plane local Z
//   row 7: x = 1 enable; y = design eye relief (m); z, w = window half-size (m)
//
// Only measured sights are listed. Each entry is identified by the exact
// shader and index count, and the shader additionally requires every vertex
// to lie on the listed plane inside the listed window, so another
// part using the same shader is drawn unchanged.
//
// Self-lit reticle. Metro shades the reticle like scene geometry: the pixel
// shader fades it against the depth buffer and with distance, and its colour
// is a plain texture value that the frame's exposure and tonemap darken or
// wash out. VR shooters draw reflex dots self-lit instead, so they stay
// readable against lamps and lit walls. For the same qualified draws, and only
// when the game's own reticle pixel shader is bound (both are shared with
// other draws, so they are never replaced globally), the guard binds a
// mod-owned pixel shader and a premultiplied-alpha blend state:
//   - the dot covers the background (alpha-over), no depth or distance fade
//   - its texture hue is normalised to full saturation and scaled to HDR
//     intensity (REFLEX BRIGHTNESS in the VR menu; 0 keeps Metro's shading)
//   - a faint halo of the same colour adds light around it, never darkens
// Row 12 carries the light parameters while the guard is active:
//   row 12: x = core intensity, y = halo strength, z = halo blur in mip
//           levels, w = 1 alpha-blended reticle, 2 additive reticle

#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <cstring>

#include "Globals.h"

namespace CollimatedReticle {

	static const int kCentreRow = 6;
	static const int kParamsRow = 7;
	static const int kLightRow = 12;
	// Row 16 is also used during the separate, non-overlapping PiP glass pass.
	// Only the GPU upload for a reflex draw carries these screen centers.
	static const int kReflexRow = 16;
	static bool ProjectReflex(DirectX::XMFLOAT4 &centers);

	// The game's reticle pixel shaders (see the header comment). The
	// self-lit path only replaces these; any other shader bound to a
	// qualified draw keeps drawing unchanged.
	static const UINT64 kReticlePS = 0x0B10C41A3E3D6BEBull;
	static const UINT64 kReflexPS = 0xF75B45FF6DC5971Cull;

	struct Sight {
		UINT64 vs;
		UINT indexCount;
		float centreX, centreY, planeZ, glassZ;
		float relief, windowX, windowY;
		// A magnifying scope's crosshair: Metro's own shading (never
		// self-lit), and in PICTURE-IN-PICTURE its relief grows with the
		// magnification so it keeps its size relative to the eyepiece.
		bool scope = false;
	};

	// Measured in the Firing Range (Builds/vr-sights-20261208, GOG, OpenXR
	// simulator). Local units are the mesh's int16 positions x 0.000366210938.
	// relief = distance from the flat game's ADS camera to the reticle plane
	// with the native aim engaged, so the reticle subtends the same angle as
	// in the flat game. A real collimated sight has one reticle angle, so a
	// sight shared by two weapons gets one value (see NIGHT VISION SIGHT).
	static const Sight kSights[] = {
		// REFLEX SIGHT (Kalash): red dot quad on VS AE8E..., 2.3 cm beyond its
		// glass (255A.../C2E6..., 120 indices, half-size 16.9 x 13.2 mm).
		// Native aim: dot plane 0.3865 m from the camera.
		{ 0xAE8EE3FAFC5A1C9Eull, 6, 0.0f, 0.0f, 75 * 0.000366210938f, 13 * 0.000366210938f,
			0.3865f, 0.0160f, 0.0125f },
		// COMPACT REFLEX SIGHT (Hellbreath): dot quad on 255A..., lens
		// (6019.../08A6..., 78 indices) 1 cm nearer the eye, half-size 14.5 mm.
		// Native aim: 0.2660 m.
		{ 0x255A848E4649B9DBull, 6, -0.000183f, 0.008423f, -206 * 0.000366210938f,
			-234.5f * 0.000366210938f, 0.2660f, 0.0140f, 0.0140f },
		// NIGHT VISION SIGHT (Kalash, Helsing): reticle texture on a disc that
		// fills the tube, so the window is the disc itself (half-size 16.9 mm).
		// Native aim: 0.3575 m (Kalash), 0.4544 m (Helsing); the mean keeps
		// both within 12% of their flat-game size.
		{ 0x255A848E4649B9DBull, 24, 0.0f, 0.0f, -224 * 0.000366210938f, -224 * 0.000366210938f,
			0.406f, 0.0160f, 0.0160f },
		// Magnifying-scope crosshairs (Builds/pip-scopes-20261210), collimated
		// in the lens. Design eye 6 cm behind the eyepiece glass, so
		// a centred eye sees the crosshair at the size Metro paints it; the
		// window is the reticle quad's own extent (the eyepiece housing
		// occludes the rest).
		// 2X SCOPE (Kalash family): crosshair quad at local Z -0.0861,
		// eyepiece glass (61DA..., 120 indices) at -0.122, radius 14.6 mm.
		{ 0xAE8EE3FAFC5A1C9Eull, 24, 0.0f, 0.0f, -0.0861f, -0.122f,
			0.0961f, 0.0215f, 0.0215f, true },
		// 4X SCOPE (Hellbreath): crosshair at local Z -0.0692, rear lens at
		// -0.300 centred 63 mm up.
		{ 0xAE8EE3FAFC5A1C9Eull, 27, -0.0004f, 0.0628f, -0.0692f, -0.300f,
			0.2908f, 0.0205f, 0.0205f, true },
		// 2X SCOPE (Tikhar): green ring reticle at local Z +0.0828, glass
		// (61DA..., 384 indices) around +0.007.
		{ 0x255A848E4649B9DBull, 48, 0.0001f, 0.028f, 0.0828f, 0.007f,
			0.1358f, 0.0150f, 0.0150f, true },
	};

	inline const Sight *Find(UINT64 vsHash, UINT64 psHash, UINT indexCount, UINT instanceCount)
	{
		// The NV filter and Tikhar crosshair both use 255A… with 48 indices.
		// Only the crosshair uses the additive reticle material.
		if (instanceCount != 1 || (psHash != kReticlePS && psHash != kReflexPS))
			return nullptr;
		for (const Sight &s : kSights)
			if (s.vs == vsHash && s.indexCount == indexCount)
				return &s;
		return nullptr;
	}

	// Same inputs as both game reticle shaders (SV_Position, TEXCOORD0,
	// TEXCOORD1), so it links with the original and replacement VS alike.
	static const char kSelfLitPSSrc[] = R"(
Texture2D<float4> tBase : register(t0);
SamplerState sWrap : register(s2);
Texture1D<float4> IniParams : register(t120);
float4 main(float4 pos : SV_Position, float4 uv : TEXCOORD0, float4 fade : TEXCOORD1) : SV_Target
{
	// x = core intensity, y = halo strength, z = halo blur (mip levels above
	// the drawn one), w = 1 alpha-blended reticle, 2 additive reticle
	float4 light = IniParams.Load(int2(12, 0));
	float4 tex = tBase.Sample(sWrap, uv.xy);
	float peak = max(max(tex.r, tex.g), tex.b);
	// The REFLEX dot is alpha-blended: its shape is in alpha. The other
	// reticles are added onto the scene: their shape is the colour itself
	// over a black (often opaque) background.
	bool additive = light.w > 1.5;
	// Additive reticle textures carry faint colour noise across the whole
	// disc (invisible when Metro adds it at scene brightness). Keep only
	// the drawn lines so the boost does not light the noise up.
	// Metro adds these with (ONE, ONE), so their alpha never mattered.
	float core = additive ? saturate((peak - 0.2) / 0.6) : tex.a;
	core = saturate(core * uv.z);
	float3 colour = peak > 1e-4 ? tex.rgb / peak : float3(0, 0, 0);
	// Glow: the same texture blurred by sampling a smaller mip at the same
	// UV, so it follows the reticle's shape on screen and never reaches
	// neighbouring atlas images. It only adds light.
	float lod = tBase.CalculateLevelOfDetail(sWrap, uv.xy);
	float4 b1 = tBase.SampleLevel(sWrap, uv.xy, lod + light.z * 0.5);
	float4 b2 = tBase.SampleLevel(sWrap, uv.xy, lod + light.z);
	float blur = additive
		? saturate((0.5 * (max(max(b1.r, b1.g), b1.b) + max(max(b2.r, b2.g), b2.b)) - 0.1) / 0.5)
		: 0.5 * (b1.a + b2.a);
	float halo = saturate(blur * uv.z) * light.y * (1 - core);
	return float4(colour * light.x * (core + halo), core);
}
)";

	// Lazily created per device; one reticle draw at a time on the immediate
	// context, so plain statics are sufficient.
	struct SelfLitResources {
		ID3D11Device *device = nullptr;
		ID3D11PixelShader *ps = nullptr;
		ID3D11BlendState *blend = nullptr;
		bool failed = false;

		bool Ensure(ID3D11DeviceContext1 *context)
		{
			ID3D11Device *dev = nullptr;
			context->GetDevice(&dev);
			if (!dev)
				return false;
			if (dev != device) {
				if (ps) ps->Release();
				if (blend) blend->Release();
				ps = nullptr;
				blend = nullptr;
				failed = false;
				device = dev;
			}
			if (!failed && (!ps || !blend)) {
				ID3DBlob *code = nullptr, *errors = nullptr;
				HRESULT hr = D3DCompile(kSelfLitPSSrc, sizeof(kSelfLitPSSrc) - 1, "vr_self_lit_reticle_ps",
					nullptr, nullptr, "main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
				if (SUCCEEDED(hr) && code)
					hr = dev->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &ps);
				else
					LogInfo("Collimated reticle: self-lit PS compile failed: %s\n",
						errors ? (const char *)errors->GetBufferPointer() : "(no error text)");
				if (code) code->Release();
				if (errors) errors->Release();
				D3D11_BLEND_DESC bd = {};
				D3D11_RENDER_TARGET_BLEND_DESC &rt = bd.RenderTarget[0];
				rt.BlendEnable = TRUE;
				rt.SrcBlend = D3D11_BLEND_ONE;
				rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
				rt.BlendOp = D3D11_BLEND_OP_ADD;
				rt.SrcBlendAlpha = D3D11_BLEND_ZERO;
				rt.DestBlendAlpha = D3D11_BLEND_ONE;
				rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
				// Metro writes colour only for these draws; keep its alpha channel.
				rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED
					| D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
				if (SUCCEEDED(hr))
					hr = dev->CreateBlendState(&bd, &blend);
				if (FAILED(hr) || !ps || !blend) {
					LogInfo("Collimated reticle: self-lit resources unavailable (%x)\n", hr);
					failed = true;
				}
			}
			dev->Release();
			return !failed && ps && blend;
		}
	};
	inline SelfLitResources &SelfLit() { static SelfLitResources r; return r; }

	// REFLEX BRIGHTNESS 100% = this core intensity in the scene's linear HDR
	// colour. See docs/VR_SIGHTS_2026-12-08.md for the measurement.
	static const float kCoreIntensity = 4.0f;
	static const float kHaloStrength = 0.35f;
	static const float kHaloBlurLevels = 4.0f;

	class Guard {
		ID3D11DeviceContext1 *context_ = nullptr;
		ID3D11Resource *iniTexture_ = nullptr;
		bool selfLit_ = false;
		ID3D11PixelShader *gamePS_ = nullptr;
		ID3D11ClassInstance *gamePSInstances_[8]; // filled only on the self-lit path
		UINT gamePSInstanceCount_ = 0;
		ID3D11BlendState *gameBlend_ = nullptr;
		FLOAT gameBlendFactor_[4] = {};
		UINT gameSampleMask_ = 0;

		static bool Upload(ID3D11DeviceContext1 *context, ID3D11Resource *iniTexture, const Sight *sight = nullptr)
		{
			D3D11_MAPPED_SUBRESOURCE m;
			if (FAILED(context->Map(iniTexture, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
				return false;
			memcpy(m.pData, G->iniParams.data(),
				sizeof(DirectX::XMFLOAT4) * G->iniParams.size());
#if defined(METRO_CONTROLLER_GRIP_HANDS)
			if (sight) {
				// Select the current attachment before computing its first frame.
				const int kind = int(sight - kSights);
				VRPose::NoteCollimatedSightDraw(kind);
				DirectX::XMFLOAT4 centers;
				if ((kind == 0 || kind == 1) && G->iniParams.size() > kReflexRow && ProjectReflex(centers)) {
					auto *rows = static_cast<DirectX::XMFLOAT4 *>(m.pData);
					rows[kReflexRow] = centers;
					rows[kParamsRow].x = 2.0f;
				}
			}
#endif
			context->Unmap(iniTexture, 0);
			return true;
		}

		static void Write(const Sight *s, float intensity, float mode, float reliefScale = 1.0f)
		{
			DirectX::XMFLOAT4 &centre = G->iniParams[kCentreRow];
			DirectX::XMFLOAT4 &params = G->iniParams[kParamsRow];
			DirectX::XMFLOAT4 &light = G->iniParams[kLightRow];
			if (s) {
				centre = DirectX::XMFLOAT4(s->centreX, s->centreY, s->planeZ, s->glassZ);
				params = DirectX::XMFLOAT4(1.0f, s->relief * reliefScale, s->windowX, s->windowY);
			} else {
				centre = DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
				params = DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
			}
			light = s && intensity > 0.0f
				? DirectX::XMFLOAT4(intensity, kHaloStrength, kHaloBlurLevels, mode)
				: DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
		}

	public:
		// brightnessPercent: REFLEX BRIGHTNESS; 0 keeps Metro's own reticle
		// shading. pixelShader: hash of the game PS bound for this draw.
		// scopeReliefScale: the PICTURE-IN-PICTURE magnification while a scope
		// is engaged in that mode, else 1.
		Guard(ID3D11DeviceContext1 *context, ID3D11Resource *iniTexture, const Sight *sight,
			UINT64 pixelShader, int brightnessPercent, float scopeReliefScale = 1.0f)
		{
			if (!sight || !context || !iniTexture ||
				G->iniParams.size() <= (size_t)kLightRow)
				return;
			const float reliefScale = sight->scope && scopeReliefScale > 1.0f ? scopeReliefScale : 1.0f;
			bool selfLit = !sight->scope && brightnessPercent > 0
				&& (pixelShader == kReticlePS || pixelShader == kReflexPS)
				&& SelfLit().Ensure(context);
			// Metro alpha-blends the REFLEX dot and adds the others (ONE, ONE).
			// The self-lit shader reads the reticle's shape accordingly.
			float mode = 0.0f;
			if (selfLit) {
				context->OMGetBlendState(&gameBlend_, gameBlendFactor_, &gameSampleMask_);
				D3D11_BLEND_DESC bd = {};
				if (gameBlend_)
					gameBlend_->GetDesc(&bd);
				const D3D11_RENDER_TARGET_BLEND_DESC &rt = bd.RenderTarget[0];
				if (rt.BlendEnable && rt.SrcBlend == D3D11_BLEND_SRC_ALPHA && rt.DestBlend == D3D11_BLEND_INV_SRC_ALPHA)
					mode = 1.0f;
				else if (rt.BlendEnable && rt.SrcBlend == D3D11_BLEND_ONE && rt.DestBlend == D3D11_BLEND_ONE)
					mode = 2.0f;
				else {
					// Unknown blending: leave Metro's own reticle untouched.
					if (gameBlend_) gameBlend_->Release();
					gameBlend_ = nullptr;
					selfLit = false;
				}
			}
			const float intensity = selfLit ? kCoreIntensity * brightnessPercent / 100.0f : 0.0f;
			Write(sight, intensity, mode, reliefScale);
			if (!Upload(context, iniTexture, sight)) {
				Write(nullptr, 0.0f, 0.0f);
				if (gameBlend_) gameBlend_->Release();
				gameBlend_ = nullptr;
				return;
			}
			context_ = context;
			iniTexture_ = iniTexture;
			if (selfLit) {
				gamePSInstanceCount_ = ARRAYSIZE(gamePSInstances_);
				context->PSGetShader(&gamePS_, gamePSInstances_, &gamePSInstanceCount_);
				context->PSSetShader(SelfLit().ps, nullptr, 0);
				context->OMSetBlendState(SelfLit().blend, gameBlendFactor_, gameSampleMask_);
				selfLit_ = true;
			}
		}

		~Guard()
		{
			if (!context_)
				return;
			if (selfLit_) {
				context_->PSSetShader(gamePS_, gamePSInstances_, gamePSInstanceCount_);
				context_->OMSetBlendState(gameBlend_, gameBlendFactor_, gameSampleMask_);
				if (gamePS_) gamePS_->Release();
				for (UINT i = 0; i < gamePSInstanceCount_; ++i)
					if (gamePSInstances_[i]) gamePSInstances_[i]->Release();
				if (gameBlend_) gameBlend_->Release();
			}
			Write(nullptr, 0.0f, 0.0f);
			Upload(context_, iniTexture_);
		}

		bool SelfLitActive() const { return selfLit_; }

		bool Active() const { return context_ != nullptr; }

		Guard(const Guard &) = delete;
		Guard &operator=(const Guard &) = delete;
	};
}

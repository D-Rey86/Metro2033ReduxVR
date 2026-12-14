// Private, development-only viewmodel draw capture for measuring sight
// reticles. Compiled only with METRO_SIGHT_CAPTURE; never in a release DLL.
//
// Request: game-local vr_sight_capture_request.txt holding "pid id ms".
// While active, every first-seen viewmodel single-instance draw writes one
// record to vr_sight_capture.bin: header, 64-byte instance, and for draws of
// at most 512 indices the indices and the referenced vertex range of stream 0.
#if defined(METRO_SIGHT_CAPTURE)
#include <set>
#include <tuple>
static FILE *sSightCapture = nullptr;
static FILE *sSightState = nullptr;   // text: pipeline state of each record
// Per kSights entry: reticle draws seen with rows uploaded (low 16 bits) and
// with the upload refused (high 16 bits).
static unsigned sSightGateDraws[_countof(CollimatedReticle::kSights)] = {};
static ULONGLONG sSightCaptureEnd = 0, sSightCapturePoll = 0;
static unsigned sSightCaptureLast = 0;
static std::set<std::tuple<UINT64, UINT64, UINT, UINT, INT>> sSightCaptureSeen;

static void SightCaptureDraw(ID3D11DeviceContext1 *ctx, UINT64 vs, UINT64 ps,
	UINT count, UINT start, INT base, UINT startInstance)
{
	const ULONGLONG now = GetTickCount64();
	if (sSightCapture && now >= sSightCaptureEnd) {
		fclose(sSightCapture);
		sSightCapture = nullptr;
		if (sSightState)
			fclose(sSightState);
		sSightState = nullptr;
	}
	if (now >= sSightCapturePoll) {
		sSightCapturePoll = now + 200;
		FILE *request = nullptr;
		if (!fopen_s(&request, "vr_sight_capture_request.txt", "r") && request) {
			unsigned pid = 0, id = 0, ms = 0;
			const int n = fscanf_s(request, "%u %u %u", &pid, &id, &ms);
			fclose(request);
			if (n == 3 && pid == GetCurrentProcessId() && id > sSightCaptureLast && ms && ms <= 20000) {
				sSightCaptureLast = id;
				if (sSightCapture)
					fclose(sSightCapture);
				if (sSightState)
					fclose(sSightState);
				sSightCapture = nullptr;
				sSightState = nullptr;
				char name[64];
				sprintf_s(name, "vr_sight_capture_%u.bin", id);
				fopen_s(&sSightCapture, name, "wb");
				sprintf_s(name, "vr_sight_state_%u.txt", id);
				fopen_s(&sSightState, name, "w");
				sSightCaptureEnd = now + ms;
				sSightCaptureSeen.clear();
			}
		}
	}
	if (!sSightCapture)
		return;
	if (!sSightCaptureSeen.insert(std::make_tuple(vs, ps, count, start, base)).second)
		return;

	const UINT indexSize = sIAIndexFormat == DXGI_FORMAT_R32_UINT ? 4 : 2;
	unsigned char *indices = nullptr, *vertices = nullptr;
	UINT minIndex = 0, maxIndex = 0, vertexBytes = 0;
	if (count <= 512 && sIAIndexBuffer && sIAVertexBuffers[0] && sIAStrides[0]) {
		indices = ReadBufferRange(ctx, sIAIndexBuffer, sIAIndexOffset + start * indexSize, count * indexSize);
		if (indices) {
			minIndex = 0xFFFFFFFFu;
			for (UINT i = 0; i < count; i++) {
				const UINT v = indexSize == 4 ? ((UINT *)indices)[i] : ((unsigned short *)indices)[i];
				minIndex = min(minIndex, v);
				maxIndex = max(maxIndex, v);
			}
			const long long first = (long long)minIndex + base;
			const UINT n = maxIndex - minIndex + 1;
			if (first >= 0 && n <= 4096) {
				vertexBytes = n * sIAStrides[0];
				vertices = ReadBufferRange(ctx, sIAVertexBuffers[0],
					sIAOffsets[0] + (UINT)first * sIAStrides[0], vertexBytes);
			}
		}
	}
	float instance[16] = {};
	const unsigned char *inst = sIAVertexBuffers[1] && sIAStrides[1] == 64
		? ViewDynamicShadowRange(sIAVertexBuffers[1], sIAOffsets[1] + startInstance * 64, 64) : nullptr;
	if (inst)
		memcpy(instance, inst, sizeof(instance));

	const unsigned header[16] = {
		0x53494748u, G->frame_no, (unsigned)vs, (unsigned)(vs >> 32), (unsigned)ps, (unsigned)(ps >> 32),
		count, start, (unsigned)base, indexSize, sIAStrides[0], minIndex, maxIndex,
		indices ? count * indexSize : 0u, vertices ? vertexBytes : 0u, inst ? 1u : 0u };
	fwrite(header, sizeof(header), 1, sSightCapture);
	fwrite(instance, sizeof(instance), 1, sSightCapture);
	if (indices)
		fwrite(indices, count * indexSize, 1, sSightCapture);
	if (vertices)
		fwrite(vertices, vertexBytes, 1, sSightCapture);
	fflush(sSightCapture);
	if (sSightState) {
		// Blend, target, depth and base texture of this draw, for the
		// reticle brightness work.
		ID3D11BlendState *blend = nullptr; float factor[4] = {}; UINT mask = 0;
		ctx->OMGetBlendState(&blend, factor, &mask);
		D3D11_BLEND_DESC bd = {}; bool hasBlend = blend != nullptr;
		if (blend) { blend->GetDesc(&bd); blend->Release(); }
		const D3D11_RENDER_TARGET_BLEND_DESC &b = bd.RenderTarget[0];
		ID3D11RenderTargetView *rtv[2] = {}; ID3D11DepthStencilView *dsv = nullptr;
		ctx->OMGetRenderTargets(2, rtv, &dsv);
		D3D11_RENDER_TARGET_VIEW_DESC rd = {}; UINT rw = 0, rh = 0;
		if (rtv[0]) {
			rtv[0]->GetDesc(&rd);
			ID3D11Resource *res = nullptr; rtv[0]->GetResource(&res);
			ID3D11Texture2D *tex = nullptr;
			if (res && SUCCEEDED(res->QueryInterface(__uuidof(ID3D11Texture2D), (void **)&tex))) {
				D3D11_TEXTURE2D_DESC td; tex->GetDesc(&td); rw = td.Width; rh = td.Height; tex->Release();
			}
			if (res) res->Release();
		}
		for (auto *v : rtv) if (v) v->Release();
		if (dsv) dsv->Release();
		ID3D11DepthStencilState *ds = nullptr; UINT stencilRef = 0;
		ctx->OMGetDepthStencilState(&ds, &stencilRef);
		D3D11_DEPTH_STENCIL_DESC dd = {}; bool hasDs = ds != nullptr;
		if (ds) { ds->GetDesc(&dd); ds->Release(); }
		ID3D11ShaderResourceView *srv = nullptr;
		ctx->PSGetShaderResources(0, 1, &srv);
		D3D11_SHADER_RESOURCE_VIEW_DESC sd = {}; UINT sw = 0, sh = 0, mips = 0;
		if (srv) {
			srv->GetDesc(&sd);
			ID3D11Resource *res = nullptr; srv->GetResource(&res);
			ID3D11Texture2D *tex = nullptr;
			if (res && SUCCEEDED(res->QueryInterface(__uuidof(ID3D11Texture2D), (void **)&tex))) {
				D3D11_TEXTURE2D_DESC td; tex->GetDesc(&td); sw = td.Width; sh = td.Height; mips = td.MipLevels; tex->Release();
			}
			if (res) res->Release();
			srv->Release();
		}
		fprintf(sSightState,
			"frame=%u vs=%016llx ps=%016llx count=%u blend=%d en=%d src=%d dst=%d op=%d srcA=%d dstA=%d opA=%d mask=%x a2c=%d "
			"factor=%.3f,%.3f,%.3f,%.3f rtv=%d %ux%u dsv=%d ds=%d depth=%d write=%d func=%d t0=%d %ux%u mips=%u\n",
			G->frame_no, (unsigned long long)vs, (unsigned long long)ps, count, hasBlend ? 1 : 0,
			b.BlendEnable, b.SrcBlend, b.DestBlend, b.BlendOp, b.SrcBlendAlpha, b.DestBlendAlpha, b.BlendOpAlpha,
			b.RenderTargetWriteMask, bd.AlphaToCoverageEnable, factor[0], factor[1], factor[2], factor[3],
			(int)rd.Format, rw, rh, dsv ? 1 : 0, hasDs ? 1 : 0, dd.DepthEnable, (int)dd.DepthWriteMask,
			(int)dd.DepthFunc, (int)sd.Format, sw, sh, mips);
		fflush(sSightState);
	}
	free(indices);
	free(vertices);
}
// Range loadout request: game-local vr_sight_loadout.txt "pid id weapon part"
// (part -1 = none). Applies through the Firing Range's own queue and writes
// vr_sight_status.txt "id atBooth equipped fitted".
static ULONGLONG sSightLoadoutPoll = 0;
static void SightLoadoutPoll()
{
	const ULONGLONG now = GetTickCount64();
	if (now < sSightLoadoutPoll)
		return;
	sSightLoadoutPoll = now + 250;
	// Native aim (right mouse) for measuring the flat game's ADS sight pose:
	// game-local vr_sight_ads.txt "pid state".
	{
		static int sAds = 0;
		FILE *ads = nullptr;
		unsigned adsPid = 0;
		int state = 0;
		if (!fopen_s(&ads, "vr_sight_ads.txt", "r") && ads) {
			const int got = fscanf_s(ads, "%u %d", &adsPid, &state);
			fclose(ads);
			if (got == 2 && adsPid == GetCurrentProcessId() && (state ? 1 : 0) != sAds) {
				sAds = state ? 1 : 0;
				INPUT in = {};
				in.type = INPUT_MOUSE;
				in.mi.dwFlags = sAds ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
				SendInput(1, &in, sizeof(INPUT));
			}
		}
	}
	FILE *request = nullptr;
	unsigned pid = 0, id = 0;
	int weapon = -1, part = -1;
	if (fopen_s(&request, "vr_sight_loadout.txt", "r") || !request)
		return;
	const int n = fscanf_s(request, "%u %u %d %d", &pid, &id, &weapon, &part);
	fclose(request);
	if (n != 4 || pid != GetCurrentProcessId())
		return;
	// weapon -2: start the Firing Range from the title menu (same entry the
	// native Chapters row uses), once per request id.
	static unsigned sStarted = 0;
	if (weapon == -2 && id != sStarted && VRPose::PracticeChapterAvailable()) {
		if (VRPose::StartPracticeChapter())
			sStarted = id;
	}
	const bool booth = VRPose::PracticeRangeAtBooth();
	const int equipped = VRPose::PracticeRangeEquippedWeapon();
	if (booth && weapon >= 0 && equipped != weapon)
		VRPose::QueuePracticeRangeWeapon(weapon);
	else if (booth && part >= 0 && equipped == weapon && !VRPose::PracticeRangeAttachmentFitted(part))
		VRPose::QueuePracticeRangeAttachment(part);
	FILE *status = nullptr;
	if (!fopen_s(&status, "vr_sight_status.txt", "w") && status) {
		fprintf(status, "%u %d %d %d", id, booth ? 1 : 0, equipped,
			part >= 0 && VRPose::PracticeRangeAttachmentFitted(part) ? 1 : 0);
		for (unsigned gate : sSightGateDraws)
			fprintf(status, " %u", gate);
		fprintf(status, "\n");
		fclose(status);
	}
}
#endif

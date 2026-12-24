#include <tuple>
#include <cstdint>
#include <atomic>

// Metro's hand and sleeve ranges share one large pair of DEFAULT buffers.
// A new stereo view says nothing about these bytes. Keep only positive,
// fully hashed matches for one plain pair, without retaining the resources.
namespace HandMesh {
using Key = std::tuple<uintptr_t, uintptr_t, UINT, INT, UINT, UINT, UINT, UINT, unsigned long long>;
static const GUID identity = {0x6a187d6e, 0x40d5, 0x45d3, {0xa1,0xd3,0x41,0x12,0xf0,0xa1,0x1b,0x62}};
static std::atomic<ID3D11Resource *> indices{}, vertices{};
static std::atomic<unsigned long long> writes{0};

static void Invalidate(ID3D11Resource *dst)
{
    if (dst == indices.load(std::memory_order_relaxed) || dst == vertices.load(std::memory_order_relaxed))
        ++writes;
}

static bool Plain(const D3D11_BUFFER_DESC &d, UINT bind)
{
    return d.Usage == D3D11_USAGE_DEFAULT && d.BindFlags == bind && !d.MiscFlags && !d.CPUAccessFlags;
}

struct VerifiedPair {
    // Tags live on the two COM objects. Reusing either address after
    // destruction cannot revive the previous result.
    unsigned long long tag = 0, version = 0;
    Key ranges[8]{};
    unsigned count = 0;

    bool SameLifetime(ID3D11Buffer *buffer) const
    {
        UINT size = sizeof(tag);
        unsigned long long value = 0;
        return SUCCEEDED(buffer->GetPrivateData(identity, &size, &value)) && size == sizeof(tag) && value == tag;
    }

    bool Current(ID3D11Buffer *ib, ID3D11Buffer *vb) const
    {
        return count && ib == indices.load() && vb == vertices.load() && version == writes.load()
            && SameLifetime(ib) && SameLifetime(vb);
    }

    bool Remember(ID3D11Buffer *ib, ID3D11Buffer *vb, const Key &key)
    {
        if (!Current(ib, vb)) {
            count = 0;
            ++tag;
            if (FAILED(ib->SetPrivateData(identity, sizeof(tag), &tag))
                || FAILED(vb->SetPrivateData(identity, sizeof(tag), &tag)))
                return false;
            indices.store(ib);
            vertices.store(vb);
            version = writes.load();
        }
        if (count == _countof(ranges))
            return false;
        ranges[count++] = key;
        return true;
    }
};
}

static bool MatchesIKHandFamilyGeometry(ID3D11DeviceContext1 *ctx,
	UINT startIndex, INT baseVertex, UINT indexCount,
	unsigned long long expectedHash)
{
	if (!ctx || !sIAIndexBuffer || !sIAVertexBuffers[0]
		|| sIAIndexFormat != DXGI_FORMAT_R16_UINT || sIAStrides[0] != 32)
		return false;

    using HandMesh::Key;
    static HandMesh::VerifiedPair verified;
    static std::map<Key, bool> cache;
    static ID3D11DeviceContext1 *owner = nullptr;
    static unsigned long long generation = 0, version = 0;
    const auto current = StereoTwin::gViewGeneration;
    if (!current)
        return false;
    const auto writes = HandMesh::writes.load();
    if (owner != ctx || version != writes) {
        verified.count = 0;
        cache.clear();
        owner = ctx;
        version = writes;
    }
    if (generation != current) {
        cache.clear();
        generation = current;
    }
    const Key key{reinterpret_cast<uintptr_t>(sIAIndexBuffer),reinterpret_cast<uintptr_t>(sIAVertexBuffers[0]),
        startIndex,baseVertex,sIAIndexOffset,sIAOffsets[0],sIAStrides[0],indexCount,expectedHash};
    if (verified.Current(sIAIndexBuffer, sIAVertexBuffers[0])) {
        for (unsigned i = 0; i < verified.count; ++i)
            if (verified.ranges[i] == key)
                return true;
    }
    auto cached = cache.find(key);
    if (cached != cache.end())
        return cached->second;

	const UINT indexBytes = indexCount * sizeof(unsigned short);
	D3D11_BUFFER_DESC ibDesc = {}, vbDesc = {};
	sIAIndexBuffer->GetDesc(&ibDesc);
	sIAVertexBuffers[0]->GetDesc(&vbDesc);
	const unsigned long long ibBegin = (unsigned long long)sIAIndexOffset
		+ (unsigned long long)startIndex * sizeof(unsigned short);
	if (ibBegin + indexBytes > ibDesc.ByteWidth) {
		cache[key] = false;
		return false;
	}

	unsigned char *indexData = ReadBufferRange(ctx, sIAIndexBuffer,
		(UINT)ibBegin, indexBytes);
	if (!indexData) {
		cache[key] = false;
		return false;
	}
	const unsigned short *indices =
		reinterpret_cast<const unsigned short *>(indexData);
	UINT lo = 0xFFFFFFFF, hi = 0;
	for (UINT i = 0; i < indexCount; ++i) {
		lo = min(lo, (UINT)indices[i]);
		hi = max(hi, (UINT)indices[i]);
	}
	const INT firstVertex = (INT)lo + baseVertex;
	const UINT vertexCount = hi >= lo ? hi - lo + 1 : 0;
	const unsigned long long vbBegin = firstVertex >= 0
		? (unsigned long long)sIAOffsets[0]
			+ (unsigned long long)(UINT)firstVertex * sIAStrides[0]
		: ~0ull;
	const unsigned long long vertexBytes =
		(unsigned long long)vertexCount * sIAStrides[0];
	if (firstVertex < 0 || !vertexCount || vbBegin + vertexBytes > vbDesc.ByteWidth
		|| vertexBytes > UINT_MAX) {
		free(indexData);
		cache[key] = false;
		return false;
	}

	unsigned char *vertexData = ReadBufferRange(ctx, sIAVertexBuffers[0],
		(UINT)vbBegin, (UINT)vertexBytes);
	if (!vertexData) {
		free(indexData);
		cache[key] = false;
		return false;
	}
	unsigned long long hash = 14695981039346656037ull;
	auto append = [&](const unsigned char *bytes, size_t count) {
		for (size_t i = 0; i < count; ++i) {
			hash ^= bytes[i];
			hash *= 1099511628211ull;
		}
	};
	append(indexData, indexBytes);
	append(vertexData, (size_t)vertexBytes);
	free(vertexData);
	free(indexData);
	const bool match = hash == expectedHash;
    // No UAV, stream output, shared allocation or CPU write access. Direct
    // destination writes and command list execution invalidate this pair.
    const bool retained = match && HandMesh::Plain(ibDesc, D3D11_BIND_INDEX_BUFFER)
        && HandMesh::Plain(vbDesc, D3D11_BIND_VERTEX_BUFFER)
        && ctx->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE
        && verified.Remember(sIAIndexBuffer, sIAVertexBuffers[0], key);
    // Keep the original per-view behavior on capacity or driver failure.
    if (!retained)
        cache[key] = match;
	return match;
}

static void FitNormalOpenCuff(unsigned char* vertices, UINT vertexCount)
{
    // Normal hand only. The shared seam ends at packed X 2001 and
    // the final distal forearm influence is at 2249. Distribute the
    // wrist bend across that band. Leave the seam and digit weights alone.
    constexpr int seam=2001, end=2249, span=end-seam;
    for(UINT i=0;i<vertexCount;++i){
        auto* packed=vertices+i*32;
        int16_t x;
        memcpy(&x,packed,sizeof(x));
        if(x<=seam||x>end)continue;
        auto* rows=packed+20;
        auto* weights=packed+24;
        int distal=-1,palm=-1,unused=-1;
        for(int k=0;k<4;++k){
            if(!weights[k])unused=k;
            else if(rows[k]==102)distal=k;
            else if(rows[k]==105)palm=k;
        }
        if(distal<0)continue;
        if(palm<0)palm=unused;
        if(palm<0)continue;
        const int total=weights[distal]+weights[palm];
        rows[palm]=105;
        weights[palm]=static_cast<unsigned char>((total*(x-seam)+span/2)/span);
        weights[distal]=static_cast<unsigned char>(total-weights[palm]);
        // Both hand shaders read Z, then Y, then (only if Y and X
        // are nonzero) X and W. Never leave a hole before a weight.
        constexpr int order[]={2,1,0,3};
        int count=0;
        for(int src:order){
            if(!weights[src])continue;
            const int dst=order[count++];
            if(dst!=src){
                rows[dst]=rows[src];
                weights[dst]=weights[src];
                weights[src]=0;
            }
        }
    }
}

#if defined(METRO_IK_ARMS)
static ID3D11Buffer* FittedNormalHandVertices(ID3D11DeviceContext1* context,
    UINT start, INT base, INT& compactBase)
{
    using Microsoft::WRL::ComPtr;
    struct Cache {
        ID3D11DeviceContext1* owner = nullptr;
        unsigned long long generation = 0;
        ID3D11Buffer *indices = nullptr, *vertices = nullptr;
        UINT start = 0, indexOffset = 0, vertexOffset = 0;
        INT base = 0, compactBase = 0;
        ComPtr<ID3D11Buffer> fitted;
    };
    static Cache cache;
    constexpr UINT count = 12132, stride = 32;
    if (!sIAIndexBuffer || !sIAVertexBuffers[0] || sIAStrides[0] != stride
        || sIAIndexFormat != DXGI_FORMAT_R16_UINT) return nullptr;
    const auto generation = StereoTwin::gViewGeneration;
    if (context != cache.owner || generation != cache.generation
        || sIAIndexBuffer != cache.indices || sIAVertexBuffers[0] != cache.vertices
        || start != cache.start || base != cache.base
        || sIAIndexOffset != cache.indexOffset || sIAOffsets[0] != cache.vertexOffset) {
        cache = {};
        cache.owner = context;
        cache.generation = generation;
        cache.indices = sIAIndexBuffer;
        cache.vertices = sIAVertexBuffers[0];
        cache.start = start;
        cache.base = base;
        cache.indexOffset = sIAIndexOffset;
        cache.vertexOffset = sIAOffsets[0];
        // The fingerprint also validates the index and vertex ranges.
        if (!MatchesIKHandFamilyGeometry(context, start, base, count,
            HandArmFamily::Get(HandArmFamily::Kind::Normal).geometry)) return nullptr;
        const UINT indexOffset = sIAIndexOffset + start * sizeof(uint16_t);
        std::unique_ptr<unsigned char, decltype(&free)> indices(
            ReadBufferRange(context, sIAIndexBuffer, indexOffset, count * sizeof(uint16_t)), &free);
        if (!indices) return nullptr;
        const auto* values = reinterpret_cast<const uint16_t*>(indices.get());
        const auto bounds = std::minmax_element(values, values + count);
        const UINT vertexCount = UINT(*bounds.second - *bounds.first) + 1;
        const UINT vertexOffset = sIAOffsets[0] + UINT(base + *bounds.first) * stride;
        const UINT vertexBytes = vertexCount * stride;
        std::unique_ptr<unsigned char, decltype(&free)> vertices(
            ReadBufferRange(context, sIAVertexBuffers[0], vertexOffset, vertexBytes), &free);
        if (!vertices) return nullptr;
        FitNormalOpenCuff(vertices.get(), vertexCount);
        ComPtr<ID3D11Device> device;
        context->GetDevice(device.GetAddressOf());
        D3D11_BUFFER_DESC desc{};
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        desc.ByteWidth = vertexBytes;
        D3D11_SUBRESOURCE_DATA data{};
        data.pSysMem = vertices.get();
        if (FAILED(device->CreateBuffer(&desc, &data, cache.fitted.GetAddressOf()))) return nullptr;
        cache.compactBase = -INT(*bounds.first);
    }
    if (cache.fitted) compactBase = cache.compactBase;
    return cache.fitted.Get();
}
#endif

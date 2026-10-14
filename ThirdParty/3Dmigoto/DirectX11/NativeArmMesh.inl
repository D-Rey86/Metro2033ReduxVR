#include <tuple>
#include <cstdint>
static bool MatchesIKHandFamilyGeometry(ID3D11DeviceContext1 *ctx,
	UINT startIndex, INT baseVertex, UINT indexCount,
	unsigned long long expectedHash)
{
	if (!ctx || !sIAIndexBuffer || !sIAVertexBuffers[0]
		|| sIAIndexFormat != DXGI_FORMAT_R16_UINT || sIAStrides[0] != 32)
		return false;

    // Preserve the qualified range fingerprint; avoid formatting or temporary
    // strings on cache hits. Invalidate on context or stereo-resource rebuild.
    using Key=std::tuple<uintptr_t,uintptr_t,UINT,INT,UINT,UINT,UINT,UINT,unsigned long long>;
    static std::map<Key,bool> cache;
    static ID3D11DeviceContext1* owner=nullptr;
    static unsigned long long generation=0;
    const auto current=StereoTwin::gViewGeneration;
    if(!current)return false;
    if(owner!=ctx||generation!=current){cache.clear();owner=ctx;generation=current;}
    const Key key{reinterpret_cast<uintptr_t>(sIAIndexBuffer),reinterpret_cast<uintptr_t>(sIAVertexBuffers[0]),
        startIndex,baseVertex,sIAIndexOffset,sIAOffsets[0],sIAStrides[0],indexCount,expectedHash};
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
	cache[key] = match;
	return match;
}


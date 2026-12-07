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

#if defined(METRO_IK_ARMS)
static void FitNormalOpenCuff(unsigned char* vertices, UINT vertexCount)
{
    // The audited normal suit has identical 20-vertex rings on the skin
    // and sleeve. Move the short dominant cuff toward the hand's wrist
    // plane on both meshes, with a monotonic blend back to the native fit.
    constexpr double unit = 12.0 / 32768.0;
    const auto smooth = [](double value) {
        const double t = (std::max)(0.0, (std::min)(1.0, value));
        return t * t * (3.0 - 2.0 * t);
    };
    for (UINT i = 0; i < vertexCount; ++i) {
        auto* packed = vertices + i * 32;
        int16_t coordinate;
        memcpy(&coordinate, packed, sizeof(coordinate));
        const double x = coordinate * unit;
        if (x <= .655 || x >= .799) continue;
        const double offset = .032 * smooth((x - .655) / .068)
            * (1.0 - smooth((x - .723) / .076));
        coordinate = static_cast<int16_t>(coordinate + std::lround(offset / unit));
        memcpy(packed, &coordinate, sizeof(coordinate));
    }
}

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

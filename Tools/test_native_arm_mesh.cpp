// Test the release matcher with deterministic buffer lifetimes and read counts.
// The fake implements only the descriptor, private data and range reads it uses.
#include <windows.h>
#include <dxgiformat.h>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

enum { D3D11_USAGE_DEFAULT, D3D11_USAGE_IMMUTABLE, D3D11_USAGE_DYNAMIC };
enum { D3D11_BIND_VERTEX_BUFFER = 1, D3D11_BIND_INDEX_BUFFER = 2, D3D11_DEVICE_CONTEXT_IMMEDIATE = 0 };
struct D3D11_BUFFER_DESC {
    UINT ByteWidth, Usage, BindFlags, CPUAccessFlags, MiscFlags;
};
struct ID3D11Resource {};
struct ID3D11Buffer : ID3D11Resource {
    D3D11_BUFFER_DESC desc;
    std::vector<unsigned char> data;
    unsigned long long tag = 0;
    bool rejectTag = false;

    ID3D11Buffer(UINT size, UINT bind) : desc{size, D3D11_USAGE_DEFAULT, bind, 0, 0}, data(size) {}
    void GetDesc(D3D11_BUFFER_DESC *out) const { *out = desc; }
    HRESULT SetPrivateData(const GUID &, UINT size, const void *src) {
        if (rejectTag || size != sizeof(tag)) return E_FAIL;
        memcpy(&tag, src, size);
        return S_OK;
    }
    HRESULT GetPrivateData(const GUID &, UINT *size, void *dst) const {
        if (!tag || *size != sizeof(tag)) return E_FAIL;
        memcpy(dst, &tag, *size);
        return S_OK;
    }
};
struct ID3D11DeviceContext1 {
    int GetType() const { return D3D11_DEVICE_CONTEXT_IMMEDIATE; }
};
namespace StereoTwin { static unsigned long long gViewGeneration = 1; }
static ID3D11Buffer *sIAIndexBuffer, *sIAVertexBuffers[1];
static DXGI_FORMAT sIAIndexFormat = DXGI_FORMAT_R16_UINT;
static UINT sIAStrides[1] = {32}, sIAIndexOffset, sIAOffsets[1], reads;
static unsigned char *ReadBufferRange(ID3D11DeviceContext1 *, ID3D11Buffer *b, UINT offset, UINT size)
{
    assert(size <= b->data.size() && offset <= b->data.size() - size);
    ++reads;
    auto *copy = static_cast<unsigned char *>(malloc(size));
    assert(copy);
    memcpy(copy, b->data.data() + offset, size);
    return copy;
}
#include "../ThirdParty/3Dmigoto/DirectX11/NativeArmMesh.inl"

static void CheckWristWeights()
{
    for (int16_t x = 2000; x <= 2250; ++x) {
        for (int influences = 1; influences <= 3; ++influences) {
            unsigned char vertex[32] = {};
            memcpy(vertex, &x, sizeof(x));
            auto* rows = vertex + 20;
            auto* weights = vertex + 24;
            rows[2] = 102;
            weights[2] = 255;
            if (influences >= 2) {
                rows[1] = 105;
                weights[1] = 84;
                weights[2] -= 84;
            }
            if (influences == 3) {
                rows[0] = 54;
                weights[0] = 21;
                weights[2] -= 21;
            }
            unsigned char before[32];
            memcpy(before, vertex, 32);
            FitNormalOpenCuff(vertex, 1);
            if (x <= 2001 || x > 2249) {
                assert(!memcmp(vertex, before, 32));
                continue;
            }
            assert(!memcmp(vertex, before, 20) && !memcmp(vertex + 28, before + 28, 4));
            // Mirror the nested branches in VS 79ba9f1ecfaf0ca1 and 03065006306540d5.
            int seen[256] = {};
            seen[rows[2]] += weights[2];
            if (weights[1]) {
                seen[rows[1]] += weights[1];
                if (weights[0]) {
                    seen[rows[0]] += weights[0];
                    seen[rows[3]] += weights[3];
                }
            }
            assert(seen[54] == (influences == 3 ? 21 : 0));
            assert(seen[54] + seen[102] + seen[105] == 255);
            assert(seen[105] == ((255 - seen[54]) * (x - 2001) + 124) / 248);
        }
    }
}

int main()
{
    CheckWristWeights();
    ID3D11DeviceContext1 first, second;
    ID3D11Buffer ib(8, D3D11_BIND_INDEX_BUFFER), vb(320, D3D11_BIND_VERTEX_BUFFER);
    sIAIndexBuffer = &ib;
    sIAVertexBuffers[0] = &vb;
    unsigned long long hash = 14695981039346656037ull;
    for (int i = 0; i < 36; ++i) hash *= 1099511628211ull; // Two zero indices and one vertex.
    auto match = [&]() { return MatchesIKHandFamilyGeometry(&first, 0, 0, 2, hash); };
    assert(match() && reads == 2);
    assert(MatchesIKHandFamilyGeometry(&first, 2, 1, 2, hash) && reads == 4);
    ++StereoTwin::gViewGeneration;
    assert(match() && MatchesIKHandFamilyGeometry(&first, 2, 1, 2, hash) && reads == 4);
    assert(!MatchesIKHandFamilyGeometry(&first, 0, 0, 2, hash + 1) && reads == 6);
    vb.data[0] = 42;
    HandMesh::Invalidate(&vb);
    assert(!match() && reads == 8);
    vb.data[0] = 0;
    HandMesh::Invalidate(&vb);
    assert(match() && reads == 10);
    ib.data[0] = 1;
    HandMesh::Invalidate(&ib);
    assert(!match() && reads == 12);
    ib.data[0] = 0;
    HandMesh::Invalidate(&ib);
    assert(match() && reads == 14);
    // Same address, different underlying object. Even a same-view hit must validate both tags.
    vb = ID3D11Buffer(320, D3D11_BIND_VERTEX_BUFFER);
    assert(match() && reads == 16);
    ib = ID3D11Buffer(8, D3D11_BIND_INDEX_BUFFER);
    assert(match() && reads == 18);
    ++HandMesh::writes; // Executing a recorded command list.
    assert(match() && reads == 20);
    assert(MatchesIKHandFamilyGeometry(&second, 0, 0, 2, hash) && reads == 22);
    assert(match() && reads == 24);
    vb.rejectTag = true;
    vb.tag = 0;
    assert(match() && match() && reads == 26);
    ++StereoTwin::gViewGeneration;
    assert(match() && reads == 28);
    vb.rejectTag = false;
    vb.desc.Usage = D3D11_USAGE_DYNAMIC;
    for (UINT n = 1; n <= 2; ++n) {
        ++StereoTwin::gViewGeneration;
        assert(match() && match() && reads == 28 + 2 * n);
    }
    vb.desc.Usage = D3D11_USAGE_DEFAULT;
    ++StereoTwin::gViewGeneration;
    for (UINT base = 0; base < 10; ++base)
        assert(MatchesIKHandFamilyGeometry(&first, 0, static_cast<INT>(base), 2, hash));
    assert(reads == 52);
    for (UINT base = 0; base < 10; ++base)
        assert(MatchesIKHandFamilyGeometry(&first, 0, static_cast<INT>(base), 2, hash));
    assert(reads == 52);
    StereoTwin::gViewGeneration = 0;
    assert(!match() && reads == 52);
}

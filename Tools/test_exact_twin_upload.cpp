// Exercise the same cached upload used by the renderer without a GPU.
#include <windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

struct ID3D11Buffer {
    unsigned char gpu[384] = {};
    UINT width;
};

struct ID3D11DeviceContext1 {
    unsigned writes = 0;
    void UpdateSubresource(ID3D11Buffer *dst, UINT index, const void *box,
        const void *src, UINT row, UINT depth) {
        assert(!index && !box && !row && !depth);
        std::memcpy(dst->gpu, src, dst->width);
        ++writes;
    }
};

#include "../ThirdParty/3Dmigoto/DirectX11/TwinEyeUpload.h"

int main() {
    ID3D11DeviceContext1 ctx, other;
    for (UINT slot : {0u, 1u}) {
        ID3D11Buffer buffer, alternate;
        const UINT width = slot == 0 ? 208 : 352;
        buffer.width = alternate.width = width;
        unsigned char source[384] = {}, copy[384] = {};
        TwinEyeUpload cache;
        auto send = [&](bool expected) {
            unsigned before = ctx.writes;
            bool sent = cache.Write(&ctx, &buffer, width, source);
            assert(sent == expected && ctx.writes == before + unsigned(expected));
            assert(!std::memcmp(buffer.gpu, source, width));
        };
        // No registration on the deferred path. Even all-zero first writes matter.
        send(true);
        send(true);
        cache.Created(&ctx, &buffer, slot, width);
        send(true);
        assert(!cache.Write(&ctx, &buffer, width, copy));
        for (UINT i = 0; i < width; ++i) {
            source[i] ^= 0x80;
            send(true);
            send(false);
        }
        source[width] = 1;
        send(false);
        // In-place CPU edits and edits back to the original bytes.
        for (unsigned i = 0; i < 10000; ++i) {
            source[width-1] ^= 1;
            send(true);
            send(false);
        }
        buffer.gpu[0] ^= 1;
        cache.Invalidate();
        send(true);
        cache.Reset();
        send(true);
        cache.Created(&ctx, &buffer, slot, width);
        send(true);
        send(false);
        // A new resource at a recycled address needs a fresh upload.
        buffer.gpu[0] ^= 1;
        cache.Created(&ctx, &buffer, slot, width);
        send(true);
        assert(cache.Write(&other, &buffer, width, source));
        send(true);
        assert(cache.Write(&ctx, &alternate, width, source));
        send(true);
        cache.Created(&ctx, &buffer, 1 - slot, width);
        send(true);
        send(true);
        buffer.width = width + 16;
        cache.Created(&ctx, &buffer, slot, buffer.width);
        for (int i = 0; i < 3; ++i)
            assert(cache.Write(&ctx, &buffer, buffer.width, source));
        buffer.width = width;
        cache.Created(&ctx, &buffer, slot, width);
        send(true);
        assert(cache.Write(&ctx, &buffer, width - 16, source));
        send(true);
    }
    std::printf("PASS exact stereo uploads, byte changes, deferred path, replacement and invalidation\n");
}

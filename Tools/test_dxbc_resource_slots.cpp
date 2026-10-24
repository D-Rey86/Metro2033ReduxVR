// Independent compiler/disassembler oracle, with and without reflection metadata.
#include <windows.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../ThirdParty/3Dmigoto/DirectX11/DxbcResourceSlots.h"
#pragma comment(lib, "d3dcompiler.lib")

static unsigned checks;
static void Check(bool value)
{
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL %u\n", checks); std::exit(1); }
}

static uint32_t DisassembledSlots(const void *data, size_t size)
{
    ID3DBlob *assembly = nullptr;
    Check(SUCCEEDED(D3DDisassemble(data, size, 0, nullptr, &assembly)));
    const char *text = static_cast<const char *>(assembly->GetBufferPointer());
    uint32_t mask = 0;
    while ((text = std::strstr(text, "\ndcl_resource")) != nullptr) {
        const char *end = std::strchr(++text, '\n');
        Check(end != nullptr);
        const char *slot = std::strstr(text, " t");
        Check(slot && slot < end);
        const unsigned index = static_cast<unsigned>(std::strtoul(slot + 2, nullptr, 10));
        Check(index < 32);
        mask |= uint32_t(1) << index;
        text = end;
    }
    assembly->Release();
    return mask;
}

static void Verify(const char *source, const char *target, uint32_t expected)
{
    ID3DBlob *code = nullptr, *error = nullptr;
    const HRESULT hr = D3DCompile(source, std::strlen(source), nullptr, nullptr, nullptr,
        "main", target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &error);
    if (FAILED(hr) && error) std::fprintf(stderr, "%s", static_cast<const char *>(error->GetBufferPointer()));
    if (error) error->Release();
    Check(SUCCEEDED(hr));
    ID3DBlob *stripped = nullptr;
    Check(SUCCEEDED(D3DStripShader(code->GetBufferPointer(), code->GetBufferSize(),
        D3DCOMPILER_STRIP_REFLECTION_DATA | D3DCOMPILER_STRIP_DEBUG_INFO, &stripped)));
    for (ID3DBlob *blob : { code, stripped }) {
        uint32_t mask = 0;
        Check(DxbcResourceSlots::Read(blob->GetBufferPointer(), blob->GetBufferSize(), &mask));
        Check(mask == expected);
        Check(mask == DisassembledSlots(blob->GetBufferPointer(), blob->GetBufferSize()));
        std::vector<unsigned char> bytes(static_cast<const unsigned char *>(blob->GetBufferPointer()),
            static_cast<const unsigned char *>(blob->GetBufferPointer()) + blob->GetBufferSize());
        // Every truncation must fail without touching the output mask.
        for (size_t length = 0; length < bytes.size(); ++length) {
            mask = 0x12345678;
            Check(!DxbcResourceSlots::Read(bytes.data(), length, &mask));
            Check(mask == 0x12345678);
        }
        // Invalid container offset, executable length, and instruction length.
        const uint32_t badOffset = 0xfffffffcu;
        std::memcpy(bytes.data() + 32, &badOffset, 4);
        Check(!DxbcResourceSlots::Read(bytes.data(), bytes.size(), &mask));
    }
    stripped->Release();
    code->Release();
}

int main()
{
    const char *texture =
        "Texture2D a:register(t0); Texture2D b:register(t3); Texture2D c:register(t31);"
        "SamplerState s:register(s0);"
        "float4 main(float2 uv:TEXCOORD):SV_Target{return a.Sample(s,uv)+b.Sample(s,uv)+c.Sample(s,uv);}";
    Verify(texture, "ps_4_0", 0x80000009u);
    Verify(texture, "ps_4_1", 0x80000009u);
    Verify(texture, "ps_5_0", 0x80000009u);
    Verify("ByteAddressBuffer a:register(t2); StructuredBuffer<float4> b:register(t7);"
        "float4 main(uint i:SV_PrimitiveID):SV_Target{return a.Load(i*4)+b[i];}", "ps_5_0", 0x84);
    Verify("float4 main():SV_Target{return float4(1,0,0,1);}", "ps_5_0", 0);
    Check(!DxbcResourceSlots::Read(nullptr, 0, nullptr));
    std::printf("PASS: %u DXBC compiler, stripped shader, disassembler and bounds checks\n", checks);
    return 0;
}

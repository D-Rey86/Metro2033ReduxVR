#pragma once
#include <windows.h>
#include <wrl/client.h>
#include <SpriteFont.h>
#include <memory>
#include <vector>
#pragma comment(lib, "gdi32.lib")

namespace VRWelcome {
// The shared menu font is a 24.5 px bitmap. Rasterize system glyphs once
// near the sign's largest type size, then discard the atlas after drawing.
// This is an immutable SpriteFont source, not another render target.
inline std::unique_ptr<DirectX::SpriteFont> SignFont(ID3D11Device *device) noexcept
{
    if (!device) return {};
    using Font = DirectX::SpriteFont;
    using Microsoft::WRL::ComPtr;
    struct FontDC {
        HDC dc = CreateCompatibleDC(nullptr);
        HFONT font = CreateFontW(-128, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
        ~FontDC() {
            if (dc) DeleteDC(dc);
            if (font) DeleteObject(font);
        }
    } source;
    TEXTMETRICW metrics{};
    if (!source.dc || !source.font || !SelectObject(source.dc, source.font)
        || !GetTextMetricsW(source.dc, &metrics) || metrics.tmHeight <= 0)
        return {};
    try {
        constexpr unsigned width = 1024, maxHeight = 2048;
        std::vector<Font::Glyph> glyphs;
        std::vector<unsigned> pixels;
        std::vector<BYTE> bitmap;
        MAT2 identity{};
        identity.eM11.value = identity.eM22.value = 1;
        unsigned x = 2, y = 2, bottom = 2;
        for (unsigned ch = 32; ch <= 126; ++ch) {
            GLYPHMETRICS g{};
            const auto bytes = GetGlyphOutlineW(source.dc, ch, GGO_GRAY8_BITMAP, &g, 0, nullptr, &identity);
            if (bytes == GDI_ERROR || bytes > 256 * 256 || g.gmBlackBoxX > 256 || g.gmBlackBoxY > 256)
                return {};
            const unsigned w = g.gmBlackBoxX, h = g.gmBlackBoxY, stride = (w + 3u) & ~3u;
            if (x + w + 2 > width) { x = 2; y = bottom + 2; }
            if (y + h + 2 > maxHeight) return {};
            bottom = (std::max)(bottom, y + h + 2);
            pixels.resize(width * bottom);
            if (ch != ' ' && w && h) {
                if (bytes < h * stride) return {};
                bitmap.resize(bytes);
                if (GetGlyphOutlineW(source.dc, ch, GGO_GRAY8_BITMAP, &g, bytes, bitmap.data(), &identity) != bytes)
                    return {};
                for (unsigned row = 0; row < h; ++row)
                    for (unsigned col = 0; col < w; ++col) {
                        const unsigned a = (bitmap[row * stride + col] * 255u + 32u) / 64u;
                        pixels[(y + row) * width + x + col] = a * 0x01010101u;
                    }
            }
            glyphs.push_back({ch, {LONG(x), LONG(y), LONG(x+w), LONG(y+h)},
                float(g.gmptGlyphOrigin.x), float(metrics.tmAscent - g.gmptGlyphOrigin.y),
                float(g.gmCellIncX - g.gmptGlyphOrigin.x - LONG(w))});
            x += w + 4;
        }
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = bottom;
        desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{pixels.data(), width * 4u, 0};
        ComPtr<ID3D11Texture2D> atlas;
        ComPtr<ID3D11ShaderResourceView> view;
        if (FAILED(device->CreateTexture2D(&desc, &data, atlas.GetAddressOf()))
            || FAILED(device->CreateShaderResourceView(atlas.Get(), nullptr, view.GetAddressOf())))
            return {};
        return std::make_unique<Font>(view.Get(), glyphs.data(), glyphs.size(), float(metrics.tmHeight));
    } catch (...) {
        return {};
    }
}
}

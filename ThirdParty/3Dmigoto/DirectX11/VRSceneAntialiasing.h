#pragma once

namespace VRSceneAA {

enum class Mode { Off, FXAA, FXAAQuality, EdgeBlend, Temporal, Count };

inline Mode FromValue(int value)
{
    return value >= 0 && value < static_cast<int>(Mode::Count)
        ? static_cast<Mode>(value) : Mode::Off;
}

// Keep saved numeric IDs stable when opening a profile from an earlier build.
inline Mode MenuMode(Mode mode)
{
    if (mode == Mode::Temporal) return mode;
    return mode == Mode::Off ? Mode::Off : Mode::FXAAQuality;
}

inline Mode NextMenuMode(Mode current, bool forward)
{
    switch (MenuMode(current)) {
    case Mode::Off: return forward ? Mode::FXAAQuality : Mode::Temporal;
    case Mode::FXAAQuality: return forward ? Mode::Temporal : Mode::Off;
    default: return forward ? Mode::Off : Mode::FXAAQuality;
    }
}

// Used by the existing final scene copy, before its target receives HUD draws.
// Each sample keeps the native array slice selected for the current eye.
constexpr char PixelShader[] = R"hlsl(
Texture2DArray scene : register(t0);
SamplerState linearClamp : register(s0);
cbuffer EyeParameters : register(b0) {
    float eyeSlice;
    float mode;
    float2 pixel;
};

float4 Read(float2 uv)
{
    return scene.SampleLevel(linearClamp, float3(uv, eyeSlice), 0);
}

float Luma(float3 rgb)
{
    // The SRGB view decodes to linear. Use perceptual luma for edge tests
    // and blend sampled colors in linear space.
    return sqrt(saturate(dot(rgb, float3(0.2126, 0.7152, 0.0722))));
}

float SearchEnd(float2 origin, float2 stepUV, float edgeLuma, float stopGradient,
    int limit, out float difference)
{
    float distance = 1.0;
    [loop] for (int stepIndex = 0; stepIndex < limit; ++stepIndex) {
        difference = Luma(Read(origin + stepUV * distance).rgb) - edgeLuma;
        if (abs(difference) >= stopGradient || stepIndex + 1 == limit)
            break;
        distance += stepIndex < 3 ? 1.0 : 2.0;
    }
    return distance;
}

float4 main(float4 position : SV_POSITION, float2 uv : TEXCOORD0) : SV_Target
{
    float4 center = Read(uv);
    [branch] if (mode < 0.5)
        return center;

    float m = Luma(center.rgb);
    float n = Luma(Read(uv - float2(0, pixel.y)).rgb);
    float s = Luma(Read(uv + float2(0, pixel.y)).rgb);
    float w = Luma(Read(uv - float2(pixel.x, 0)).rgb);
    float e = Luma(Read(uv + float2(pixel.x, 0)).rgb);
    float high = max(m, max(max(n, s), max(w, e)));
    float low = min(m, min(min(n, s), min(w, e)));
    float contrast = high - low;
    bool quality = mode > 1.5 && mode < 2.5;
    [branch] if (contrast < max(quality ? 0.018 : 0.032, high * (quality ? 0.10 : 0.15)))
        return center;

    [branch] if (mode > 2.5) {
        // A short symmetric filter across the luma gradient. Equal opposing
        // taps keep the edge centered, including at diagonal orientations.
        float2 gradient = float2(e - w, s - n);
        float magnitude = length(gradient);
        if (magnitude < contrast * 0.45)
            return center;
        float2 tap = gradient / magnitude * pixel * 0.65;
        float3 blended = (Read(uv - tap).rgb + Read(uv + tap).rgb) * 0.5;
        return float4(lerp(center.rgb, blended, 0.65), center.a);
    }

    float nw = Luma(Read(uv - pixel).rgb);
    float ne = Luma(Read(uv + float2(pixel.x, -pixel.y)).rgb);
    float sw = Luma(Read(uv + float2(-pixel.x, pixel.y)).rgb);
    float se = Luma(Read(uv + pixel).rgb);
    float horizontal = 2 * abs(n + s - 2 * m)
        + abs(nw + sw - 2 * w) + abs(ne + se - 2 * e);
    float vertical = 2 * abs(w + e - 2 * m)
        + abs(nw + ne - 2 * n) + abs(sw + se - 2 * s);
    bool horizontalEdge = horizontal >= vertical;
    float a = horizontalEdge ? n : w;
    float b = horizontalEdge ? s : e;
    bool negativeSide = abs(a - m) >= abs(b - m);
    float neighbor = negativeSide ? a : b;
    float2 across = horizontalEdge ? float2(0, pixel.y) : float2(pixel.x, 0);
    across *= negativeSide ? -1.0 : 1.0;
    float2 along = horizontalEdge ? float2(pixel.x, 0) : float2(0, pixel.y);
    float edgeLuma = (neighbor + m) * 0.5;
    float gradientFloor = abs(neighbor - m) * 0.25;
    float2 start = uv + across * 0.5;
    float diffA, diffB;
    int searchSteps = quality ? 8 : 4;
    float distA = SearchEnd(start, -along, edgeLuma, gradientFloor, searchSteps, diffA);
    float distB = SearchEnd(start, along, edgeLuma, gradientFloor, searchSteps, diffB);
    float nearestDifference = distA < distB ? diffA : diffB;
    float edgeOffset = (nearestDifference < 0) == (m < edgeLuma) ? 0
        : 0.5 - min(distA, distB) / (distA + distB);
    // Quality uses the longer edge search without the neighborhood blur.
    // Local contrast alone also occurs within textures and fine patterns.
    [branch] if (quality)
        return edgeOffset > 0 ? float4(Read(uv + across * edgeOffset).rgb, center.a) : center;

    float average = (2 * (n + s + w + e) + nw + ne + sw + se) / 12.0;
    float subpixel = saturate(abs(average - m) / contrast);
    subpixel = subpixel * subpixel * (3 - 2 * subpixel);
    subpixel = subpixel * subpixel * 0.5;
    return float4(Read(uv + across * max(edgeOffset, subpixel)).rgb, center.a);
}
)hlsl";

} // namespace VRSceneAA

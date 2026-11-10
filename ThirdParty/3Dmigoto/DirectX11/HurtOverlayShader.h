#pragma once

// Metro's hit vignette and four directional strips are camera-local particles.
// Their opaque edges belong at the viewport boundary. Keep the game's blend,
// color and fade, and fit only these atlas tiles to the current eye viewport.
static const char kHurtOverlayGS[] = R"HLSL(
Texture2D<float4> atlas : register(t0);

struct Particle
{
    float4 position : SV_Position;
    float4 color : TEXCOORD0;
#if METRO_HURT_LIT
    // The lit flash pixel shader also needs its original lighting inputs.
    float4 viewPosition : TEXCOORD2;
    float3 viewNormal : TEXCOORD4;
#endif
    float4 atlasUV : TEXCOORD1;
    float2 parameters : TEXCOORD3;
};

bool MatchesAtlas(bool ring, uint2 size)
{
    // Metro streams both atlases into identically described resources. Sample
    // their distinct patterns in the bound mip, independent of resource IDs.
    const float4 nearEdge = atlas.Load(int3(float2(0.375, 0.765625) * size, 0));
    const float4 farEdge = atlas.Load(int3(float2(0.375, 0.984375) * size, 0));
    const float4 upperTile = atlas.Load(int3(float2(0.9, 0.12) * size, 0));
    bool match = nearEdge.r < 0.2 && nearEdge.a > 0.8
        && farEdge.r > 0.3 && farEdge.r < 0.55 && farEdge.a < 0.12
        && upperTile.g > 0.48 && upperTile.g < 0.68
        && abs(upperTile.g - upperTile.r) < 0.04 && upperTile.a > 0.6;
    if (ring)
    {
        const float4 center = atlas.Load(int3(size / 2 + uint2(0, size.y / 4), 0));
        match = nearEdge.r > 0.9 && nearEdge.a < 0.3
            && farEdge.r > 0.75 && farEdge.a > 0.9
            && center.r > 0.9 && center.a < 0.03
            && upperTile.a > 0.9 && upperTile.g > upperTile.r + 0.045;
    }
    return match;
}

[maxvertexcount(3)]
void main(triangle Particle vertices[3], inout TriangleStream<Particle> output)
{
    const float2 uvMin = min(vertices[0].atlasUV.xy, min(vertices[1].atlasUV.xy, vertices[2].atlasUV.xy));
    const float2 uvMax = max(vertices[0].atlasUV.xy, max(vertices[1].atlasUV.xy, vertices[2].atlasUV.xy));
    const bool ring = all(uvMin == float2(0, 0.5)) && all(uvMax == float2(1, 1));
#if METRO_HURT_LIT
    const bool strip = false;
#else
    const bool strip = all(uvMin == float2(0.25, 0.75)) && all(uvMax == float2(0.5, 1));
#endif
    const bool inFront = min(vertices[0].position.w, min(vertices[1].position.w, vertices[2].position.w)) > 0.00001;
    const float2 tileSize = uvMax - uvMin;
    bool remap = false;
    float2 origin = 0;
    float2 acrossScale = 0;
    float2 inwardScale = 0;
    float depth = 0;
    if ((ring || strip) && inFront && vertices[0].parameters.y == 0)
    {
        uint2 size = 0;
        atlas.GetDimensions(size.x, size.y);
        if (size.x == size.y && size.x >= 16 && size.x <= 1024 && MatchesAtlas(ring, size))
        {
            const float2 uv0 = (vertices[0].atlasUV.xy - uvMin) / tileSize;
            const float2 uv10 = (vertices[1].atlasUV.xy - vertices[0].atlasUV.xy) / tileSize;
            const float2 uv20 = (vertices[2].atlasUV.xy - vertices[0].atlasUV.xy) / tileSize;
            const float determinant = uv10.x * uv20.y - uv20.x * uv10.y;
            if (abs(determinant) > 0.00001)
            {
                // Recover the same quad center and UV axes from either triangle.
                const float4 clip10 = vertices[1].position - vertices[0].position;
                const float4 clip20 = vertices[2].position - vertices[0].position;
                const float4 clipAcross = (clip10 * uv20.y - clip20 * uv10.y) / determinant;
                const float4 clipInward = (clip20 * uv10.x - clip10 * uv20.x) / determinant;
                const float4 center = vertices[0].position
                    + clipAcross * (0.5 - uv0.x) + clipInward * (0.5 - uv0.y);
                const float2 ndcCenter = center.xy / center.w;
                const float2 acrossUV = (clipAcross.xy - ndcCenter * clipAcross.w) / center.w;
                const float2 inwardUV = (clipInward.xy - ndcCenter * clipInward.w) / center.w;
                const float thickness = length(inwardUV);
                if (thickness > 0.00001)
                {
                    float2 inward = inwardUV / thickness;
                    if (ring)
                    {
                        // The ring covers the full viewport. Preserve the native
                        // UV orientation and triangle winding when aligning it.
                        inward = abs(inward.x) > abs(inward.y)
                            ? float2(sign(inward.x), 0) : float2(0, sign(inward.y));
                    }
                    float2 across = float2(inward.y, -inward.x);
                    across *= dot(across, acrossUV) < 0 ? -1 : 1;
                    const float acrossExtent = abs(across.x) + abs(across.y);
                    const float inwardExtent = abs(inward.x) + abs(inward.y);
                    // Move the strip's opaque end to the edge of clip space.
                    // The transparent end keeps the native projected thickness.
                    origin = -across * acrossExtent - inward * inwardExtent;
                    acrossScale = 2 * acrossExtent * across;
                    inwardScale = (ring ? 2 : min(thickness, inwardExtent)) * inward;
                    depth = center.z / center.w;
                    remap = true;
                }
            }
        }
    }
    [unroll]
    for (int i = 0; i < 3; ++i)
    {
        Particle particle = vertices[i];
        if (remap)
        {
            const float2 uv = (particle.atlasUV.xy - uvMin) / tileSize;
            const float2 ndc = origin + acrossScale * uv.x + inwardScale * uv.y;
            particle.position = float4(ndc, depth, 1);
        }
        output.Append(particle);
    }
}
)HLSL";

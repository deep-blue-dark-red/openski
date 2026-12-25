// shared.h - structures used by both the C++ side and the shaders. Defined once, as a macro, so they cannot drift apart.
#pragma once
#define SHARED_STRUCTS                                                                                              \
    struct Frame {                                                                                                  \
        float4x4 viewProj;      /* camera-relative world to clip, jittered, reversed infinite depth */              \
        float4x4 viewProjNJ;    /* the same without jitter */                                                       \
        float4x4 prevViewProjNJ;                                                                                    \
        float4x4 shadowVP[4];                                                                                       \
        float4 cam;             /* xyz world position, w time in seconds */                                         \
        float4 camDelta;        /* cam - previous cam */                                                            \
        float4 right, up, fwd;  /* camera axes; right and up are scaled by the half-view tangents */                \
        float4 res;             /* render width, height, 1/width, 1/height */                                       \
        float4 sun;             /* direction to the sun, w = tangent of angular radius */                           \
        float4 jitter;          /* xy jitter in NDC, z near plane, w angle covered by one pixel */                  \
        float4 cascade;         /* cascade half-sizes in metres */                                                  \
        float4 snow;            /* fresh snow depth, tree snow load, rime amount, wetness */                        \
        float4 wind;            /* xz direction * speed, y gust, w snowfall rate */                                 \
        float4 haze;            /* mie scale, ground fog density, fog top, precipitation extinction */              \
        float4 cloudA;          /* cover, base, top, density */                                                     \
        float4 cloudB;          /* valley cloud: cover, base, top, density */                                       \
        float4 cloudC;          /* cirrus amount, wind offset x, z, detail erosion */                               \
        float4 look;            /* exposure, contrast, saturation, vignette */                                      \
        float4 look2;           /* white balance (positive warms), grain, bloom, sharpen */                         \
        float4 deform;          /* near track map: origin x, z, size, texels */                                     \
        float4 deform2;         /* wide track map */                                                                \
        float4 lens;            /* aperture radius, focus distance, sample index, sample count */                   \
        float4 region;          /* tree line, near-grid half size, tree data radius, tree draw distance */          \
        uint4 idx;              /* frame counter, noise seed, flags, photo mode */                                  \
    };                                                                                                              \
    struct SkyInfo { float4 sh[9]; float4 sunE; float4 skyE; float4 avgLum; };                                      \
    struct TreeInst { float x, y, z; uint packed; };       /* packed: height u8 (0.15 m), seed u8, kind u8, spare */ \
    struct TreeRange { uint first, count; };                                                                        \
    struct MeshVtx { packed_float3 p; uint n; float2 uv; uint col; uint mat; };                                     \
    struct ObjInst { float4x4 m; float4x4 prev; float4 tint; };                                                     \
    struct SkinVtx { packed_float3 p; uint n; uint bone; uint weight; uint col; uint mat; };                        \
    struct Particle { packed_float3 p; float size; packed_float3 v; float life; float alpha; float seed; float kind; float age; }; \
    struct Splat { float4 a; float4 b; };                  /* track segment: x0 z0 x1 z1 | half width, depth, berm, softness */ \
    struct UIVtx { packed_float2 p; packed_float2 uv; uint col; };
#define STR_(...) #__VA_ARGS__
#define STR(...) STR_(__VA_ARGS__)

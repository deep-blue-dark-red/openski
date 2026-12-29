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
        float4 sun;             /* direction to the light that casts shadows: the sun, or the moon at night; w = tangent of angular radius */\
        float4 key;             /* colour and strength of that light, sunlight = 1; w = brightness of the stars */  \
        float4 solar;           /* where the sun really is, also below the horizon; w = 0 by day to 1 at night */   \
        float4 moon;            /* where the moon is; w = strength of its light in the sky */                       \
        float4 stars;           /* sidereal angle, sine and cosine of latitude, 1 while the moon is the key light */\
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
        float4 powder;          /* map of snow that has slid: centre x, z, half size in metres, 1 if anything has moved */\
        float4 aval;            /* map of big avalanches: centre x, z, half size in metres, 1 if there is one, 2 if there is powder in the air */\
        float4 avalLo, avalHi;  /* box round the cloud; w of the second: height of the tallest part */              \
        float4 avalMove;        /* how far the cloud has come as a whole in x and z, and how fast it goes */        \
        float4 lampP[9];        /* camera-relative position and power; the first is the skier's headlamp */         \
        float4 lampD[9];        /* direction, cosine of the cone's edge */                                          \
        float4 fluff[3];        /* powder in the air, three nested grids, finest first: first cell in x and z, cell size, 1 if in use */\
        float4 sluff;           /* window of the snow running along the ground, as fluff[0] was a frame ago */      \
        float4 skier;           /* camera-relative position of the player, 1 to keep them in sight through powder */    \
        float4 region;          /* tree line, near-grid half size, tree data radius, tree draw distance */          \
        float4 ground;          /* 1 if the near terrain was measured finely enough to show its own gullies; how much more snow far trees hold than a mix with pines; widest crown of a conifer and of a larch, in tree heights */ \
        float4 bed;             /* direction across the beds of the rock; w: its kind, see Bedrock */               \
        uint4 idx;              /* frame counter, noise seed, number of lamps, photo mode */                                  \
    };                                                                                                              \
    struct SkyInfo { float4 sh[9]; float4 sunE; float4 skyE; float4 avgLum; };                                      \
    struct FluffSrc { float4 a, b, v, d; };                /* capsule a to b, a.w = radius | velocity | fine, coarse powder as area in m2, push on the air 0..1 */\
    struct FluffP { int4 o; int4 up; float4 a; float4 wind; float4 t; float4 mid, half_; uint4 n; }; /* window origin now and before, in cells | origin of the next coarser window, 1 if there is one | cell, dt, cell of the coarser grid | wind | time | box round all sources | sources, level */\
    struct TreeInst { float x, y, z; uint packed; };       /* packed: height u8 (0.15 m), seed u8, kind u8, spare */ \
    struct TreeRange { uint first, count; };                                                                        \
    struct MeshVtx { packed_float3 p; uint n; float2 uv; uint col; uint mat; };                                     \
    struct ObjInst { float4x4 m; float4x4 prev; float4 tint; };                                                     \
    struct SkinVtx { packed_float3 p; uint n; uint bone; uint weight; uint col; uint mat; };                        \
    struct Particle { packed_float3 p; float size; packed_float3 v; float life; float alpha; float seed; float kind; float age; }; \
    struct Splat { float4 a; float4 u; float4 b; };        /* swept by a ski: middle before, now | half its length before, now | half width, depth, berm, softness */ \
    struct UIVtx { packed_float2 p; packed_float2 uv; uint col; };
#define STR_(...) #__VA_ARGS__
#define STR(...) STR_(__VA_ARGS__)

// renderer.h - what the game sees of the renderer. No Metal types here.
#pragma once
#include "../world.h"

struct Weather {
    float freshSnow = .12f, treeSnow = .6f, rime = .1f, wet = 0;   // metres of new snow; loads 0..1
    float windX = 2, windZ = 1, gust = 0, snowfall = 0;            // m/s; snowfall 0..1
    float haze = .8f, groundFog = 0, fogTop = 1700, precip = 0;    // aerosol scale; ground fog density 1/m; whiteout extinction 1/m
    float cover = .0f, base = 2900, top = 4200, dens = 1;          // cumulus deck
    float vCover = 0, vBase = 1550, vTop = 1950, vDens = 1;        // valley cloud
    float cirrus = 0, cloudX = 0, cloudZ = 0, erosion = .38f;
};
struct Look { float exposure = 0 /* 0 = automatic */, ev = 0, contrast = 1.18f, saturation = 1.12f, vignette = .18f, warmth = 0, grain = .016f, bloom = .035f, sharpen = .28f; };
struct Camera { vec3 pos, fwd = vec3(0, 0, -1), up = vec3(0, 1, 0); float fovy = .8f, aperture = 0, focus = 10; float nearZ = .12f; };

enum { BONES = 26 };
struct Actor { mat4 bone[BONES], prev[BONES]; vec4 tint[8]; bool headless = false; }; // tint: jacket, pants, helmet, gloves, boots, skis, accent, lens; headless: seen from inside, so head and trunk are only in the shadow
struct Object { int mesh; mat4 m, prev; vec4 tint = vec4(1, 1, 1, 0); };
struct ParticleCPU { vec3 p; float size; vec3 v; float life; float alpha, seed, kind, age; };
struct TrackSplat { float x0, z0, x1, z1 /* the middle of the ski before and now */, ax0, az0, ax1, az1 /* from there to its tip, before and now */, half, depth, berm, soft; }; // what a ski swept over between two frames
struct PowderPatch { static constexpr int N = 16, WINDOW = 64 /* blocks across the map, which wraps around */; static constexpr float CELL = .3f; static constexpr int RUN = 4; float v[N * N * 2]; float run[RUN * RUN * 4] = {}; }; // change in snow height, how churned up it is; and the snow in motion on 1.2 m cells: depth, depth times velocity, how ragged it is
struct AvalPatch { static constexpr int N = 16, WINDOW = 64 /* tiles across the map, which wraps around */; static constexpr float CELL = 4.8f /* one block of a PowderPatch */; __fp16 ground[N * N * 4]; __fp16 cloud[N * N * 4]; __fp16 core[N * N * 4]; }; // a big avalanche: change in snow height times how disturbed it is, that, how churned | kg of powder in a m3; that times how high it reaches and times its velocity | depth of flowing snow, that times its velocity, the hardest push so far in kPa
struct UIVertex { float x, y, u, v; u32 col; };
struct Glyph { float u0, v0, u1, v1, w, h, ox, oy, adv; };

struct FluffSource { vec3 a; float r = .15f; vec3 b; float pad0 = 0; vec3 v; float pad1 = 0; float fine = 0, coarse = 0, push = 0, pad2 = 0; }; // stirs the air along a capsule and puts powder in it: m2 of light-blocking area, for dust that hangs and for heavier snow that runs
struct FluffStats { double fine = 0, coarse = 0; float speed = 0, divergence = 0; int bad = 0; };
struct Lamp { vec3 p; float power = 0; vec3 dir = vec3(0, -1, 0); float cone = -1; }; // power: irradiance at 1 m, on the scale where sunlight is 1; cone: cosine of the edge

struct Scene {
    Camera cam; vec3 sun = vec3(0, 1, 0); float time = 0; vec3 moon = vec3(0, -1, 0); float moonlight = 0, sidereal = 0, latitude = .9f; std::vector<Lamp> lamps; // moonlight: strength of the full moon, 0 = no night sky
    Weather wx; Look look; vec3 focusPoint; // track maps are centred here
    std::vector<Object> objects; std::vector<Actor> actors; std::vector<ParticleCPU> particles; std::vector<TrackSplat> tracks; std::unordered_map<int, PowderPatch> powder; vec2 powderAt; bool slid = false; std::unordered_map<int, AvalPatch> aval; bool slidBig = false, cloudy = false; vec3 avalLo, avalHi; float avalTall = 0; vec4 avalMove; /* big avalanches: changed tiles, whether there are any, a box round their cloud, how far and how fast it moves */ std::function<bool(float, float)> wipe; /* old ski tracks that have been run over */ std::vector<FluffSource> fluff; vec3 fluffAt; bool windy = false, sliding = false; /* the widest grid of air is needed: snow drifts, or a slide throws it up */ float dt = 0; // tracks: new since last frame; powder: changed blocks by map slot
    std::vector<UIVertex> ui; bool cut = false;                    // cut: camera jumped, drop history
};
struct MeshData { struct V { float p[3]; u32 n; float u, v; u32 col, mat; }; std::vector<V> v; std::vector<u32> i;
    void tri(u32 a, u32 b, u32 c) { i.push_back(a); i.push_back(b); i.push_back(c); }
    static u32 packN(vec3 n) { n = normalize(n); auto q = [](float f) { return (u32)(u8)(int8_t)std::lround(clampv(f, -1.f, 1.f) * 127); }; return q(n.x) | q(n.y) << 8 | q(n.z) << 16; }
    static u32 packC(vec3 c, float a = 1) { auto q = [](float f) { return (u32)std::lround(saturate(f) * 255); }; return q(c.x) | q(c.y) << 8 | q(c.z) << 16 | q(a) << 24; }
    static u32 packM(int id, float rough, float metal = 0, int slot = 0) { return (u32)id | (u32)std::lround(saturate(rough) * 255) << 8 | (u32)std::lround(saturate(metal) * 255) << 16 | (u32)slot << 24; }
    u32 add(vec3 p, vec3 n, float u, float w, u32 c, u32 m) { v.push_back({{p.x, p.y, p.z}, packN(n), u, w, c, m}); return (u32)v.size() - 1; } };
struct SkinData { struct V { float p[3]; u32 n, bone, weight, col, mat; }; std::vector<V> v; std::vector<u32> i; };

struct Input { bool key[256] = {}; bool pressed[256] = {}; float mdx = 0, mdy = 0, scroll = 0; bool mouse = false, click = false, quit = false; float mx = 0, my = 0; std::string text; };

struct Renderer {
    struct Impl; Impl* d = nullptr; int outW = 0, outH = 0, renW = 0, renH = 0; float gpuMs = 0, renderScale = 1, uiScale = 1; std::string gpuName, capture; bool stream = false; /* without a window, build rock in the background all the same, as a check */ // capture: file name for a picture of the next frame
    void init(World& w, int outw, int outh, float scale, bool window, const char* title);
    void rest(); ~Renderer() { rest(); }                 // stops background work; call before the world goes away
    void travel(World& w);                              // another mountain in the same window; meshes and skins must be added again
    void resize(int outw, int outh);                    // headless only: change the image size without reloading anything
    int addMesh(const MeshData& m); void addLod(int mesh, const MeshData& m); /* the next coarser version of a mesh, drawn when it is small on the screen */ void markGlass(int mesh); void clearTracks(); void setSkin(const SkinData& s, int lod = 0); const Glyph& glyph(int font, int ch); float fontAscent(int font);
    bool poll(Input& in);                               // pumps window events; false once the window is closed
    void captureMouse(bool on); void toggleFullscreen(); void atQuit(std::function<void()> f); /* called when the system ends the program without closing the window */
    void frame(Scene& s);                               // one real-time frame, presented to the window (or offscreen when headless)
    std::vector<u8> photo(Scene& s, int samples, float shutter = 0); // accumulates many jittered frames; returns RGB, top row first
    void setProfile(bool on); std::string profileReport(); // time every pass separately (slows the frame down)
    FluffStats fluffStats(int level);                   // reads the air back; slow, for checks
    std::vector<float> trackMap(vec2& org, float& cell, int& n); // reads the near track map back, how deep n x n spots are pressed and how high snow is piled on them; slow, for checks
    std::string cragReport();                           // how the streaming of rock and cornices keeps up
    float fixDetail = 0; int onlyLod = -1; void rewind();  // for checks: hold the level of detail (0 = steer it by frame time); draw every tree as 0 full, 1 light, 2 picture; start the frame count, and so all noise, again
    void settle();                                      // adapt the exposure at once instead of over a second
    std::vector<u8> readback();                         // last real-time frame
};

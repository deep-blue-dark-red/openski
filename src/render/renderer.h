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
struct Actor { mat4 bone[BONES], prev[BONES]; vec4 tint[8]; };     // tint: jacket, pants, helmet, gloves, boots, skis, accent, lens
struct Object { int mesh; mat4 m, prev; vec4 tint = vec4(1, 1, 1, 0); };
struct ParticleCPU { vec3 p; float size; vec3 v; float life; float alpha, seed, kind, age; };
struct TrackSplat { float x0, z0, x1, z1, half, depth, berm, soft; };
struct UIVertex { float x, y, u, v; u32 col; };
struct Glyph { float u0, v0, u1, v1, w, h, ox, oy, adv; };

struct Scene {
    Camera cam; vec3 sun = vec3(0, 1, 0); float time = 0; Weather wx; Look look; vec3 focusPoint; // track maps are centred here
    std::vector<Object> objects; std::vector<Actor> actors; std::vector<ParticleCPU> particles; std::vector<TrackSplat> tracks; // tracks: new since last frame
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
    struct Impl; Impl* d = nullptr; int outW = 0, outH = 0, renW = 0, renH = 0; float gpuMs = 0, renderScale = 1, uiScale = 1; std::string gpuName, capture; // capture: file name for a picture of the next frame
    void init(World& w, int outw, int outh, float scale, bool window, const char* title);
    void resize(int outw, int outh);                    // headless only: change the image size without reloading anything
    int addMesh(const MeshData& m); void markGlass(int mesh); void clearTracks(); void setSkin(const SkinData& s, int lod = 0); const Glyph& glyph(int font, int ch); float fontAscent(int font);
    bool poll(Input& in);                               // pumps window events; false once the window is closed
    void captureMouse(bool on); void toggleFullscreen();
    void frame(Scene& s);                               // one real-time frame, presented to the window (or offscreen when headless)
    std::vector<u8> photo(Scene& s, int samples, float shutter = 0); // accumulates many jittered frames; returns RGB, top row first
    void setProfile(bool on); std::string profileReport(); // time every pass separately (slows the frame down)
    std::vector<u8> readback();                         // last real-time frame
};

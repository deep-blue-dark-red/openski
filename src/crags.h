// crags.h - the shape of bare rock and of cornices. One set of functions, used both to build the meshes that are drawn and by the physics.
//
// Rock      A cliff is broken along its bedding and along joints across it. Space is cut into irregular blocks at four sizes, flattened along the beds; every
//           block stands out or back a little and has a face tilted its own way. The surface of the mountain, moved outwards by this, has ledges, corners,
//           cracks and small overhangs. Where little rock shows, only the blocks that stand out furthest break through the snow.
// Cornice   Wind packs snow into a roof that grows out over the steep side of a crest: a gentle ramp, a rounded lip, and a hollow underneath.
#pragma once
#include "core.h"

static inline u32 hash3i(int x, int y, int z, u32 s) { return hashu((u32)x * 0x9E3779B1u ^ hashu((u32)y * 0x85EBCA77u ^ hashu((u32)z * 0xC2B2AE3Du + s * 0x27D4EB2Fu + 0x165667B1u))); }
static inline float bits(u32 h, int shift) { return (float)((h >> shift) & 1023) * (1.f / 1023) - .5f; } // -0.5 .. 0.5
static float gnoise3(vec3 p, u32 seed) { // gradient noise, about -1 .. 1
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z); float a = p.x - x, b = p.y - y, c = p.z - z; auto F = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); }; float u = F(a), v = F(b), w = F(c), r[8];
    for (int k = 0; k < 8; k++) { int i = k & 1, j = k >> 1 & 1, l = k >> 2; u32 h = hash3i(x + i, y + j, z + l, seed); r[k] = bits(h, 0) * (a - i) + bits(h, 10) * (b - j) + bits(h, 20) * (c - l); }
    return 2.6f * lerpf(lerpf(lerpf(r[0], r[1], u), lerpf(r[2], r[3], u), v), lerpf(lerpf(r[4], r[5], u), lerpf(r[6], r[7], u), v), w); }

struct Bedrock {
    vec3 up = vec3(0, 1, 0), across = vec3(1, 0, 0), along = vec3(0, 0, 1); /* square to the beds, and two directions within them */ float flat = .36f; int kind = 0; // flat: thickness of a block over its width; kind: 0 grey bedded limestone, 1 rusty slate and quartzite standing on edge, 2 dark massive granite and greenstone, broken along steep joints, 3 tan limestone and dolomite in thick beds, as in the Tetons, 4 brown quartzite and shale that dip to the north-east, as in the Wasatch
    void set(int k) { kind = k; up = normalize(k == 4 ? vec3(.30f, .80f, -.52f) : k == 3 ? vec3(-.17f, 1, -.02f) /* the range is tilted to the west */ : k == 2 ? vec3(.80f, .42f, -.43f) : k ? vec3(-.60f, .52f, .61f) : vec3(.06f, 1, -.055f)); flat = k == 4 ? .50f : k == 3 ? .44f : k == 2 ? .72f : k ? .42f : .34f; across = normalize(cross(up, vec3(.31f, .05f, 1))); along = cross(across, up); }
    static constexpr float SIZE[4] = {13, 4.8f, 1.75f, .66f}, AMP[4] = {2.1f, .95f, .36f, .13f};
    // Metres the rock stands out from the smooth ground at p, about -2 .. 2. fine: blocks smaller than this are left out. tone: the shade of the block, 0..1.
    float relief(vec3 p, float fine, float* tone = nullptr) const {
        vec3 w(gnoise3(p * .085f, 11), gnoise3(p * .085f, 12), gnoise3(p * .085f, 13)); p += w * 3.2f; float out = 0, shade = 0; const vec3 q0(dot(p, across), dot(p, up), dot(p, along));
        for (int k = 0; k < 4; k++) { const float L = SIZE[k], keep = 1 - smoothstep(L * .22f, L * .5f, fine); if (keep <= 0) break; vec3 q(q0.x / L, q0.y / (L * flat), q0.z / L); if (k & 1) q = vec3(q.x * .8f + q.z * .6f, q.y, q.z * .8f - q.x * .6f); /* the joints of one size do not line up with those of the next */ int x = (int)std::floor(q.x - .5f), y = (int)std::floor(q.y - .5f), z = (int)std::floor(q.z - .5f); float d1 = 9, d2 = 9; u32 id = 0, id2 = 0; vec3 r, r2;
            for (int c = 0; c < 8; c++) { int i = x + (c & 1), j = y + (c >> 1 & 1), l = z + (c >> 2); u32 h = hash3i(i, j, l, 31 + k); vec3 e(q.x - i - .5f - bits(h, 0) * .62f, q.y - j - .5f - bits(h, 10) * .5f, q.z - l - .5f - bits(h, 20) * .62f); float d = dot(e, e); if (d < d1) { d2 = d1; id2 = id; r2 = r; d1 = d; id = h; r = e; } else if (d < d2) { d2 = d; id2 = h; r2 = e; } }
            auto face = [&](u32 b, vec3 e) { u32 g = hashu(b ^ 0x5bd1e995u); return bits(g, 0) * 1.05f + (e.x * bits(g, 10) + e.z * bits(g, 20) + e.y * bits(hashu(g), 0) * .6f) * 1.6f; }; // where the block stands and how its face is tilted
            float gap = std::sqrt(d2) - std::sqrt(d1), edge = std::max(.05f, 2.4f * fine / L), o = face(id, r), m = .5f * (1 - smoothstep(0, edge, gap)); if (m > 0) o = lerpf(o, face(id2, r2), m); /* corners are only as sharp as the mesh can show, or they come out as teeth */ out += keep * AMP[k] * (o - .30f * std::exp(-gap * 14) * (1 - smoothstep(.07f, .25f, fine / L))); shade += bits(hashu(id ^ 0x5bd1e995u), 5) * (k < 3 ? .5f : .25f); }
        if (tone) *tone = saturate(.5f + shade); return out; }
    // How far the rock surface stands above the snow, given how rocky the place is (0..1 from the rock map)
    static float base(float rocky) { return lerpf(-2.3f, 1.35f, smoothstep(.12f, .86f, rocky)); } static float rough(float rocky) { return .55f + .45f * smoothstep(.3f, .7f, rocky); }
    float stand(vec3 p, float rocky, float fine, float* tone = nullptr) const { float s = base(rocky) + rough(rocky) * relief(p, fine, tone), least = lerpf(-6.f, .12f, smoothstep(.62f, .80f, rocky)), d = s - least; return d > .6f ? s : least + .6f * std::exp((d - .6f) / .6f); } // in the middle of a cliff the cracks do not go down to the snow
    static constexpr float LEAST = .2f; // below this nothing can break through the snow
    static vec3 outwards(vec3 n) { return normalize(vec3(n.x, n.y * .62f, n.z)); } };
constexpr float Bedrock::SIZE[4]; constexpr float Bedrock::AMP[4];

// A cornice: points along the crest about 1 m apart. x is measured forwards from the crest, over the drop.
struct LipPoint { vec2 p, d; /* place, direction of the drop */ float y = 0, rise = 0, reach = 0, thick = 0; }; // y: height of the roof where it leaves the ground, BACK metres behind the crest; rise: its slope there
struct Cornice { std::vector<LipPoint> l; vec3 c; float rad = 0; static constexpr float BACK = 2.6f, LEAST = .25f; /* a reach below this is no cornice */
    static LipPoint blend(const LipPoint& a, const LipPoint& b, float t) { LipPoint r; r.p = a.p + (b.p - a.p) * t; r.d = normalize(a.d + (b.d - a.d) * t); r.y = lerpf(a.y, b.y, t); r.rise = lerpf(a.rise, b.rise, t); r.reach = lerpf(a.reach, b.reach, t); r.thick = lerpf(a.thick, b.thick, t); return r; }
    static float roof(const LipPoint& l, float x) { float u = saturate((x + BACK) / (BACK + l.reach)); return l.y + l.rise * (x + BACK) * (1 - .45f * u * (l.rise > 0)) - .16f * l.reach * u * u * u; }
    static float under(const LipPoint& l, float x) { float v = saturate((l.reach - x) / (l.reach + .6f)); return roof(l, l.reach) - l.thick + .22f * l.thick * std::sin(PI * saturate(v * 1.6f)) - .30f * l.reach * v * v; } }; // the ceiling of the hollow
constexpr float Cornice::BACK;

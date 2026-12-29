// drafts.h - the air a parafoil flies in
//
// Wind      Weaker close to the ground, and in gusts that travel with it.
// Slopes    Air follows the ground: where the wind meets a slope it climbs, in the lee it sinks, and up a slope in the sun it creeps by itself. The higher above
//           the slope, the less of it is left.
// Thermals  Rock and slopes that face the sun warm the air above them. It rises in columns that lean with the wind, widen with height, and come and go within
//           minutes; around each column the air sinks a little. No sun, no thermals.
// The updrafts are about half as strong again as a real winter day would give.
#pragma once
#include "world.h"

struct Drafts {
    const World* w = nullptr; float windX = 0, windZ = 0, sunny = 1 /* how much of the sun gets through, 0..1 */, t = 0; vec3 sun = vec3(0, .5f, .87f);
    static constexpr float CELL = 310, TOP = 1000; // one place where thermals start in every square of this size; how high they reach
    struct Source { vec2 p; vec3 n; float power = 0, seed = 0; }; mutable std::unordered_map<int, Source> known; // used by one thread only: there is one parafoil
    const Source& source(int i, int j) const {
        const int key = (i + 512) * 1024 + j + 512; auto it = known.find(key); if (it != known.end()) return it->second; Source b; float bs = -1e9f;
        for (int k = 0; k < 9; k++) { vec2 q((i + hash01(i * 9 + k, j, 611)) * CELL, (j + hash01(i, j * 9 + k, 612)) * CELL); vec3 n = w->normal(q.x, q.y, 20); float h = w->height(q.x, q.y), round = 0; for (int a = 0; a < 6; a++) round += h - w->height(q.x + 60 * std::cos(a * TAU / 6), q.y + 60 * std::sin(a * TAU / 6)); float s = (w->rock.empty() ? 0 : 1.3f * w->rocky(q.x, q.y)) + .8f * n.z /* faces south */ + clampv(round / 6 / 25, -.6f, .6f) /* a knoll or a rib lets go of the warm air */; if (s > bs) { bs = s; b.p = q; b.n = n; } }
        b.power = lerpf(3.2f, 6.f, hash01(i, j, 613)); b.seed = hash01(i, j, 614); return known[key] = b; }
    float strength(const Source& s) const { // m/s in the middle of the column, now
        if (sun.y < .03f || sunny <= .02f) return 0; float lit = saturate(dot(s.n, sun) * 1.6f + .1f) * smoothstep(.03f, .20f, sun.y); return s.power * lit * sunny * smoothstep(-.70f, .0f, gnoise(t / 110 + s.seed * 57, s.seed * 31, 615)); }
    vec2 middle(const Source& s, float above) const { return s.p + vec2(windX, windZ) * (std::min(above, TOP) / 3.4f); } // of the column, at a height above the ground
    template <class F> void around(vec2 q, F f) const { const int a = (int)std::floor(q.x / CELL), b = (int)std::floor(q.y / CELL); for (int j = b - 1; j <= b + 1; j++) for (int i = a - 1; i <= a + 1; i++) f(source(i, j)); }
    vec3 at(const vec3& p) const {
        const vec2 q(p.x, p.z), U(windX, windZ); const float sp = length(U), g = w->height(p.x, p.z), h = std::max(0.f, p.y - g), gust = 1 + .28f * gnoise((p.x - windX * t) / 150, (p.z - windZ * t) / 150, 616), k = gust * lerpf(.5f, 1.f, smoothstep(0, 45, h)); vec3 a(U.x * k, 0, U.y * k);
        if (sp > .1f) { const vec2 d = U / sp; auto rise = [&](float r) { return (w->height(q.x + d.x * r, q.y + d.y * r) - w->height(q.x - d.x * r, q.y - d.y * r)) / (2 * r); }; float s = clampv(.5f * (rise(22) + rise(60)), -.8f, 1.f); a.y += 1.5f * sp * gust * s * std::exp(-h / 200) * (s < 0 ? .5f : 1.f); }
        if (sun.y > .03f && sunny > .02f && h < 600) { const vec3 n = w->normal(p.x, p.z, 25); a.y += 2.4f * sunny * saturate(dot(n, sun) * 1.6f + .1f) * smoothstep(.03f, .20f, sun.y) * saturate((1 - n.y) * 9) * std::exp(-h / 130); } // the breeze that creeps up a slope in the sun
        const vec2 lean = U * (std::min(h, TOP) / 3.4f); around(q - lean, [&](const Source& s) { const float R = 46 + .09f * h; vec2 r = q - lean - s.p; float r2 = dot(r, r) / (R * R); if (r2 > 7) return; float S = strength(s); if (S <= 0) return; S *= (1 - smoothstep(TOP * .55f, TOP, h)) * lerpf(.45f, 1.f, smoothstep(0, 40, h)); const float e = std::exp(-r2); a.y += S * (1 - .9f * r2) * e; float in = .22f * S * e; a.x -= r.x / R * in; a.z -= r.y / R * in; /* and draws the air around it in */ });
        return a; }
};

// powder.h - loose snow that flows: ski-triggered slabs and sluffs, and the powder cloud they raise
//
// Layers    Each 0.3 m cell holds snow at rest on a bed, and snow in motion above it. Only ground that somebody has disturbed is stored, in blocks of
//           16 x 16 cells, so slides stay where they ran however far you ski, and an untouched mountain costs nothing.
// Size      Most of what lets go is a small sluff. Where deep snow lies on one unbroken weak layer, the crack hardly tires and a whole slope goes: thousands of cubic metres.
// Release   A cell holds while friction and cohesion exceed the pull of the slope plus the weight of a ski. Deep snow has proportionally less cohesion. When a cell
//           fails it hands part of its load to its neighbours, so a crack runs outward until it meets stronger, shallower or flatter snow.
// Whole bowls  When the slab is deep and unbroken for hundreds of metres, avalanche.h takes over from here.
// Flow      Depth-averaged granular flow (Savage-Hutter with Voellmy drag): gravity and the slope of the moving surface drive it, the bed holds it back with Coulomb
//           friction, drag limits its speed; deep fast flows rub less, so big slides run faster and farther. Fast snow picks up more from the bed, slow snow settles. Upwind finite volumes conserve every kilogram.
#pragma once
#include "avalanche.h"

struct Powder {
    Avalanche big; float danger = 0 /* 0..1: how readily whole bowls go, from the weather */, calmT = 60 /* s until the next may go by itself */;
    static constexpr int B = PowderPatch::N, WIN = PowderPatch::WINDOW; static constexpr float C = PowderPatch::CELL, BS = B * C, G = 9.81f, EPS = .003f;
    static constexpr float MU = .37f /* deep moving snow stops below 20 degrees */, MU0 = .50f, STICK = .012f /* cohesion, m: thin sheets of snow stop sooner */, XI = 1100 /* Voellmy drag, m/s2 */, MU1 = .24f, XI1 = 5200 /* the same two for a deep, fast flow */, FAST = 32 /* m/s */, CAP = 4200 /* m3 in motion, as much as a frame has time for */;
    struct Block { int bi = 0, bj = 0; float bed[B * B], rest0[B * B], rest[B * B], h[B * B], mx[B * B], mz[B * B], hold[B * B], tan[B * B], stir[B * B], slab[B * B] /* how well a crack carries, 0..1 */, nr[B * B], nh[B * B], nx[B * B], nz[B * B]; int mark[B * B] = {}; bool live = false, changed = false, dirty = false; float calm = 0; };
    struct Flow { float h = 0; vec2 u; bool big = false; };
    struct Dust { vec3 p, v; float h; };

    const World* w = nullptr; void on(const World& W) { w = big.w = &W; big.onTake = [this](int i, int j) { if (Block* b = find(i, j)) strip(*b); }; } float fresh = 0; std::unordered_map<u64, std::unique_ptr<Block>> all; Block* slot[WIN * WIN] = {}; bool drawn[WIN * WIN] = {}; std::vector<Block*> live; int ci = 1 << 20, cj = 0; vec2 centre;
    struct Crack { int i, j; float e; }; std::vector<Crack> front, next; std::vector<Dust> dust; Rng r{31}; float crackT = 0;
    float since = 9, sinceBig = 99 /* s; after a whole slope has gone, what is left around it holds for a while */, event = 0, limit = 0 /* m3 this slide can let go */, rumble = 0 /* 0..1, a big one close by */, biggest = 0, moving = 0 /* m3 */, released = 0, fastest = 0, roar = 0; int slides = 0; // for sound, checks and the display

    static u64 key(int bi, int bj) { return (u64)(u32)bi << 32 | (u32)bj; }
    static int slotOf(int bi, int bj) { return (bj & (WIN - 1)) * WIN + (bi & (WIN - 1)); }
    static int cell(float x) { return (int)std::floor(x / C); }
    static int at(int i, int j) { return (j & (B - 1)) * B + (i & (B - 1)); }
    Block* find(int bi, int bj) const { Block* b = slot[slotOf(bi, bj)]; if (b && b->bi == bi && b->bj == bj) return b; auto it = all.find(key(bi, bj)); return it == all.end() ? nullptr : it->second.get(); }

    // How far the snow surface stands above (or below) where it lay before anything moved. The skis and the picture both use this.
    float delta(float x, float z) const { return big.delta(x, z) + own(x, z); }
    float own(float x, float z) const { // without what a big one did
        if (all.empty()) return 0; float u = x / C - .5f, v = z / C - .5f; int i = (int)std::floor(u), j = (int)std::floor(v); u -= i; v -= j;
        auto g = [&](int a, int b) { int bi = a >> 4, bj = b >> 4; const Block* q = slot[slotOf(bi, bj)]; if (!q || q->bi != bi || q->bj != bj || !q->changed) return 0.f; int k = at(a, b); return q->rest[k] + q->h[k] - q->rest0[k]; };
        return lerpf(lerpf(g(i, j), g(i + 1, j), u), lerpf(g(i, j + 1), g(i + 1, j + 1), u), v); }
    bool still() const { return live.empty() && big.still(); }
    Flow flow(float x, float z) const { Flow f; if (!big.live.empty()) { Avalanche::Flow b = big.flow(x, z); if (b.h > .1f) { f.h = b.h; f.u = b.u; f.big = true; return f; } } if (live.empty()) return f; int i = cell(x), j = cell(z); const Block* q = slot[slotOf(i >> 4, j >> 4)]; if (!q || q->bi != i >> 4 || q->bj != j >> 4 || !q->live) return f; int k = at(i, j); f.h = q->h[k]; if (f.h > EPS) f.u = vec2(q->mx[k], q->mz[k]) / f.h; return f; }

    Block* make(int bi, int bj) {
        if (Block* b = find(bi, bj)) return b; auto p = std::make_unique<Block>(); Block* b = p.get(); b->bi = bi; b->bj = bj;
        for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) { int k = j * B + i; float x = (bi * B + i + .5f) * C, z = (bj * B + j + .5f) * C, d = w->sinkDepth(x, z, fresh); vec4 m = w->mask(w->maskA, x, z); vec3 n = w->normal(x, z, 1.2f);
            b->rest[k] = b->rest0[k] = d; b->bed[k] = w->surface(x, z, fresh) - d; b->h[k] = b->mx[k] = b->mz[k] = b->stir[k] = 0; b->tan[k] = std::sqrt(n.x * n.x + n.z * n.z) / std::max(.1f, n.y);
            b->hold[k] = .56f + .10f * gnoise(x / 7, z / 7, 311) + .16f * gnoise(x / 34, z / 34, 313) + .45f * m.y /* trees anchor the snow */ + .6f * (m.x + m.z) /* rolled and ploughed */; b->slab[k] = smoothstep(-.12f, .30f, gnoise(x / 120, z / 120, 317)) * smoothstep(.15f, .38f, d) * smoothstep(.46f, .62f, b->tan[k]) * saturate(1 - 2.5f * m.y) * saturate(1 - 2 * (m.x + m.z)); }
        if (big.used && big.scoured((bi + .5f) * BS, (bj + .5f) * BS)) strip(*b);
        Block*& s = slot[slotOf(bi, bj)]; if (std::abs(bi - ci) < WIN / 2 && std::abs(bj - cj) < WIN / 2) s = b; all[key(bi, bj)] = std::move(p); return b; }
    static void strip(Block& b) { for (int k = 0; k < B * B; k++) { b.bed[k] += b.rest[k]; b.rest0[k] -= b.rest[k] + b.h[k]; b.rest[k] = b.h[k] = b.mx[k] = b.mz[k] = b.stir[k] = 0; } } // its loose snow has gone with a big one, or lies packed in the debris; the shape of the ground stays as it was
    void wake(Block* b) { b->calm = 0; b->changed = b->dirty = true; if (!b->live) { b->live = true; live.push_back(b); } }
    static float strength(const Block& b, int k) { return b.hold[k] + .042f / std::max(.03f, b.rest[k]); }
    static bool ready(const Block& b, int k) { return b.rest[k] > .11f && b.h[k] < .03f; }

    // Loose snow of this depth on this slope could slide: a cheap test before anything is stored
    bool prone(float x, float z) const { if (!w->near.inside(x, z, 60) || w->sinkDepth(x, z, fresh) < .12f) return false; vec3 n = w->normal(x, z, 1.2f); return n.x * n.x + n.z * n.z > sq(.38f * n.y) && !big.scoured(x, z); }
    // Weight on the snow at a point; extra is the added pull as a slope tangent, about 0.2 for a standing skier
    bool press(float x, float z, float extra, float reach) {
        if (since < 2.6f || moving > 250 || big.moving > 4000) return false; /* one slide at a time: the snow round a fresh break has just been relieved */ bool cut = false; float carry = 0; int i0 = cell(x - reach), i1 = cell(x + reach), j0 = cell(z - reach), j1 = cell(z + reach); for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { float d = length(vec2((i + .5f) * C - x, (j + .5f) * C - z)) / reach; if (d > 1) continue; Block* b = make(i >> 4, j >> 4); int k = at(i, j); if (ready(*b, k) && b->tan[k] + extra * (1 - .5f * d) > strength(*b, k)) { front.push_back({i, j, 1}); cut = true; carry = std::max(carry, b->slab[k]); } }
        if (cut) { slides++; since = 0; event = released; limit = 70 + 3000 * sq(carry * saturate((sinceBig - 25) / 30)) * r.range(.45f, 1); if (limit > 400) sinceBig = 0; if (danger > 0 && carry > .35f && big.since > 90 && r.f() < .4f * danger * carry && big.zone({x, z}, 16000) > 9000 && big.release({x, z}, bowl(), 6)) { front.clear(); limit = 0; sinceBig = 0; } } return cut; }
    float bowl() { return 9000 + 170000 * std::pow(r.f(), 2.2f); } // m2 that let go: most are middling, now and then one is huge
    // Sometimes a bowl goes by itself, somewhere in sight but never above the skier or above houses. ahead: the way one looks
    bool wild(float dt, vec2 me, vec2 ahead) {
        if (danger <= 0 || !big.still()) return false; if ((calmT -= dt) > 0) return false; calmT = 3; for (int tries = 0; tries < 8; tries++) { const float a = std::atan2(ahead.y, ahead.x) + r.range(-1.1f, 1.1f), d = r.range(320, 1500); const vec2 p = me + vec2(std::cos(a), std::sin(a)) * d; if (big.load(p.x, p.y) < Avalanche::LOADED || big.scoured(p.x, p.y) || big.zone(p, 16000) < 9000) continue;
        const auto way = big.wayDown(p); if (way.size() < 20 || w->height(p.x, p.y) - w->height(way.back().x, way.back().y) < 130) continue; bool ok = true; for (auto& q : way) { ok &= length(q - me) > 210; for (auto& b : w->buildings) ok &= length(b.c - q) > 130; }
            if (!ok || !big.release(p, bowl(), 10)) continue; calmT = lerpf(900, 260, danger) * r.range(.6f, 1.5f); return true; } return false; }
    // Snow thrown by the skis lands and may run on by itself: a sluff
    void toss(vec3 p, vec3 v, float kg) { int i = cell(p.x), j = cell(p.z); Block* b = make(i >> 4, j >> 4); int k = at(i, j); if (b->tan[k] < .5f || b->h[k] > .4f) return; float d = std::min(kg / (110 * C * C), std::max(0.f, b->rest[k] - .06f) * .25f); if (d < .002f) return; b->rest[k] -= d; b->h[k] += d; b->mx[k] += d * v.x * .5f; b->mz[k] += d * v.z * .5f; b->stir[k] = std::max(b->stir[k], .35f); wake(b); }

    void setFresh(float f) { // new snow settles on old slides and leaves their shape; a thaw takes it away again
        for (auto& kv : all) { auto& b = *kv.second; for (int k = 0; k < B * B; k++) { float x = (b.bi * B + (k & (B - 1)) + .5f) * C, z = (b.bj * B + k / B + .5f) * C, add = std::max(w->sinkDepth(x, z, f) - w->sinkDepth(x, z, fresh), -b.rest[k]); b.rest[k] += add; b.rest0[k] += add; b.bed[k] -= add; } } fresh = big.fresh = f; }
    void clear() { big.clearAll(); calmT = 60; for (int s = 0; s < WIN * WIN; s++) if (drawn[s]) stale.push_back(s); all.clear(); live.clear(); front.clear(); next.clear(); dust.clear(); memset(slot, 0, sizeof slot); moving = roar = rumble = 0; }

    void step(float dt, vec2 c, vec2 wind = {}) {
        big.step(dt, c, wind); follow(c); dust.clear(); since += dt; sinceBig += dt; biggest = std::max(biggest, released - event); crackT = std::min(crackT + dt, .05f); while (crackT >= 1 / 60.f) { crackT -= 1 / 60.f; for (int k = front.size() > 260 ? 3 : front.size() > 90 ? 2 : 1; k > 0; k--) spread(); } if (live.empty()) { moving = fastest = 0; roar = approach(roar, 0, 2, dt); rumble = approach(rumble, 0, 2, dt); return; }
        float top = 1; for (Block* b : live) for (int k = 0; k < B * B; k++) if (b->h[k] > EPS) top = std::max(top, std::max(std::fabs(b->mx[k]), std::fabs(b->mz[k])) / b->h[k]); fastest = top; int n = clampv((int)std::ceil(dt * (top + 1.5f) / (.25f * C)), 1, 8); for (int s = 0; s < n; s++) advance(std::min(dt / n, .25f * C / (top + 1.5f))); // a cell can never lose more than it holds
        moving = 0; float near = 0; for (size_t q = 0; q < live.size();) { Block* b = live[q]; float m = 0; for (int k = 0; k < B * B; k++) m += b->h[k]; m *= C * C; moving += m; vec2 o((b->bi + .5f) * BS, (b->bj + .5f) * BS); near += m / (1 + sq(length(o - centre) / 22)); b->dirty = true; if (m > .002f) { b->calm = 0; if (live.size() < 90 || r.f() * live.size() < 90) puff(*b, dt); } else b->calm += dt; if (b->calm > .6f && m <= 0) { b->live = false; live[q] = live.back(); live.pop_back(); } else q++; }
        roar = approach(roar, saturate(near / 30) * saturate(top / 6), 5, dt); rumble = approach(rumble, saturate(near / 500 - .06f) * saturate(top / 9), 4, dt); }

    // Blocks whose picture has to change, for the renderer. The texture wraps around, so each block always lands in the same place.
    void patches(std::unordered_map<int, PowderPatch>& out) { auto send = [&](Block& b) { PowderPatch& p = out[slotOf(b.bi, b.bj)]; for (int k = 0; k < B * B; k++) { p.v[k * 2] = b.rest[k] + b.h[k] - b.rest0[k]; p.v[k * 2 + 1] = b.stir[k]; } // and what moves, for the air above it
        const int M = PowderPatch::RUN, S = B / M; for (int j = 0; j < M; j++) for (int i = 0; i < M; i++) { float h = 0, x = 0, z = 0, lo = 1e9f, hi = 0; for (int q = 0; q < S * S; q++) { int k = (j * S + q / S) * B + i * S + q % S; h += b.h[k]; x += b.mx[k]; z += b.mz[k]; lo = std::min(lo, b.h[k]); hi = std::max(hi, b.h[k]); } float* o = p.run + (j * M + i) * 4; const float a = 1.f / (S * S); o[0] = h * a; o[1] = x * a; o[2] = z * a; o[3] = hi > .02f ? 1 - lo / hi : 0; } b.dirty = false; drawn[slotOf(b.bi, b.bj)] = true; }; for (Block* b : live) if (b->dirty && slot[slotOf(b->bi, b->bj)] == b) send(*b); for (int s : stale) { Block* b = slot[s]; if (b && b->changed) send(*b); else if (drawn[s]) { out[s] = PowderPatch(); memset(out[s].v, 0, sizeof out[s].v); drawn[s] = false; } } stale.clear(); }
    double volume() const { double s = 0; for (auto& kv : all) for (int k = 0; k < B * B; k++) s += kv.second->rest[k] + kv.second->h[k]; return s * C * C; }

  private:
    std::vector<int> stale;
    void follow(vec2 c) {
        centre = c; int a = (int)std::floor(c.x / BS), b = (int)std::floor(c.y / BS); if (a == ci && b == cj) return; ci = a; cj = b; if (all.empty()) return;
        for (int j = cj - WIN / 2 + 1; j < cj + WIN / 2; j++) for (int i = ci - WIN / 2 + 1; i < ci + WIN / 2; i++) { int s = slotOf(i, j); if (slot[s] && slot[s]->bi == i && slot[s]->bj == j) continue; auto it = all.find(key(i, j)); Block* q = it == all.end() ? nullptr : it->second.get(); if (q || slot[s]) { slot[s] = q; stale.push_back(s); } }
        if (all.size() > 5000) for (auto it = all.begin(); it != all.end();) { auto& q = *it->second; bool far = std::abs(q.bi - ci) >= WIN / 2 || std::abs(q.bj - cj) >= WIN / 2; if (far && !q.live && (!q.changed || all.size() > 9000)) it = all.erase(it); else ++it; } }
    void spread() { // one ring of the crack
        next.clear(); ring++; for (auto& f : front) { Block* b = make(f.i >> 4, f.j >> 4); int k = at(f.i, f.j); if (!ready(*b, k) || moving + released_ > CAP || released - event > limit) continue; float d = b->rest[k] * .90f; b->rest[k] -= d; b->h[k] += d; { vec3 g = w->normal((f.i + .5f) * C, (f.j + .5f) * C, 1.2f); b->mx[k] += d * g.x * 1.6f; b->mz[k] += d * g.z * 1.6f; } /* the slab drops onto its bed and lurches off */ released += d * C * C; released_ += d * C * C; b->stir[k] = std::max(b->stir[k], .5f); wake(b);
            for (int q = 0; q < 8; q++) { static const int D[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}}; int i = f.i + D[q][0], j = f.j + D[q][1]; float e = f.e * lerpf((q < 4 ? .955f : .938f) * r.range(.96f, 1.03f), (q < 4 ? .9985f : .998f) * r.range(.990f, 1.010f), std::min(1.f, 1.35f * b->slab[k])); e = std::min(e, 1.f); if (e < .3f) continue; Block* t = make(i >> 4, j >> 4); int m = at(i, j); if (t->mark[m] != ring && ready(*t, m) && t->tan[m] + .30f * e > strength(*t, m)) { t->mark[m] = ring; next.push_back({i, j, e}); } } }
        released_ = 0; front.swap(next); }
    float released_ = 0; int ring = 0;

    // One finite-volume step of every moving block: gather a border of one cell, find what crosses each face, then drive, drag, pick up and settle
    void advance(float dt) {
        for (size_t q = 0, n = live.size(); q < n; q++) { Block* b = live[q]; bool e[4] = {}; for (int k = 0; k < B; k++) { e[0] |= b->h[k * B] > EPS; e[1] |= b->h[k * B + B - 1] > EPS; e[2] |= b->h[k] > EPS; e[3] |= b->h[(B - 1) * B + k] > EPS; } if (e[0]) wake(make(b->bi - 1, b->bj)); if (e[1]) wake(make(b->bi + 1, b->bj)); if (e[2]) wake(make(b->bi, b->bj - 1)); if (e[3]) wake(make(b->bi, b->bj + 1)); }
        const int P = B + 2; const float room = saturate(1 - moving / CAP);
        shareOut((int)live.size(), 12, [&](int job) { Block* b = live[job]; bool any = false; for (int k = 0; k < B * B && !any; k++) any = b->h[k] > 0; const Block *W = find(b->bi - 1, b->bj), *O = find(b->bi + 1, b->bj), *N = find(b->bi, b->bj - 1), *S = find(b->bi, b->bj + 1); for (int k = 0; k < B && !any; k++) any = (W && W->h[k * B + B - 1] > 0) || (O && O->h[k * B] > 0) || (N && N->h[(B - 1) * B + k] > 0) || (S && S->h[k] > 0);
            memcpy(b->nr, b->rest, sizeof b->nr); if (!any) { memset(b->nh, 0, sizeof b->nh); memset(b->nx, 0, sizeof b->nx); memset(b->nz, 0, sizeof b->nz); return; }
            float H[P * P], U[P * P], V[P * P], E[P * P]; auto load = [&](int o, const Block* s, int k, float edge) { H[o] = s ? s->h[k] : 0; bool m = H[o] > 1e-5f; U[o] = m ? s->mx[k] / H[o] : 0; V[o] = m ? s->mz[k] / H[o] : 0; E[o] = s ? s->bed[k] + s->rest[k] + s->h[k] : edge; };
            for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) load((j + 1) * P + i + 1, b, j * B + i, 0);
            for (int k = 0; k < B; k++) { load((k + 1) * P, W, k * B + B - 1, E[(k + 1) * P + 1]); load((k + 1) * P + B + 1, O, k * B, E[(k + 1) * P + B]); load(k + 1, N, (B - 1) * B + k, E[P + k + 1]); load((B + 1) * P + k + 1, S, k, E[B * P + k + 1]); }
            for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) { int o = (j + 1) * P + i + 1, k = j * B + i; float m = 0, x = 0, z = 0; auto face = [&](int L, int R, const float* Q, float sg) { float hl = H[L], hr = H[R]; if (hl < 1e-6f && hr < 1e-6f) return; float u = hl > EPS && hr > EPS ? .5f * (Q[L] + Q[R]) : hl > hr ? Q[L] : Q[R]; int s = u > 0 ? L : R; if (H[s] <= EPS) return; float f = u * H[s] * sg; m += f; x += f * U[s]; z += f * V[s]; };
                face(o - 1, o, U, 1); face(o, o + 1, U, -1); face(o - P, o, V, 1); face(o, o + P, V, -1); const float c = dt / C; float h = std::max(0.f, b->h[k] + m * c), px = b->mx[k] + x * c, pz = b->mz[k] + z * c; if (h < 1e-5f) { b->nr[k] += h; b->nh[k] = b->nx[k] = b->nz[k] = 0; continue; }
                float gx = clampv((E[o + 1] - E[o - 1]) / (2 * C), -2.f, 2.f), gz = clampv((E[o + P] - E[o - P]) / (2 * C), -2.f, 2.f), g = G / (1 + gx * gx + gz * gz); vec2 u(px / h, pz / h); const float v0 = length(u); u += vec2(-gx, -gz) * (g * dt); const float deep = saturate((h - .12f) * 4), mu = v0 < .2f ? MU0 : lerpf(MU, MU1, deep * saturate((v0 - 1) / 5)), xi = lerpf(XI, XI1, deep); float v = length(u), rub = ((mu + STICK / std::max(h, .01f)) * g + v * v * G / (xi * std::max(h, .04f))) * dt; u = v > rub ? u * (1 - rub / v) : vec2(); v = std::min(v - std::min(v, rub), FAST);
                float slope = std::sqrt(gx * gx + gz * gz), mxn = h * u.x, mzn = h * u.y; if (v > 1.2f && slope > .42f && b->nr[k] > .02f) { float d = std::min(b->nr[k] - .02f, .012f * v * saturate(h * 6 - .3f) * room * dt); if (d > 0) { b->nr[k] -= d; h += d; } } // what it picks up starts from rest, so momentum is unchanged
                { const bool held = slope < MU + STICK / std::max(h, .01f) + .04f; float d = h * std::min(1.f, dt * (.085f /* left behind along the way */ + (held ? 3.5f * sq(saturate(1 - v / 2.5f)) : 0))); if (h - d < EPS) d = h; b->nr[k] += d; float s = h > 0 ? 1 - d / h : 0; h -= d; mxn *= s; mzn *= s; } b->stir[k] = std::max(b->stir[k], saturate(h * 6 + v * .12f)); b->nh[k] = h; b->nx[k] = mxn; b->nz[k] = mzn; } });
        for (Block* b : live) { memcpy(b->rest, b->nr, sizeof b->rest); memcpy(b->h, b->nh, sizeof b->h); memcpy(b->mx, b->nx, sizeof b->mx); memcpy(b->mz, b->nz, sizeof b->mz); } }

    void puff(const Block& b, float dt) { // fast snow throws part of itself into the air
        for (int q = 0; q < 3; q++) { int k = r.next() % (B * B); float h = b.h[k]; if (h < .04f) continue; vec2 u(b.mx[k] / h, b.mz[k] / h); float v = length(u); if (v < 1.4f || r.f() > (v - 1.1f) * saturate(h * 6) * 9 * dt) continue; float x = (b.bi * B + (k & (B - 1)) + r.f()) * C, z = (b.bj * B + k / B + r.f()) * C; int o = k + (k % B < B - 1 ? 1 : -1), s = k + (k < B * (B - 1) ? B : -B); auto E = [&](int c) { return b.bed[c] + b.rest[c] + b.h[c]; }; float gx = (E(o) - E(k)) / (C * (o - k)), gz = (E(s) - E(k)) / (C * ((s - k) / B)); dust.push_back({vec3(x, E(k), z), vec3(u.x, clampv(u.x * gx + u.y * gz, -v * 1.2f, v), u.y), h}); } }
};

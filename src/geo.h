// geo.h - map projections, HTTP range reads and a GeoTIFF / cloud-optimised GeoTIFF reader.
// Nothing here trusts its input: every offset, count and size read from a file is checked.
#pragma once
#include "core.h"
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;

// ---- projections (double precision; WGS84/GRS80 are the same to well under a metre) --------
struct Proj {
    enum Kind { Geographic, WebMercator, TransverseMercator, LambertConic } kind = Geographic;
    double lon0 = 0, lat0 = 0, k0 = 1, fe = 0, fn = 0, n = 0, F = 0, r0 = 0;
    static constexpr double A = 6378137.0, f = 1 / 298.257222101, E2 = f * (2 - f), D = M_PI / 180;
    static Proj geographic() { return Proj(); }
    static Proj tm(double lon0, double lat0 = 0, double k0 = 1, double fe = 0, double fn = 0) { Proj p; p.kind = TransverseMercator; p.lon0 = lon0; p.lat0 = lat0; p.k0 = k0; p.fe = fe; p.fn = fn; return p; }
    static double tfn(double phi) { double e = std::sqrt(E2), s = std::sin(phi); return std::tan(M_PI / 4 - phi / 2) / std::pow((1 - e * s) / (1 + e * s), e / 2); }
    static Proj lcc(double lat1, double lat2, double lat0, double lon0, double fe = 0, double fn = 0) {
        Proj p; p.kind = LambertConic; p.lon0 = lon0; p.lat0 = lat0; p.fe = fe; p.fn = fn; auto m = [](double ph) { double s = std::sin(ph); return std::cos(ph) / std::sqrt(1 - E2 * s * s); };
        double p1 = lat1 * D, p2 = lat2 * D; p.n = std::fabs(p1 - p2) < 1e-10 ? std::sin(p1) : (std::log(m(p1)) - std::log(m(p2))) / (std::log(tfn(p1)) - std::log(tfn(p2))); p.F = m(p1) / (p.n * std::pow(tfn(p1), p.n)); p.r0 = A * p.F * std::pow(tfn(lat0 * D), p.n); return p; }
    static Proj fromEPSG(int c) {
        Proj p; if (c == 4326 || c == 4269 || c == 4617 || c == 4258) return p; if (c == 3857 || c == 900913) { p.kind = WebMercator; return p; }
        if (c == 3979 || c == 3978) return lcc(49, 77, 49, -95);
        if (c > 32600 && c <= 32660) return tm((c - 32600) * 6 - 183, 0, .9996, 500000, 0); if (c > 32700 && c <= 32760) return tm((c - 32700) * 6 - 183, 0, .9996, 500000, 1e7);
        if (c > 26900 && c <= 26923) return tm((c - 26900) * 6 - 183, 0, .9996, 500000, 0); if (c > 25800 && c <= 25860) return tm((c - 25800) * 6 - 183, 0, .9996, 500000, 0); if (c >= 2950 && c <= 2962) return tm((c - 2948 + 7 - 1) * 6 - 183, 0, .9996, 500000, 0);
        if (c == 2154) return lcc(49, 44, 46.5, 3, 700000, 6600000); if (c == 31287) return lcc(49, 46, 47.5, 13.3333333333, 400000, 400000);
        fail("unsupported coordinate system EPSG:%d (reproject the raster to EPSG:4326, 3857, 3979 or a UTM zone)", c); }
    static double merid(double ph) { const double e4 = E2 * E2, e6 = e4 * E2; return A * ((1 - E2 / 4 - 3 * e4 / 64 - 5 * e6 / 256) * ph - (3 * E2 / 8 + 3 * e4 / 32 + 45 * e6 / 1024) * std::sin(2 * ph) + (15 * e4 / 256 + 45 * e6 / 1024) * std::sin(4 * ph) - (35 * e6 / 3072) * std::sin(6 * ph)); }
    void fwd(double lon, double lat, double& x, double& y) const {
        if (kind == Geographic) { x = lon; y = lat; return; } if (kind == WebMercator) { x = A * lon * D; y = A * std::asinh(std::tan(lat * D)); return; }
        if (kind == LambertConic) { double r = A * F * std::pow(tfn(lat * D), n), th = n * (lon - lon0) * D; x = fe + r * std::sin(th); y = fn + r0 - r * std::cos(th); return; }
        double ph = lat * D, s = std::sin(ph), c = std::cos(ph), t = std::tan(ph), ep = E2 / (1 - E2), N = A / std::sqrt(1 - E2 * s * s), T = t * t, C = ep * c * c, a = c * (lon - lon0) * D, M = merid(ph), M0 = merid(lat0 * D);
        x = fe + k0 * N * (a + (1 - T + C) * a * a * a / 6 + (5 - 18 * T + T * T + 72 * C - 58 * ep) * std::pow(a, 5) / 120);
        y = fn + k0 * (M - M0 + N * t * (a * a / 2 + (5 - T + 9 * C + 4 * C * C) * std::pow(a, 4) / 24 + (61 - 58 * T + T * T + 600 * C - 330 * ep) * std::pow(a, 6) / 720)); }
    void inv(double x, double y, double& lon, double& lat) const {
        if (kind == Geographic) { lon = x; lat = y; return; } if (kind == WebMercator) { lon = x / A / D; lat = std::atan(std::sinh(y / A)) / D; return; }
        if (kind == LambertConic) { double dx = x - fe, dy = r0 - (y - fn), r = std::copysign(std::sqrt(dx * dx + dy * dy), n), th = std::atan2(n < 0 ? -dx : dx, n < 0 ? -dy : dy), t = std::pow(r / (A * F), 1 / n), e = std::sqrt(E2), ph = M_PI / 2 - 2 * std::atan(t);
            for (int i = 0; i < 6; i++) { double s = std::sin(ph); ph = M_PI / 2 - 2 * std::atan(t * std::pow((1 - e * s) / (1 + e * s), e / 2)); } lat = ph / D; lon = th / n / D + lon0; return; }
        double M = merid(lat0 * D) + (y - fn) / k0, mu = M / (A * (1 - E2 / 4 - 3 * E2 * E2 / 64 - 5 * E2 * E2 * E2 / 256)), e1 = (1 - std::sqrt(1 - E2)) / (1 + std::sqrt(1 - E2));
        double p1 = mu + (3 * e1 / 2 - 27 * e1 * e1 * e1 / 32) * std::sin(2 * mu) + (21 * e1 * e1 / 16 - 55 * std::pow(e1, 4) / 32) * std::sin(4 * mu) + (151 * e1 * e1 * e1 / 96) * std::sin(6 * mu);
        double s = std::sin(p1), c = std::cos(p1), t = std::tan(p1), ep = E2 / (1 - E2), C1 = ep * c * c, T1 = t * t, N1 = A / std::sqrt(1 - E2 * s * s), R1 = A * (1 - E2) / std::pow(1 - E2 * s * s, 1.5), d = (x - fe) / (N1 * k0);
        lat = (p1 - (N1 * t / R1) * (d * d / 2 - (5 + 3 * T1 + 10 * C1 - 4 * C1 * C1 - 9 * ep) * std::pow(d, 4) / 24 + (61 + 90 * T1 + 298 * C1 + 45 * T1 * T1 - 252 * ep - 3 * C1 * C1) * std::pow(d, 6) / 720)) / D;
        lon = lon0 + ((d - (1 + 2 * T1 + C1) * d * d * d / 6 + (5 - 2 * C1 + 28 * T1 - 3 * C1 * C1 + 8 * ep + 24 * T1 * T1) * std::pow(d, 5) / 120) / c) / D; }
};
// World space: x = east, z = south, metres from the resort centre; y = metres above sea level.
struct LocalFrame { double lat0 = 0, lon0 = 0; Proj p; LocalFrame() {} LocalFrame(double la, double lo) : lat0(la), lon0(lo), p(Proj::tm(lo, la)) {}
    vec2 toLocal(double lat, double lon) const { double x, y; p.fwd(lon, lat, x, y); return {(float)x, (float)-y}; }
    void toGeo(double x, double z, double& lat, double& lon) const { p.inv(x, -z, lon, lat); } };

// ---- HTTP through /usr/bin/curl, spawned directly (no shell) ------------------------------
// The User-Agent is deliberately generic: it names the kind of client and nothing about the user.
static const char* kUserAgent = "ski-terrain-importer/1.0";
static int runCurl(std::vector<std::string> args) {
    args.insert(args.begin(), {"/usr/bin/curl", "-sS", "-L", "-f", "--proto", "=https", "--proto-redir", "=https", "--retry", "3", "--connect-timeout", "10", "-A", kUserAgent});
    std::vector<char*> a; for (auto& s : args) a.push_back(&s[0]); a.push_back(nullptr); pid_t pid; if (posix_spawn(&pid, "/usr/bin/curl", nullptr, nullptr, a.data(), environ)) return -1; int st = 0; waitpid(pid, &st, 0); return WIFEXITED(st) ? WEXITSTATUS(st) : -1; }
static std::string tempPath() { static std::atomic<int> k(0); const char* t = getenv("TMPDIR"); return strf("%s/skiimport_%d_%d", t ? t : "/tmp", (int)getpid(), k++); }
// Every response is kept on disk, keyed by URL + range + body, so repeating an import costs no network traffic.
static std::string cacheDir() { static std::string d = [] { std::string p = homeDir() + "/Library/Caches/ski-terrain-importer"; makeDirs(p); return p; }(); return d; }
static std::vector<u8> httpFetch(const std::string& url, u64 a, u64 b, int maxTime, const std::string& postBody);
static std::vector<u8> httpGet(const std::string& url, u64 a = 0, u64 b = 0, int maxTime = 60, const std::string& postBody = "") {
    std::string k = url + strf("|%llu-%llu|", a, b) + postBody; u64 h = 1469598103934665603ull; for (unsigned char c : k) h = (h ^ c) * 1099511628211ull; std::string p = cacheDir() + strf("/%016llx-%zx", h, k.size());
    if (fileExists(p)) return readFile(p); auto d = httpFetch(url, a, b, maxTime, postBody); writeFile(p, d.data(), d.size()); return d; }
static std::vector<u8> httpFetch(const std::string& url, u64 a, u64 b, int maxTime, const std::string& postBody) {
    std::string t = tempPath(), q; std::vector<std::string> g = {"--max-time", strf("%d", maxTime), "-o", t}; if (b > a) { g.push_back("-r"); g.push_back(strf("%llu-%llu", a, b - 1)); g[1] = strf("%d", maxTime * 20); for (const char* k : {"--speed-limit", "1500", "--speed-time", "40"}) g.push_back(k); /* pieces of a large file: given up when nothing more comes, not because the line is slow */ }
    if (!postBody.empty()) { q = t + ".q"; writeFile(q, postBody.data(), postBody.size()); g.push_back("--data-urlencode"); g.push_back("data@" + q); }
    g.push_back(url); int rc = runCurl(g); std::vector<u8> d; if (rc == 0 && fileExists(t)) d = readFile(t); unlink(t.c_str()); if (!q.empty()) unlink(q.c_str()); if (rc) fail("download failed (curl %d): %s", rc, url.c_str()); return d; }
static bool httpExists(const std::string& url) { return runCurl({"-I", "--max-time", "15", "-o", "/dev/null", url}) == 0; }

// ---- random access to a local or remote file ----------------------------------------------
struct ByteSource {
    std::string path; bool remote; FILE* f = nullptr; std::mutex mu; std::map<u64, std::vector<u8>> blocks; static constexpr u64 B = 1 << 18; std::atomic<u64> fetched{0};
    explicit ByteSource(const std::string& p) : path(p), remote(p.rfind("https://", 0) == 0) { if (!remote) { f = fopen(p.c_str(), "rb"); if (!f) fail("cannot open %s", p.c_str()); } }
    ~ByteSource() { if (f) fclose(f); } ByteSource(const ByteSource&) = delete;
    std::vector<u8> raw(u64 a, u64 n) { if (n > (1ull << 30)) fail("unreasonable read of %llu bytes", n); if (remote) { fetched += n; return httpGet(path, a, a + n); } std::lock_guard<std::mutex> l(mu); std::vector<u8> d(n); fseeko(f, a, SEEK_SET); d.resize(fread(d.data(), 1, n, f)); return d; }
    std::vector<u8> read(u64 a, u64 n) { // small metadata reads go through a block cache
        if (n > (1ull << 28)) fail("unreasonable read of %llu bytes", n); std::vector<u8> o; o.reserve(n); u64 e = a + n;
        while (a < e) { u64 k = a / B, off = a % B; { std::unique_lock<std::mutex> l(mu); if (!blocks.count(k)) { l.unlock(); auto d = raw(k * B, B); l.lock(); blocks[k] = std::move(d); } auto& d = blocks[k]; if (off >= d.size()) fail("read past end of %s", path.c_str()); u64 m = std::min<u64>(e - a, d.size() - off); o.insert(o.end(), d.begin() + off, d.begin() + off + m); a += m; } } return o; }
};

struct Raster { int w = 0, h = 0; double x0 = 0, y0 = 0, dx = 1, dy = -1; Proj proj; std::vector<float> v; static constexpr float ND = -1e30f; // pixel-centre convention
    bool valid() const { return w > 0 && h > 0; }
    float at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? ND : v[(size_t)y * w + x]; }
    float nearest(double lon, double lat) const { double X, Y; proj.fwd(lon, lat, X, Y); return at((int)std::lround((X - x0) / dx), (int)std::lround((Y - y0) / dy)); }
    float cubic(double lon, double lat) const { double X, Y; proj.fwd(lon, lat, X, Y); double u = (X - x0) / dx, t = (Y - y0) / dy; int ix = (int)std::floor(u), iy = (int)std::floor(t); float a = (float)(u - ix), b = (float)(t - iy), s = 0, ws = 0;
        auto k = [](float f, float* w) { w[0] = -.5f * f + f * f - .5f * f * f * f; w[1] = 1 - 2.5f * f * f + 1.5f * f * f * f; w[2] = .5f * f + 2 * f * f - 1.5f * f * f * f; w[3] = -.5f * f * f + .5f * f * f * f; }; float wx[4], wy[4]; k(a, wx); k(b, wy);
        for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { float q = at(ix + i - 1, iy + j - 1); if (q > ND) { s += q * wx[i] * wy[j]; ws += wx[i] * wy[j]; } } return ws > .3f ? s / ws : ND; } };

struct GeoTiff {
    struct Level { u32 w = 0, h = 0, tw = 0, th = 0, bps = 8, comp = 1, pred = 1, fmt = 1, spp = 1; bool tiled = false; u64 offPos = 0, cntPos = 0, nOff = 0; int offT = 4, cntT = 4; u64 offInl = 0, cntInl = 0; };
    ByteSource src; bool big = false; std::vector<Level> levels; double ox = 0, oy = 0, sx = 1, sy = 1; int epsg = 0; bool hasND = false; double nodata = 0; bool pixelIsPoint = false;
    static int tsize(int t) { switch (t) { case 1: case 2: case 6: case 7: return 1; case 3: case 8: return 2; case 4: case 9: case 11: case 13: return 4; default: return 8; } }
    static u64 rd(const u8* p, int t) { switch (tsize(t)) { case 1: return *p; case 2: { u16 v; memcpy(&v, p, 2); return v; } case 4: { u32 v; memcpy(&v, p, 4); return v; } default: { u64 v; memcpy(&v, p, 8); return v; } } }
    explicit GeoTiff(const std::string& path) : src(path) {
        auto h = src.read(0, 16); if (h[0] != 'I' || h[1] != 'I') fail("%s: not a little-endian TIFF", path.c_str()); u16 mg; memcpy(&mg, &h[2], 2); if (mg != 42 && mg != 43) fail("%s: not a TIFF", path.c_str()); big = mg == 43; u64 off = big ? rd(&h[8], 16) : rd(&h[4], 4);
        for (int k = 0; off && k < 16; k++) { u64 n = big ? rd(src.read(off, 8).data(), 16) : rd(src.read(off, 2).data(), 3); if (n > 400) fail("%s: bad TIFF directory", path.c_str()); int es = big ? 20 : 12; u64 base = off + (big ? 8 : 2); auto d = src.read(base, n * es + (big ? 8 : 4)); Level L; bool mask = false;
            for (u64 i = 0; i < n; i++) { const u8* e = &d[i * es]; int tag = (int)rd(e, 3), ty = (int)rd(e + 2, 3); u64 cnt = big ? rd(e + 4, 16) : rd(e + 4, 4); const u8* vp = e + (big ? 12 : 8); bool inl = cnt <= 8 && cnt * tsize(ty) <= (big ? 8u : 4u); u64 pos = inl ? base + i * es + (big ? 12 : 8) : rd(vp, big ? 16 : 4); u64 v = rd(vp, ty);
                auto dbl = [&](u64 m) { if (cnt < m || ty != 12) fail("bad geo tag"); auto b = src.read(pos, m * 8); std::vector<double> o(m); memcpy(o.data(), b.data(), m * 8); return o; };
                switch (tag) { case 254: mask = v & 4; break; case 256: L.w = (u32)v; break; case 257: L.h = (u32)v; break; case 258: L.bps = inl ? (u32)v : (u32)rd(src.read(pos, 2).data(), 3); break; case 259: L.comp = (u32)v; break; case 277: L.spp = (u32)v; break; case 278: if (!L.tiled) L.th = (u32)v; break; case 317: L.pred = (u32)v; break;
                    case 322: L.tw = (u32)v; L.tiled = true; break; case 323: L.th = (u32)v; L.tiled = true; break; case 339: L.fmt = inl ? (u32)v : (u32)rd(src.read(pos, 2).data(), 3); break;
                    case 273: case 324: L.offPos = pos; L.nOff = cnt; L.offT = ty; break; case 279: case 325: L.cntPos = pos; L.cntT = ty; break;
                    case 33550: if (!k) { auto o = dbl(2); sx = o[0]; sy = o[1]; } break; case 33922: if (!k) { auto o = dbl(6); ox = o[3] - o[0] * sx; oy = o[4] + o[1] * sy; } break;
                    case 34735: if (!k && cnt >= 4 && cnt < 4096) { auto b = src.read(pos, cnt * 2); std::vector<u16> g(cnt); memcpy(g.data(), b.data(), cnt * 2); int geog = 0, pr = 0; for (u64 q = 4; q + 3 < cnt; q += 4) { if (g[q + 1]) continue; if (g[q] == 2048) geog = g[q + 3]; if (g[q] == 3072) pr = g[q + 3]; if (g[q] == 1025) pixelIsPoint = g[q + 3] == 2; } epsg = pr ? pr : geog; } break;
                    case 42113: if (!k && cnt < 64) { auto b = src.read(pos, cnt); nodata = atof(std::string(b.begin(), b.end()).c_str()); hasND = true; } break; } }
            if (!L.tiled) { L.tw = L.w; if (!L.th || L.th > L.h) L.th = L.h; } if (!L.w || !L.h || !L.tw || !L.th || L.tw > 1u << 20 || L.th > 1u << 20 || (u64)L.tw * L.th > 1u << 28 || L.spp != 1 || (L.bps != 8 && L.bps != 16 && L.bps != 32 && L.bps != 64)) { if (!k) fail("%s: unsupported raster layout", path.c_str()); } else if (!mask) levels.push_back(L);
            off = big ? rd(&d[n * es], 16) : rd(&d[n * es], 4); }
        if (levels.empty()) fail("%s: no usable image", path.c_str()); if (!epsg) fail("%s: no coordinate system recorded", path.c_str()); }
    static std::vector<u8> lzw(const u8* p, size_t n, size_t want) {
        std::vector<u8> o; o.reserve(want); struct E { int prev; u8 c, first; u16 len; }; std::vector<E> t(4097); for (int i = 0; i < 256; i++) t[i] = {-1, (u8)i, (u8)i, 1}; int next = 258, w = 9, old = -1; u32 acc = 0; int nb = 0; size_t i = 0;
        auto emit = [&](int c) { size_t l = t[c].len, at = o.size(); if (at + l > want + 65536) fail("lzw: too big"); o.resize(at + l); while (c >= 0 && l) { o[at + --l] = t[c].c; c = t[c].prev; } };
        while (o.size() < want) { while (nb < w) { if (i >= n) return o; acc = acc << 8 | p[i++]; nb += 8; } int c = (acc >> (nb - w)) & ((1 << w) - 1); nb -= w; if (c == 257) break; if (c == 256) { next = 258; w = 9; old = -1; continue; }
            if (old < 0) { if (c > 255) fail("lzw: bad stream"); emit(c); old = c; continue; } if (next > 4095) fail("lzw: table overflow");
            if (c < next) { t[next] = {old, t[c].first, t[old].first, (u16)(t[old].len + 1)}; next++; emit(c); } else if (c == next) { t[next] = {old, t[old].first, t[old].first, (u16)(t[old].len + 1)}; next++; emit(c); } else fail("lzw: bad code");
            old = c; if (next >= (1 << w) - 1 && w < 12) w++; } return o; }
    void decode(const Level& L, std::vector<u8> d, u32 rows, float* out) const {
        size_t rb = (size_t)L.tw * L.bps / 8, want = rb * rows; if (L.comp == 5) d = lzw(d.data(), d.size(), want); else if (L.comp == 8 || L.comp == 32946) d = zlibDecompress(d.data(), d.size(), want, rb * L.th + 65536); else if (L.comp != 1) fail("unsupported TIFF compression %u", L.comp); if (d.size() < want) d.resize(want, 0);
        int bs = L.bps / 8; std::vector<u8> tmp(rb);
        for (u32 y = 0; y < rows; y++) { u8* r = &d[y * rb]; if (L.pred == 2) { if (bs == 1) for (u32 x = 1; x < L.tw; x++) r[x] += r[x - 1]; else if (bs == 2) { u16* q = (u16*)r; for (u32 x = 1; x < L.tw; x++) q[x] += q[x - 1]; } else if (bs == 4) { u32* q = (u32*)r; for (u32 x = 1; x < L.tw; x++) q[x] += q[x - 1]; } }
            else if (L.pred == 3) { for (size_t x = 1; x < rb; x++) r[x] += r[x - 1]; memcpy(tmp.data(), r, rb); for (u32 x = 0; x < L.tw; x++) for (int b = 0; b < bs; b++) r[x * bs + b] = tmp[(size_t)(bs - 1 - b) * L.tw + x]; }
            for (u32 x = 0; x < L.tw; x++) { const u8* q = r + x * bs; double v; if (L.fmt == 3) { if (bs == 4) { float f; memcpy(&f, q, 4); v = f; } else memcpy(&v, q, 8); } else if (L.fmt == 2) v = bs == 1 ? (int8_t)*q : bs == 2 ? *(const i16*)q : *(const int32_t*)q; else v = bs == 1 ? *q : bs == 2 ? *(const u16*)q : *(const u32*)q;
                out[(size_t)y * L.tw + x] = (hasND && v == nodata) || !std::isfinite(v) ? Raster::ND : (float)v; } } }
    // Read everything needed to cover a lat/lon box at roughly `res` metres per pixel.
    Raster window(double s, double w, double n, double e, double res, int threads = 10) {
        Proj P = Proj::fromEPSG(epsg); double X0 = 1e300, X1 = -1e300, Y0 = 1e300, Y1 = -1e300; for (int i = 0; i <= 16; i++) for (int j = 0; j <= 16; j++) { double x, y; P.fwd(w + (e - w) * i / 16, s + (n - s) * j / 16, x, y); X0 = std::min(X0, x); X1 = std::max(X1, x); Y0 = std::min(Y0, y); Y1 = std::max(Y1, y); }
        double unit = P.kind == Proj::Geographic ? 111320 : P.kind == Proj::WebMercator ? std::cos((s + n) / 2 * M_PI / 180) : 1; int li = 0; for (size_t k = 0; k < levels.size(); k++) if (sy * levels[0].h / levels[k].h * unit <= res * 1.2) li = (int)k; const Level& L = levels[li];
        double px = sx * levels[0].w / L.w, py = sy * levels[0].h / L.h, half = pixelIsPoint ? 0 : .5; long cx0 = std::max(0L, (long)std::floor((X0 - ox) / px) - 3), cx1 = std::min((long)L.w, (long)std::ceil((X1 - ox) / px) + 3), cy0 = std::max(0L, (long)std::floor((oy - Y1) / py) - 3), cy1 = std::min((long)L.h, (long)std::ceil((oy - Y0) / py) + 3);
        Raster R; R.proj = P; if (cx1 <= cx0 || cy1 <= cy0) return R; if ((u64)(cx1 - cx0) * (cy1 - cy0) > 600000000ull) fail("window too large"); R.w = (int)(cx1 - cx0); R.h = (int)(cy1 - cy0); R.dx = px; R.dy = -py; R.x0 = ox + (cx0 + half) * px; R.y0 = oy - (cy0 + half) * py; R.v.assign((size_t)R.w * R.h, Raster::ND);
        u32 tx0 = (u32)(cx0 / L.tw), tx1 = (u32)((cx1 - 1) / L.tw), ty0 = (u32)(cy0 / L.th), ty1 = (u32)((cy1 - 1) / L.th), across = (L.w + L.tw - 1) / L.tw; struct Job { u32 tx, ty; u64 off, cnt; }; std::vector<Job> jobs;
        for (u32 ty = ty0; ty <= ty1; ty++) { u64 a = (u64)ty * across + tx0, m = tx1 - tx0 + 1; if (a + m > L.nOff) fail("tile index out of range"); auto o = src.read(L.offPos + a * tsize(L.offT), m * tsize(L.offT)), c = src.read(L.cntPos + a * tsize(L.cntT), m * tsize(L.cntT)); for (u64 i = 0; i < m; i++) jobs.push_back({(u32)(tx0 + i), ty, rd(&o[i * tsize(L.offT)], L.offT), rd(&c[i * tsize(L.cntT)], L.cntT)}); }
        // Neighbouring pieces are usually adjacent in the file; merge them so that striped files need few requests.
        struct Run { size_t a, b; u64 off, len; }; std::vector<size_t> ord; for (size_t i = 0; i < jobs.size(); i++) if (jobs[i].cnt) ord.push_back(i); std::sort(ord.begin(), ord.end(), [&](size_t a, size_t b) { return jobs[a].off < jobs[b].off; }); std::vector<Run> runs;
        for (size_t i = 0; i < ord.size(); i++) { auto& j = jobs[ord[i]]; if (j.cnt > (1u << 28)) fail("tile too large"); if (!runs.empty() && j.off >= runs.back().off && j.off - (runs.back().off + runs.back().len) < 4096 + 0ull && runs.back().len < 6u << 20) { runs.back().b = i + 1; runs.back().len = j.off + j.cnt - runs.back().off; } else runs.push_back({i, i + 1, j.off, j.cnt}); }
        parallelFor((int)runs.size(), [&](int k) { auto& r = runs[k]; auto d = src.raw(r.off, r.len); std::vector<float> t((size_t)L.tw * L.th);
            for (size_t i = r.a; i < r.b; i++) { auto& j = jobs[ord[i]]; u64 at = j.off - r.off; if (at + j.cnt > d.size()) fail("short read"); u32 rows = L.tiled ? L.th : std::min(L.th, L.h - j.ty * L.th); decode(L, std::vector<u8>(d.begin() + at, d.begin() + at + j.cnt), rows, t.data());
                for (u32 y = 0; y < rows; y++) { long Y = (long)j.ty * L.th + y - cy0; if (Y < 0 || Y >= R.h) continue; for (u32 x = 0; x < L.tw; x++) { long X = (long)j.tx * L.tw + x - cx0; if (X >= 0 && X < R.w) R.v[(size_t)Y * R.w + X] = t[(size_t)y * L.tw + x]; } } } }, threads);
        return R; }
};

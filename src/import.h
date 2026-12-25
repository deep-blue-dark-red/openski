// import.h - turns open geodata into a playable world file for any ski area on Earth.
//
//   terrain      HRDEM lidar + MRDEM-30 (Canada), USGS 3DEP 1/3" (USA), Copernicus GLO-30 (everywhere), or your own GeoTIFF
//   trees        Meta / WRI global canopy height, 1 m: individual trees are placed where the canopy really is
//   land cover   ESA WorldCover 10 m
//   resort       OpenStreetMap: pistes, lifts, pylons, buildings, roads, water, glaciers, peaks
#pragma once
#include "geo.h"

struct Blob { std::string name; std::vector<u8> d; };
static void saveWorld(const std::string& path, const std::vector<Blob>& bl) {
    std::vector<u8> o = {'O', 'S', 'K', '1'}; auto put = [&](const void* p, size_t n) { o.insert(o.end(), (const u8*)p, (const u8*)p + n); };
    u32 c = (u32)bl.size(); put(&c, 4); for (auto& b : bl) { u32 n = (u32)b.name.size(); u64 m = b.d.size(); put(&n, 4); put(b.name.data(), n); put(&m, 8); put(b.d.data(), m); } writeFile(path, o.data(), o.size()); }
static std::map<std::string, std::vector<u8>> loadWorldBlobs(const std::string& path) {
    auto f = readFile(path); size_t i = 8; if (f.size() < 8 || memcmp(f.data(), "OSK1", 4)) fail("%s is not an OpenSki world file", path.c_str()); u32 c; memcpy(&c, &f[4], 4); std::map<std::string, std::vector<u8>> r;
    for (u32 k = 0; k < c; k++) { u32 n; u64 m; if (i + 4 > f.size()) fail("world file truncated"); memcpy(&n, &f[i], 4); i += 4; if (n > 64 || i + n + 8 > f.size()) fail("world file corrupt"); std::string s((char*)&f[i], n); i += n; memcpy(&m, &f[i], 8); i += 8; if (m > f.size() - i) fail("world file truncated"); r[s].assign(f.begin() + i, f.begin() + i + m); i += m; } return r; }

struct GridSpec { int n; float cell; }; // square, centred on the origin; sample (i,j) sits at ((i-n/2)*cell, (j-n/2)*cell)
static const GridSpec kOuter{2048, 60}, kMid{2048, 20}, kNear{2048, 5}, kCover{2048, 20};

struct ImportOptions { std::string name, out; double lat = 0, lon = 0, radiusKm = 0; std::vector<std::string> dems; };

static std::string overpass(const std::string& q) {
    std::string err; for (const char* u : {"https://overpass-api.de/api/interpreter", "https://overpass.private.coffee/api/interpreter", "https://overpass.kumi.systems/api/interpreter"}) try { auto d = httpGet(u, 0, 0, 90, q); return std::string(d.begin(), d.end()); } catch (std::exception& e) { err = e.what(); } fail("OpenStreetMap query failed: %s", err.c_str()); }
static std::string cleanText(std::string s) { for (char& c : s) if (c == '|' || c == '\n' || (unsigned char)c < 32) c = ' '; if (s.size() > 80) s.resize(80); return s; }

static void importWorld(ImportOptions op) {
    double t0 = nowSec();
    if (op.radiusKm <= 0) { // look the ski area up by name
        std::string esc; for (char c : op.name) { if (strchr("\\\"[](){}.*+?^$|", c)) esc += '.'; else esc += c; }
        Json j; { std::string r = overpass("[out:json][timeout:60];nwr[\"landuse\"=\"winter_sports\"][\"name\"~\"" + esc + "\",i];out center bb 5;"); j = Json::parse(r.data(), r.data() + r.size()); }
        const Json* e = nullptr; for (auto& k : j["elements"].arr) if (k.has("bounds")) { e = &k; break; } if (!e) fail("no ski area named \"%s\" in OpenStreetMap; try --center LAT,LON --radius KM", op.name.c_str());
        auto& b = (*e)["bounds"]; op.lat = (b["minlat"].n() + b["maxlat"].n()) / 2; op.lon = (b["minlon"].n() + b["maxlon"].n()) / 2; op.radiusKm = std::max((b["maxlat"].n() - b["minlat"].n()) * 55.6, (b["maxlon"].n() - b["minlon"].n()) * 55.6 * std::cos(op.lat * M_PI / 180)) + .8; LOG("found %s at %.4f, %.4f (%.1f km)", (*e)["tags"]["name"].s().c_str(), op.lat, op.lon, op.radiusKm); }
    op.radiusKm = clampv(op.radiusKm, 1.0, 5.0); LocalFrame F(op.lat, op.lon); auto box = [&](double km, double o[4]) { double dl = km / 111.2, dn = km / (111.32 * std::cos(op.lat * M_PI / 180)); o[0] = op.lat - dl; o[1] = op.lon - dn; o[2] = op.lat + dl; o[3] = op.lon + dn; };
    std::vector<Blob> blobs; std::mutex mu; std::string credits; auto add = [&](const char* n, std::vector<u8> d) { std::lock_guard<std::mutex> l(mu); blobs.push_back({n, std::move(d)}); }; auto credit = [&](const std::string& s) { std::lock_guard<std::mutex> l(mu); if (credits.find(s) == std::string::npos) credits += s + "\n"; };
    bool canada = op.lat > 41.6 && op.lon > -141 && op.lon < -52.6 && !(op.lat < 48.9 && op.lon < -95.2), usa = op.lat > 24.5 && op.lat < 49.0 && op.lon > -125 && op.lon < -66.9 && !canada;
    std::vector<float> G[3]; const GridSpec gs[3] = {kOuter, kMid, kNear}; std::string osmErr; double rb[4]; box(op.radiusKm, rb);

    // --- terrain: later sources win where they have data ---
    auto terrain = [&](int gi) {
        auto g = gs[gi]; double ext = g.n * g.cell / 2000.0 * 1.02, b[4]; box(ext, b); double res = gi == 0 ? 60 : gi == 1 ? 25 : 5; std::vector<std::pair<std::string, std::string>> src; std::vector<Raster> R;
        auto deg = [&](const char* fmt, const char* cr, bool us) { for (int la = (int)std::floor(b[0]); la <= (int)std::floor(b[2]); la++) for (int lo = (int)std::floor(b[1]); lo <= (int)std::floor(b[3]); lo++) { if (us) { char nm[256]; snprintf(nm, sizeof nm, fmt, la + 1, -lo, la + 1, -lo); src.push_back({nm, cr}); } else { char nm[256], c[64]; snprintf(c, sizeof c, "Copernicus_DSM_COG_10_%c%02d_00_%c%03d_00_DEM", la < 0 ? 'S' : 'N', std::abs(la), lo < 0 ? 'W' : 'E', std::abs(lo)); snprintf(nm, sizeof nm, fmt, c, c); src.push_back({nm, cr}); } } };
        const char* cop = "Copernicus DEM GLO-30 (c) DLR e.V. 2010-2014 and Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA";
        if (canada) src.push_back({"https://canelevation-dem.s3.ca-central-1.amazonaws.com/mrdem-30/mrdem-30-dtm.tif", "MRDEM-30: Natural Resources Canada, Open Government Licence - Canada"}); else deg("https://copernicus-dem-30m.s3.amazonaws.com/%s/%s.tif", cop, false);
        if (usa && gi > 0) deg("https://prd-tnm.s3.amazonaws.com/StagedProducts/Elevation/13/TIFF/current/n%02dw%03d/USGS_13_n%02dw%03d.tif", "3DEP 1/3 arc-second DEM: U.S. Geological Survey (public domain)", true);
        if (canada && gi == 2) try { auto d = httpGet(strf("https://datacube.services.geo.ca/stac/api/search?collections=hrdem-mosaic-2m&bbox=%.4f,%.4f,%.4f,%.4f&limit=10", b[1], b[0], b[3], b[2]), 0, 0, 30); Json j = Json::parse((char*)d.data(), (char*)d.data() + d.size()); for (auto& f : j["features"].arr) { std::string u = f["assets"]["dtm"]["href"].s(); if (u.rfind("https://canelevation-dem.s3.ca-central-1.amazonaws.com/", 0) == 0) src.push_back({u, "HRDEM lidar mosaic: Natural Resources Canada, Open Government Licence - Canada"}); } } catch (std::exception& e) { LOG("lidar catalogue unavailable (%s); using the 30 m model", e.what()); }
        for (auto& u : op.dems) src.push_back({u, "Terrain supplied by the user: " + u.substr(u.find_last_of('/') + 1)});
        R.resize(src.size()); std::vector<char> ok(src.size(), 0); parallelFor((int)src.size(), [&](int i) { try { GeoTiff t(src[i].first); R[i] = t.window(b[0], b[1], b[2], b[3], res); size_t c = 0; for (float v : R[i].v) c += v > Raster::ND; ok[i] = c > 0; if (ok[i]) credit(src[i].second); LOG("  terrain %d: %s covers %.0f%%", gi, src[i].first.substr(src[i].first.find_last_of('/') + 1).c_str(), 100.0 * c / std::max<size_t>(1, R[i].v.size())); } catch (std::exception& e) { LOG("  terrain %d: skipped (%s)", gi, e.what()); } }, 8);
        std::vector<float>& o = G[gi]; o.assign((size_t)g.n * g.n, Raster::ND); parallelFor(g.n, [&](int j) { for (int i = 0; i < g.n; i++) { double la, lo; F.toGeo((i - g.n / 2) * (double)g.cell, (j - g.n / 2) * (double)g.cell, la, lo); for (int k = (int)src.size(); k-- > 0;) if (ok[k]) { float v = R[k].cubic(lo, la); if (v > -500 && v < 9000) { o[(size_t)j * g.n + i] = v; break; } } } });
        float last = 0; size_t miss = 0; for (float v : o) if (v > Raster::ND) { last = v; break; } for (float& v : o) { if (v <= Raster::ND) { v = last; miss++; } else last = v; } if (miss == o.size()) fail("no terrain data for this location"); if (miss) LOG("  terrain %d: %zu missing samples filled", gi, miss); };

    auto cover = [&] { double b[4]; box(kCover.n * kCover.cell / 2000.0 * 1.02, b); std::vector<u8> o((size_t)kCover.n * kCover.n, 0); std::vector<Raster> R; std::vector<std::string> u;
        for (int la = (int)std::floor(b[0] / 3) * 3; la <= b[2]; la += 3) for (int lo = (int)std::floor(b[1] / 3) * 3; lo <= b[3]; lo += 3) u.push_back(strf("https://esa-worldcover.s3.eu-central-1.amazonaws.com/v200/2021/map/ESA_WorldCover_10m_2021_v200_%c%02d%c%03d_Map.tif", la < 0 ? 'S' : 'N', std::abs(la), lo < 0 ? 'W' : 'E', std::abs(lo)));
        R.resize(u.size()); parallelFor((int)u.size(), [&](int i) { try { GeoTiff t(u[i]); R[i] = t.window(b[0], b[1], b[2], b[3], 20); credit("ESA WorldCover 10 m 2021 v200 (c) ESA WorldCover project, CC BY 4.0"); } catch (std::exception& e) { LOG("  land cover skipped (%s)", e.what()); } });
        parallelFor(kCover.n, [&](int j) { for (int i = 0; i < kCover.n; i++) { double la, lo; F.toGeo((i - kCover.n / 2) * (double)kCover.cell, (j - kCover.n / 2) * (double)kCover.cell, la, lo); for (auto& r : R) if (r.valid()) { float v = r.nearest(lo, la); if (v > 0) { o[(size_t)j * kCover.n + i] = (u8)v; break; } } } }); add("cover", std::move(o)); LOG("  land cover done"); };

    // --- individual trees: one stem per jittered cell, snapped to the tallest canopy sample in the cell ---
    auto trees = [&] { std::map<std::string, int> keys; for (int i = 0; i < 4; i++) { double la = rb[i & 1 ? 2 : 0], lo = rb[i & 2 ? 3 : 1]; int x = (int)((lo + 180) / 360 * 512), y = (int)((1 - std::asinh(std::tan(la * M_PI / 180)) / M_PI) / 2 * 512); std::string q; for (int b = 8; b >= 0; b--) q += (char)('0' + ((x >> b) & 1) + 2 * ((y >> b) & 1)); keys[q]; }
        std::vector<Raster> R; for (auto& k : keys) try { GeoTiff t("https://dataforgood-fb-data.s3.amazonaws.com/forests/v1/alsgedi_global_v6_float/chm/" + k.first + ".tif"); R.push_back(t.window(rb[0], rb[1], rb[2], rb[3], 1, 12)); credit("High Resolution Canopy Height Maps (c) Meta and World Resources Institute 2024, CC BY 4.0"); } catch (std::exception& e) { LOG("  canopy tile skipped (%s)", e.what()); }
        LOG("  canopy height downloaded"); double half = op.radiusKm * 1000; const float C = 3.1f; int N = (int)(2 * half / C); std::vector<std::vector<u8>> rows(N);
        auto smp = [&](double x, double z) { double la, lo; F.toGeo(x, z, la, lo); for (auto& r : R) if (r.valid()) { float v = r.nearest(lo, la); if (v > Raster::ND) return v; } return 0.f; };
        parallelFor(N, [&](int j) { auto& o = rows[j]; for (int i = 0; i < N; i++) { double cx = -half + (i + .5 + (hash01(i, j, 1) - .5) * .55) * C, cz = -half + (j + .5 + (hash01(i, j, 2) - .5) * .55) * C, bx = cx, bz = cz; float bh = smp(cx, cz); if (bh < 1) { float t = smp(cx + 1.2, cz + 1.2); if (t < 2) continue; }
                for (int a = 0; a < 4; a++) { double x = cx + (a & 1 ? .85 : -.85), z = cz + (a & 2 ? .85 : -.85); float h = smp(x, z); if (h > bh) { bh = h; bx = x; bz = z; } } if (bh < 2 || hash01(i, j, 3) > .45f + bh * .06f) continue; bh *= .82f + .42f * hash01(i, j, 4);
                double ux = (bx + 6553.6) / .2, uz = (bz + 6553.6) / .2; if (ux < 0 || uz < 0 || ux > 65535 || uz > 65535) continue; u16 X = (u16)ux, Z = (u16)uz; u8 r[6]; memcpy(r, &X, 2); memcpy(r + 2, &Z, 2); r[4] = (u8)clampv(bh / .15f, 10.f, 255.f); r[5] = (u8)hash2i(i, j, 5); o.insert(o.end(), r, r + 6); } });
        std::vector<u8> all; for (auto& r : rows) all.insert(all.end(), r.begin(), r.end()); LOG("  %zu trees placed", all.size() / 6); add("trees", std::move(all)); };

    auto osm = [&] { double w[4]; box(20, w); std::string B = strf("(%.5f,%.5f,%.5f,%.5f)", rb[0], rb[1], rb[2], rb[3]), W = strf("(%.5f,%.5f,%.5f,%.5f)", w[0], w[1], w[2], w[3]);
        std::string qs[2] = {"[out:json][timeout:80];(way[\"piste:type\"]" + B + ";relation[\"piste:type\"]" + B + ";way[\"aerialway\"]" + B + ";node[\"aerialway\"]" + B + ";way[\"building\"]" + B + ";way[\"amenity\"=\"parking\"]" + B + ";);out geom;",
                             "[out:json][timeout:80];(node[\"natural\"=\"peak\"][\"name\"]" + W + ";way[\"natural\"~\"^(water|glacier)$\"]" + W + ";relation[\"natural\"~\"^(water|glacier)$\"]" + W + ";way[\"highway\"~\"^(motorway|trunk|primary|secondary|tertiary|residential|unclassified|service)$\"]" + W + ";way[\"waterway\"=\"river\"]" + W + ";way[\"railway\"=\"rail\"]" + W + ";);out geom;"};
        std::string r[2]; parallelFor(2, [&](int i) { r[i] = overpass(qs[i]); }, 2); std::string o; int cnt[8] = {0};
        auto geom = [&](const Json& g) { std::string s; int n = 0; for (auto& p : g.arr) if (p.has("lat")) { vec2 q = F.toLocal(p["lat"].n(), p["lon"].n()); s += strf(" %.1f %.1f", q.x, q.y); n++; } return strf("%d", n) + s; };
        for (auto& txt : r) { Json j = Json::parse(txt.data(), txt.data() + txt.size()); for (auto& e : j["elements"].arr) { auto& t = e["tags"]; auto T = [&](const char* k) { return cleanText(t[k].s()); }; std::string type = e["type"].s(); 
                if (type == "node") { vec2 q = F.toLocal(e["lat"].n(), e["lon"].n()); if (T("natural") == "peak") { o += strf("peak|%s|%s|1 %.1f %.1f\n", T("name").c_str(), T("ele").c_str(), q.x, q.y); cnt[0]++; } else if (T("aerialway") == "pylon") { o += strf("pylon|1 %.1f %.1f\n", q.x, q.y); cnt[1]++; } continue; }
                auto emit = [&](const Json& g) { std::string head; if (t.has("piste:type")) { cnt[2]++; head = "piste|" + T("name") + "|" + T("ref") + "|" + T("piste:type") + "|" + T("piste:difficulty") + "|" + T("piste:grooming") + "|" + T("area"); }
                    else if (t.has("aerialway")) { if (T("aerialway") == "station") { cnt[3]++; head = "station|" + T("name"); } else { cnt[4]++; head = "lift|" + T("name") + "|" + T("aerialway") + "|" + T("aerialway:occupancy") + "|" + T("aerialway:bubble") + "|" + T("aerialway:duration"); } }
                    else if (t.has("building")) { cnt[5]++; head = "building|" + T("name") + "|" + T("building") + "|" + T("building:levels"); } else if (T("amenity") == "parking") head = "parking"; else if (t.has("natural")) { cnt[6]++; head = T("natural") + "|" + T("name"); } else if (t.has("highway")) { cnt[7]++; head = "road|" + T("highway"); } else if (t.has("waterway")) head = "river"; else if (t.has("railway")) head = "rail"; else return; o += head + "|" + geom(g) + "\n"; };
                if (type == "way") emit(e["geometry"]); else for (auto& m : e["members"].arr) if (m.has("geometry") && m["role"].s() != "inner") emit(m["geometry"]); } }
        credit("Pistes, lifts, buildings, roads, water and peaks (c) OpenStreetMap contributors, ODbL 1.0"); LOG("  OpenStreetMap: %d pistes, %d lifts, %d pylons, %d stations, %d buildings, %d peaks, %d water/glacier, %d roads", cnt[2], cnt[4], cnt[1], cnt[3], cnt[5], cnt[0], cnt[6], cnt[7]); add("osm", std::vector<u8>(o.begin(), o.end())); };

    std::function<void()> tasks[] = {[&] { terrain(0); }, [&] { terrain(1); }, [&] { terrain(2); }, cover, trees, osm}; parallelFor(6, [&](int i) { tasks[i](); }, 6);
    const char* nm[3] = {"outer", "mid", "near"}; for (int k = 0; k < 3; k++) { auto& g = G[k]; auto mm = std::minmax_element(g.begin(), g.end()); float a = *mm.first, s = std::max(1e-3f, (*mm.second - a) / 65535.f); std::vector<u8> d(8 + g.size() * 2); memcpy(&d[0], &a, 4); memcpy(&d[4], &s, 4); for (size_t i = 0; i < g.size(); i++) { u16 v = (u16)std::lround((g[i] - a) / s); memcpy(&d[8 + i * 2], &v, 2); } add(nm[k], std::move(d)); }
    std::string meta = strf("%.7f %.7f %.3f\n%s\n%s", op.lat, op.lon, op.radiusKm, op.name.c_str(), credits.c_str()); add("meta", std::vector<u8>(meta.begin(), meta.end())); saveWorld(op.out, blobs); LOG("wrote %s in %.1f s", op.out.c_str(), nowSec() - t0); }

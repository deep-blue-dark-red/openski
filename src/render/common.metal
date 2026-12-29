R"MSL(
constant float PI_ = 3.14159265358979;
constant float TAU_ = 6.28318530717959;
constexpr sampler sLin(filter::linear, address::clamp_to_edge, mip_filter::linear);
constexpr sampler sRep(filter::linear, address::repeat, mip_filter::linear, max_anisotropy(8));
constexpr sampler sAni(filter::linear, address::clamp_to_edge, mip_filter::linear, max_anisotropy(8));
constexpr sampler sShadow(filter::linear, address::clamp_to_edge, compare_func::greater_equal);
#define sat(x) saturate(x)
inline float sq(float x) { return x * x; }
inline float lum(float3 c) { return dot(c, float3(.2126, .7152, .0722)); }
inline uint hashu(uint x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline uint hash2i(int2 p, uint s) { return hashu(uint(p.x) * 0x9E3779B1U ^ hashu(uint(p.y) * 0x85EBCA77U + s * 0xC2B2AE3DU + 0x27D4EB2FU)); }
inline float hash01(int2 p, uint s) { return float(hash2i(p, s) >> 8) * (1.0 / 16777216.0); }
inline float2 hash02(int2 p, uint s) { uint h = hash2i(p, s); return float2(h & 0xffff, h >> 16) / 65535.0; }
inline float rnd(thread uint& s) { s = s * 747796405U + 2891336453U; uint w = ((s >> ((s >> 28) + 4)) ^ s) * 277803737U; return float((w >> 22) ^ w) * (1.0 / 4294967296.0); }
inline float ign(float2 p) { return fract(52.9829189 * fract(dot(p, float2(.06711056, .00583715)))); }
inline float pixNoise(uint2 p, uint f) { return fract(ign(float2(p) + 5.588238 * float(f % 64)) ); }
inline float gnoise(float2 p, uint seed) { float2 f = floor(p); int2 i = int2(f); f = p - f; float2 u = f * f * f * (f * (f * 6 - 15) + 10); float v[4];
    for (int k = 0; k < 4; k++) { int2 o = int2(k & 1, k >> 1); float t = hash01(i + o, seed) * TAU_; v[k] = dot(float2(cos(t), sin(t)), f - float2(o)); } return mix(mix(v[0], v[1], u.x), mix(v[2], v[3], u.x), u.y) * 1.45; }
inline float fbm(float2 p, int oct, uint seed) { float a = 1, s = 0, n = 0; for (int i = 0; i < oct; i++) { s += a * gnoise(p, seed + i * 17); n += a; a *= .5; p *= 2; } return s / n; }
inline float2 octEnc(float3 n) { n /= abs(n.x) + abs(n.y) + abs(n.z); float2 e = n.xy; if (n.z < 0) e = (1 - abs(n.yx)) * select(float2(-1), float2(1), n.xy >= 0); return e; }
inline float3 octDec(float2 e) { float3 n = float3(e, 1 - abs(e.x) - abs(e.y)); if (n.z < 0) n.xy = (1 - abs(n.yx)) * select(float2(-1), float2(1), n.xy >= 0); return normalize(n); }
inline float3 unpackN(uint n) { return normalize(unpack_snorm4x8_to_float(n).xyz + 1e-6); }
inline float3 toLinear(float3 c) { return c * (c * (c * .305306011 + .682171111) + .012522878); }
inline void basis(float3 n, thread float3& t, thread float3& b) { float s = n.z >= 0 ? 1.0 : -1.0, a = -1 / (s + n.z), c = n.x * n.y * a; t = float3(1 + s * n.x * n.x * a, s * c, -s * n.x); b = float3(c, s + n.y * n.y * a, -n.y); }

struct GOut { float4 albedo [[color(0)]]; float4 normal [[color(1)]]; float4 mat [[color(2)]]; float dist [[color(3)]]; float2 vel [[color(4)]]; };
// Material ids stored in mat.x
constant float M_SNOW = 1, M_ROCK = 2, M_LEAF = 3, M_CLOTH = 4, M_GLOSS = 5, M_MIRROR = 6, M_WOOD = 7, M_GLOW = 8, M_NYLON = 9;
inline float2 velocity(float4 now, float4 prev) { return (now.xy / now.w - prev.xy / prev.w) * float2(.5, -.5); } // UV space, current minus previous

// ---- terrain sampling: must agree with world.h ----
struct Terrain { texture2d<float> hNear; texture2d<float> hMid; texture2d<float> hOuter; texture2d<float> gNear; texture2d<float> gMid; texture2d<float> gOuter;
    texture2d<float> maskA; texture2d<float> maskB; texture2d<float> lateral; texture2d<float> cover; texture2d<float> canopy; texture2d<float> tile0; texture2d<float> tile1; texture2d<float> tile2;
    texture2d<float> deformN; texture2d<float> deformW; texture2d<float> shadowNear; texture2d<float> shadowMid; texture2d<float> skyVis; texture2d<float> powder; texture2d<float> sluff; texture2d<float> rock; texture2d<float> avG; texture2d<float> avA; texture2d<float> avC; };
constant float NEAR_CELL = 2.5, MID_CELL = 10, OUT_CELL = 60;
inline float2 uvNear(float2 p) { return (p / NEAR_CELL + 2048.5) / 4096; }
inline float2 uvMid(float2 p) { return (p / MID_CELL + 2048.5) / 4096; }
inline float2 uvOuter(float2 p) { return (p / OUT_CELL + 1024.5) / 2048; }
inline float cubicTex(texture2d<float> t, float2 uv, float n) { float2 x = uv * n - .5, i = floor(x), f = x - i, q = 1 - f; float2 w0 = q * q * q / 6, w1 = (3 * f * f * f - 6 * f * f + 4) / 6, w2 = (3 * q * q * q - 6 * q * q + 4) / 6, w3 = f * f * f / 6; float2 s0 = w0 + w1, s1 = w2 + w3, a = (i - .5 + w1 / s0) / n, b = (i + 1.5 + w3 / s1) / n;
    float4 h = float4(t.sample(sLin, float2(a.x, a.y), level(0)).x, t.sample(sLin, float2(b.x, a.y), level(0)).x, t.sample(sLin, float2(a.x, b.y), level(0)).x, t.sample(sLin, float2(b.x, b.y), level(0)).x); return mix(mix(h.w, h.z, s0.x), mix(h.y, h.x, s0.x), s0.y); }
inline float nearWeight(float2 p) { float d = 2048 * NEAR_CELL - max(abs(p.x), abs(p.y)); return smoothstep(20., 320., d); }
inline float midWeight(float2 p) { float d = 2048 * MID_CELL - max(abs(p.x), abs(p.y)); return smoothstep(60., 1200., d); }
inline float terrainH(constant Terrain& T, float2 p, float cell) { float k = nearWeight(p), m = midWeight(p), h = 0; if (m < 1) h = T.hOuter.sample(sLin, uvOuter(p), level(log2(max(cell / OUT_CELL, 1.)))).x; if (m > 0 && k < 1) h = mix(h, T.hMid.sample(sLin, uvMid(p), level(log2(max(cell / MID_CELL, 1.)))).x, m);
    if (k > 0) { float a = cell < 2 ? cubicTex(T.hNear, uvNear(p), 4096) : T.hNear.sample(sLin, uvNear(p), level(log2(max(cell / NEAR_CELL, 1.)))).x; h = mix(h, a, k); } return h; }
// Bumps of full size on ungroomed runs: height, and its slope. d: the way down, as the mask holds it. Must match World::bumps(), which says why they stand at fixed places.
inline float3 bumps(float2 p, float2 d) { const float C = 3.1, K = 3.2; float n = length(d), sure = sat(n * 2 - .3), a = mix(.30, .19, sure), b = mix(.30, .42, sure), sum = 0; float2 g = 0; d = n > 1e-4 ? d / n : float2(1, 0); int2 c = int2(floor(p / C));
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int2 q = c + int2(i, j); uint h = hash2i(q, 811); float2 e = p - (float2(q) + .5 + (float2(h & 2047, h >> 11 & 2047) / 2047. - .5) * .55) * C; float l = dot(e, d), w = e.y * d.x - e.x * d.y, k = exp(-K * (l * l * a + w * w * b - .45 * float(h >> 22) / 1023.)); sum += k; g -= k * 2 * (d * (l * a) + float2(-d.y, d.x) * (w * b)); }
    return .42 * float3(log(sum) / K + .13, g / sum); }
inline float bumpSize(constant Frame& F, float mask) { return mask * (1 - .4 * sat(F.snow.x * 3)); } // new snow fills the troughs
// Fraction of the sun's disc that clears the terrain (and far tree canopy) at a point. Maps hold the shadow heights cast by the disc's lower and upper edges.
inline float farShadow(constant Terrain& T, float3 w, bool useNear) { float2 m = T.shadowMid.sample(sLin, uvMid(w.xz), level(0)).xy; float s = sat((w.y - m.y + 3) / max(m.x - m.y, 5.)); float k = nearWeight(w.xz); if (useNear && k > 0) { float2 n = T.shadowNear.sample(sLin, uvNear(w.xz), level(0)).xy; s = min(s, mix(1., sat((w.y - n.y + .6) / max(n.x - n.y, 1.2)), k)); } return s; }

// ---- big avalanches (avalanche.h): the ground they have changed. Must match Avalanche::look() ----
constant float AVAL_SPAN = 4915.2; // m, the map before it repeats: AvalPatch::WINDOW tiles
inline float avalFade(constant Frame& F, float2 w) { if (F.aval.w <= 0) return 0; float2 c = abs(w - F.aval.xy); return 1 - smoothstep(F.aval.z - 120, F.aval.z - 20, max(c.x, c.y)); }
inline float avalBlocks(float2 p, float size, uint seed) { p /= size; int2 c = int2(floor(p - .5)); float top = 0; for (int k = 0; k < 4; k++) { int2 i = c + int2(k & 1, k >> 1); uint h = hash2i(i, seed); float2 e = p - (float2(i) + .5 + (float2(h & 1023, h >> 10 & 1023) / 1023. - .5) * .8); if (dot(e, e) > .42) continue; float q = float(h >> 22) / 1023.; float2 cs = float2(h & 255, h >> 8 & 255) / 255. - .5; cs *= rsqrt(dot(cs, cs) + 1e-4); float u = abs(dot(cs, e)), v = abs(cs.x * e.y - cs.y * e.x) * (1.1 + .9 * float(h >> 14 & 255) / 255.), d = max(max(u, v), .74 * (u + v)); top = max(top, q * q * (1 - smoothstep(.10 + .24 * q, .22 + .30 * q, d)) * (1 + .7 * dot(cs, e))); } return top; }
inline float avalRubble(float2 w, float px) { return (px < 1.4 ? .52 * (1 - smoothstep(.6, 1.4, px)) * avalBlocks(w, 3.6, 715) : 0.) + (px < .6 ? .26 * (1 - smoothstep(.25, .6, px)) * avalBlocks(w, 1.5, 717) : 0.) + (px < .24 ? .11 * (1 - smoothstep(.10, .24, px)) * avalBlocks(w, .62, 719) : 0.); }
inline float3 avalAt(constant Terrain& T, constant Frame& F, float2 w, float px) { // change in height, how disturbed (0 or 1 but for the rim), how churned
    float k = avalFade(F, w); if (k <= 0) return 0; const float n = 1024; float2 x = w / AVAL_SPAN * n - .5, i = floor(x), f = x - i, q = 1 - f; float2 w0 = q * q * q / 6, w1 = (3 * f * f * f - 6 * f * f + 4) / 6, w2 = (3 * q * q * q - 6 * q * q + 4) / 6, w3 = f * f * f / 6; float2 s0 = w0 + w1, s1 = w2 + w3, a = (i - .5 + w1 / s0) / n, b = (i + 1.5 + w3 / s1) / n;
    float3 h = mix(mix(T.avG.sample(sRep, float2(b.x, b.y), level(0)).xyz, T.avG.sample(sRep, float2(a.x, b.y), level(0)).xyz, s0.x), mix(T.avG.sample(sRep, float2(b.x, a.y), level(0)).xyz, T.avG.sample(sRep, float2(a.x, a.y), level(0)).xyz, s0.x), s0.y); if (h.y < .08) return 0;
    float on = 1; if (h.y < .80) on = smoothstep(.45, .55, h.y + (px < 4 ? .17 * gnoise(w / 6.5, 711) + (px < 1.5 ? .07 * gnoise(w / 1.9, 713) : 0.) : 0.)); if (on <= 0) return 0; const float d = h.x / h.y, much = min(h.z, 1.) * smoothstep(-.55, .45, d); float r = 0;
    if (px < 1.4 && much > .01) { const float4 c = T.avC.sample(sRep, w / AVAL_SPAN, level(0)); const float2 u = c.x > .03 ? c.yz / c.x : float2(0); if (dot(u, u) < .02) r = avalRubble(w, px); else { /* while it flows its lumps go with it */ const float t = F.cam.w * .7, f0 = fract(t), f1 = fract(t + .5); r = 1.2 * mix(avalRubble(w - u * (f0 / .7), px), avalRubble(w - u * (f1 / .7), px), abs(2 * f0 - 1)); } }
    return float3(on * (d + r * much), on, h.z * on) * k; }
inline float avalPush(constant Terrain& T, constant Frame& F, float2 w) { return avalFade(F, w) > .5 ? T.avC.sample(sampler(filter::nearest, address::repeat), w / AVAL_SPAN, level(0)).w : 0.; } // kPa
inline float2 avalWind(constant Terrain& T, constant Frame& F, float2 w) { if (F.aval.w < 1.5 || avalFade(F, w) <= 0) return 0; float4 a = T.avA.sample(sRep, w / AVAL_SPAN, level(0)); return a.x > .02 ? a.zw / a.x * sat(a.x * 3) : float2(0); }

// ---- atmosphere (Hillaire 2020), kilometres ----
constant float RG = 6361.2, RT = 6460;
struct Med { float3 sca, ext; float ray, mie; };
inline Med medium(float r, float mieScale) { float h = max(0., r - 6360); Med m; float3 ray = float3(5.802, 13.558, 33.1) * 1e-3 * exp(-h / 8.); float mi = exp(-(h - 1.2) / 1.3) * mieScale; float ms = 3.996e-3 * mi; m.ray = ray.y; m.mie = ms; /* ozone as a display's broad red, green and blue see it; the usual figures are for 680 nm, where it hardly absorbs, and turn dusk purple */ float3 oz = float3(2.05, 1.80, .13) * 1e-3 * max(0., 1 - abs(h - 25) / 15); m.sca = ray + ms; m.ext = ray + ms * 1.11 + oz; return m; }
inline float raySphere(float3 o, float3 d, float R) { float b = dot(o, d), c = dot(o, o) - R * R, q = b * b - c; if (q < 0) return -1; q = sqrt(q); return -b - q > 0 ? -b - q : -b + q; }
inline float2 transUV(float r, float mu) { float H = sqrt(RT * RT - RG * RG), rho = sqrt(max(0., r * r - RG * RG)), d = max(0., -r * mu + sqrt(max(0., r * r * (mu * mu - 1) + RT * RT))), dm = RT - r, dM = rho + H; return float2((d - dm) / (dM - dm), rho / H); }
inline float3 transmittance(texture2d<float> t, float r, float mu) { return t.sample(sLin, transUV(clamp(r, RG, RT), mu), level(0)).xyz; }
inline float phaseR(float c) { return 3 / (16 * PI_) * (1 + c * c); }
inline float phaseHG(float c, float g) { return (1 - g * g) / (4 * PI_ * pow(1 + g * g - 2 * g * c, 1.5)); }
inline float phaseM(float c) { return mix(phaseHG(c, .78), phaseHG(c, .2), .35); }
inline float2 skyUV(float3 d, float3 sun, float r) { float hz = -acos(clamp(sqrt(max(0., r * r - RG * RG)) / r, -1., 1.)); (void)hz; float beta = acos(clamp(sqrt(max(0., r * r - RG * RG)) / r, -1., 1.)); float zen = acos(clamp(d.y, -1., 1.)), zh = PI_ - beta; float v; if (zen < zh) { float c = 1 - zen / zh; v = (1 - sqrt(max(0., c))) * .5; } else { v = .5 + .5 * sqrt(sat((zen - zh) / beta)); }
    float2 a = normalize(d.xz + 1e-6), b = normalize(sun.xz + 1e-6); float cs = clamp(dot(a, b), -1., 1.); return float2(sqrt(acos(cs) / PI_), v); }
constant float3 MOONLIGHT = float3(.40, .66, 1.15); // the sun's light off grey rock, seen by eyes that have gone blue in the dark
inline float duskLift(constant Frame& F) { return 1 + 90 * sq(sat((-F.solar.y - .015) / .16)); } // eyes follow the fading light over many minutes; the picture has to do it for them
// The sky table holds two skies one above the other: lit by the sun, and lit by the moon. Starlight and airglow never quite go out.
inline float3 skyRadiance(texture2d<float> lut, float3 d, constant Frame& F) { float r = 6360 + max(F.cam.y, 1300.) * 1e-3, H = lut.get_height() * .5; float2 a = skyUV(d, F.solar.xyz, r); float3 c = lut.sample(sLin, float2(a.x, clamp(a.y * H, .5, H - .5) / (2 * H)), level(0)).xyz; if (F.moon.w > 0) { a = skyUV(d, F.moon.xyz, r); c += lut.sample(sLin, float2(a.x, (H + clamp(a.y * H, .5, H - .5)) / (2 * H)), level(0)).xyz; } return c + F.key.w * float3(.0009, .0013, .0021); }
// ---- grids of powder in the air (fluff.metal) ----
constant int2 FGRID[3] = {int2(128, 24), int2(64, 24), int2(64, 24)}; /* cells across, cells high */ constant float DUST_FALL = .22, SNOW_FALL = 1.1; // m/s
constant float FLOW_SPAN = 307.2; // m, the map of moving snow before it repeats: PowderPatch::WINDOW blocks
constexpr sampler sWin(filter::linear, mip_filter::linear, s_address::repeat, t_address::clamp_to_edge, r_address::repeat);
inline int2 fluffCell(uint2 p, int2 o, int n) { return o + ((int2(p) - o) & (n - 1)); }
inline float3 fluffUV(float3 g, int2 o, int2 n) { return float3((g.x + float(o.x & (n.x - 1))) / n.x, g.y / n.y, (g.z + float(o.y & (n.x - 1))) / n.x); } // g: cells from the corner of the window
inline bool fluffIn(float2 g, int n) { return all(g > .5) && all(g < n - .5); }
constexpr sampler sWin2(filter::linear, address::repeat);
// How much a grid counts at a place, 0 at its edge and 1 well inside: what it shows gives way to the next coarser one over this band, and the coarsest fades out. g: cells from the corner, y: cells above the snow
inline float fluffWeight(int l, float2 g, float y) { const float n = FGRID[l].x, top = FGRID[l].y; float2 e = min(g, n - g); return smoothstep(l == 2 ? 2. : 4., l == 2 ? 16. : n * .24, min(e.x, e.y)) * (1 - smoothstep(top - 9, top - 2, y)); }
inline float4 fluffGround(texture2d<float> G, float2 g, int2 o, int n) { return G.sample(sWin2, (g + float2(o & (n - 1))) / n, level(0)); }
// Light from the headlamp and from lamps on buildings and lifts, falling on a surface (n = 0: on something without one, like a snowflake)
inline float3 lampLight(constant Frame& F, float3 rel, float3 n) { float3 s = 0; for (uint i = 0; i < F.idx.z; i++) { float3 q = F.lampP[i].xyz - rel; float d2 = dot(q, q); if (d2 > 14400) continue; q *= rsqrt(d2 + 1e-4); float edge = F.lampD[i].w, cone = edge > -1 ? sq(sat((dot(-q, F.lampD[i].xyz) - edge) / (1 - edge))) * 1.4 : 1; float nl = any(n != 0) ? sat(dot(n, q) * .85 + .15) : .5; s += (i == 0 ? float3(1, .96, .88) : float3(1, .70, .38)) * (F.lampP[i].w * cone * nl / (d2 + 4) * sat(1 - d2 / 14400)); } return s; }
inline float3 shEval(constant SkyInfo& S, float3 n) { // irradiance / pi from L2 radiance coefficients
    float3 r = .886227 * S.sh[0].xyz + 1.023328 * (S.sh[1].xyz * n.y + S.sh[2].xyz * n.z + S.sh[3].xyz * n.x) + .858086 * (S.sh[4].xyz * n.x * n.y + S.sh[5].xyz * n.y * n.z + S.sh[7].xyz * n.x * n.z) + S.sh[6].xyz * (.743125 * n.z * n.z - .247708) + .429043 * S.sh[8].xyz * (n.x * n.x - n.y * n.y); return max(r, 0.) / PI_; }
)MSL"

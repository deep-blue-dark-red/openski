// renderer.mm - Metal implementation of the renderer and the macOS window.
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
#import <QuartzCore/CAMetalLayer.h>
#include <simd/simd.h>
#include "cragmesh.h"
#include <pthread.h>
#include "shared.h"
using namespace simd;
struct packed_float3 { float x, y, z; }; // the Metal type has no counterpart in <simd/simd.h>
SHARED_STRUCTS
static_assert(sizeof(ParticleCPU) == sizeof(Particle) && sizeof(MeshData::V) == sizeof(MeshVtx) && sizeof(SkinData::V) == sizeof(SkinVtx) && sizeof(TrackSplat) == sizeof(Splat) && sizeof(UIVertex) == sizeof(UIVtx) && sizeof(FluffSource) == sizeof(FluffSrc), "CPU and GPU layouts must match");

static const char* kCommon =
#include "common.metal"
    ;
static const char* kSky =
#include "sky.metal"
    ;
static const char* kTerrain =
#include "terrain.metal"
    ;
static const char* kCrags =
#include "crags.metal"
    ;
static const char* kClouds =
#include "clouds.metal"
    ;
static const char* kAvalSrc =
#include "avalanche.metal"
    ;
static const char* kLightSrc =
#include "light.metal"
    ;
static const char* kPost =
#include "post.metal"
    ;
static const char* kFluffSrc =
#include "fluff.metal"
    ;
static const char* kTreesSrc =
#include "trees.metal"
    ;
static const char* kObjects =
#include "objects.metal"
    ;

static inline float4x4 M(const mat4& m) { float4x4 r; memcpy(&r, m.m, 64); return r; }
static inline float4 V4(const vec3& v, float w = 0) { return simd_make_float4(v.x, v.y, v.z, w); }

struct Tex { id<MTLTexture> t = nil; };
typedef id<MTLTexture> TexP; typedef id<MTLBuffer> BufP; typedef id<MTLComputePipelineState> CP; typedef id<MTLRenderPipelineState> RP;

@class SkiView;
static Input* gIn = nullptr; static std::function<void()> gAtQuit;
// The icon for when the program is started by itself; OpenSki.app has its own copy. Made by tools/icon.swift
asm(".section __TEXT,__icon\n.incbin \"src/icon.icns\"\n.text");

struct Mesh { BufP v, i; u32 n = 0; vec3 c; float rad = 0; struct Lod { BufP v, i; u32 n; }; std::vector<Lod> lod; u32 solid = 0; /* trees: indices before the snow pillows, enough for a shadow */ };
static const int TREE_KINDS = 3, TREE_VARS = 2, IMP_N = 8, IMP_W = 192, IMP_H = 384;

struct Renderer::Impl {
    id<MTLDevice> dev; id<MTLCommandQueue> q; id<MTLResidencySet> res; NSWindow* win = nil; CAMetalLayer* layer = nil; SkiView* view = nil; dispatch_semaphore_t sem = dispatch_semaphore_create(2);
    std::map<std::string, CP> cp; std::map<std::string, RP> rp; id<MTLDepthStencilState> dsWrite, dsRead, dsNone; std::mutex mu;
    World* W = nullptr; BufP terr; TexP hNear, hMid, hOuter, gNear, gMid, gOuter, maskA, maskB, lateral, cover, canopy, tile[3], shNear[3], shMid[3], skyVis, defN[2], defW[2], slid, slideRun, skim, puffs, rockT, avG, avA, avC;
    TexP trans, multi, skyview, apL, apT, cloudN, cloudSh, cloud[2]; BufP sky[2], meter; id<MTLSamplerState> samp;
    TexP gA, gN, gMt, gD, gV, depth, ao, hdr, acc, shadow, bloom, up, final, font; id<MTLFXTemporalScaler> fx = nil;
    BufP patchIdx; u32 patchN = 0; std::vector<Mesh> meshes; Mesh skin[3]; Glyph glyphs[3][128]; float asc[3];
    BufP treeInst, treeArgs, treeOut[8], treeRanges[2]; Mesh treeMesh[TREE_KINDS][TREE_VARS][2]; TexP leafTex, leafNrm, impA[TREE_KINDS * TREE_VARS], impN[TREE_KINDS * TREE_VARS]; bool treesReady = false;
    int rw = 0, rh = 0, ow = 0, oh = 0; u32 frameNo = 0; mat4 prevVP; vec3 prevCam; float expo = 1; bool hist = false, headless = true; vec3 sweptSun; bool swept = false; vec2 dOrg[2]; bool dInit = false; float gpu = 0; int cur = 0; int sweepStep = -1; vec3 sweepSun;

    // ---- helpers ----
    void add(id<MTLAllocation> a) { [res addAllocation:a]; }
    TexP tex(MTLPixelFormat f, int w, int h, bool mips = false, int depthN = 1, MTLTextureUsage u = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite, MTLStorageMode sm = MTLStorageModePrivate, int arr = 1) { MTLTextureDescriptor* t = [MTLTextureDescriptor new]; t.pixelFormat = f; t.width = w; t.height = h; t.depth = depthN; t.textureType = depthN > 1 ? MTLTextureType3D : arr > 1 ? MTLTextureType2DArray : MTLTextureType2D; t.arrayLength = arr; t.usage = u; t.storageMode = sm; if (mips) t.mipmapLevelCount = 1 + (int)std::floor(std::log2(std::max(w, h))); TexP r = [dev newTextureWithDescriptor:t]; if (!r) fail("out of GPU memory for a %dx%d texture", w, h); add(r); return r; }
    TexP upload(MTLPixelFormat f, int w, int h, const void* p, size_t bpp, bool mips) { TexP s = tex(f, w, h, mips, 1, MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget, MTLStorageModeShared); [s replaceRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0 withBytes:p bytesPerRow:w * bpp]; return s; }
    BufP buf(size_t n, const void* p = nullptr) { BufP b = p ? [dev newBufferWithBytes:p length:n options:MTLResourceStorageModeShared] : [dev newBufferWithLength:std::max<size_t>(n, 16) options:MTLResourceStorageModeShared]; if (!b) fail("out of GPU memory"); add(b); return b; }
    void run(const std::function<void(id<MTLCommandBuffer>)>& f) { [res commit]; id<MTLCommandBuffer> c = [q commandBuffer]; f(c); [c commit]; [c waitUntilCompleted]; if (c.error) fail("GPU error: %s", c.error.localizedDescription.UTF8String); }
    void disp(id<MTLComputeCommandEncoder> e, const char* k, int w, int h, int d = 1) { CP p = cp[k]; if (!p) fail("missing kernel %s", k); [e setComputePipelineState:p]; MTLSize tg = d > 1 ? MTLSizeMake(4, 4, 4) : h > 1 ? MTLSizeMake(8, 8, 1) : MTLSizeMake(std::min<NSUInteger>(64, p.maxTotalThreadsPerThreadgroup), 1, 1); [e dispatchThreads:MTLSizeMake(w, h, d) threadsPerThreadgroup:tg]; }
    void mips(id<MTLCommandBuffer> c, std::initializer_list<TexP> ts) { auto b = [c blitCommandEncoder]; for (TexP t : ts) [b generateMipmapsForTexture:t]; [b endEncoding]; }

    void compile() {
        double t0 = nowSec(); std::string pre = std::string("#include <metal_stdlib>\nusing namespace metal;\n") + STR(SHARED_STRUCTS) + "\n" + kCommon; struct Mod { const char* name; std::string src; std::vector<const char*> kernels; }; std::string Tr = kTerrain;
        std::vector<Mod> mods = {{"sky", pre + kSky, {"kTransmittance", "kMultiScatter", "kSkyView", "kAerial", "kSkySH"}}, {"terrain", pre + Tr + kCrags, {}}, {"clouds", pre + kClouds, {"kCloudNoise", "kClouds", "kCloudShadow"}}, {"aval", pre + kClouds + kAvalSrc, {"kAvalDraw"}}, {"light", pre + kClouds + kAvalSrc + kLightSrc, {"kSweepInit", "kSweep", "kGradient", "kTileGrad", "kSkyVis", "kAO", "kLight"}}, {"fluff", pre + Tr + kClouds + kAvalSrc + kLightSrc + kFluffSrc, {"kFluffGround", "kFluffCurl", "kFluffMove", "kFluffDiv", "kFluffPress", "kFluffProject", "kFluffCarry", "kFluffSettle", "kFluffLow", "kFluffSkim", "kFluffLight", "kFluffDraw", "kFluffMix"}}, {"post", pre + kPost, {"kAccum", "kResolve", "kDown", "kUp", "kMeter"}}, {"trees", pre + kTreesSrc, {"kTreeCull"}}, {"objects", pre + kClouds + kAvalSrc + kLightSrc + kObjects, {}}};
        std::vector<id<MTLLibrary>> libs(mods.size()); std::string err; parallelFor((int)mods.size(), [&](int i) { @autoreleasepool { MTLCompileOptions* o = [MTLCompileOptions new]; o.languageVersion = MTLLanguageVersion3_2; o.mathMode = MTLMathModeRelaxed; NSError* e = nil; libs[i] = [dev newLibraryWithSource:[NSString stringWithUTF8String:mods[i].src.c_str()] options:o error:&e]; if (!libs[i]) { std::lock_guard<std::mutex> l(mu); err += std::string(mods[i].name) + ": " + e.localizedDescription.UTF8String; } } }); if (!err.empty()) fail("shader compilation failed\n%s", err.substr(0, 6000).c_str());
        std::vector<std::pair<int, const char*>> ks; for (size_t i = 0; i < mods.size(); i++) for (auto k : mods[i].kernels) ks.push_back({(int)i, k});
        struct RD { const char *name; int lib; const char *vs, *fs; std::vector<MTLPixelFormat> col; bool dep; int blend; int vlib = -1; }; const auto G = std::vector<MTLPixelFormat>{MTLPixelFormatRGBA8Unorm, MTLPixelFormatRGBA16Float, MTLPixelFormatRGBA8Unorm, MTLPixelFormatR32Float, MTLPixelFormatRG16Float}; const auto H = std::vector<MTLPixelFormat>{MTLPixelFormatRGBA16Float};
        std::vector<RD> rs = {{"terrain", 1, "vTerrain", "fTerrain", G, true, 0}, {"crag", 1, "vCrag", "fCrag", G, true, 0}, {"cragSh", 1, "vCragSh", nullptr, {}, true, 0}, {"tone", 6, "vFull", "fTone", {MTLPixelFormatBGRA8Unorm}, false, 0}, {"ui", 6, "vUI", "fUI", {MTLPixelFormatBGRA8Unorm}, false, 1}, {"tree", 7, "vTree", "fTree", G, true, 0}, {"treeSh", 7, "vTreeSh", "fTreeSh", {}, true, 0}, {"imp", 7, "vImp", "fImp", G, true, 0}, {"impSh", 7, "vImpSh", "fImpSh", {}, true, 0}, {"bake", 7, "vBake", "fBake", {MTLPixelFormatRGBA8Unorm, MTLPixelFormatRGBA8Unorm}, true, 0},
            {"obj", 8, "vObj", "fObj", G, true, 0}, {"objSh", 8, "vObjSh", nullptr, {}, true, 0}, {"skin", 8, "vSkin", "fObj", G, true, 0}, {"skinSh", 8, "vSkinSh", nullptr, {}, true, 0}, {"part", 8, "vPart", "fPart", H, false, 2}, {"splat", 8, "vSplat", "fSplat", {MTLPixelFormatRG16Float}, false, 0}, {"glass", 8, "vObj", "fGlass", H, true, 2}, {"sky", 8, "vSky", "fSky", G, true, 0}};
        std::string e2; parallelFor((int)(ks.size() + rs.size()), [&](int i) { @autoreleasepool { NSError* e = nil; if (i < (int)ks.size()) { id<MTLFunction> f = [libs[ks[i].first] newFunctionWithName:[NSString stringWithUTF8String:ks[i].second]]; CP p = f ? [dev newComputePipelineStateWithFunction:f error:&e] : nil; std::lock_guard<std::mutex> l(mu); if (!p) e2 += std::string(ks[i].second) + (e ? e.localizedDescription.UTF8String : " missing") + "\n"; cp[ks[i].second] = p; return; }
            auto& r = rs[i - ks.size()]; MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new]; d.vertexFunction = [libs[r.lib] newFunctionWithName:[NSString stringWithUTF8String:r.vs]]; if (r.fs) d.fragmentFunction = [libs[r.lib] newFunctionWithName:[NSString stringWithUTF8String:r.fs]]; for (size_t k = 0; k < r.col.size(); k++) { auto a = d.colorAttachments[k]; a.pixelFormat = r.col[k]; if (r.blend) { a.blendingEnabled = YES; a.sourceRGBBlendFactor = r.blend == 1 ? MTLBlendFactorSourceAlpha : MTLBlendFactorOne; a.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha; a.sourceAlphaBlendFactor = MTLBlendFactorOne; a.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha; } } if (r.dep) d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
            RP p = d.vertexFunction && (!r.fs || d.fragmentFunction) ? [dev newRenderPipelineStateWithDescriptor:d error:&e] : nil; std::lock_guard<std::mutex> l(mu); if (!p) e2 += std::string(r.name) + ": " + (e ? e.localizedDescription.UTF8String : "function missing") + "\n"; rp[r.name] = p; } }); if (!e2.empty()) fail("pipeline creation failed\n%s", e2.substr(0, 4000).c_str()); LOG("shaders ready in %.1f s", nowSec() - t0); }

    void initWorld(World& w) {
        W = &w; auto up32 = [&](const std::vector<float>& h, int n, bool m) { return upload(MTLPixelFormatR32Float, n, n, h.data(), 4, m); }; hNear = up32(w.near.h, 4096, true); hMid = up32(w.mid.h, 4096, true); hOuter = up32(w.outer.h, 2048, true); lateral = up32(w.lateral.h, 4096, false); canopy = up32(w.canopy.h, 4096, true); maskA = upload(MTLPixelFormatRGBA8Unorm, 4096, 4096, w.maskA.data(), 4, true); maskB = upload(MTLPixelFormatRGBA8Unorm, 4096, 4096, w.maskB.data(), 4, true); cover = upload(MTLPixelFormatRGBA8Unorm, 2048, 2048, w.cover.data(), 4, true); rockT = upload(MTLPixelFormatR8Unorm, 4096, 4096, w.rock.data(), 1, true);
        auto UM = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite | MTLTextureUsageRenderTarget; gNear = tex(MTLPixelFormatRG16Float, 4096, 4096, true, 1, UM); gMid = tex(MTLPixelFormatRG16Float, 4096, 4096, true, 1, UM); gOuter = tex(MTLPixelFormatRG16Float, 2048, 2048, true, 1, UM); TexP traw[3]; for (int k = 0; k < 3; k++) { tile[k] = tex(MTLPixelFormatRGBA16Float, 1024, 1024, true, 1, UM); traw[k] = upload(MTLPixelFormatR32Float, 1024, 1024, w.tile[k].data(), 4, false); }
        shNear[0] = tex(MTLPixelFormatRG32Float, 4096, 4096); shMid[0] = tex(MTLPixelFormatRG32Float, 4096, 4096); for (int k = 1; k < 3; k++) shNear[k] = shMid[k] = tex(MTLPixelFormatRG32Float, 4096, 4096); /* the two maps are swept one after the other, so they share scratch space */ skyVis = tex(MTLPixelFormatR16Float, 2048, 2048); defN[0] = tex(MTLPixelFormatRG16Float, 2048, 2048, true, 1, UM); defW[0] = tex(MTLPixelFormatRG16Float, 4096, 4096, true, 1, UM);
        for (auto* v : {&w.lateral.h, &w.canopy.h}) std::vector<float>().swap(*v); /* only the GPU needs these from here on */ trans = tex(MTLPixelFormatRGBA16Float, 256, 64); multi = tex(MTLPixelFormatRGBA16Float, 32, 32); skyview = tex(MTLPixelFormatRGBA16Float, 256, 320); /* sunlit and moonlit */ apL = tex(MTLPixelFormatRGBA16Float, 64, 40, false, 40); apT = tex(MTLPixelFormatRGBA16Float, 64, 40, false, 40); cloudN = tex(MTLPixelFormatRGBA8Unorm, 128, 128, true, 128); cloudSh = tex(MTLPixelFormatRG16Float, 512, 512); shadow = tex(MTLPixelFormatDepth32Float, 2048, 2048, false, 1, MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead, MTLStorageModePrivate, 4);
        initFluff(); for (int k = 0; k < 2; k++) sky[k] = buf(sizeof(SkyInfo)); meter = buf(16); { const int n = PowderPatch::N * PowderPatch::WINDOW; std::vector<float> z((size_t)n * n * 2, 0); slid = upload(MTLPixelFormatRG32Float, n, n, z.data(), 8, false); const int m = PowderPatch::RUN * PowderPatch::WINDOW; slideRun = upload(MTLPixelFormatRGBA32Float, m, m, z.data(), 16, false); } skim = tex(MTLPixelFormatRGBA16Float, 128, 128); { const int n = AvalPatch::N * AvalPatch::WINDOW; std::vector<__fp16> z((size_t)n * n * 4, 0); for (TexP __strong* t : {&avG, &avA, &avC}) *t = upload(MTLPixelFormatRGBA16Float, n, n, z.data(), 8, false); } terr = buf(25 * 8); bindTerrain();
        run([&](id<MTLCommandBuffer> c) { mips(c, {hNear, hMid, hOuter, canopy, maskA, maskB, cover, rockT}); auto e = [c computeCommandEncoder]; TexP g[3] = {gNear, gMid, gOuter}, h[3] = {hNear, hMid, hOuter}; float cs[3] = {2.5f, 10, 60}; for (int k = 0; k < 3; k++) { [e setTexture:g[k] atIndex:0]; [e setTexture:h[k] atIndex:1]; [e setBytes:&cs[k] length:4 atIndex:0]; disp(e, "kGradient", (int)g[k].width, (int)g[k].height); } for (int k = 0; k < 3; k++) { float tc = World::TS[k] / 1024; [e setTexture:tile[k] atIndex:0]; [e setTexture:traw[k] atIndex:1]; [e setBytes:&tc length:4 atIndex:0]; disp(e, "kTileGrad", 1024, 1024); } [e setTexture:cloudN atIndex:0]; disp(e, "kCloudNoise", 128, 128, 128); [e setTexture:skyVis atIndex:0]; [e setBuffer:terr offset:0 atIndex:0]; disp(e, "kSkyVis", 2048, 2048); [e endEncoding]; mips(c, {gNear, gMid, gOuter, tile[0], tile[1], tile[2], cloudN}); });
        std::vector<u32> ix; const int P = 64; for (int y = 0; y < P; y++) for (int x = 0; x < P; x++) { u32 a = y * (P + 1) + x, b = a + 1, c = a + P + 1, d = c + 1; if ((x ^ y) & 1) { for (u32 k : {a, c, b, b, c, d}) ix.push_back(k); } else for (u32 k : {a, c, d, a, d, b}) ix.push_back(k); } patchN = (u32)ix.size(); patchIdx = buf(ix.size() * 4, ix.data()); }
    void bindTerrain() { TexP t[25] = {hNear, hMid, hOuter, gNear, gMid, gOuter, maskA, maskB, lateral, cover, canopy, tile[0], tile[1], tile[2], defN[0], defW[0], shNear[0], shMid[0], skyVis, slid, skim, rockT, avG, avA, avC}; MTLResourceID* r = (MTLResourceID*)terr.contents; for (int i = 0; i < 25; i++) r[i] = t[i].gpuResourceID; }

    void targets(int w, int h, int o_w, int o_h) { if (w == rw && h == rh && o_w == ow && o_h == oh) return; for (TexP t : {gA, gN, gMt, gD, gV, depth, ao, hdr, acc, bloom, up, final, cloud[0], cloud[1], puffs}) if (t) [res removeAllocation:t]; rw = w; rh = h; ow = o_w; oh = o_h; auto RT_ = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead, RWT = RT_ | MTLTextureUsageShaderWrite; gA = tex(MTLPixelFormatRGBA8Unorm, w, h, false, 1, RT_); gN = tex(MTLPixelFormatRGBA16Float, w, h, false, 1, RT_); gMt = tex(MTLPixelFormatRGBA8Unorm, w, h, false, 1, RT_); gD = tex(MTLPixelFormatR32Float, w, h, false, 1, RT_); gV = tex(MTLPixelFormatRG16Float, w, h, false, 1, RT_); depth = tex(MTLPixelFormatDepth32Float, w, h, false, 1, RT_); ao = tex(MTLPixelFormatR8Unorm, w, h); hdr = tex(MTLPixelFormatRGBA16Float, w, h, false, 1, RWT);
        puffs = tex(MTLPixelFormatRGBA16Float, (w + 1) / 2, (h + 1) / 2); bool full = headless && w == o_w; for (int k = 0; k < 2; k++) cloud[k] = tex(MTLPixelFormatRGBA16Float, full ? w : (w + 1) / 2, full ? h : (h + 1) / 2); acc = full ? tex(MTLPixelFormatRGBA32Float, w, h) : nil; bloom = tex(MTLPixelFormatRGBA16Float, std::max(8, o_w / 2), std::max(8, o_h / 2), true); up = tex(MTLPixelFormatRGBA16Float, o_w, o_h, false, 1, RWT); final = tex(MTLPixelFormatBGRA8Unorm, o_w, o_h, false, 1, RT_, MTLStorageModeShared); fx = nil;
        if (w != o_w || !headless) { MTLFXTemporalScalerDescriptor* s = [MTLFXTemporalScalerDescriptor new]; s.colorTextureFormat = MTLPixelFormatRGBA16Float; s.depthTextureFormat = MTLPixelFormatDepth32Float; s.motionTextureFormat = MTLPixelFormatRG16Float; s.outputTextureFormat = MTLPixelFormatRGBA16Float; s.inputWidth = w; s.inputHeight = h; s.outputWidth = o_w; s.outputHeight = o_h; s.autoExposureEnabled = NO; fx = [s newTemporalScalerWithDevice:dev]; if (!fx) fail("MetalFX temporal scaler unavailable for %dx%d to %dx%d", w, h, o_w, o_h); } hist = false; [res commit]; }

    // ---- sun visibility: log2(n) max-sweeps along the sun's azimuth give exact heightfield shadows with a true penumbra ----
    void sweep(id<MTLCommandBuffer> c, vec3 s, int first, int last, int only = -1) { float hl = std::max(1e-4f, std::sqrt(s.x * s.x + s.z * s.z)), el = std::atan2(s.y, hl), a = .00465f; for (int g = 0; g < 2; g++) { if (only >= 0 && g != only) continue; TexP __strong* t = g ? shMid : shNear; float cs = g ? 10 : 2.5f; float4 P = simd_make_float4(s.x / hl, s.z / hl, std::tan(el - a) * cs, std::tan(el + a) * cs), P0 = simd_make_float4(P.x, P.y, std::tan(el) * cs, g ? 0 : 1); auto e = [c computeCommandEncoder]; for (int k = first; k < last; k++) { TexP src = (k & 1) ? t[1] : t[2], dst = (k & 1) ? t[2] : t[1]; if (k == 0) { [e setTexture:dst atIndex:0]; [e setTexture:g ? hMid : hNear atIndex:1]; [e setTexture:canopy atIndex:2]; [e setBytes:&P0 length:16 atIndex:0]; disp(e, "kSweepInit", 4096, 4096); } else { float st = std::pow(2.f, k - 1); [e setTexture:k == 12 ? t[0] : dst atIndex:0]; [e setTexture:src atIndex:1]; [e setBytes:&P length:16 atIndex:0]; [e setBytes:&st length:4 atIndex:1]; disp(e, "kSweep", 4096, 4096); } } [e endEncoding]; } }

    void drawTerrain(id<MTLRenderCommandEncoder> e, const Frame& F, const vec3& cam, const mat4& vp, bool photo) {
        struct PI { float ox, oz, cell, lv, hx, hz, hs, pad; }; std::vector<PI> ps; const float c0 = photo ? .02f : .04f; const int L = photo ? 17 : 16; for (int l = 0; l < L; l++) { float c = c0 * (float)(1 << l), S = c * 64, sn = c * 2; float cx = std::floor(cam.x / sn) * sn, cz = std::floor(cam.z / sn) * sn, fx_ = std::floor(cam.x / c) * c, fz_ = std::floor(cam.z / c) * c; bool gap = fx_ != cx || fz_ != cz; for (int j = -2; j < 2; j++) for (int i = -2; i < 2; i++) { bool inner = i >= -1 && i < 1 && j >= -1 && j < 1; if (l && inner && !gap) continue; float x = cx + i * S, z = cz + j * S; if (std::fabs(x) > 61000 || std::fabs(z) > 61000) continue; vec3 lo(x - cam.x - c, 700 - cam.y, z - cam.z - c), hi(x + S - cam.x + c, 3900 - cam.y, z + S - cam.z + c); if (l < 8) { float h = W->height(x + S / 2, z + S / 2) - cam.y, r = S * 1.6f + 8; lo.y = h - r; hi.y = h + r; } if (visible(vp, lo, hi)) ps.push_back({x, z, c, (float)l, fx_, fz_, l ? S : 0.f, 0}); } }
        // Each ring snaps to its own grid, so the finer ring can sit one cell off centre; the vertex shader drops coarse vertices strictly inside it, which tiles exactly.
        if (ps.empty()) return; BufP b = [dev newBufferWithBytes:ps.data() length:ps.size() * sizeof(PI) options:MTLResourceStorageModeShared]; [e setRenderPipelineState:rp["terrain"]]; [e setDepthStencilState:dsWrite]; [e setCullMode:MTLCullModeNone]; [e setVertexBytes:&F length:sizeof F atIndex:0]; [e setFragmentBytes:&F length:sizeof F atIndex:0]; [e setVertexBuffer:b offset:0 atIndex:1]; [e setVertexBuffer:terr offset:0 atIndex:2]; [e setFragmentBuffer:terr offset:0 atIndex:2]; [e setFragmentBuffer:sky[cur] offset:0 atIndex:3]; [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:patchN indexType:MTLIndexTypeUInt32 indexBuffer:patchIdx indexBufferOffset:0 instanceCount:ps.size()]; }
    static bool visible(const mat4& vp, vec3 a, vec3 b) { int o[5] = {0}; for (int k = 0; k < 8; k++) { vec4 p = vp * vec4(k & 1 ? b.x : a.x, k & 2 ? b.y : a.y, k & 4 ? b.z : a.z, 1); o[0] += p.x < -p.w; o[1] += p.x > p.w; o[2] += p.y < -p.w; o[3] += p.y > p.w; o[4] += p.w < 0; } for (int k = 0; k < 5; k++) if (o[k] == 8) return false; return true; }

#include "renderer_scene.inc"
#include "renderer_crags.inc"
#include "renderer_fluff.inc"
#include "renderer_frame.inc"
};
#include "renderer_window.inc"

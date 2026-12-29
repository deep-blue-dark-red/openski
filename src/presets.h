// presets.h - camera, sun and weather set-ups that recreate the reference photographs in examples/
#pragma once
#include "snowfx.h"
#include "structures.h"

struct PhotoPreset { const char *name, *file; int w, h; float x, z, agl, yaw, pitch, fov /* horizontal */; float sunAz, sunEl, aperture = 0; const char* world = "lakelouise"; };
static const PhotoPreset kPhotos[] = {
    {"corduroy", "ski-resort_lake-louise-mountain-resort_n4811-55892-1_raw", 1400, 933, -1560, 1003, .62f, 233.0f, 2.2f, 61, 128, 13},
    {"larch", "ski-resort_lake-louise-mountain-resort_n4811-55895-1_raw", 1400, 933, -360, -600, 2.1f, 231, -3.0f, 69, 140, 13},
    {"peaks", "ski0118_tra1_lakelouise_courtesyreubenkrabbe", 1400, 932, -1744, -3744, 4, 255.8f, -1.8f, 20, 150, 19, .02f},
    {"powder", "614690f2-ad38-44e8-891b-0220f5f57c31", 1200, 1200, -2160, -2800, .75f, 0, 0, 50, 112, 34, .006f},
    {"chair", "b12602ab2b568a91d9d2667d0c6eccef9d1e6ec2-6000x4000", 1400, 621, -900, 300, 9, 251, .6f, 24, 150, 24, .02f},
    {"crystal", "A-Beginners-Path-to-Progression-at-Kicking-Horse-5", 1400, 1050, -1285, 905, 45, 106, -13, 58, 150, 22, 0, "kickinghorse"},
    {"cpr", "Trent-26-HR", 1400, 930, 300, 880, 6, 274, -6, 71, 165, 26, 0, "kickinghorse"},
    {"ribs", "Trent-18-HR-e1558725668417", 1400, 812, -547, 344, 8, 120, -2, 60, 230, 30, 0, "kickinghorse"},
    {"cornice", "Trent-26-HR", 1400, 930, -1090, 712, 13, 222, 2, 70, 330, 25, 0, "kickinghorse"},
    {"dusk", "best-140120-2114", 1400, 933, 212, 1280, 14, 294, 7, 92, 245, -5.6f, 0, "kickinghorse"},
    {"heaven", "GettyImages-905763564-scaled", 1400, 933, -950, 1750, 6, 64, -3.4f, 46, 172, 20, 0, "whistlerblackcomb"},
    {"aerial", "aerial-whistler.jpg", 1350, 600, -5000, -8500, 1700, 146, -12, 65, 232, 4, 0, "whistlerblackcomb"},
    {"peak2peak", "peak2peak-gondola-whistler-blackcomb", 1400, 933, -560, 440, 62, 232, -6, 62, 190, 26, 0, "whistlerblackcomb"},
    {"rendezvous", "whistler-blackcomb-aerial-shot-matthew-sylvestre-medium.jpg;w=960", 1400, 933, 1527, -1578, 40, 65, -5, 38, 170, 30, 0, "whistlerblackcomb"},
    {"corbets", "03", 1400, 982, -172, -900, 4, 240.3f, 11.1f, 23.4f, 120, 26, 0, "jacksonhole"},
    {"tram", "jackson-hole-tram", 1400, 933, -1320, -313, 2, 29, -3, 66, 165, 30, 0, "jacksonhole"},
    {"couloir", "IMG_2772-960x1280", 960, 1280, -1100, -430, 1.8f, 251.5f, 33, 39, 150, 40, 0, "jacksonhole"},
    {"massif", "Jackson-Hole-Skier-1536x1024", 1400, 933, -90, -1010, 6, 243, 6.5f, 34, 135, 30, 0, "jacksonhole"},
    {"village", "" /* no photograph to compare with */, 1400, 933, 2300, 900, 40, 300, 2, 62, 135, 30, 0, "jacksonhole"},
    {"gate", "", 1400, 933, -1594, 152, 1.8f, 235, 4, 60, 135, 30, 0, "jacksonhole"},
    {"hidden", "Snowbird_Tram_at_Hidden_Peak", 1400, 1050, 375, 640, 5, 338, -4, 60, 200, 30, 0, "snowbirdandalta"},
    {"cirque", "", 1400, 933, 60, 60, 3, 165, 14, 66, 130, 35, 0, "snowbirdandalta"},
    {"basin", "", 1400, 933, 1150, 1150, 8, 300, 8, 70, 150, 35, 0, "snowbirdandalta"},
    {"lodge", "", 1400, 933, -560, -1900, 25, 130, 0, 70, 200, 30, 0, "snowbirdandalta"},
};
// The view behind the title: a place anyone who has skied there would know. The menu covers the left third, so the landmarks stand to the right of it.
struct Cover { const char *mountain /* part of its name */, *weather /* see photoWeather */; float x, z, agl, yaw, pitch, fov /* horizontal */, hour, ahead, aside /* where the skier stands, seen from the camera, in metres */, faces /* degrees off the view */; }; // skiing starts right there: it takes snow that goes down the way the skier faces, and room to turn
static const Cover kCovers[] = {
    {"Louise", "front", -250, -350, 2.5f, 206.5f, -4, 62, 9.7f, 10.5f, 5.2f, 24 /* between the trees */}, // the front side: Mount Temple, Fairview, and Mount Victoria above the lake
    {"Kicking Horse", "dusk", 201, 1289, 2.4f, 272, -3, 76, 18.3f, 7, 3.5f, -9 /* left of the rocks */}, // Terminator ridge at dusk: the lights of the Eagle's Eye, CPR Ridge, Blue Heaven
    {"Whistler", "coast", -1400, 1120, 2.4f, 58, -2, 74, 13.2f, 9, 1.7f, 8}, // beside the Roundhouse: the Peak 2 Peak setting out for Blackcomb, 7th Heaven and Blackcomb Peak
    {"Snowbird", "wasatch", 385, 640, 2.4f, 318, -3, 74, 14.2f, 9.5f, 2.6f, 9}, // Hidden Peak: a tram cabin coming up past the last tower, and Mount Superior across Little Cottonwood Canyon
    {"Jackson", "teton", -1040, -430, 2.4f, 238, 15.2f, 72, 9.9f, 9.5f, 2.6f, 93 /* across the slope: straight on is uphill */}, // Tensleep Bowl: Corbet's Couloir between its cliffs, and the tram passing over it
};
static const Cover* findCover(const std::string& mountain) { for (auto& c : kCovers) if (mountain.find(c.mountain) != std::string::npos) return &c; return nullptr; }
static vec3 dirAzEl(float az, float el) { float a = radians(az), e = radians(el); return {std::sin(a) * std::cos(e), std::sin(e), -std::cos(a) * std::cos(e)}; }
static const PhotoPreset* findPhoto(const std::string& n) { for (auto& p : kPhotos) if (n == p.name) return &p; return nullptr; }
static void photoWeather(const std::string& n, Weather& w, Look& l) {
    if (n == "corduroy") { w.treeSnow = .04f; w.rime = 0; w.freshSnow = 0; w.haze = .55f; w.cirrus = .22f; l.contrast = 1.22f; l.ev = -.45f; }
    else if (n == "larch") { w.treeSnow = .85f; w.rime = .7f; w.freshSnow = .16f; w.haze = .8f; w.cover = .46f; w.base = 2950; w.top = 4100; w.dens = 1; }
    else if (n == "peaks") { w.treeSnow = .25f; w.rime = .08f; w.haze = .45f; w.cover = .50f; w.base = 3050; w.top = 3900; w.vCover = .26f; w.vBase = 1600; w.vTop = 2000; w.vDens = .9f; l.contrast = 1.32f; l.ev = -.35f; l.warmth = .05f; }
    else if (n == "powder") { w.treeSnow = .75f; w.rime = .2f; w.freshSnow = .30f; w.haze = 2.2f; w.cirrus = .18f; w.vCover = .5f; w.vBase = 1600; w.vTop = 1900; w.vDens = .5f; l.ev = -.05f; }
    else if (n == "crystal") { w.treeSnow = .15f; w.rime = 0; w.freshSnow = .06f; w.haze = .7f; w.cover = .75f; w.base = 4200; w.top = 4800; w.dens = .35f; w.cirrus = .8f; }
    else if (n == "cpr" || n == "ribs" || n == "cornice") { w.treeSnow = .12f; w.rime = 0; w.freshSnow = .10f; w.haze = .5f; w.cirrus = .55f; }
    else if (n == "dusk") { w.treeSnow = .2f; w.rime = 0; w.freshSnow = .08f; w.haze = .5f; w.cirrus = .5f; l.ev = .5f; }
    else if (n == "peak2peak") { w.treeSnow = .7f; w.rime = .3f; w.freshSnow = .15f; w.haze = 1.8f; w.cover = .72f; w.base = 2050; w.top = 2900; w.dens = .7f; w.vCover = .35f; w.vBase = 1500; w.vTop = 1800; w.vDens = .3f; }
    else if (n == "heaven" || n == "rendezvous" || n == "coast") { w.treeSnow = .28f; w.rime = .06f; w.freshSnow = .10f; w.haze = .6f; w.cirrus = .12f; }
    else if (n == "corbets" || n == "tram" || n == "couloir" || n == "massif" || n == "village" || n == "gate" || n == "teton" || n == "hidden" || n == "cirque" || n == "basin" || n == "lodge" || n == "wasatch") { w.treeSnow = .5f; w.rime = .15f; w.freshSnow = .12f; w.haze = .6f; w.cirrus = .3f; if (n == "teton") w.freshSnow = .05f; if (n == "tram") { w.haze = 1.2f; w.cover = .72f; w.base = 3350; w.top = 4300; w.dens = .7f; } }
    else if (n == "aerial") { w.treeSnow = .35f; w.rime = .2f; w.freshSnow = .08f; w.haze = .5f; w.cirrus = .3f; l.ev = .3f; }
    else if (n == "front") { w.treeSnow = .85f; w.rime = .45f; w.freshSnow = .12f; w.haze = .55f; w.cover = .28f; w.base = 3900; w.top = 4700; w.dens = .8f; w.cirrus = .3f; }
    else if (n == "chair") { w.treeSnow = .5f; w.rime = .2f; w.haze = 1.3f; w.cover = .80f; w.base = 2850; w.top = 4300; w.dens = .9f; w.cirrus = .5f; } }
static void photoCamera(const PhotoPreset& p, const World& w, Scene& s) {
    float y = radians(p.yaw), q = radians(p.pitch); s.cam.pos = vec3(p.x, w.surface(p.x, p.z, 0) + p.agl, p.z); s.cam.fwd = vec3(std::sin(y) * std::cos(q), std::sin(q), -std::cos(y) * std::cos(q)); s.cam.up = vec3(0, 1, 0); s.cam.fovy = 2 * std::atan(std::tan(radians(p.fov) / 2) * p.h / p.w); s.sun = dirAzEl(p.sunAz, p.sunEl); s.focusPoint = s.cam.pos + s.cam.fwd * 12.f; s.cut = true; }
static mat4 skiFrame(vec3 at, vec3 fwd, vec3 up, float edge) { vec3 f = normalize(reject(fwd, up)), x = normalize(cross(f, up)); vec3 y = rotateAbout(up, f, edge); x = normalize(cross(f, y)); return mat4::basis(x, y, -f, at); }

// presets.h - camera, sun and weather set-ups that recreate the reference photographs in examples/lakelouise
#pragma once
#include "snowfx.h"
#include "structures.h"

struct PhotoPreset { const char *name, *file; int w, h; float x, z, agl, yaw, pitch, fov /* horizontal */; float sunAz, sunEl, aperture = 0; };
static const PhotoPreset kPhotos[] = {
    {"corduroy", "ski-resort_lake-louise-mountain-resort_n4811-55892-1_raw", 1400, 933, -1560, 1003, .62f, 233.0f, 2.2f, 61, 128, 13},
    {"larch", "ski-resort_lake-louise-mountain-resort_n4811-55895-1_raw", 1400, 933, -360, -600, 2.1f, 231, -3.0f, 69, 140, 13},
    {"peaks", "ski0118_tra1_lakelouise_courtesyreubenkrabbe", 1400, 932, -1744, -3744, 4, 255.8f, -1.8f, 20, 150, 19, .02f},
    {"powder", "614690f2-ad38-44e8-891b-0220f5f57c31", 1200, 1200, -2160, -2800, .75f, 0, 0, 50, 112, 34, .006f},
    {"chair", "b12602ab2b568a91d9d2667d0c6eccef9d1e6ec2-6000x4000", 1400, 621, -900, 300, 9, 251, .6f, 24, 150, 24, .02f},
};
static vec3 dirAzEl(float az, float el) { float a = radians(az), e = radians(el); return {std::sin(a) * std::cos(e), std::sin(e), -std::cos(a) * std::cos(e)}; }
static const PhotoPreset* findPhoto(const std::string& n) { for (auto& p : kPhotos) if (n == p.name) return &p; return nullptr; }
static void photoWeather(const std::string& n, Weather& w, Look& l) {
    if (n == "corduroy") { w.treeSnow = .04f; w.rime = 0; w.freshSnow = 0; w.haze = .55f; w.cirrus = .22f; l.contrast = 1.22f; l.ev = -.45f; }
    else if (n == "larch") { w.treeSnow = .85f; w.rime = .7f; w.freshSnow = .16f; w.haze = .8f; w.cover = .46f; w.base = 2950; w.top = 4100; w.dens = 1; }
    else if (n == "peaks") { w.treeSnow = .25f; w.rime = .08f; w.haze = .45f; w.cover = .50f; w.base = 3050; w.top = 3900; w.vCover = .26f; w.vBase = 1600; w.vTop = 2000; w.vDens = .9f; l.contrast = 1.32f; l.ev = -.35f; l.warmth = .05f; }
    else if (n == "powder") { w.treeSnow = .75f; w.rime = .2f; w.freshSnow = .30f; w.haze = 2.2f; w.cirrus = .18f; w.vCover = .5f; w.vBase = 1600; w.vTop = 1900; w.vDens = .5f; l.ev = -.05f; }
    else if (n == "chair") { w.treeSnow = .5f; w.rime = .2f; w.haze = 1.3f; w.cover = .80f; w.base = 2850; w.top = 4300; w.dens = .9f; w.cirrus = .5f; } }
static void photoCamera(const PhotoPreset& p, const World& w, Scene& s) {
    float y = radians(p.yaw), q = radians(p.pitch); s.cam.pos = vec3(p.x, w.surface(p.x, p.z, 0) + p.agl, p.z); s.cam.fwd = vec3(std::sin(y) * std::cos(q), std::sin(q), -std::cos(y) * std::cos(q)); s.cam.up = vec3(0, 1, 0); s.cam.fovy = 2 * std::atan(std::tan(radians(p.fov) / 2) * p.h / p.w); s.sun = dirAzEl(p.sunAz, p.sunEl); s.focusPoint = s.cam.pos + s.cam.fwd * 12.f; s.cut = true; }
static mat4 skiFrame(vec3 at, vec3 fwd, vec3 up, float edge) { vec3 f = normalize(reject(fwd, up)), x = normalize(cross(f, up)); vec3 y = rotateAbout(up, f, edge); x = normalize(cross(f, y)); return mat4::basis(x, y, -f, at); }

# OpenSki

A ski simulator for Apple silicon, built on open terrain data. The first mountain is Lake Louise: real relief, 134 named runs, 10 rideable chairlifts and gondolas, and about four million trees placed where the 1 m canopy data says they stand.

## Build and run

macOS 15 or later on Apple silicon, with Apple's command line tools. Nothing else to install.

```
clang++ -std=c++17 -O2 openski.cpp src/render/renderer.mm -fobjc-arc -o openski -framework Cocoa -framework Metal -framework MetalFX -framework QuartzCore -framework CoreText -framework CoreGraphics -framework AudioToolbox
./openski
```

`--scale 0.3..1` sets the internal resolution before MetalFX upscaling (default 0.5).

## Playing

Every named run is timed as soon as you ski into it. Finish it for a medal, then press **R** to go again against the ghost of your best time, or **L** to be put on a lift back up. Races add a countdown and gates. Airs, spins, clean carves and near misses build a style chain that a fall wipes out. Three goals are always active, and progress is saved in `~/Library/Application Support/OpenSki`.

| Key | |
|---|---|
| A D / arrows | lean and turn |
| W | tuck; skate when slow or on the flat |
| Shift | skate: hold for a rhythm, tap for a single push |
| S | wedge when slow, hockey stop when fast |
| Space | hold and release to jump; get up; skip a lift ride |
| A D, W S in the air | spin, flip |
| R, L, E | run again, back to a lift, board the lift you are at |
| C, mouse drag | camera (chase, close, goggles, drone), look around |
| M, Tab | trail map, goals |
| 1-6, [ ] | weather, time of day |
| G, U, K, F, Esc | autopilot, hide display, save picture, full screen, pause |

## Other resorts

```
./openski --import "Alta Ski Area"                                  # by its OpenStreetMap name
./openski --import "Zermatt" --center 45.990,7.735 --radius 3.5     # by position (radius up to 5 km)
./openski --import "My hill" --center LAT,LON --dem survey.tif      # with your own GeoTIFF terrain
./openski --world data/altaskiarea.osk
```

Imports take 5 to 30 seconds; downloads are cached in `~/Library/Caches/ski-terrain-importer`.

| Data | Source |
|---|---|
| Terrain | HRDEM lidar and MRDEM-30 (Canada), USGS 3DEP 1/3" (USA), Copernicus GLO-30 (elsewhere) |
| Trees | Meta / WRI 1 m canopy height |
| Land cover | ESA WorldCover 10 m |
| Pistes, lifts, buildings, roads, peaks | OpenStreetMap |

Lake Louise has no public lidar, so its terrain is the 30 m model with finer relief added procedurally.

## How it works

- **Snow and skis** (`src/physics.h`): 2 kHz simulation. Each ski is sampled at 17 points against a layered snowpack that compacts, planes and shears. Carving and skidding both come out of slip along the bent sidecut. The skier is an inverted pendulum on two legs of limited strength, with an expert's timing: a turn bites about 0.3 s after the key and reverses as quickly.
- **Falls**: a 13-joint body at 960 Hz with inelastic contact. Skis release above 20 km/h.
- **Rendering** (`src/render`): Metal. Geometry-clipmap terrain, physically based sky, ray-marched clouds and valley fog, heightfield sun shadows, GPU-culled trees with baked impostors, carved ski tracks, MetalFX upscaling.

## Checking changes

```
./openski --handling           # turn radius, stopping, carving, skating, and the delay from key press to turn
tools/check.sh                 # handling rig, 24 racing bots, 24 falls, then a scripted play-through
./openski --tour               # times eight demanding scenes against the 60 fps budget
./openski --photo larch chair  # high-quality stills: corduroy larch peaks powder chair
```

## Data licences

MRDEM/HRDEM: Natural Resources Canada, Open Government Licence - Canada. 3DEP: U.S. Geological Survey, public domain. Copernicus DEM GLO-30: (c) DLR e.V. 2010-2014 and Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA. Canopy height: (c) Meta and World Resources Institute, CC BY 4.0. WorldCover: (c) ESA WorldCover project 2021, CC BY 4.0. Map data: (c) OpenStreetMap contributors, ODbL 1.0.

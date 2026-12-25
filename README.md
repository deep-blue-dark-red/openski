# OpenSki

A ski simulator for Apple silicon, built on open terrain data. The first mountain is Lake Louise: real relief, 134 named runs, 10 rideable chairlifts and gondolas, and about four million trees placed where the 1 m canopy data says they stand. Days and nights pass, sixty other skiers go about their own day, and loose snow behaves like a fluid, from the dust behind your skis to small avalanches.

## Build and run

macOS 15 or later on Apple silicon, with Apple's command line tools. Nothing else to install.

```
clang++ -std=c++17 -O2 openski.cpp src/render/renderer.mm -fobjc-arc -o openski -framework Cocoa -framework Metal -framework MetalFX -framework QuartzCore -framework CoreText -framework CoreGraphics -framework AudioToolbox
./openski
```

`--scale 0.3..1` sets the internal resolution before MetalFX upscaling (default 0.5).

## Playing

Every named run is timed as soon as you ski into it. Finish it for a medal, then press **R** to go again against the ghost of your best time, or **L** to be put on a lift back up. Races add a countdown and gates. Airs, spins, clean carves and near misses build a style chain that a fall wipes out. Three goals are always active.

Progress is saved in `~/Library/Application Support/OpenSki`. The file ending in `-people.txt` holds the clock and the other skiers; delete it while the game is closed to start them afresh.

### Day and night

The clock runs ten times as fast as you ski, so a day and a night take 2.4 hours. The sun, the moon with its phases, and the stars move as they do over the real place. After dark you have a headlamp, and lodges and lift stations are lit. `[` and `]` turn the clock back and forward.

### Other skiers

Sixty regulars live on the mountain, each with a name, a pace and a taste in runs. They arrive in the morning, ride the lifts, ski, rest, and go home after the lifts close at 16:00 (you can ride at any hour). They carry on while you are elsewhere, and the next time you play they are where you left them. Close by, you see their names, what they are doing and how often you have met; on the maps they are dots.

### Snow

Every turn throws powder that billows, hangs and drifts on the wind, even from a groomed run. Heavier snow runs downhill beside your tracks in thin streams, and strong wind lifts ribbons of it off the ground.

Deep snow on steep ground can also slide. In Valley inversion, Snowing and Storm weather, slopes above about 25 degrees that are not groomed, which means most black runs, can let go in small avalanches as you ski them. A slide pushes you along and a deep one takes you off your feet, so keep moving. The scars and debris stay until you quit.

### Controls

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
| 1-6 | weather: Bluebird, Broken cloud, Valley inversion, Overcast, Snowing, Storm |
| [ ] | turn the clock back, forward |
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
- **Slides** (`src/powder.h`): snow is held by friction and cohesion until a ski overloads it; the crack spreads from cell to cell, and the released snow runs as a depth-averaged granular flow (0.3 m grid, Coulomb friction with Voellmy drag) that picks up and drops snow, pushes skiers, raises a powder cloud and leaves its track. Only disturbed ground is stored.
- **Powder in the air** (`src/render/fluff.metal`): the air around the skier is simulated on the GPU as an incompressible fluid, on a 16 m grid of 12.5 cm cells inside a 38 m grid of 60 cm cells, both following the skier. Skis, bodies, falls, slides and wind stir it. It carries fine dust, which hangs and drifts in clouds, and heavier snow, which sinks and runs downhill in thin streams. Wind picks up loose snow in ribbons. The clouds are lit through their own depth and cast shadows. Beyond the grids, sprites stand in.
- **People** (`src/people.h`): ways down are worked out from the mapped runs and lifts. Near you the regulars are full physical skiers; farther away they follow the same lines without the physics.
- **Rendering** (`src/render`): Metal. Geometry-clipmap terrain, physically based sky lit by sun or moon, stars, ray-marched clouds and valley fog, heightfield shadows, GPU-culled trees with baked impostors, carved ski tracks, MetalFX upscaling.

## Checking changes

`tools/check.sh` builds, then runs everything in the first list below and prints only a summary and what went wrong. `SKIP_LOOP=1 tools/check.sh` leaves out the last two, which use the graphics card.

```
./openski --handling           # turn radius, stopping, carving, skating, and the delay from key press to turn
./openski --bots 24            # racing bots on 24 courses: times, medals, and the cause of every fall
./openski --falls              # 24 falls: a falling body never gains energy, slides and stops
./openski --slides             # slides on smooth slopes: what lets go, how far it runs, that no snow is lost
./openski --people             # a day in the life of the other skiers, and their save file
./openski --selftest           # a scripted play-through: menus, race, lift, falls, night
./openski --fluffstrip         # powder in the air; fails if the fluid misbehaves
```

These measure or draw something to look at. Pictures go to `build/`, or to the folder given with `--out`.

```
./openski --slides mountain    # the black runs of the resort, with and without moving snow
./openski --tour               # times eight demanding scenes against the 60 fps budget
./openski --photo larch chair  # high-quality stills: corduroy larch peaks powder chair
./openski --daystrip           # one view through a day and a night (--weather 0..5, --day 1..365)
./openski --slidestrip         # one slide from release to rest (--hour H, --cam 0 for the player's view)
./openski --fluffstrip --only "wind night"   # or groomed dusting powder stop streams sluff backlit
```

Run one that draws at a time: several at once can bring the machine to a halt.

## Data licences

MRDEM/HRDEM: Natural Resources Canada, Open Government Licence - Canada. 3DEP: U.S. Geological Survey, public domain. Copernicus DEM GLO-30: (c) DLR e.V. 2010-2014 and Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA. Canopy height: (c) Meta and World Resources Institute, CC BY 4.0. WorldCover: (c) ESA WorldCover project 2021, CC BY 4.0. Map data: (c) OpenStreetMap contributors, ODbL 1.0.

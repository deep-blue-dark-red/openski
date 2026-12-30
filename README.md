# OpenSki

![Lake Louise](images/larch.jpg)

A ski simulator for Apple silicon, built on open terrain data. Five mountains are included, and the menu travels between them:

- **Lake Louise**: 134 named runs, 10 rideable chairlifts and gondolas, and about four million trees placed where the 1 m canopy data says they stand.
- **Kicking Horse**: 115 named runs, most of them the chutes that drop off its ridges, 4 rideable lifts, and ground and trees measured by lidar.
- **Whistler Blackcomb**: both mountains, 371 named runs, 23 rideable lifts, five million trees, and the Peak 2 Peak Gondola, which crosses between them on ropes 434 m above the valley.
- **Jackson Hole**: 141 named runs from Rendezvous Bowl to Teewinot, with Corbet's Couloir and the Hobacks among them, 14 rideable lifts, and ground, trees and the roofs of Teton Village measured by lidar. Boards name the runs where they start, gates lead out through the boundary ropes, and on the way up you can read who the runs are named after. The Aerial Tram climbs 1,245 m to the summit with one red cabin while the other comes down.
- **Snowbird and Alta**: 250 named runs and 18 rideable lifts, from Gad Valley over Hidden Peak to Mineral Basin and across the ridge into Alta, all on ground measured by lidar. A red and a blue tram cabin pass each other above the Cirque, Chip's Run winds down from the summit to the village, and the Cliff Lodge stands at its true height.

Days and nights pass, sixty other skiers go about their own day, and loose snow behaves like a fluid, from the dust behind your skis to avalanches that take a whole slope.

<table>
  <tr>
    <td><img src="images/crystal.jpg" alt="Kicking Horse"><br><sub>Kicking Horse — Eagle's Eye and Terminator Ridge</sub></td>
    <td><img src="images/heaven.jpg" alt="Whistler Blackcomb"><br><sub>Whistler Blackcomb — Whistler from 7th Heaven</sub></td>
  </tr>
  <tr>
    <td><img src="images/peak2peak.jpg" alt="Peak 2 Peak Gondola"><br><sub>Whistler Blackcomb — Peak 2 Peak Gondola</sub></td>
    <td><img src="images/corduroy.jpg" alt="Lake Louise corduroy and gondola"><br><sub>Lake Louise — groomed corduroy and gondola</sub></td>
  </tr>
  <tr>
    <td><img src="images/corbets.jpg" alt="Corbet's Couloir and the Aerial Tram"><br><sub>Jackson Hole — Corbet's Couloir and the Aerial Tram</sub></td>
    <td><img src="images/tram.jpg" alt="The Aerial Tram from the lip of Corbet's Couloir"><br><sub>Jackson Hole — the Aerial Tram from the lip of Corbet's</sub></td>
  </tr>
  <tr>
    <td><img src="images/village.jpg" alt="Teton Village below Rendezvous Mountain"><br><sub>Jackson Hole — Teton Village below Rendezvous Mountain</sub></td>
    <td><img src="images/gate.jpg" alt="A backcountry gate in the boundary rope"><br><sub>Jackson Hole — the way out to Rock Springs Bowl</sub></td>
  </tr>
  <tr>
    <td><img src="images/hidden.jpg" alt="The Aerial Tram below Hidden Peak"><br><sub>Snowbird and Alta — the Aerial Tram below Hidden Peak, and Mount Superior</sub></td>
    <td><img src="images/lodge.jpg" alt="The Cliff Lodge below Mount Baldy"><br><sub>Snowbird and Alta — the Cliff Lodge below Mount Baldy</sub></td>
  </tr>
</table>

## Licence

Please read [LICENCE.md](LICENCE.md): OpenSki has a non-standard, restrictive licence.

## Install

macOS 15 or later on Apple silicon.

```
brew install deep-blue-dark-red/tap/openski
openski
```

This is one program with the five mountains inside, about 290 MB. It can be started from any folder. `brew upgrade openski` fetches a newer version, and `openski --mountains` lists the mountains and the sources of their data.

It comes as `OpenSki.app`. To start it from the Applications folder as well:

```
ln -sfn "$(brew --prefix openski)/OpenSki.app" /Applications/OpenSki.app
```

## Build and run

With Apple's command line tools and nothing else, in a checkout of this repository:

```
clang++ -std=c++17 -O2 openski.cpp src/render/renderer.mm -fobjc-arc -o openski -framework Cocoa -framework Metal -framework MetalFX -framework QuartzCore -framework CoreText -framework CoreGraphics -framework AudioToolbox
./openski
```

`--world kickinghorse`, `--world whistlerblackcomb`, `--world jacksonhole` or `--world snowbirdandalta` starts at another mountain. `--scale 0.3..1` sets the internal resolution before MetalFX upscaling (default 0.5).

## Playing

Every named run is timed as soon as you ski into it. Finish it for a medal, then press **R** to go again against the ghost of your best time, or **L** to be put on a lift back up. Races add a countdown and gates. Gondolas with a middle station carry on through it unless you press **Space** to get off, and the Peak 2 Peak can be ridden from either end. An aerial tram has only two cabins, but you never have to wait for one. Airs, spins, clean carves and near misses build a style chain that a fall wipes out. Three goals are always active.

**Ski** goes on from the title picture: you stand where the skier in it stands, at that hour and in that weather, until you press a key. Each start is a new day if it was later than that when you stopped. Kicking Horse opens at dusk, so it soon gets dark there; `]` turns the clock on to the morning.

Progress is saved in `~/Library/Application Support/OpenSki`. The file ending in `-people.txt` holds the clock and the other skiers; delete it while the game is closed to start them afresh.

![Bubble chairlift at Lake Louise](images/chair.jpg)

### Day and night

The clock runs ten times as fast as you ski, so a day and a night take 2.4 hours. The sun, the moon with its phases, and the stars move as they do over the real place. After dark you have a headlamp, and lodges and lift stations are lit. `[` and `]` turn the clock back and forward.

![Dusk over Kicking Horse](images/dusk.jpg)

### Other skiers

Sixty regulars live on the mountain, each with a name, a pace and a taste in runs. They arrive in the morning, ride the lifts, ski, rest, and go home after the lifts close at 16:00 (you can ride at any hour). They carry on while you are elsewhere, and the next time you play they are where you left them. Close by, you see their names, what they are doing and how often you have met; on the maps they are dots.

### Snow

Every turn throws powder that billows, hangs and drifts on the wind, even from a groomed run. Heavier snow runs downhill beside your tracks in thin streams, and strong wind lifts ribbons of it off the ground.

<img src="images/powder.jpg" alt="Powder turn above valley fog at Lake Louise" width="560">

Deep snow on steep ground can also slide. In Valley inversion, Snowing and Storm weather, slopes above about 25 degrees that are not groomed, which means most black runs, can let go as you ski them. Most slides are small. Where deep snow lies on one unbroken weak layer, the crack runs on and a whole slope goes: up to about 2,000 cubic metres, under a cloud of powder. That happens mostly in Storm weather. A slide pushes you along and a deep one takes you off your feet, so ski out to the side and keep moving. The scars and debris stay until you quit.

Rarely, a whole bowl breaks away: tens to hundreds of thousands of cubic metres, at up to 180 km/h, for a kilometre or two. It leaves a wall of snow where it broke, flattens the forest in its way and pushes a cloud of powder ahead that can stand 100 m high and hangs in the valley for minutes. If you set one off, you have a few seconds while the slab still carries you. The blast of the cloud alone can knock you over. In snowy weather one goes by itself now and then, somewhere in the distance but never above you.

To trigger an avalanche yourself with dynamite, open **Cheats** in the menu, enable **Avalanches**, and press **B** to set off the slope you are looking at — ideally while parafoiling (with **Parachute** enabled) so you can watch the whole slope come down from above.

![Massive avalanche down Jackson Hole seen while parafoiling](images/avalanche.jpg)

### Rock and cornices

Cliffs, ribs and loose outcrops are solid. Skis scrape over the low edge of a rock; ski into a bigger one at more than about 17 km/h and you fall. Named runs always have a clear way down between them.

Cornices hang over the lee side of the ridges. You can ski out onto the roof and off the lip. Where a named run drops in, the lip has been skied down to a small step.

<table>
  <tr>
    <td><img src="images/ribs.jpg" alt="Rock ribs at Kicking Horse"><br><sub>Purcell slate ribs and chutes — Kicking Horse</sub></td>
    <td><img src="images/cornice.jpg" alt="Cornice and slate outcrops at Kicking Horse"><br><sub>Overhanging cornice and slate outcrops — Kicking Horse</sub></td>
  </tr>
</table>

### Cheats

**Cheats** in the menu has four switches. They stay on until you quit, also when you travel to another mountain. While one is on nothing counts: no best times, medals, goals or points.

- **Huge air**: jumps throw you about 8 m up, lips throw you further than they should, and your legs take any landing. You can still land sideways and fall.
- **Parachute**: press **Space** in the air, or just after a jump, to open a parafoil. **A** and **D** turn, **W** or the up arrow tips the sail over its nose: it shoots ahead, from 40 to 70 km/h within a second, and then dives at up to about 120 km/h (let go to swoop up again), **S** brakes and brings you down to land, and **Space** lets go of it again. It is carried by the air: up where the wind meets a slope, up in the thermals over rock and slopes in the sun, down in the lee. Take your hands off for a few seconds and it looks for rising air by itself. Green arrows show the nearest columns, and ice crystals drift with the air around you.
- **No fall**: whatever would have been a fall becomes a hop. You bounce over rocks and slip round trees.
- **Avalanches**: press **B** to trigger an avalanche with dynamite on the slope you look at, in any weather — ideally while parafoiling (with **Parachute** on) for the best view. The slope has to be steep and open; if it is not, the nearest one that can slide goes.

### Controls

| Key | |
|---|---|
| A D / arrows | lean and turn |
| W | tuck; skate when slow or on the flat |
| Shift | skate: hold for a rhythm, tap for a single push |
| S | wedge when slow, hockey stop when fast |
| Space | hold and release to jump; get up; skip a lift ride |
| A D, W S in the air | spin, flip |
| Space in the air | open or let go of the parafoil (with the Parachute cheat) |
| B | trigger an avalanche with dynamite on the slope you look at (with the Avalanches cheat) |
| R, L, E | run again, back to a lift, board the lift you are at |
| C, mouse drag | camera (chase, close, goggles, drone), look around |
| M, Tab | trail map, goals |
| 1-7 | weather: Bluebird, Broken cloud, Valley inversion, Overcast, Snowing, Storm, and Today, as in the title picture |
| [ ] | turn the clock back, forward |
| G, U, K, F, Esc | autopilot, hide display, save picture, full screen, pause |

## Other resorts

```
./openski --import "Alta Ski Area"                                  # by its OpenStreetMap name
./openski --import "Zermatt" --center 45.990,7.735 --radius 3.5     # by position (radius up to 5 km)
./openski --import "My hill" --center LAT,LON --dem survey.tif      # with your own GeoTIFF terrain
./openski --world data/altaskiarea.osk
```

Everything in `data/` appears under Mountain in the menu. The installed program keeps its imports in `~/Library/Application Support/OpenSki/mountains` instead, and one with the same name as a mountain inside it takes that one's place. Imports take 5 to 60 seconds; downloads are cached in `~/Library/Caches/ski-terrain-importer`.

| Data | Source |
|---|---|
| Terrain | HRDEM 2 m lidar and MRDEM-30 (Canada), USGS 3DEP 1 m lidar and 1/3" (USA), Copernicus GLO-30 (elsewhere) |
| Trees | HRDEM lidar (Canada) and 3DEP lidar points (USA, see below), where there are some; Meta / WRI 1 m canopy height elsewhere |
| Land cover | ESA WorldCover 10 m |
| Pistes, lifts, buildings, roads, peaks | OpenStreetMap |

Lake Louise has no public lidar, and Whistler Blackcomb has it only in the valley, so their terrain is the 30 m model with finer relief added procedurally: ribs and couloirs on the steep faces, and a couloir along every steep named chute. Where there is lidar it is kept at 2.5 m and used as it is, except that snow fills the small hollows (not on cliffs) and groomers level the pistes. The rock and the cornices are invented on all five mountains, in the places where the shape of the ground calls for them.

In the USA the ground comes from the 1 m lidar surveys by itself, but the trees are only published as billions of points. The same points have hit the roofs, so there houses get their true heights as well. `tools/canopy.py` (it needs [uv](https://docs.astral.sh/uv/)) finds the treetops in them, and the import takes the result:

```
alias canopy='uv run --with rasterio --with "laspy[lazrs]" --with pyproj python -I tools/canopy.py'
canopy 43.595 -110.85 4.2          # the surveys, and how much of the 8.4 km square each one covers
canopy 43.595 -110.85 4.2 treetops.tif WY_GrandTetonNP_1_D22 WY_NConverse_5_2020 WY_NConverse_3_2020     # about 2 GB to download
./openski --import "Jackson Hole" --center 43.593,-110.852 --radius 4.4 --surface treetops.tif

canopy 40.567 -111.65 4.4 snowbird.tif NV_USFSR4_2_D23 USGS_LPC_UT_Central_QL1_B1_2018_LAS_2019     # about 1 GB
./openski --import "Snowbird and Alta" --center 40.567,-111.650 --radius 4.2 --surface snowbird.tif
```

### Runs that the map lacks or misnames

OpenStreetMap has few of the chutes at Kicking Horse. `data/kickinghorse.runs` adds them, and an import picks up `data/NAME.runs` by itself (or `--runs FILE`):

```
name  WAY  Stellar Jay                                        # name an OpenStreetMap line, or - to take its name away
grade WAY  advanced                                           # easy, intermediate, advanced or expert
rename Peak to Creek - Upper = Peak to Creek                  # every line of that name; pieces with one name become one run
trace expert  51.2759,-117.0774  51.2787,-117.0787  Golden Spike   # a run from here to there, down the measured ground
skip  WAY                                                     # leave a line out that the measured ground shows to be wrong
track South Pass Traverse                                     # a cat track: narrow, and cut level into the slope
building 40.561093,-111.644992 40.561093,-111.644838 40.560715,-111.644886  The Summit   # a house that the map lacks, by its corners
note  Corbet's Couloir = Barry Corbet saw it on a climb ...   # to read on the way up and in the list of runs; these runs come first as goals
sign  gate 43.5916,-110.8718 235 ROCK SPRINGS BOWL / ...      # board, warning or gate, read by someone who looks along that bearing
rope  43.5970,-110.8713 43.5967,-110.8720 ...                 # a boundary rope on poles
detail boards                                                 # names on boards at every run and lift; also: cars (parked), carpets (for beginners)
```

The names and their order along each ridge are from the resort's trail map. The lines are not: each is traced down the lidar from a start spaced along the crest, so a chute can be some tens of metres from the real one. This is a game map, not one to ski by. `data/whistlerblackcomb.runs` only corrects names: OpenStreetMap has the runs, but splits some of them. `data/jacksonhole.runs` does that too, moves two lines off the cliffs, adds four runs, and carries nine short chutes on into the bowls below them so that they can be timed. Its ropes and gates stand where the trail map shows the boundary, give or take some ten metres. `data/snowbirdandalta.runs` gives pieces of summer roads the names they have on the winter map, adds five runs, takes two chutes off the cliffs, and adds the restaurant on Hidden Peak, the Cliff Lodge and Alta Lodge, outlined from the lidar. To rebuild the mountains, in a checkout (Jackson Hole, and Snowbird and Alta, are above):

```
./openski --import "Kicking Horse" --center 51.2848248,-117.0726709 --radius 4.8
./openski --import "Whistler Blackcomb" --center 50.0806,-122.9261 --radius 5
```

## How it works

- **Snow and skis** (`src/physics.h`): 2 kHz simulation. Each ski is sampled at 17 points against a layered snowpack that compacts, planes and shears. Carving and skidding both come out of slip along the bent sidecut. The skier is an inverted pendulum on two legs of limited strength, with an expert's timing: a turn bites about 0.3 s after the key and reverses as quickly. The legs fold over crests and reach into hollows seen about half a second ahead, so the body stays quiet and the skis stay on the snow; a landing is spread over all the bend the knees have. In powder the skis ride higher the faster they go.
- **Snow surface** (`relief` in `src/world.h`, `src/render/terrain.metal`): drifts, chop and bumps are one function, which the skis feel and the shader draws. Bumps stand at fixed scattered places and only their shape turns with the slope. Corduroy follows the groomer's path; its ridges and their shade are averaged over what each pixel covers, by formula, so that they fade out with distance instead of making patterns.
- **Falls**: a 13-joint body at 960 Hz with inelastic contact. Skis release above 20 km/h.
- **Slides** (`src/powder.h`): snow is held by friction and cohesion until a ski overloads it; the crack spreads from cell to cell, far where the slab is deep and the weak layer unbroken, and the released snow runs as a depth-averaged granular flow (0.3 m grid, Coulomb friction with Voellmy drag, both lower in deep fast flows) that picks up and drops snow, pushes skiers, tears the air along with it and leaves its track. Only disturbed ground is stored.
- **Big avalanches** (`src/avalanche.h`, `src/render/avalanche.metal`): too much snow for cells of 0.3 m, so what happens inside a 4.8 m cell is described by averages over its depth, as in the models behind hazard maps. Two layers, each with its own mass and momentum: a dense core with Coulomb friction and Voellmy drag, which tears up the snow it runs over, and a powder cloud that the core throws up, that runs down under its own weight, swallows air, climbs the far side and settles. A step can be as long as a frame, so a kilometre of avalanche costs about 1 ms. The solver gives the cloud its height, density and speed; the billows are noise that travels with it. The friction and the rate at which powder is thrown up are set by hand, so that speed and reach come out in the usual range for avalanches of this size. They are not fitted to any real one, so do not judge a real slope by them.
- **Rock and cornices** (`src/crags.h`, `src/render/cragmesh.h`): a map of how rocky each spot is comes from slope, ribs, sun and forest. There the surface is pushed outwards by broken blocks in four sizes, flattened along the beds: level grey limestone in the Rockies, rusty slate on edge in the Purcells, dark massive granite and greenstone on the coast, thick beds of tan limestone in the Tetons, brown quartzite dipping north-east in the Wasatch. Snow settles on the ledges. Cornices are traced along crests where gentle ground breaks to steep, larger on the side away from the west wind, and swept into a roof, a lip and a hollow. The meshes, from 12 cm to 4 m between vertices, are built by background threads around the camera; the physics uses the same functions.
- **Powder in the air** (`src/render/fluff.metal`): the air around the skier is simulated on the GPU as an incompressible fluid, on three nested grids that follow the skier: 16 m across in 12.5 cm cells, 38 m in 60 cm cells and 154 m in 2.4 m cells. Each takes from the next what crosses its border, and gives way to it gradually, so no edge shows. Skis, bodies, falls, slides and wind stir it. It carries fine dust, which hangs and drifts in clouds, and heavier snow, which sinks and runs downhill in thin streams. Wind picks up loose snow in ribbons. In a hard stop the skis throw a curtain of loose lumps ahead and upwards; the air slows them, they crumble into powder, and the skier brakes into it. A slide drives the air over it and sheds powder where it is fast and ragged. The clouds are lit through their own depth and cast shadows. Beyond the grids, sprites stand in.
- **People** (`src/people.h`): ways down are worked out from the mapped runs and lifts. Near you the regulars are full physical skiers; farther away they follow the same lines without the physics.
- **Rendering** (`src/render`): Metal. Geometry-clipmap terrain, physically based sky lit by sun or moon, stars, ray-marched clouds and valley fog, heightfield shadows, GPU-culled trees, carved ski tracks, MetalFX upscaling. A tree is a full mesh near by, a lighter one made of the same branches farther off, and beyond that a card with baked views of the full mesh, shaded by the same rules. While it changes from one to the next both are drawn, each in the pixels the other leaves out.
- **Houses and signs** (`src/village.h`): where roofs were measured, a house stands on its mapped footprint. The roof rises from the walls at one slope and is cut where two walls are equally far, which is where a builder puts ridges, hips and valleys. Letters are strokes, as if routed into the board.
- **Skier and lifts** (`src/skier.h`, `src/lifts.h`): the clothing, helmet, boots and bindings are distance functions, meshed once at start-up in three levels of detail; zips, seams, vents and ski graphics are drawn by the shader so that they stay sharp. Chairs, cabins, towers and terminals are built from bent tubes, turned wheels, padded boxes and drilled plates, also in three levels.

## Checking changes

`tools/check.sh` builds, then runs everything in the first list below and prints only a summary and what went wrong. `WORLD=kickinghorse tools/check.sh` does it on another mountain. `SKIP_LOOP=1 tools/check.sh` leaves out the last six, which use the graphics card.

```
./openski --handling           # turn radius, stopping, carving, skating, the delay from key press to turn, legs on rolls, powder
./openski --bots 24            # racing bots on 24 courses: times, medals, and the cause of every fall
./openski --falls              # 24 falls (or --falls 480): a falling body never gains energy, slides and stops
./openski --crags              # cornices can be skied off, rocks stop you, runs are clear of them, and what is drawn is what you hit
./openski --cheats             # huge air can be landed, no fall means none whatever the keys, the parafoil glides, shoots ahead, dives, turns at once, never flies backwards, climbs with the hands off and lands
./openski --avalanches         # whole bowls: how much goes, how far and how fast, that no snow is lost, that all of it stops, and that a frame has time for it
./openski --slides             # slides on smooth slopes: what lets go, how far it runs, that no snow is lost
./openski --people             # a day in the life of the other skiers, and their save file; an aerial tram, if there is one; whether any lift touches a house
./openski --selftest           # a scripted play-through: menus, race, lift, falls, night
./openski --fluffstrip         # powder in the air; fails if the fluid misbehaves
./openski --seams              # from above: fails if the edge of a powder grid shows in the picture (--only "calm breeze wind gale stop")
./openski --tracks             # stopping, creeping, pivoting, carving: fails if snow is pressed where no ski has been, or a ski leaves no mark (--only "stop creep pivot carve deepstop deepcreep deeppivot deepturns")
./openski --treepop            # how suddenly trees change from one model to the next; fails if it can be seen
./openski --travel             # to every mountain in data/ and back, by the menu, and from each title into the skiing; fails if the picture or the camera jumps (--legs 1: only to the next one, --plain: as on an imported mountain, which has no title picture)
```

These measure or draw something to look at. Pictures go to `build/`, or to the folder given with `--out`.

```
./openski --slides mountain    # the black runs of the resort, with and without moving snow
./openski --tour               # times nine demanding scenes against the 60 fps budget
./openski --photo larch chair  # high-quality stills: corduroy larch peaks powder chair, crystal cpr ribs cornice dusk, heaven aerial peak2peak rendezvous, corbets tram couloir massif village gate, hidden cirque basin lodge
./openski --turntable helmet   # a model by itself: skier helmet goggles chair bubble gondola cabin tram dock tower lattice terminal wing pack (no name: all of them)
./openski --cheatstrip         # huge air, a rock, the parafoil from its opening to the landing, and the page of cheats (--only "menu air rock open fly sail dash land")
./openski --daystrip           # one view through a day and a night (--weather 0..5, --day 1..365)
./openski --snowstrip          # the snow surface as the player sees it, groomed and not (--only "groomed ungroomed", or --run "Quasar,Piccolo" --at 0.35 --weather 0..5 --cam 0..3)
./openski --slidestrip         # one slide from release to rest (--hour H, --cam 0 for the player's view, 2 from far off, --least 400 for a big one, --full at the size of the game)
./openski --avalanchestrip     # a big one: --cam 0 from the valley, 1 beside its path, 2 as a skier in its way, 3 on it, 4 where it breaks, 5 where it ends (--bowl 0..11, --size M2, --when "5,15,30", --hour H, --weather 0..5)
./openski --fluffstrip --only "wind night"   # or groomed dusting powder stop brake streams sluff backlit
```

Run one that draws at a time: several at once can bring the machine to a halt.

## Releasing

`tools/release.sh 1.2.0` builds `OpenSki.app` and packs it. In `dist/` it leaves the app, the archive for the GitHub release and `openski.rb`, the formula for the Homebrew tap. It publishes nothing; the commands that do are printed at the end. The program in the app, `Contents/MacOS/openski`, has everything inside and also works by itself.

The app is not notarized, so macOS stops a copy that was downloaded with a browser. Homebrew's copy is not affected.

The icon is made from `icon.png`; after changing that, run `swift tools/icon.swift icon.png src/icon.icns`.

## Data licences

MRDEM/HRDEM: Natural Resources Canada, Open Government Licence - Canada. 3DEP: U.S. Geological Survey, public domain. Copernicus DEM GLO-30: (c) DLR e.V. 2010-2014 and Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA. Canopy height: (c) Meta and World Resources Institute, CC BY 4.0. WorldCover: (c) ESA WorldCover project 2021, CC BY 4.0. Map data: (c) OpenStreetMap contributors, ODbL 1.0.

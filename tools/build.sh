#!/bin/zsh
# Developer build: compiles the two translation units in parallel and only when their sources changed.
cd "${0:h}/.."; mkdir -p build; F=(-framework Cocoa -framework Metal -framework MetalFX -framework QuartzCore -framework CoreText -framework CoreGraphics -framework AudioToolbox)
stale() { [[ ! -f $1 ]] || [[ -n $(find openski.cpp src -newer $1 -type f | head -1) ]] }
( stale build/renderer.o && { clang++ -std=c++17 -O2 -fobjc-arc -c src/render/renderer.mm -o build/renderer.tmp.o && mv build/renderer.tmp.o build/renderer.o || touch build/failed } ) &
( stale build/openski.o && { clang++ -std=c++17 -O2 -c openski.cpp -o build/openski.tmp.o && mv build/openski.tmp.o build/openski.o || touch build/failed } ) & wait
if [[ -f build/failed ]]; then rm build/failed; exit 1; fi; clang++ build/openski.o build/renderer.o -o openski $F

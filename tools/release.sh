#!/bin/zsh
# release.sh VERSION : OpenSki.app, packed for Homebrew. Writes dist/OpenSki.app, dist/openski-macos-arm64-VERSION.tar.xz and dist/openski.rb, and publishes nothing.
# Its program has everything inside and also works alone: the mountains of data/ that git knows become sections of the segment __WORLDS (see openFile in src/core.h), which macOS reads in
# when they are used. The shaders and the icon are in every build.
set -e; cd "${0:h}/.."; V=${1#v}; [[ $V == <->.<->.<-> ]] || { echo "usage: tools/release.sh VERSION, as in 1.2.0"; exit 1; }
F=(-framework Cocoa -framework Metal -framework MetalFX -framework QuartzCore -framework CoreText -framework CoreGraphics -framework AudioToolbox); W=(); seen=()
for f in ${(f)"$(git ls-files 'data/*.osk')"}; do n=${${f:t:r}[1,16]}; (( ${seen[(Ie)$n]} )) && { echo "two mountains start with $n: a section name holds 16 letters"; exit 1; }; seen+=$n; W+=(-Wl,-sectcreate,__WORLDS,$n,$f); done
(( $#seen )) || { echo "no mountains in data/"; exit 1; }
rm -rf dist; N=openski-macos-arm64-$V; A=dist/OpenSki.app; mkdir -p $A/Contents/{MacOS,Resources}; B=$PWD/$A/Contents/MacOS/openski; O=(-std=c++17 -O2 -arch arm64 -mmacosx-version-min=15.0)
clang++ $O -DOPENSKI_VERSION="\"$V\"" -c openski.cpp -o dist/openski.o & a=$!; clang++ $O -fobjc-arc -c src/render/renderer.mm -o dist/renderer.o & b=$!; wait $a; wait $b
clang++ $O dist/openski.o dist/renderer.o -o $B $F $W -Wl,-segprot,__WORLDS,r,r; rm dist/*.o; cp src/icon.icns $A/Contents/Resources/OpenSki.icns
P=$A/Contents/Info.plist; plutil -create xml1 $P; p() { plutil -insert $1 $2 $3 $P; }
p CFBundleName -string OpenSki; p CFBundleDisplayName -string OpenSki; p CFBundleIdentifier -string io.github.deep-blue-dark-red.openski; p CFBundleExecutable -string openski; p CFBundleIconFile -string OpenSki; p CFBundlePackageType -string APPL
p CFBundleShortVersionString -string $V; p CFBundleVersion -string $V; p LSMinimumSystemVersion -string 15.0; p LSApplicationCategoryType -string public.app-category.sports-games; p LSSupportsGameMode -bool true; p NSHighResolutionCapable -bool true
codesign -f -s - $A 2>/dev/null; codesign --verify --strict $A # signed without an identity: runs where it is built or put by Homebrew, but macOS stops a copy downloaded with a browser
# it must find its mountains without the checkout around it
( cd /; [[ $($B --version) == "openski $V" ]] && (( $($B --mountains | grep -c -- '^[^ ].*(') >= $#seen )) ) || { echo "$B does not work by itself"; exit 1; }
mkdir dist/$N; cp -Rc $A dist/$N/; COPYFILE_DISABLE=1 tar -C dist --uid 0 --gid 0 -cf - $N | xz -T0 -6 > dist/$N.tar.xz; rm -r dist/$N; S=$(shasum -a 256 dist/$N.tar.xz | cut -d' ' -f1)
sed -e "s/@VERSION@/$V/g" -e "s/@SHA256@/$S/" tools/openski.rb.in > dist/openski.rb; du -sh dist/*
cat <<END

To publish, once this version is committed and pushed:
  gh release create v$V dist/$N.tar.xz --title "OpenSki $V" --generate-notes
  git clone git@github.com:deep-blue-dark-red/homebrew-tap.git build/tap 2>/dev/null || git -C build/tap pull
  mkdir -p build/tap/Formula && cp dist/openski.rb build/tap/Formula/ && git -C build/tap add Formula && git -C build/tap commit -m "openski $V" && git -C build/tap push
END

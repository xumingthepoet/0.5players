#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

case "${1:-dbg}" in
    dbg) flags=(-g -Og) ;;
    opt) flags=(-O2 -DNDEBUG) ;;
    *) echo 'Usage: ./build.sh [dbg|opt]' >&2; exit 2 ;;
esac

cache=.build/macos
raylib="$cache/raylib-5.5_macos"
archive="$raylib.tar.gz"
mkdir -p "$cache"
checksum=930c67b676963c6cffbd965814664523081ecbf3d30fc9df4211d0064aa6ba39
if [[ ! -f "$archive" ]] || ! echo "$checksum  $archive" | shasum -a 256 -c -; then
    curl -fL --retry 3 -o "$archive.part" \
        https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_macos.tar.gz
    echo "$checksum  $archive.part" | shasum -a 256 -c -
    mv "$archive.part" "$archive"
fi
tar -xzf "$archive" -C "$cache"

app=0.5players.app
resources="$app/Contents/Resources"
mkdir -p "$app/Contents/MacOS" "$resources/assets"
clang++ -std=c++20 -DMACOS_APP "${flags[@]}" -I "$raylib/include" main.cpp "$raylib/lib/libraylib.a" \
    -framework Cocoa -framework IOKit -framework OpenGL -framework CoreVideo \
    -o "$cache/0.5players"
mv "$cache/0.5players" "$app/Contents/MacOS/"
cp macos/Info.plist "$app/Contents/"
cp assets/{tiles.glb,walls.png,wires.png,level.bin,replays.bin} "$resources/assets/"
cp LICENSE "$resources/"
cp "$raylib/LICENSE" "$resources/raylib-LICENSE"
codesign --force --sign - "$app"
echo "Run with: open $app"

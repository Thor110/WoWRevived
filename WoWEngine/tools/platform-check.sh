#!/bin/bash
# (round 578, V034-PLAN.md 5.12) the Windows and macOS builds' usual breakages caught on Linux before a push:
#  1. every source compiled as Windows by MinGW (syntax only): windows.h's macros (near, far, min, max, ...) clashing
#     with names in the code, the failure the Windows CI hit from round 567 to 577
#  2. every source compiled by clang with its dangling-reference warnings, the failure the macOS CI hit (a check
#     holding into a temporary vector; GCC on Linux let it pass)
# Use: tools/platform-check.sh <a configured build folder, for generated/Version.h and SDL3's headers>
# Needs x86_64-w64-mingw32-g++ and clang++; prints what fails, ends 1 if anything did.
cd "$(dirname "$0")/.." || exit 2
build="${1:-../build}"
sdl="$(find "$build/_deps" -path '*include/SDL3/SDL.h' 2>/dev/null | head -1 | sed 's|/SDL3/SDL.h||')"
[ -n "$sdl" ] || { echo "no SDL3 headers under $build/_deps: configure a build first"; exit 2; }
inc="-Isrc -I$build/generated -I../WoWPatches/Common -I$sdl"
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
# Linux- and macOS-only files left out of the Windows pass; the Windows-only ones out of the clang (Linux) pass
find src tools tests -name '*.cpp' | grep -v 'FfmpegMovie' | sort > "$out/win"
find src tools tests -name '*.cpp' | grep -vE 'Mp4Movie|Discord|install/Disc|DriveAudio|src/main' | sort > "$out/clang"
fail=0
if command -v x86_64-w64-mingw32-g++ >/dev/null; then
    xargs -P 8 -I{} sh -c "x86_64-w64-mingw32-g++ -std=c++20 -fsyntax-only -w -DWOWENGINE_SOURCE_DIR='\"x\"' $inc {} >/dev/null 2>&1 || echo 'Windows: {}'" < "$out/win" > "$out/w.txt"
    [ -s "$out/w.txt" ] && { cat "$out/w.txt"; fail=1; } || echo "Windows (MinGW): all $(wc -l < "$out/win") files compile"
else echo "Windows: x86_64-w64-mingw32-g++ not installed, skipped"; fi
if command -v clang++ >/dev/null; then
    xargs -P 8 -I{} sh -c "clang++ -std=c++20 -fsyntax-only -Wdangling -Wdangling-gsl -Wreturn-stack-address -DWOWENGINE_SOURCE_DIR='\"x\"' $inc {} 2>&1 | grep -E 'warning: .*(dangl|destroyed|stack)|error:'" < "$out/clang" > "$out/c.txt"
    [ -s "$out/c.txt" ] && { cat "$out/c.txt"; fail=1; } || echo "clang (macOS's compiler): all $(wc -l < "$out/clang") files compile, nothing dangling"
else echo "clang: clang++ not installed, skipped"; fi
exit $fail

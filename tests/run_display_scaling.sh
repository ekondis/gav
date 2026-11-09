#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build=$(mktemp -d /tmp/gav-display.XXXXXX)
trap 'rm -rf "$build"' EXIT HUP INT TERM
${CXX:-g++} $(sdl2-config --cflags) -DNONET -I"$root" "$root/tests/display_scaling.cpp" "$root/globals.cpp" -o "$build/test" $(sdl2-config --libs)
SDL_VIDEODRIVER=dummy "$build/test"

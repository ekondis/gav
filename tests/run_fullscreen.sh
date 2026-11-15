#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build=$(mktemp -d /tmp/gav-fullscreen.XXXXXX)
trap 'rm -rf "$build"' EXIT HUP INT TERM
${CXX:-g++} -shared -fPIC $(sdl2-config --cflags) "$root/tests/fullscreen_driver.cpp" -o "$build/driver.so" $(sdl2-config --libs) -ldl
# Use an explicit temporary configuration; never write the user's settings.
printf 'fullscreen no\nsound no\n' > "$build/game.ini"
cd "$root"
GAV_TEST_CONFIG_FILE="$build/game.ini" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LD_PRELOAD="$build/driver.so" timeout 10 ./gav
GAV_TEST_RESIZE=1 GAV_TEST_CONFIG_FILE="$build/game.ini" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LD_PRELOAD="$build/driver.so" timeout 10 ./gav
GAV_TEST_MENU=1 GAV_TEST_CONFIG_FILE="$build/game.ini" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LD_PRELOAD="$build/driver.so" timeout 10 ./gav

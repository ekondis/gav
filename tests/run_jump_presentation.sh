#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build=$(mktemp -d /tmp/gav-jump.XXXXXX)
trap 'rm -rf "$build"' EXIT HUP INT TERM
${CXX:-g++} -std=c++11 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=all -I"$root" "$root/tests/jump_presentation.cpp" "$root/OriginalMatch.cpp" -o "$build/jump"
"$build/jump"

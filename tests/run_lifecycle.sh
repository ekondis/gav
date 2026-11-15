#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
build=$(mktemp -d /tmp/av-lifecycle.XXXXXX)
trap 'rm -rf "$build"' EXIT HUP INT TERM
${CXX:-g++} -std=c++11 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=all -I"$root/gav" "$root/gav/tests/original_lifecycle.cpp" "$root/gav/OriginalMatch.cpp" -o "$build/lifecycle"
"$build/lifecycle"

#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d /tmp/gav-keys.XXXXXX)
trap 'rm -rf "$build"' EXIT HUP INT TERM
# Use the same feature flags and objects as the full application.
make -s all
flags=$(make -s --no-print-directory -f Makefile -f - print-test-flags <<'MAKE'
print-test-flags:
	@echo $(CXXFLAGS)
MAKE
)
libs=$(make -s --no-print-directory -f Makefile -f - print-test-libs <<'MAKE'
print-test-libs:
	@echo $(LDFLAGS)
MAKE
)
objects=$(find . -maxdepth 1 -name '*.o' ! -name main.o)
${CXX:-g++} $flags -I. -Imenu -Iautoma -Inet tests/key_redefinition.cpp $objects menu/menu_module.o automa/automa_module.o net/net_module.o -o "$build/test" $libs
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$build/test" "$build/gav.ini"

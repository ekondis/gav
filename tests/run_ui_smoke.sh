#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build=$(mktemp -d /tmp/gav-ui-smoke.XXXXXX)
trap 'rm -rf "$build"' EXIT HUP INT TERM
${CXX:-g++} -shared -fPIC $(sdl2-config --cflags) "$root/tests/ui_smoke_driver.cpp" -o "$build/driver.so" $(sdl2-config --libs) -ldl
printf 'gameplay gav\nball_speed very_fast\nleft_nplayers 2\nright_nplayers 2\nleft_player1 human\nright_player1 human\nfullscreen no\nsound no\n' > "$build/game.ini"
cd "$root"
GAV_UI_CAPTURE_DIR="$build" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LD_PRELOAD="$build/driver.so" timeout 20 ./gav --config "$build/game.ini"
for name in menu right-jump left-jump game returned-menu; do
  test -s "$build/$name.bmp"
done
if [ -n "${GAV_UI_SAVE_DIR:-}" ]; then
  mkdir -p "$GAV_UI_SAVE_DIR"
  cp "$build/"*.bmp "$GAV_UI_SAVE_DIR/"
fi
python3 - "$build" <<'PY_CHECK'
import pathlib,struct,sys
root=pathlib.Path(sys.argv[1])
def crop(name,x0,x1,y0=220,y1=400):
    data=(root/(name+'.bmp')).read_bytes()
    offset=struct.unpack_from('<I',data,10)[0]
    width,height=struct.unpack_from('<ii',data,18)
    bpp=struct.unpack_from('<H',data,28)[0]//8
    stride=(width*bpp+3)&~3
    return b''.join(data[offset+(height-1-y)*stride+x0*bpp:offset+(height-1-y)*stride+x1*bpp] for y in range(y0,y1))
assert crop('menu',90,220)==crop('right-jump',90,220), 'Left should wait during first right jump'
assert crop('menu',420,550)!=crop('right-jump',420,550), 'Right player did not visibly jump first'
assert crop('menu',90,220)!=crop('left-jump',90,220), 'Left player did not visibly jump next'
assert crop('menu',420,550)==crop('left-jump',420,550), 'Right should wait during left jump'
# The recovered serve waits for the left player with its ball centered at (156, 292).
assert crop('game',146,166,285,300)!=crop('menu',146,166,285,300), 'Original serve ball missing with a legacy config'
assert crop('game',80,115,370,395)!=crop('menu',80,115,370,395), 'Second left player missing'
assert crop('game',535,570,370,395)!=crop('menu',535,570,370,395), 'Second right player missing'
PY_CHECK
printf 'Visible alternating menu jumps, navigation, Play, and Esc return smoke passed\n'

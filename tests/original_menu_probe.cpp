#include "OriginalMenuAnimation.h"
#include <cassert>
#include <iostream>
int main() {
  original::MenuAnimation menu;

  for (int tick = 0; tick < 1200; ++tick) {
    if (tick == 600)
      menu.reset();
    menu.step();
    const original::MenuState &s = menu.state();
    assert(!(s.player[0].phase >= 0 && s.player[1].phase >= 0));
    std::cout << menu.activeSide() << ' ' << s.random;
    for (int side = 0; side < 2; ++side)
      std::cout << ' ' << s.player[side].x << ' ' << s.player[side].y << ' ' << s.player[side].phase
                << ' ' << s.player[side].animation;
    std::cout << '\n';
  }
}

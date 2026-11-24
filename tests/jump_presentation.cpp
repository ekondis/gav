#include "OriginalMatch.h"
#include "OriginalMenuAnimation.h"
#include "OriginalPresentation.h"
#include <cstdio>
#include <cstdlib>

int main() {
  original::Match match;
  original::MenuAnimation menu;
  original::Inputs input;
  input.jump[0] = input.jump[1] = true;
  // Compare one complete gameplay jump (including landing) with the smooth
  // menu trajectory, using the same theme-coordinate adapter as gameplay.
  for (int tick = 0; tick < 39; ++tick) {
    match.players(input);
    input.jump[0] = input.jump[1] = false;
    menu.step();
    const original::PlayerState &player = match.state.player[1];
    int actual = original::themePlayerY(player);
    int expected = menu.state().player[1].y;
    if (original::themePlayerY(match.state.player[0]) != actual)
      return EXIT_FAILURE;
    if (actual != expected) {
      std::fprintf(stderr, "Jump tick %d: theme y=%d, smooth y=%d (animation %d)\n", tick, actual,
                   expected, player.animation);
      return EXIT_FAILURE;
    }
    // Presentation must preserve the recovered DOS physics coordinates.
    if (player.y != expected - (player.animation == 3 ? 4 : 0))
      return EXIT_FAILURE;
  }
  std::puts("Gameplay theme jump matches smooth menu motion through peak and landing");
}

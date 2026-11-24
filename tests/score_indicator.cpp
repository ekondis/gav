#define main gav_application_main
#include "../main.cpp"
#undef main
#include <cassert>
#include <vector>
static std::vector<unsigned char> pixels() {
  const unsigned char *p = static_cast<unsigned char *>(screen->pixels);
  return std::vector<unsigned char>(p, p + screen->pitch * screen->h);
}
int main() {
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) == 0);
  configuration.sound = false;
  setThemeDir("themes");
  controlsArray = new ControlsArray();
  applyConfiguration();
  Team left(-1), right(1);
  SDL_FillRect(screen, 0, 0);
  left.draw(screen);
  right.draw(screen);
  const std::vector<unsigned char> neither = pixels();
  SDL_FillRect(screen, 0, 0);
  left.draw(screen, true);
  right.draw(screen);
  const std::vector<unsigned char> leftDot = pixels();
  assert(leftDot != neither);
  SDL_FillRect(screen, 0, 0);
  left.draw(screen);
  right.draw(screen, true);
  const std::vector<unsigned char> rightDot = pixels();
  assert(rightDot != neither && rightDot != leftDot);
  SDL_FillRect(screen, 0, 0);
  left.draw(screen);
  right.draw(screen);
  assert(pixels() == neither); // Redrawing removes the former server's dot.
  puts("Score dot appears on either side and clears when ownership changes");
}

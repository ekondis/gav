// LD_PRELOAD driver: exercise the real application's menu, play, and Esc path.
#include <SDL.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static unsigned frame;
extern "C" const Uint8 *SDL_GetKeyboardState(int *count) {
  static Uint8 keys[SDL_NUM_SCANCODES];
  std::memset(keys, 0, sizeof(keys));
  if (count)
    *count = SDL_NUM_SCANCODES;
  if (frame == 79)
    keys[SDL_SCANCODE_DOWN] = 1;
  if (frame == 81)
    keys[SDL_SCANCODE_UP] = 1;
  if (frame == 84)
    keys[SDL_SCANCODE_RETURN] = 1;
  if (frame >= 180)
    keys[SDL_SCANCODE_ESCAPE] = 1;
  return keys;
}
extern "C" int SDL_UpdateWindowSurface(SDL_Window *window) {
  typedef int (*Update)(SDL_Window *);
  static Update real = reinterpret_cast<Update>(dlsym(RTLD_NEXT, "SDL_UpdateWindowSurface"));
  int result = real(window);
  const char *name =
    frame == 0
      ? "menu"
      : (frame == 18
           ? "right-jump"
           : (frame == 58 ? "left-jump"
                          : (frame == 90 ? "game" : (frame == 180 ? "returned-menu" : 0))));
  if (name) {
    char path[1024];
    std::snprintf(path, sizeof(path), "%s/%s.bmp", std::getenv("GAV_UI_CAPTURE_DIR"), name);
    if (SDL_SaveBMP(SDL_GetWindowSurface(window), path) != 0)
      std::exit(4);
  }
  if (frame++ == 220) {
    SDL_Event quit = {};
    quit.type = SDL_QUIT;
    SDL_PushEvent(&quit);
  }
  return result;
}

#include <SDL.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
// Redirect only the test application's settings file, leaving user settings alone.
extern "C" FILE *fopen(const char *path, const char *mode) {
  typedef FILE *(*Fn)(const char *, const char *);
  static Fn real = (Fn)dlsym(RTLD_NEXT, "fopen");
  const char *config = std::getenv("GAV_TEST_CONFIG_FILE");
  const char *base = std::strrchr(path, '/');
  base = base ? base + 1 : path;
  if (config && (!std::strcmp(base, ".gav") || !std::strcmp(base, "gav.ini")))
    path = config;
  return real(path, mode);
}
static unsigned frame, toggles;
extern "C" const Uint8 *SDL_GetKeyboardState(int *count) {
  static Uint8 keys[SDL_NUM_SCANCODES];
  memset(keys, 0, sizeof keys);
  if (count)
    *count = SDL_NUM_SCANCODES;
  // Hold one physical F10 press across several host updates.
  if (std::getenv("GAV_TEST_MENU")) {
    // Root: Up twice reaches Extra. Extra: Up three times reaches Fullscreen.
    if (frame == 3 || frame == 5 || frame == 10 || frame == 12 || frame == 14)
      keys[SDL_SCANCODE_UP] = 1;
    if (frame == 7 || frame == 16)
      keys[SDL_SCANCODE_RETURN] = 1;
  } else if (!std::getenv("GAV_TEST_RESIZE") && frame >= 3 && frame < 12)
    keys[SDL_SCANCODE_F10] = 1;
  return keys;
}
extern "C" int SDL_SetWindowFullscreen(SDL_Window *w, Uint32 flags) {
  typedef int (*Fn)(SDL_Window *, Uint32);
  static Fn real = (Fn)dlsym(RTLD_NEXT, "SDL_SetWindowFullscreen");
  ++toggles;
  return real(w, flags);
}
extern "C" int SDL_UpdateWindowSurface(SDL_Window *w) {
  typedef int (*Fn)(SDL_Window *);
  static Fn real = (Fn)dlsym(RTLD_NEXT, "SDL_UpdateWindowSurface");
  int result = real(w);
  if (result < 0) {
    fprintf(stderr, "FAIL: window update: %s\n", SDL_GetError());
    exit(4);
  }
  if (std::getenv("GAV_TEST_RESIZE")) {
    if (result < 0) {
      fprintf(stderr, "FAIL: drawing after resize: %s\n", SDL_GetError());
      exit(4);
    }
    if (frame == 3) {
      int width, height;
      SDL_GetWindowSize(w, &width, &height);
      SDL_SetWindowSize(w, width + 16, height);
    }
    if (++frame == 20) {
      fprintf(stderr, "Drawing continues after surface-invalidating resize\n");
      exit(0);
    }
    return result;
  }
  if (++frame == 32) {
    fprintf(stderr, "Fullscreen transitions via %s: %u (expected 1); drawing continues\n",
            std::getenv("GAV_TEST_MENU") ? "menu" : "held F10", toggles);
    exit(toggles == 1 ? 0 : 3);
  }
  return result;
}

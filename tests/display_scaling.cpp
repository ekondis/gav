#include "globals.h"
#include <cassert>
#include <cstdio>
Configuration configuration;
static void expect(SDL_Surface *s, int x, int y, Uint8 red, Uint8 green, Uint8 blue) {
  Uint32 pixel =
    *reinterpret_cast<Uint32 *>(static_cast<Uint8 *>(s->pixels) + y * s->pitch + x * 4);
  Uint8 r, g, b;
  SDL_GetRGB(pixel, s->format, &r, &g, &b);
  if (r != red || g != green || b != blue) {
    fprintf(stderr, "FAIL: canvas does not fill display at (%d,%d): got %u,%u,%u\n", x, y, r, g, b);
    exit(1);
  }
}
int main() {
  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
  configuration.setResolution(320, 200);
  updateVideoMode();
#ifndef TEST_LEGACY_PRESENTATION
  assert(SDL_GetWindowFlags(window) & SDL_WINDOW_RESIZABLE);
#endif
  SDL_FillRect(screen, 0, SDL_MapRGB(screen->format, 255, 0, 0));
  SDL_Rect corner = {310, 190, 10, 10};
  SDL_FillRect(screen, &corner, SDL_MapRGB(screen->format, 0, 0, 255));
  SDL_SetWindowSize(window, 960, 600);
  SDL_PumpEvents();
  SDL_Surface *display = SDL_GetWindowSurface(window);
  assert(display && display->w == 960 && display->h == 600);
#ifdef TEST_LEGACY_PRESENTATION
  SDL_UpdateWindowSurface(window);
#else
  presentScreen();
#endif
  expect(display, 480, 300, 255, 0, 0);
  expect(display, 950, 590, 0, 0, 255);
#ifndef TEST_LEGACY_PRESENTATION
  // A resize must not change the game's coordinate canvas or its contents.
  assert(screen->w == 320 && screen->h == 200);
  SDL_SetWindowSize(window, 320, 200);
  SDL_PumpEvents();
  presentScreen();
  display = SDL_GetWindowSurface(window);
  expect(display, 315, 195, 0, 0, 255);
  // Fullscreen desktop uses the same canvas and fills the actual display surface.
  screenFlags = SDL_WINDOW_FULLSCREEN_DESKTOP;
  configuration.fullscreen = true;
  updateVideoMode();
  SDL_PumpEvents();
  presentScreen();
  display = SDL_GetWindowSurface(window);
  expect(display, display->w / 2, display->h / 2, 255, 0, 0);
  expect(display, display->w - 1, display->h - 1, 0, 0, 255);
  assert(screen->w == 320 && screen->h == 200);
  screenFlags = 0;
  configuration.fullscreen = false;
  updateVideoMode();
  presentScreen();
  assert(SDL_GetWindowFlags(window) & SDL_WINDOW_RESIZABLE);
  display = SDL_GetWindowSurface(window);
  assert(display->w == 320 && display->h == 200);
  expect(display, 315, 195, 0, 0, 255);
  SDL_FreeSurface(screen);
#endif
  SDL_DestroyWindow(window);
  SDL_Quit();
  puts("Complete canvas scales to the display and returns to windowed size");
}

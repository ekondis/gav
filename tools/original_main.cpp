// Minimal SDL2-only host for the same simulation used by StatePlaying.
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "OriginalMatch.h"
#include "OriginalRenderer.h"
int main(int argc, char **argv) {
  original::Match match;
  match.state.computer[1] = true;
  unsigned hz = 60;
  int testTicks = 0;
  const char *capture = 0;
  for (int i = 1; i < argc; ++i) {
    if (!std::strcmp(argv[i], "--human-right"))
      match.state.computer[1] = false;
    else if (!std::strcmp(argv[i], "--cpu-left"))
      match.state.computer[0] = true;
    else if (!std::strcmp(argv[i], "--hz") && i + 1 < argc) {
      int value = std::atoi(argv[++i]);
      if (value < 20 || value > 240)
        return 2;
      hz = value;
    } else if (!std::strcmp(argv[i], "--test-ticks") && i + 1 < argc)
      testTicks = std::atoi(argv[++i]);
    else if (!std::strcmp(argv[i], "--capture") && i + 1 < argc)
      capture = argv[++i];
    else {
      std::fprintf(
        stderr,
        "Usage: %s [--human-right] [--cpu-left] [--hz 20..240] [--test-ticks N] [--capture "
        "file.bmp]\nZ/C/X: left player; arrows: right player; Esc: quit; R: restart\n",
        argv[0]);
      return 2;
    }
  }
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
    std::fprintf(stderr, "%s\n", SDL_GetError());
    return 1;
  }
  SDL_Window *window = SDL_CreateWindow(
    "Arcade Volleyball - original mechanics | Z/C/X, arrows | R restart, Esc quit",
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_RESIZABLE);
  if (!window) {
    std::fprintf(stderr, "%s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  {
    OriginalRenderer renderer;
    Uint64 last = SDL_GetPerformanceCounter(), frequency = SDL_GetPerformanceFrequency(), clock = 0;
    bool quit = false;
    for (int ticks = 0; !quit;) {
      SDL_Event event;
      while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT)
          quit = true;
        if (event.type == SDL_KEYDOWN) {
          if (event.key.keysym.sym == SDLK_ESCAPE)
            quit = true;
          if (event.key.keysym.sym == SDLK_r) {
            bool left = match.state.computer[0], right = match.state.computer[1];
            match.reset();
            match.state.computer[0] = left;
            match.state.computer[1] = right;
            clock = 0;
          }
        }
      }
      Uint64 now = SDL_GetPerformanceCounter(), elapsed = now - last;
      last = now;
      if (elapsed > frequency / 4)
        elapsed = 0;
      clock += elapsed * hz;
      if (testTicks)
        clock = frequency;
      while (clock >= frequency && !match.state.finished) {
        clock -= frequency;
        original::Inputs input;
        const Uint8 *keys = SDL_GetKeyboardState(0);
        input.left[0] = keys[SDL_SCANCODE_Z];
        input.right[0] = keys[SDL_SCANCODE_C];
        input.jump[0] = keys[SDL_SCANCODE_X];
        input.left[1] = keys[SDL_SCANCODE_LEFT];
        input.right[1] = keys[SDL_SCANCODE_RIGHT];
        input.jump[1] = keys[SDL_SCANCODE_UP];
        match.step(input);
        ++ticks;
      }
      if (match.state.finished)
        clock = 0;
      SDL_Surface *screen = SDL_GetWindowSurface(window);
      if (!screen) {
        std::fprintf(stderr, "%s\n", SDL_GetError());
        break;
      }
      renderer.draw(screen, match.state);
      SDL_UpdateWindowSurface(window);
      if (testTicks && (ticks >= testTicks || match.state.finished)) {
        if (capture && SDL_SaveBMP(screen, capture) != 0) {
          std::fprintf(stderr, "%s\n", SDL_GetError());
          return 1;
        }
        std::printf("ticks=%d ball=(%d,%d) velocity=(%d,%d) score=%d:%d\n", ticks,
                    match.state.ballX, match.state.ballY, match.state.vx, match.state.vy,
                    match.state.scores[0], match.state.scores[1]);
        quit = true;
      }
      if (!testTicks)
        SDL_Delay(1);
    }
  }
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}

#ifndef GAV_ORIGINAL_RENDERER_H
#define GAV_ORIGINAL_RENDERER_H
#include <SDL.h>
#include "OriginalMatch.h"
// Presentation only: no surface dimensions or pixels are read by the simulation.
class OriginalRenderer {
  SDL_Surface *canvas;
  void sprite(int record, int x, int y);
  void number(int value, int x, int y);

public:
  OriginalRenderer();
  ~OriginalRenderer();
  void draw(SDL_Surface *destination, const original::State &state);
};
#endif

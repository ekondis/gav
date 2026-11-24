#include "OriginalRenderer.h"
#include "OriginalAssets.h"
#include <cstdio>
#include <cstdlib>

OriginalRenderer::OriginalRenderer() {
  canvas = SDL_CreateRGBSurfaceWithFormat(0, 320, 200, 32, SDL_PIXELFORMAT_ARGB8888);
}
OriginalRenderer::~OriginalRenderer() {
  SDL_FreeSurface(canvas);
}

void OriginalRenderer::sprite(int record, int x, int y) {
  static const int lengths[20] = {70,  70,  26,  266, 266, 306, 306, 266, 266, 306,
                                  306, 202, 326, 326, 326, 326, 182, 182, 182, 182};
  int offset = 0;
  for (int i = 0; i < record; ++i)
    offset += lengths[i];
  const unsigned char *p = originalAssets + offset;
  int lastX = p[0] + 256 * p[1], height = p[2] + 256 * p[3] + 1;
  int stride = (lastX + 4) / 4;
  const Uint32 colors[4] = {0xff000000, 0xff00aaaa, 0xffaa00aa, 0xffaaaaaa};
  // Same complete-byte source footprint as 1000:22d0, clipped to the screen.
  for (int row = 0; row < height; ++row)
    for (int col = 0; col < stride * 4; ++col) {
      int xx = x + col, yy = y + row;
      if (xx < 0 || xx >= 320 || yy < 0 || yy >= 200)
        continue;
      int color = (p[4 + row * stride + col / 4] >> (6 - 2 * (col % 4))) & 3;
      reinterpret_cast<Uint32 *>(static_cast<unsigned char *>(canvas->pixels) +
                                 yy * canvas->pitch)[xx] = colors[color];
    }
}
void OriginalRenderer::number(int value, int x, int y) {
  static const char *digits[10] = {
    "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001001001001", "111101111101111", "111101111001111"};
  char text[16];
  std::snprintf(text, sizeof(text), "%d", value);
  for (const char *c = text; *c; ++c, x += 5) {
    if (*c < '0' || *c > '9')
      continue;
    for (int i = 0; i < 15; ++i)
      if (digits[*c - '0'][i] == '1') {
        SDL_Rect r = {x + i % 3, y + i / 3, 1, 1};
        SDL_FillRect(canvas, &r, 0xffaaaaaa);
      }
  }
}
void OriginalRenderer::draw(SDL_Surface *destination, const original::State &s) {
  if (!canvas)
    return;
  SDL_FillRect(canvas, 0, 0xff000000);
  SDL_Rect court = {3, 11, 310, 189};
  SDL_FillRect(canvas, &court, 0xffaaaaaa);
  SDL_Rect inside = {4, 12, 308, 187};
  SDL_FillRect(canvas, &inside, 0xff000000);
  for (int i = 0; i < 2; ++i)
    sprite((i ? 3 : 7) + (s.player[i].animation & 3), s.player[i].x, s.player[i].y);
  // The DOS renderer switches image size near players and the floor (1452).
  bool near = false;
  for (int i = 0; i < 2; ++i)
    near =
      near || (std::abs(s.ballX - s.player[i].x) < 41 && std::abs(s.ballY - s.player[i].y) < 33);
  near = near || s.oldY >= 172;
  int frame = s.ballFrame;
  sprite((near ? 16 : 12) + frame, s.ballX - (near ? 0 : 4), s.ballY - (near ? 0 : 5));
  sprite(11, 158, 103);
  number(s.scores[0], 40, 1);
  number(s.scores[1], 270, 1);
  const int serveX = 35 + 230 * (s.serving & 1);
  // Four gray pixels around an empty black center, matching the DOS marker.
  SDL_Rect serveCenter = {serveX, 3, 1, 1};
  SDL_FillRect(canvas, &serveCenter, 0xff000000);
  const int servePixels[4][2] = {{0, 2}, {-1, 3}, {1, 3}, {0, 4}};
  for (int i = 0; i < 4; ++i) {
    SDL_Rect pixel = {serveX + servePixels[i][0], servePixels[i][1], 1, 1};
    SDL_FillRect(canvas, &pixel, 0xffaaaaaa);
  }
  // Preserve the DOS 8:5 pixel canvas with an aspect-correct 4:3 presentation.
  SDL_FillRect(destination, 0, 0);
  int w = destination->w, h = w * 3 / 4;
  if (h > destination->h) {
    h = destination->h;
    w = h * 4 / 3;
  }
  SDL_Rect target = {(destination->w - w) / 2, (destination->h - h) / 2, w, h};
  SDL_BlitScaled(canvas, 0, destination, &target);
}

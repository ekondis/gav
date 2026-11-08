/* -*- C++ -*- */
/*
  GAV - Gpl Arcade Volleyball
  
  Copyright (C) 2002
  GAV team (http://sourceforge.net/projects/gav/)

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
*/

/* Global data */

#include "globals.h"

SDL_Surface *screen;
FrameSeq *background;

ScreenFont *cga, *cgaInv;

int screenFlags = 0;
SDL_Window *window = NULL;

void updateVideoMode() {
  if (!window) {
    window = SDL_CreateWindow("GPL Arcade Volleyball", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, configuration.resolution.x, configuration.resolution.y, screenFlags);
    if (!window) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); exit(1); }
  } else {
    SDL_SetWindowFullscreen(window, screenFlags & SDL_WINDOW_FULLSCREEN);
    SDL_SetWindowSize(window, configuration.resolution.x, configuration.resolution.y);
  }
  screen = SDL_GetWindowSurface(window);
  if (!screen) { fprintf(stderr, "SDL_GetWindowSurface: %s\n", SDL_GetError()); exit(1); }
}

MenuRoot *mroot;

ControlsArray *controlsArray = NULL;

#ifndef NONET
NetServer * nets = NULL;
NetClient * netc = NULL;
#endif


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

#include <SDL.h>
#include "StatePlaying.h"
#include "Automa.h"
#include "AutomaMainLoop.h"
#ifndef NONET
#include "NetServer.h"
#endif
#include "StateWithInput.h"
#include "ControlsArray.h"
#include "OriginalPresentation.h"
#include <iostream>

using namespace std;


int StatePlaying::setupConnection(InputState *is) {
#ifndef NONET
  std::string clinumb = "";
  int nclients = 0;
  signed char ch;
  
  //nets = new NetServer();
  /* first, delete the screen... */
  SDL_Rect r;
  r.x = r.y = 0;
  r.h = background->height();
  r.w = background->width();
  //SDL_BlitSurface(background, &r, screen, &r);
  background->blit(0, screen, &r);
  presentScreen();
  /* now, ask for the port to listen on */
  char msg[100];
  string ports = "";
  int port;
  sprintf(msg, "What port to listen on? [%d]", SERVER_PORT);
  cga->printRow(screen, 0, msg);
  presentScreen();
  while ( (ch = getKeyPressed(is)) != SDLK_RETURN ) {
    if ( ch == SDLK_BACKSPACE ) {
      ports = deleteOneChar(ports); // should be backspace...
      cga->printRow(screen, 1, "                 ", background);
    } else {
      char w[2];
      w[0] = (char)ch;
      w[1] = 0;
      ports = ports + w;
    }
    cga->printRow(screen, 1, ports.c_str(), background);
    presentScreen();
  }
  port = atoi(ports.c_str());
  if ( !port )
    port = SERVER_PORT;

  cga->printRow(screen, 2, "How many clients to wait? [1]");
  presentScreen();
  while ( (ch = getKeyPressed(is)) != SDLK_RETURN ) {
    if ( ch == SDLK_BACKSPACE ) {
      clinumb = deleteOneChar(clinumb); // should be backspace...
      cga->printRow(screen, 3, "                 ", background);
    } else {
      char w[2];
      w[0] = (char)ch;
      w[1] = 0;
      clinumb = clinumb + w;
    }
    cga->printRow(screen, 3, clinumb.c_str(), background);
    presentScreen();
  }
  nclients = atoi(clinumb.c_str());
  if ( !nclients )
    nclients = 1;
  
  nets->StartServer(port);
  cga->printRow(screen, 4, "Server OK. Waiting for clients...",
		background);

  presentScreen();
  int remaining = nclients;
  do {
    remaining = nets->WaitClients(is, remaining);
    char msg[100];
    sprintf(msg, "  %d connection(s) to go  ", remaining);
    cga->printRow(screen, 5, msg, background);
    presentScreen();
  } while ( remaining > 0 );
  return remaining;
#else //!NONET
  return 0;
#endif
}

// executes one step of the game's main loop
// Returns NO_TRANSITION if the game continues, the next state otherwise
int StatePlaying::execute(InputState *is, unsigned int ticks,
			  unsigned int prevTicks, int firstTime)
{
  if ( firstTime ) {
#ifndef NONET
    if ( nets ) {
      if (setupConnection(is) < 0) {
	delete(nets);
	nets = NULL;
	return(STATE_MENU);
      }
    }
#endif

#ifdef AUDIO
    soundMgr->stopSound(SND_BACKGROUND_MENU);
    soundMgr->playSound(SND_BACKGROUND_PLAYING, true);
#endif

    /* 
       First time we change to execute state: we should
       probably create players here instead of in the constructor,
       and think of a clever way to destroy them once we're done.
    */

    prevDrawn = ticks;
    originalClock = 0;
    useOriginal = configuration.originalGameplay && configuration.left_nplayers == 1 && configuration.right_nplayers == 1;
#ifndef NONET
    useOriginal = useOriginal && !nets;
#endif
    if (configuration.originalGameplay && !useOriginal)
      std::cerr << "Original gameplay requires local 1v1; using GAV rules for this match.\n";
    originalMatch.reset();
    tl = new Team(-1);
    tr = new Team(1);
    b = new Ball(BALL_ORIG);

    for ( int i = 0, j = 0; i < configuration.left_nplayers; j++ ) {
      if ( configuration.left_players[j] == PLAYER_NONE ) {
	continue;
      }

      string name = "Pippo-" + j;
      if ( configuration.left_players[j] == PLAYER_HUMAN ) {
	tl->addPlayerHuman(name.c_str(), PL_TYPE_MALE_LEFT);
      } else {
#ifndef NONET
	if (!nets || !(nets->isRemote(j*2)))
#endif
	  tl->addPlayerAI(name.c_str(), PL_TYPE_MALE_LEFT, b);
#ifndef NONET
	else
	  tl->addPlayerRemote(name.c_str(), PL_TYPE_MALE_LEFT);
#endif
      }

      i++;
    }

    for ( int i = 0, j = 0; i < configuration.right_nplayers; j++ ) {
      if ( configuration.right_players[j] == PLAYER_NONE ) {
	continue;
      }
      string name = "Pluto-" + j;
      if ( configuration.right_players[j] == PLAYER_HUMAN ) {
	tr->addPlayerHuman(name.c_str(), PL_TYPE_MALE_RIGHT);
      } else {
#ifndef NONET
	if (!nets || !(nets->isRemote(j*2+1)))
#endif
	  tr->addPlayerAI(name.c_str(), PL_TYPE_MALE_RIGHT, b);
#ifndef NONET
	else
	  tr->addPlayerRemote(name.c_str(), PL_TYPE_MALE_RIGHT);
#endif
      }

      i++;
    }

    tl->setScore(0);
    tr->setScore(0);
    originalMatch.state.computer[0] = tl->players()[0]->getCtrl() == PL_CTRL_AI;
    originalMatch.state.computer[1] = tr->players()[0]->getCtrl() == PL_CTRL_AI;
    b->resetPos((int) (configuration.SCREEN_WIDTH * 0.25),
		(int) (configuration.SCREEN_HEIGHT * 0.66));
  }
  
  if (!useOriginal) controlsArray->setControlsState(is, tl, tr);
  
  if ( is->getKeyState()[SDL_SCANCODE_ESCAPE] ) {
    delete(tl);
    delete(tr);
    delete(b);
#ifndef NONET
    if ( nets ) {
      delete(nets);
      nets = NULL;
    } 
#endif
#ifdef AUDIO
    soundMgr->stopSound(SND_BACKGROUND_PLAYING);
#endif
    return(STATE_MENU);
  }  

  if (useOriginal) {
    updateOriginal(is, firstTime ? 0 : ticks - prevTicks);
  } else {
    tl->update(ticks - prevTicks, controlsArray);
    tr->update(ticks - prevTicks, controlsArray);
    b->update(ticks - prevTicks, tl, tr);
  }
  
  if ( (ticks - prevDrawn) >
       (unsigned int) (FPS - (FPS / (configuration.frame_skip + 1)) ) ) {
    SDL_Rect r;
    r.x = r.y = 0;
    r.h = background->height();
    r.w = background->width();
    //SDL_BlitSurface(background, &r, screen, &r);
    background->blit(0, screen, &r);
    tl->draw(screen, useOriginal && originalMatch.state.serving == 0);
    tr->draw(screen, useOriginal && originalMatch.state.serving == 1);
    b->draw();
#ifndef NONET
    if (nets)
      nets->SendSnapshot(tl, tr, b);
#endif
    presentScreen();
    prevDrawn = ticks;
  }
  
  if ( (useOriginal && originalMatch.state.finished) ||
       (!useOriginal && (((tl->getScore() >= configuration.winning_score) &&
	(tl->getScore() > (tr->getScore()+1))) ||
       ((tr->getScore() >= configuration.winning_score) &&
	(tr->getScore() > (tl->getScore()+1))))) ) {
#ifdef AUDIO
    soundMgr->playSound(SND_VICTORY);
#endif // AUDIO
    /* Deallocate teams, ball and players */
    delete(tl);
    delete(tr);
    delete(b);
#ifndef NONET
    if ( nets ) {
      delete(nets);
      nets = NULL;
    }
#endif
#ifdef AUDIO
    soundMgr->stopSound(SND_BACKGROUND_PLAYING);
#endif
    return(STATE_MENU); // end of game
  }

  return(NO_TRANSITION);
}

void StatePlaying::updateOriginal(InputState *is, unsigned int elapsed) {
  // Milliseconds * Hz retains the fractional tick instead of rounding 1000/Hz.
  // A long suspension is treated as a pause; ordinary late frames catch up fully.
  if (elapsed > 250) elapsed = 0;
  originalClock += static_cast<unsigned long long>(elapsed) * configuration.originalHz;
  while (originalClock >= 1000) {
    originalClock -= 1000;
    original::Inputs input;
    const Uint8 *keys = is->getKeyState();
    std::vector<Player *> players[2] = {tl->players(),tr->players()};
    SDL_JoystickUpdate();
    for (int side=0;side<2;++side) {
      Player *p=players[side][0];
      if (p->getCtrl() != PL_CTRL_HUMAN) continue;
      int id=p->id();
      controls_t mapping=controlsArray->getControls(id);
      input.left[side]=keys[SDL_GetScancodeFromKey(mapping.left_key)];
      input.right[side]=keys[SDL_GetScancodeFromKey(mapping.right_key)];
      input.jump[side]=keys[SDL_GetScancodeFromKey(mapping.jump_key)];
      SDL_Joystick *joy=controlsArray->getJoystick(id);
      if (joy) {
        input.left[side]=input.left[side] || SDL_JoystickGetAxis(joy,0)<-10000;
        input.right[side]=input.right[side] || SDL_JoystickGetAxis(joy,0)>10000;
        input.jump[side]=input.jump[side] || SDL_JoystickGetButton(joy,0);
      }
    }
    originalMatch.step(input);
#ifdef AUDIO
    if (soundMgr) {
      unsigned events=originalMatch.events;
      if(events & original::PLAYER_HIT) soundMgr->playSound(SND_PLAYERHIT);
      if(events & original::WALL_HIT) soundMgr->playSound(SND_BOUNCE);
      if(events & original::NET_HIT) soundMgr->playSound(SND_PARTIALNET);
      if(events & original::POINT) soundMgr->playSound(SND_SCORE);
      if(events & original::SIDE_OUT) soundMgr->playSound(SND_SERVICECHANGE);
    }
#endif
  }
  tl->setScore(originalMatch.state.scores[0]);
  tr->setScore(originalMatch.state.scores[1]);
  // Adapt original logical coordinates to the existing theme. These objects are
  // display-only in original mode; their sizes never feed back into the core.
  const float sx=configuration.SCREEN_WIDTH/320.0f;
  const float sy=configuration.SCREEN_HEIGHT/200.0f;
  Team *teams[2]={tl,tr};
  for(int side=0;side<2;++side) {
    Player *p=teams[side]->players()[0];
    const original::PlayerState &source=originalMatch.state.player[side];
    p->presentOriginal(int((source.x+18.5f)*sx-p->width()/2.0f),
      p->GROUND_LEVEL()+int((original::themePlayerY(source)-173)*sy),source.animation);
  }
  b->presentOriginal(int((originalMatch.state.ballX+14)*sx-b->radius()),
    int((originalMatch.state.ballY+11)*sy-b->height()/2.0f),originalMatch.state.ballFrame);
}

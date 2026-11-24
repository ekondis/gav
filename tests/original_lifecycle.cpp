#include "OriginalMatch.h"
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
using namespace original;
static std::string snapshot(const State &s) {
  std::ostringstream o;
  for (int i = 0; i < 2; ++i)
    o << s.player[i].x << ',' << s.player[i].y << ',' << s.player[i].phase << ','
      << s.player[i].animation << ',' << s.player[i].lastAnimationX << ',' << s.player[i].contact
      << ',' << s.scores[i] << ',' << s.computer[i] << ';';
  o << s.ballX << ',' << s.ballY << ',' << s.oldX << ',' << s.oldY << ',' << s.fixedX << ','
    << s.fixedY << ',' << s.vx << ',' << s.vy << ',' << s.serving << ',' << s.lastContact << ','
    << s.touches << ',' << s.boost << ',' << s.random << ',' << s.minBallY << ',' << s.servePlan
    << ',' << s.servePhase << ',' << s.waitingServe << ',' << s.finished << ',' << s.rallyTicks
    << ',' << s.winner << ',' << s.rallyMaxX << ',' << s.rallyMaxY << ',' << s.ballFrame << ','
    << s.ballFrameCountdown;
  return o.str();
}
static Inputs scripted(unsigned tick) {
  Inputs in;
  for (int i = 0; i < 2; ++i) {
    in.left[i] = (tick / 67 + i) % 3 == 0;
    in.right[i] = (tick / 41 + i) % 3 == 1;
    in.jump[i] = (tick + i * 7) % 51 < 32;
  }
  return in;
}
static void lifecycle() {
  Match m;
  Inputs in;
  // Dormant serve preserves position and zero velocity until contact.
  std::string initial = snapshot(m.state);
  for (int tick = 0; tick < 30; ++tick)
    m.step(in);
  assert(m.state.waitingServe && m.state.fixedX == 4096 && m.state.fixedY == 8640);
  // Releasing serve runs contact response now, but movement on following tick.
  m.state.player[0].y = 135;
  m.state.player[0].phase = -1;
  m.step(in);
  assert(!m.state.waitingServe && m.state.fixedY == 8640);
  int before = m.state.fixedY;
  m.step(in);
  assert(m.state.fixedY != before);
  // A fourth distinct successive contact faults; the first contact counts as 0.
  m.reset();
  m.state.waitingServe = false;
  m.state.lastContact = 0;
  m.state.touches = 2;
  m.state.ballX = m.state.player[0].x;
  m.state.ballY = m.state.player[0].y;
  m.state.fixedX = m.state.ballX * 64;
  m.state.fixedY = m.state.ballY * 64;
  m.state.player[0].contact = false;
  m.step(in);
  assert(m.state.touches == 3 && m.state.winner == 1 && m.state.rallyTicks == 21);
  unsigned savedRandom = m.state.random;
  for (int tick = 0; tick < 21; ++tick)
    m.step(in);
  assert(m.state.waitingServe && m.state.serving == 1 && m.state.scores[1] == 0);
  assert(m.state.random == savedRandom); // Original nested settling loop does not advance RNG.
  assert(m.state.lastContact == 2 && !m.state.player[0].contact && !m.state.player[1].contact);
  assert(m.state.fixedX == 229 * 64 && m.state.fixedY == 135 * 64);
  // Side-out earns service; only a win while serving earns a point.
  m.reset();
  m.state.winner = 0;
  m.finishRally();
  assert(m.state.serving == 0 && m.state.scores[0] == 0);
  m.state.winner = 0;
  m.finishRally();
  assert(m.state.scores[0] == 1);
  m.state.scores[0] = 14;
  m.state.scores[1] = 14;
  m.state.winner = 0;
  m.finishRally();
  assert(m.state.scores[0] == 15 && !m.state.finished);
  m.state.winner = 0;
  m.finishRally();
  assert(m.state.scores[0] == 16 && m.state.finished);
  std::string won = snapshot(m.state);
  m.step(in);
  assert(snapshot(m.state) == won);
  m.reset();
  assert(snapshot(m.state) == initial);
  // Score 14 selects the original special service plan.
  m.state.serving = 0;
  m.state.scores[0] = 13;
  m.state.winner = 0;
  m.finishRally();
  assert(m.state.scores[0] == 14 && m.state.servePlan == 5 && m.state.servePhase == 0);
  // Saved complete state must support continuation without hidden global data.
  Match clone;
  clone.state = m.state;
  for (unsigned tick = 0; tick < 200; ++tick) {
    m.step(scripted(tick));
    clone.step(scripted(tick));
    assert(snapshot(m.state) == snapshot(clone.state));
  }
}
static void multiplayer() {
  Match m;
  Inputs input;
  m.reset(0, 2, 2, 5);
  assert(m.state.active[2] && m.state.active[3]);
  const int leftStart = m.state.player[2].x;
  const int rightStart = m.state.player[3].x;
  input.right[2] = true;
  input.left[3] = true;
  input.jump[2] = true;
  m.step(input);
  assert(m.state.player[2].x == leftStart + 2);
  assert(m.state.player[2].y == 169);
  assert(m.state.player[3].x == rightStart - 2);
  assert(m.state.player[0].x == 64 && m.state.player[1].x == 226);

  // The same collision from the second player contributes to their team's touches.
  Match single, doubles;
  doubles.reset(0, 2, 1);
  single.state.player[0].x = doubles.state.player[2].x;
  single.state.player[0].y = doubles.state.player[2].y = 135;
  single.state.ballX = doubles.state.ballX = doubles.state.player[2].x;
  single.state.lastContact = doubles.state.lastContact = 0;
  single.contacts(Inputs());
  doubles.contacts(Inputs());
  assert(single.state.touches == 1 && doubles.state.touches == 1);
  assert(single.state.vx == doubles.state.vx && single.state.vy == doubles.state.vy);
  assert(!doubles.state.waitingServe);

  m.state.serving = m.state.winner = 0;
  m.state.scores[0] = m.state.scores[1] = 4;
  m.finishRally();
  assert(m.state.scores[0] == 5 && !m.state.finished);
  m.finishRally();
  assert(m.state.scores[0] == 6 && m.state.finished);
  m.reset();
  assert(!m.state.active[2] && !m.state.active[3] && m.state.winningScore == 15);
}
static void ballSpeed() {
  const int speeds[] = {100, 160, 220};
  for (int speed : speeds) {
    Match m;
    if (speed != 100)
      m.reset(0, 1, 1, DefaultWinningScore, speed);
    m.state.vx = 100;
    m.state.vy = -100;
    const int startX = m.state.fixedX;
    const int startY = m.state.fixedY;
    assert(m.moveBall());
    assert(m.state.fixedX == startX + speed && m.state.fixedY == startY - speed);
    assert(m.state.vx == 100 && m.state.vy == -99);
  }
}
static std::string runSchedule(unsigned chunk) {
  Match m;
  m.state.computer[1] = true;
  unsigned accumulator = 0, tick = 0;
  std::string checkpoints;
  for (unsigned elapsed = 0; elapsed < 100000;) {
    unsigned dt = std::min(chunk, 100000 - elapsed);
    elapsed += dt;
    accumulator += dt * 60;
    while (accumulator >= 1000) {
      accumulator -= 1000;
      m.step(scripted(tick++));
      if (tick % 100 == 0)
        checkpoints += snapshot(m.state) + '\n';
    }
  }
  assert(tick == 6000);
  return checkpoints;
}
int main() {
  lifecycle();
  multiplayer();
  ballSpeed();
  std::string expected = runSchedule(1);
  assert(runSchedule(7) == expected);
  assert(runSchedule(16) == expected);
  assert(runSchedule(33) == expected);
  assert(runSchedule(47) == expected);
  std::cout << "Lifecycle, multiplayer, ball speed, complete-state continuation, and 6000-tick "
               "replay across five host schedules passed\n";
}

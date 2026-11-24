#include "OriginalMatch.h"
#include <iostream>
int main() {
  int side;
  while (std::cin >> side) {
    original::Match m;
    original::State &s = m.state;
    original::Inputs in;
    int waiting;
    std::cin >> s.player[0].x >> s.player[1].x >> s.ballX >> s.ballY >> s.vx >> s.vy >>
      s.minBallY >> s.random >> waiting >> s.serving >> s.servePlan >> s.servePhase >>
      s.lastContact >> s.touches;
    s.waitingServe = waiting;
    m.computerInputs(side, in);
    std::cout << in.left[side] << ' ' << in.right[side] << ' ' << in.jump[side] << ' ' << s.minBallY
              << ' ' << s.servePhase << '\n';
  }
}

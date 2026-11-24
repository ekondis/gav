#include "OriginalMatch.h"
#include <iostream>
int main() {
  int mode;
  while (std::cin >> mode) {
    original::Match m;
    original::State &s = m.state;
    original::Inputs in;
    for (int i = 0; i < 2; ++i) {
      int contact, l, r, j;
      std::cin >> s.player[i].x >> s.player[i].y >> s.player[i].phase >> contact >> l >> r >> j;
      s.player[i].contact = contact;
      in.left[i] = l;
      in.right[i] = r;
      in.jump[i] = j;
    }
    int waiting;
    std::cin >> s.ballX >> s.ballY >> s.oldX >> s.oldY >> s.fixedX >> s.fixedY >> s.vx >> s.vy >>
      s.lastContact >> s.touches >> s.boost >> s.random >> waiting;
    s.waitingServe = waiting;
    int alive = 1;
    if (mode == 0)
      m.players(in);
    if (mode == 1)
      alive = m.moveBall();
    if (mode == 2)
      m.contacts(in);
    for (int i = 0; i < 2; ++i)
      std::cout << s.player[i].x << ' ' << s.player[i].y << ' ' << s.player[i].phase << ' '
                << s.player[i].contact << ' ' << s.player[i].animation << ' '
                << s.player[i].lastAnimationX << ' ';
    std::cout << s.ballX << ' ' << s.ballY << ' ' << s.oldX << ' ' << s.oldY << ' ' << s.fixedX
              << ' ' << s.fixedY << ' ' << s.vx << ' ' << s.vy << ' ' << s.lastContact << ' '
              << s.touches << ' ' << s.boost << ' ' << s.waitingServe << ' ' << alive << '\n';
  }
}

#ifndef GAV_ORIGINAL_MATCH_H
#define GAV_ORIGINAL_MATCH_H

// SDL-independent reconstruction of AV.EXE's discrete match simulation.
namespace original {
struct Inputs {
  bool left[2], right[2], jump[2];
  Inputs() { for (int i=0;i<2;++i) left[i]=right[i]=jump[i]=false; }
};
struct PlayerState { int x,y,phase,animation,lastAnimationX; bool contact; };
struct State {
  PlayerState player[2];
  int ballX,ballY,oldX,oldY,fixedX,fixedY,vx,vy;
  int scores[2],serving,lastContact,touches,boost;
  unsigned random;
  bool computer[2];
  int minBallY,servePlan,servePhase;
  int controlDirection[2];
  bool waitingServe,finished;
  int rallyTicks,winner,rallyMaxX,rallyMaxY;
  int ballFrame,ballFrameCountdown;
};
enum Event { PLAYER_HIT=1, WALL_HIT=2, NET_HIT=4, POINT=8, SIDE_OUT=16, MATCH_WIN=32 };
class Match {
 public:
  State state;
  unsigned events;
  Match() { reset(); }
  void reset(int side=0);
  void step(const Inputs& inputs);
  void computerInputs(int side, Inputs& inputs);
  void advanceAnimation();
 public:
  // Phase entry points are exposed for differential testing against AV.EXE.
  void players(const Inputs&);
  void contacts(const Inputs&);
  bool moveBall();
  void resetBall(int side);
  void finishRally();
};
}
#endif

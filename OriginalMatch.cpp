#include "OriginalMatch.h"
#include <algorithm>
#include <cstdlib>

namespace original {
namespace {
// Emulate signed 16-bit register results without C++ signed overflow.
int word(int n) { unsigned u=static_cast<unsigned>(n)&65535u; return u<32768u?int(u):int(u)-65536; }
int sar(int n,unsigned bits) { n=word(n); return n>=0?n/int(1u<<bits):-int((unsigned(-n)+(1u<<bits)-1)/(1u<<bits)); }
int shl(int n,unsigned bits) { return bits>=16?0:word(int((static_cast<unsigned>(n)&65535u)<<bits)); }
int magnitude(int n) { return n<0?word(-n):n; }
const int jumpTable[38]={-4,-4,-3,-3,-3,-3,-2,-2,-2,-2,-2,-1,-1,-1,-1,-1,-1,0,0,0,0,1,1,1,1,1,1,2,2,2,2,2,3,3,3,3,4,4};
const int net[10]={0,1,2,3,3,4,6,7,9,14};
int direction(const Inputs& in,int i) { return (in.right[i]?2:0)-(in.left[i]?2:0); }
}
void Match::resetBall(int side) {
  state.ballX=state.oldX=side*165+64;
  state.ballY=state.oldY=135;
  state.fixedX=state.ballX*64; state.fixedY=8640;
  state.vx=state.vy=0; state.touches=0; state.lastContact=2;
  state.boost=1; state.waitingServe=true;
  state.minBallY=200;
  state.ballFrame=0;state.ballFrameCountdown=6;
  for(int i=0;i<2;++i) state.player[i].contact=false;
}
void Match::reset(int side) {
  state=State();events=0;
  for(int i=0;i<2;++i) {
    state.player[i].x=i?226:64; state.player[i].y=173;
    state.player[i].phase=-1;state.player[i].lastAnimationX=state.player[i].x;
  }
  state.serving=(side&1)+2; state.random=0;
  state.winner=-1; resetBall(side&1);
}
void Match::players(const Inputs& in) {
  for(int i=0;i<2;++i) {
    PlayerState& p=state.player[i];
    if(in.jump[i]&&p.phase==-1) p.phase=0;
    int movement=direction(in,i);
    int next=word(p.x+movement);
    p.x=movement<1?std::max(i*155+3,next):std::min(i*155+122,next);
    if(p.phase==-2) { p.y=173;p.phase=-1;p.animation=0; }
    if(p.phase!=-1) {
      p.animation=(p.phase>18)+2;
      if(p.phase==19) p.y-=4;
      p.y+=jumpTable[p.phase++];
      if(p.phase>37) p.phase=-2;
    } else if(!direction(in,i)) p.animation=0;
    else if(std::abs(p.lastAnimationX-p.x)>4) {p.animation^=1;p.lastAnimationX=p.x;}
  }
}
void Match::contacts(const Inputs& in) {
  for(int i=0;i<2;++i) {
    PlayerState& p=state.player[i];
    int dx=word(state.ballX-p.x-i*7),dy=sar(state.ballY-p.y,1);
    if(word(word(sar(dx,2)*dx)+word(dy*dy))<110) {
      int perturb=8-int(state.random&15u);
      state.vy=word(-magnitude(state.vy));
      if(p.phase>=0) {
        // The last active motion advances to -2 before collision: no out-of-range table read.
        unsigned count=unsigned(shl(3,unsigned(state.boost)));
        state.vy=word(state.vy+shl(jumpTable[p.phase],count));
      }
      state.vy=word(state.vy+perturb);
      state.vx=word(state.vx+word(magnitude(dx)*dx)+shl(direction(in,i),unsigned(state.boost+4))+perturb);
      if(!p.contact) {
        events|=PLAYER_HIT;
        state.waitingServe=false; state.minBallY=200;p.contact=true;
        if(state.lastContact==i) ++state.touches;
        else {state.lastContact=i;state.touches=0;}
      }
    } else if(p.contact) {state.boost=0;p.contact=false;}
  }
  bool tip=true;
  if(state.ballY>91) {
    if(state.oldX<128&&state.ballX>=128) {
      state.vx=sar(-magnitude(state.vx),1);state.fixedX=8128;tip=false;events|=NET_HIT;
    } else if(state.oldX>=160&&state.ballX<160) {
      state.vx=sar(magnitude(state.vx),1);state.fixedX=10240;tip=false;events|=NET_HIT;
    }
  }
  if(tip&&state.ballY>81&&state.ballX>127&&state.ballX<160) {
    if(state.ballY<92) {
      int profile=net[91-state.ballY];
      if((state.ballX>147&&profile<=161-state.ballX)||(state.ballX<148&&profile<=state.ballX-133)) {
        events|=NET_HIT;
        if(state.vy>0) {
          if(state.ballX<140) state.vx=word(-magnitude(state.vx));
          if(state.ballX>150) state.vx=magnitude(state.vx);
          state.vy=word(-magnitude(state.vy));
        }
        if(magnitude(state.vx)>32) state.vx=sar(state.vx,1);
        if(magnitude(state.vy)>32) state.vy=sar(state.vy,1);
      }
    } else {events|=NET_HIT;state.vx=state.ballX<148?word(-magnitude(state.vx)):magnitude(state.vx);}
  }
}
bool Match::moveBall() {
  int vx=std::max(-319,std::min(319,state.vx)),vy=std::max(-319,std::min(319,state.vy));
  state.oldX=state.ballX;state.oldY=state.ballY;
  state.fixedX=word(state.fixedX+vx);state.fixedY=word(state.fixedY+vy);
  if(state.fixedX<320||state.fixedX>18112) {
    events|=WALL_HIT;
    int opposite=state.fixedX<320?1:0;
    state.fixedX=state.fixedX<320?320:18112;
    vx=word(-vx-sar(-vx,4));vy=word(vy-sar(vy,4));
    if(state.lastContact==opposite) {state.lastContact=2;state.touches=0;}
  }
  if(state.fixedY<832) {
    events|=WALL_HIT;state.fixedY=832;vx=word(vx-sar(vx,4));vy=word(-vy-sar(-vy,4));
  }
  bool alive=state.fixedY<11393;
  if(!alive) {events|=WALL_HIT;state.fixedY=11392;vy=word(-vy);}
  state.ballX=sar(state.fixedX,6);state.ballY=sar(state.fixedY,6);
  state.vx=vx;state.vy=word(vy+1);
  return alive;
}
void Match::finishRally() {
  int winner=state.winner;
  if(state.serving==winner) {
    events|=POINT;++state.scores[winner];
    state.finished=state.scores[winner]>=15&&state.scores[winner]-state.scores[1-winner]>1;
  } else {events|=SIDE_OUT;state.serving=winner;}
  if(state.finished) events|=MATCH_WIN;
  state.rallyTicks=0;resetBall(winner);
  state.servePhase=0;state.servePlan=magnitude(word(int(state.random)))%5;
  if(state.scores[winner]==14) state.servePlan=5;
}
namespace {
bool moveToward(const State& s,int side,int target,int tolerance,Inputs& in) {
  int delta=word(s.player[side].x-target);
  bool reached=magnitude(delta)<tolerance;
  in.left[side]=!reached&&delta>=0;
  in.right[side]=!reached&&delta<0;
  return reached;
}
}
void Match::computerInputs(int side,Inputs& in) {
  in.jump[side]=false;
  state.minBallY=std::min(state.minBallY,state.ballY);
  int jitter=5-word(int(state.random))%10;
  int x=state.player[side].x;
  if(!state.waitingServe||(state.serving&1)!=side) {
    if(state.vy<1||(side?state.ballX<126:state.ballX>139)) {
      moveToward(state,side,side?211:56,8,in);return;
    }
    int duration=sar(state.vy,6)==0?0:word(140-state.ballY)/sar(state.vy,6);
    int target=(duration<1||sar(state.vx,6)==0)?state.ballX:word(sar(state.vx,6)*duration+state.ballX-4);
    int dx=word(x-state.ballX);
    if(magnitude(state.vx)<128&&state.minBallY<75) {
      bool condition=(state.ballY<158)==(state.vx<0);
      int offset=condition?15:-15;
      moveToward(state,side,state.ballX+(side?-offset:offset),3,in);return;
    }
    if(state.ballY<131) {
      int lo=side?158:3,hi=side?277:123;
      if(target<lo) target=word(lo*2-target);
      if(target>hi) target=word(hi*2-target);
      moveToward(state,side,word(target+(side?-jitter:jitter)),3,in);return;
    }
    int bias=sar(x-(side?218:60),3);
    if(magnitude(dx)>6&&magnitude(state.vx)<1024) {
      moveToward(state,side,word(state.ballX+(side?bias:-bias)),3,in);return;
    }
    moveToward(state,side,word(state.ballX+(side?-jitter-bias:jitter+bias)),10,in);
    in.jump[side]=side?(x>=176&&!(state.lastContact==1&&state.touches>1)):(x<105&&(state.lastContact!=0||state.touches<2));
    return;
  }
  bool jump=false;
  switch(state.servePlan) {
    case 0: jump=moveToward(state,side,side?232:55,2,in);break;
    case 1: jump=moveToward(state,side,side?202:84,2,in);break;
    case 2: jump=moveToward(state,side,side?208:80,2,in);break;
    case 3: case 4:
      if(!state.servePhase) {
        int target=state.servePlan==3?(side?250:44):(side?190:90);
        jump=moveToward(state,side,target,2,in);
        if(jump) state.servePhase=1;
      } else {moveToward(state,side,side?(state.servePlan==3?220:230):58,2,in);jump=true;}
      break;
    case 5:
      if(!state.servePhase) {
        if(moveToward(state,side,side?277:3,2,in)) state.servePhase=1;
      } else {
        int old=state.servePhase;state.servePhase=word(old+1);
        moveToward(state,side,side?272-old:old+8,1,in);jump=true;
      }
      break;
  }
  in.jump[side]=jump;
}
void Match::advanceAnimation() {
  int old=state.ballFrameCountdown;
  state.ballFrameCountdown=word(old-1);
  if(old==0) {
    state.ballFrameCountdown=magnitude(word(12-sar(word(magnitude(state.vx)+magnitude(state.vy)),6)));
    state.ballFrame=(state.ballFrame+1)&3;
  }
}
void Match::step(const Inputs& human) {
  Inputs in=human;events=0;
  if(state.finished) return;
  if(state.rallyTicks) {
    // 1747 runs a nested 21-iteration minimum settling loop; RNG is not advanced here.
    Inputs settling=in;settling.jump[0]=settling.jump[1]=false;
    for(int i=0;i<2;++i) if(state.computer[i]) {
      settling.left[i]=state.controlDirection[i]<0;settling.right[i]=state.controlDirection[i]>0;
    }
    players(settling);
    if(magnitude(state.vx)>state.rallyMaxX) state.vx=state.vx<0?-state.rallyMaxX:state.rallyMaxX;
    if(magnitude(state.vy)>state.rallyMaxY) state.vy=state.vy<0?-state.rallyMaxY:state.rallyMaxY;
    contacts(settling);moveBall();advanceAnimation();
    if(state.rallyTicks>1) --state.rallyTicks;
    else if(state.player[0].phase==-1&&state.player[1].phase==-1) finishRally();
    return;
  }
  state.random=(state.random*5u+1u)&65535u;
  for(int i=0;i<2;++i) if(state.computer[i]) computerInputs(i,in);
  for(int i=0;i<2;++i) state.controlDirection[i]=direction(in,i);
  players(in);
  bool wasWaiting=state.waitingServe;
  contacts(in);
  bool alive=true;
  if(!wasWaiting) alive=moveBall();
  advanceAnimation();
  if(!alive||state.touches>2) {
    state.winner=state.touches>2?1-state.lastContact:(state.ballX<150?1:0);
    advanceAnimation(); // 1747 begins with an additional 1452 render.
    state.rallyTicks=21;
    state.rallyMaxX=sar(magnitude(state.vx),3);state.rallyMaxY=sar(magnitude(state.vy),3);
  }
}
}

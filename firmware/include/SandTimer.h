#pragma once
#include <stdint.h>

// direction 表示本轮朝下的一端。到时后仅接受相反方向。
class SandTimer {
  uint32_t previous=0, changed=0;
  int candidate=0;
public:
  uint32_t elapsed=0;
  int direction=0;
  bool running=false;

  uint32_t durationMs=60000;
  void reset(){
    elapsed=0;
    direction=0;
    pause(0);
  }
  uint32_t progress() const {
    return uint32_t(uint64_t(elapsed)*60000/durationMs);
  }
  unsigned remaining() const {return (durationMs-elapsed+999)/1000;}
  bool finished()const {return elapsed>=durationMs;}
  void pause(uint32_t now){
    running=false;
    previous=now;
    candidate=0;
    changed=now;
  }
  void tick(uint32_t now,float right){
    if(running){
      uint32_t dt=now-previous;
      if(dt>=durationMs-elapsed){elapsed=durationMs;running=false;}
      else elapsed+=dt;
    }
    previous=now;
    // 启动约需倾斜 35°，接近水平时暂停，避免临界角抖动。
    float limit=running?.30f:.58f;
    int side=right>limit?1:(right< -limit?-1:0);
    if(side!=candidate){
      candidate=side;
      changed=now;
      running=false;
    }
    if(!side || now-changed<350)return;
    if(!direction || (finished() && side==-direction)){
      direction=side;
      elapsed=0;
    }
    running=side==direction && !finished();
  }
};

class SandEditor {
  uint32_t lastAction=0;
  int cursor=-1;
  unsigned digits[4]={};
public:
  bool active()const {return cursor>=0;}
  int column()const {return cursor<2?cursor:cursor+1;}
  bool expired(uint32_t now)const {return active() && now-lastAction>=20000;}
  void cancel(){cursor=-1;}
  void start(unsigned seconds,uint32_t now){
    digits[0]=seconds/600;
    digits[1]=seconds/60%10;
    digits[2]=seconds%60/10;
    digits[3]=seconds%10;
    cursor=0;
    lastAction=now;
  }
  void increment(uint32_t now){
    if(!active())return;
    digits[cursor]=(digits[cursor]+1)%(cursor==2?6:10);
    lastAction=now;
  }
  unsigned seconds()const {
    return digits[0]*600+digits[1]*60+digits[2]*10+digits[3];
  }
  bool advance(uint32_t now){
    lastAction=now;
    if(cursor<3){++cursor;return false;}
    if(!seconds())return false;
    cancel();
    return true;
  }
};

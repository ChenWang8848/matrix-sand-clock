#include "Config.h"
#include "ClockMode.h"
#include "AudioMode.h"
#include "FluidMode.h"

HT1632C_32x8 matrix(PIN_CS,PIN_WR,PIN_DATA);
ClockMode clockMode;
AudioMode audio;
FluidMode fluid;
const char* names[]={"CLK","MIC","H2O","SAND"};
const uint8_t levels[]={2,6,10,15};
int mode=0,brightness=2;
uint32_t bannerStart=0;
const char* label="CLK";
void banner(const char* s){
  label=s;bannerStart=millis();Serial.println(s);
}
void shortTap(){
  if(fluid.editing()){fluid.incrementTime();return;}
  if(fluid.calibrating()){fluid.confirmPose();return;}
  mode=(mode+1)%MODE_COUNT;
  if(mode==MODE_AUDIO)audio.begin();
  if(mode==MODE_SAND)fluid.resetSand();
  banner(names[mode]);
}

void touch(){
  static bool raw=false,held=false,handled=false;
  static uint32_t changed=0,start=0;
  uint32_t now=millis();
  bool v=digitalRead(PIN_TOUCH)==HIGH;
  if(v!=raw){raw=v;changed=now;}
  if(held!=raw && now-changed>=35){
    held=raw;
    if(held){start=now;handled=false;}
    else if(!handled){
      if(now-start<1200)shortTap();
      else if(mode==MODE_CLOCK){
        brightness=(brightness+1)%4;
        matrix.setBrightness(levels[brightness]);
        const char* text[]={"BR1","BR2","BR3","BR4"};
        banner(text[brightness]);
      }
    }
  }
  if(!held || handled)return;
  uint32_t duration=now-start;
  if(mode==MODE_SAND && duration>=1200){
    handled=true;
    const char* notice=fluid.editTime();
    if(notice)banner(notice);
  }else if(mode==MODE_CLOCK && duration>=5000){
    handled=true;
    clockMode.offer();
    banner("NET");
  }else if(mode==MODE_AUDIO && duration>=2500){
    handled=true;
    clockMode.startOTA();
    mode=MODE_CLOCK;
    banner(clockMode.inOTA()?"OTA":"ERR");
  }else if(mode==MODE_FLUID && duration>=2500){
    handled=true;
    if(fluid.calibrating()){fluid.cancelCalibration();banner("H2O");}
    else fluid.beginCalibration();
  }
}
void setup(){
  Serial.begin(115200);pinMode(PIN_TOUCH,INPUT);
  matrix.begin(HT1632_COM_8NMOS);matrix.setBrightness(levels[brightness]);
  audio.begin();fluid.begin();clockMode.begin();banner("CLK");
}
void loop(){
  if(!clockMode.inOTA())touch();
  clockMode.tick();
  uint32_t elapsed=millis()-bannerStart;
  if(label && elapsed<500){
    static uint32_t last=0;
    if(millis()-last>=20){
      last=millis();matrix.clear();
      int target=(33-6*int(strlen(label)))/2;
      int x=target;
      if(elapsed<160)x=32-int(elapsed)*(32-target)/160;
      if(elapsed>370)x=target-int(elapsed-370)*(33-target)/130;
      matrix.drawString(x,0,label);matrix.update();
    }
  }else{
    label=nullptr;
    if(mode==0)clockMode.update(matrix);
    else if(mode==1)audio.update(matrix);
    else fluid.update(matrix,mode==MODE_SAND);
  }
  if(mode==1)yield();else delay(1);
}

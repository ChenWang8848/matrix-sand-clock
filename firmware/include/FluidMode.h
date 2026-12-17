#pragma once
#include <Wire.h>
#include "SandTimer.h"
#include <EEPROM.h>
#include <math.h>
#include "Config.h"
#include "HT1632C_32x8.h"

class FluidMode {
  uint8_t addr=0, pos[52];
  bool occupied[256]={};
  uint32_t frame=0,retry=0;
  float gx=0,gy=1;
  int prev[3]={};
  bool ready=false;
  int splash=0;
  struct Vector {
    float x,y,z;
    float dot(Vector b) const {return x*b.x+y*b.y+z*b.z;}
    Vector scaled(float k) const {return {x*k,y*k,z*k};}
    Vector operator+(Vector b) const {return {x+b.x,y+b.y,z+b.z};}
    Vector normalized() const {return scaled(1.0f/sqrtf(dot(*this)));}
  };
  struct Calibration {uint32_t signature; Vector down,right;};
  static constexpr uint32_t signature=0x47524131;
  Calibration saved{};
  Vector upright{},sampleSum{},firstSample{};
  uint8_t stage=0,samples=0;
  bool sampling=false,moving=false;
  uint32_t sampleStart=0;
  void takeSample(Vector a){
    if(!samples)firstSample=a;
    Vector change=a+firstSample.scaled(-1);
    float magnitude=a.dot(a);
    moving|=magnitude<.75f || magnitude>1.3f || change.dot(change)>.0225f;
    sampleSum=sampleSum+a;
    if(++samples<24)return;
    sampling=false;
    if(moving || sampleSum.dot(sampleSum)<1) {
      Serial.println("CAL hold steady");stage=stage==1?3:4;return;
    }
    Vector v=sampleSum.normalized();
    if(stage==1){upright=v;stage=2;Serial.println("CAL RIGHT");return;}
    const float along=v.dot(upright);
    if(fabsf(along)>.45f){stage=4;Serial.println("CAL rotate right edge down 90 degrees");return;}
    Calibration next{signature,upright,(v+upright.scaled(-along)).normalized()};
    EEPROM.put(0,next);
    bool stored=EEPROM.commit();
    saved=next;gx=0;gy=0;splash=0;stage=0;
    Serial.println(stored?"CAL saved":"CAL active, flash write failed");
    result=stored?"OK":"RAM";
    resultAt=millis();
  }
  const char* result=nullptr;
  uint32_t resultAt=0;
  void probe(){
    retry=millis(); ready=false;
    for(int i=0x68;i<=0x69;i++){
      Wire.beginTransmission(i); Wire.write(0x6B); Wire.write(0);
      if(!Wire.endTransmission()){addr=i;Serial.printf("IMU %02X\n",i);return;}
    }
    Serial.println("IMU missing");
  }
  bool read(){
    Wire.beginTransmission(addr);Wire.write(0x3B);
    if(Wire.endTransmission(false)||Wire.requestFrom(int(addr),6)!=6)return false;
    int a[3],delta=0;
    for(int i=0;i<3;i++){
      int hi=Wire.read();
      a[i]=int16_t((hi<<8)|Wire.read());
      delta+=abs(a[i]-prev[i]);prev[i]=a[i];
    }
    if(ready && delta>18000)splash=6;
    ready=true;
    Vector gravity={a[0]/16384.f,a[1]/16384.f,a[2]/16384.f};
    if(sampling && millis()-sampleStart>=350)takeSample(gravity);
    float right=saved.signature==signature?gravity.dot(saved.right):RIGHT_SIGN*a[RIGHT_AXIS]/16384.f;
    float down=saved.signature==signature?gravity.dot(saved.down):DOWN_SIGN*a[DOWN_AXIS]/16384.f;
    gx=.7f*gx+.3f*right;
    gy=.7f*gy+.3f*down;
    return true;
  }
  bool move(int i,int dx,int dy){
    int x=pos[i]%32+dx,y=pos[i]/32+dy;
    if(x<0||x>=32||y<0||y>=8||occupied[y*32+x])return false;
    occupied[pos[i]]=false;pos[i]=y*32+x;occupied[pos[i]]=true;return true;
  }
  SandTimer sand;
  SandEditor editor;
  static constexpr int timerOffset=32;
  static_assert(sizeof(Calibration)<=timerOffset,"Calibration overlaps timer");
  static constexpr uint32_t timerTag=0x53440000;
  void drawTime(HT1632C_32x8& m,unsigned seconds,int cursor=-1){
    char text[6];
    snprintf(text,sizeof text,"%02u:%02u",seconds/60,seconds%60);
    for(int i=0;i<5;++i){
      int x=1+i*6;
      if(i!=cursor || millis()%700<500)m.drawChar(x,0,text[i]);
      if(i==cursor)m.drawLine(x,7,x+4,7);
    }
  }
  void renderSand(HT1632C_32x8& m){
    if(!sand.running){
      if(sand.finished()){
        m.drawString(4,0,"DONE");
        if((millis()/400)%2)m.drawLine(0,7,31,7);
      }else{
        drawTime(m,sand.remaining());
        if(sand.direction){
          int x=sand.direction>0?31:0;
          m.drawLine(x,2,x,5);
        }
      }
      return;
    }
    auto pixel=[&](int x,int y){m.setPixel(sand.direction>0?x:31-x,y);};
    for(int x=0;x<32;x++){
      int edge=x<12||x>19?0:(x<16?x-11:20-x);
      if(edge>3)edge=3;
      pixel(x,edge);pixel(x,7-edge);
    }
    const uint32_t progress=sand.progress();
    const int filled=progress/1000;
    const int phase=progress%1000;
    const int order[]={3,4,2,5,1,6};
    for(int i=0;i<filled;i++)pixel(30-i/6,order[i%6]);
    for(int i=0;i<59-filled;i++)pixel(10-i/6,order[i%6]);
    // 沙粒从瓶颈穿过时只点亮一个中心像素。
    int drop=11+phase*(20-filled/6)/1000;
    if(drop>=14 && drop<=17){
      int x=sand.direction>0?drop:31-drop;
      m.setPixel(x,3,0);m.setPixel(x,4,0);
    }
    pixel(drop,3+filled%2);
  }
public:
  bool editing() const {return editor.active();}
  void incrementTime(){editor.increment(millis());}
  const char* editTime(){
    uint32_t now=millis();
    if(!editing()){
      sand.pause(now);
      editor.start(sand.durationMs/1000,now);
      return "SET";
    }
    if(editor.column()==4 && !editor.seconds()){editor.advance(now);return "ZERO";}
    if(!editor.advance(now))return nullptr;
    unsigned seconds=editor.seconds();
    sand.durationMs=seconds*1000;
    resetSand();
    EEPROM.put(timerOffset,timerTag|seconds);
    return EEPROM.commit()?"OK":"RAM";
  }
  void resetSand(){sand.reset();gx=0;gy=0;ready=false;}
  bool calibrating() const {return stage!=0;}
  void beginCalibration(){stage=1;sampling=false;result=nullptr;Serial.println("CAL FLAT");}
  void cancelCalibration(){stage=0;sampling=false;}
  void confirmPose(){
    if(!addr || sampling || !stage)return;
    if(stage==3)stage=1;
    if(stage==4)stage=2;
    sampleSum={};samples=0;moving=false;sampleStart=millis();sampling=true;
  }
  void begin(){
    EEPROM.begin(64);EEPROM.get(0,saved);
    uint32_t setting=0;
    EEPROM.get(timerOffset,setting);
    unsigned seconds=setting&0xffff;
    if((setting&0xffff0000)==timerTag && seconds>=1 && seconds<=5999)
      sand.durationMs=seconds*1000;
    if(saved.signature==signature){
      const float a=saved.down.dot(saved.down),b=saved.right.dot(saved.right);
      if(!(a>.95f && a<1.05f && b>.95f && b<1.05f && fabsf(saved.down.dot(saved.right))<.05f))
        saved.signature=0;
    }
    Wire.begin(PIN_SDA,PIN_SCL); Wire.setClock(400000);
    for(int i=0;i<52;i++){pos[i]=i+96;occupied[pos[i]]=true;}
    probe();
  }
  void update(HT1632C_32x8& m,bool timerMode=false){
    if(millis()-frame<25)return;
    frame=millis();m.clear();
    if(timerMode && editing()){
      if(editor.expired(frame))editor.cancel();
      else{
        drawTime(m,editor.seconds(),editor.column());
        m.update();
        return;
      }
    }
    if(!addr && frame-retry>2000)probe();
    if(!addr||!read()){
      if(addr){addr=0;retry=frame;}
      sand.pause(frame);
      sampling=false;
      m.drawString(7,0,"IMU");m.update();return;
    }
    if(timerMode){
      sand.tick(frame,gx);
      renderSand(m);
      m.update();
      return;
    }
    if(stage || (result && millis()-resultAt<1000)){
      const char* prompt= !stage ? result : sampling ? "HOLD" : stage==1 ? "FLAT" : stage==2 ? "RGHT" : "AGAIN";
      m.drawString((32-(int)strlen(prompt)*6+1)/2,0,prompt);m.update();return;
    }
    // 随机化更新次序，避免粒子总往同一侧堆积
    for(int i=51;i>0;i--){int j=random(i+1);uint8_t p=pos[i];pos[i]=pos[j];pos[j]=p;}
    int sx=abs(gx)<.06f?0:(gx>0?1:-1);
    int sy=abs(gy)<.06f?0:(gy>0?1:-1);
    for(int i=0;i<52;i++){
      if(splash){move(i,random(-1,2),random(-1,2));continue;}
      if(!sx&&!sy)continue;
      bool vertical=abs(gy)>=abs(gx);
      int side=random(2)?1:-1;
      if(vertical){
        if(sx && random(100)<abs(gx)*100 && move(i,sx,sy))continue;
        if(move(i,0,sy))continue;
        if(sx){if(!move(i,sx,sy))move(i,sx,0);}
        else if(!move(i,side,sy))move(i,-side,sy);
      }else{
        if(move(i,sx,0))continue;
        if(sy){if(!move(i,sx,sy))move(i,0,sy);}
        else if(!move(i,sx,side))move(i,sx,-side);
      }
    }
    if(splash)--splash;
    for(auto p:pos)m.setPixel(p%32,p/32);
    m.update();
  }
};

#pragma once
#include "Config.h"
#include "HT1632C_32x8.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <coredecls.h>
#include <ESP8266HTTPUpdateServer.h>
#include <time.h>

class ClockMode {
  ESP8266WebServer web{80}, updateWeb{80};
  ESP8266HTTPUpdateServer updater;
  bool upgrading=false;
  char passwordCode[5]={};
  uint32_t started=0,last=0,interval=0,frame=0;
  bool connecting=false,configured=false,ntp=false;
  String ssid,key;
  char code[5]={};
  void station(){
    connecting=true; ntp=false; started=millis();
    WiFi.mode(WIFI_STA);
    if(ssid.length()) WiFi.begin(ssid.c_str(),key.c_str());
    else WiFi.begin();
  }
  void sleepRadio(uint32_t wait){
    WiFi.mode(WIFI_OFF); connecting=false; portal=false;
    last=millis(); interval=wait;
  }
public:
  bool portal=false;
  volatile bool synced=false;
  void offer(){
    if(portal) return;
    connecting=false; WiFi.disconnect(false); WiFi.mode(WIFI_AP);
    snprintf(code,sizeof code,"%04u",unsigned(os_random()%10000));
    String ap="Matrix-"+String(ESP.getChipId(),HEX);
    WiFi.softAP(ap.c_str(),(String("Desk")+code).c_str());
    web.begin(); started=millis(); portal=true;
    Serial.println(ap+"  http://192.168.4.1");
  }
  bool inOTA() const {return upgrading;}
  void startOTA(){
    if(upgrading)return;
    if(portal){web.stop();portal=false;}
    connecting=false;configured=false;
    WiFi.disconnect(false);WiFi.mode(WIFI_AP);
    WiFi.softAPdisconnect(false);
    snprintf(code,sizeof code,"%04u",unsigned(os_random()%10000));
    snprintf(passwordCode,sizeof passwordCode,"%04u",unsigned(os_random()%10000));
    String ap="Matrix-OTA-"+String(ESP.getChipId(),HEX);
    if(!WiFi.softAP(ap.c_str(),(String("Desk")+code).c_str(),1,false,1)){
      sleepRadio(10000);Serial.println("OTA AP failed");return;
    }
    updater.updateCredentials("admin",String("Flash")+passwordCode);
    updateWeb.begin();started=millis();upgrading=true;
    Serial.println(ap+" http://192.168.4.1/");
  }
  void begin(){
    updateWeb.on("/",HTTP_GET,[this](){
      updateWeb.send(200,"text/html; charset=utf-8",R"HTML(<meta name="viewport" content="width=device-width,initial-scale=1"><h2>Matrix · ESP8266</h2><p>使用本机的 firmware.bin，更新中保持供电。用户名 admin，密码为 Flash 加屏幕 B 组数字。</p><a href="/update">进入更新页</a><p>只使用 Firmware 栏，点击 Update Firmware。</p>)HTML");
    });
    updater.setup(&updateWeb,"/update","admin","inactive");
    WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(false);
    settimeofday_cb([this](bool network){if(network && connecting && ntp) synced=true;});
    web.on("/",HTTP_GET,[this](){
      web.send(200,"text/html; charset=utf-8",R"HTML(<meta name="viewport" content="width=device-width"><h2>点阵时钟 · 2.4 GHz</h2><form method="post" action="/join">网络名称 <input name="s" required maxlength="32"><p>无线密码 <input type="password" name="p" maxlength="63"></p><button>连接并校时</button></form>)HTML");
    });
    web.on("/join",HTTP_POST,[this](){
      String s=web.arg("s"),p=web.arg("p");
      if(!s.length()||s.length()>32||p.length()>63||(p.length()&&p.length()<8)){
        web.send(400,"text/plain; charset=utf-8","请检查网络名称和密码长度");return;
      }
      ssid=s;key=p; configured=true;
      web.send(200,"text/plain; charset=utf-8","正在连接，热点将关闭。若失败，请用屏幕上的新数字重新连接。");
    });
    if(WiFi.SSID().length())station(); else offer();
  }
  void tick(){
    uint32_t age=millis()-started;
    if(upgrading){
      updateWeb.handleClient();
      if(age>=300000){
        updateWeb.stop();upgrading=false;WiFi.softAPdisconnect(true);
        station();
      }
      return;
    }
    if(portal){
      web.handleClient();
      if(configured){
        configured=false; delay(60); web.stop(); portal=false;
        WiFi.mode(WIFI_STA); WiFi.persistent(true);
        station(); WiFi.persistent(false);
      }else if(age>180000){web.stop();sleepRadio(600000);}
    }else if(connecting){
      if(!ntp && WiFi.status()==WL_CONNECTED){
        ntp=true; synced=false;
        configTime(0,0,NTP_SERVER1,NTP_SERVER2,NTP_SERVER3);
      }
      if(ntp && synced){Serial.println("NTP OK");sleepRadio(7200000);}
      else if(age>30000){
        if(!ntp && time(nullptr)<1700000000) offer();
        else sleepRadio(300000);
      }
    }else if(uint32_t(millis()-last)>=interval) station();
  }
  void update(HT1632C_32x8& m){
    if(millis()-frame<125)return;
    frame=millis(); m.clear();
    time_t stamp=time(nullptr);
    if(upgrading){
      uint32_t phase=((frame-started)/2200)%3;
      if(!phase)m.drawString(7,0,"OTA");
      else{
        m.drawString(1,0,phase==1?"A":"B");
        m.drawString(8,0,phase==1?code:passwordCode);
      }
    }else if(portal)m.drawString(4,0,(frame/2000)%2?code:"WIFI");
    else if(stamp<1700000000)m.drawString(1,0,connecting?"SYNC":"--:--");
    else{
      stamp+=GMT_OFFSET_SEC;
      int h=stamp/3600%24,mi=stamp/60%60,sec=stamp%60;
      const uint8_t digits[10][4]={{62,65,65,62},{0,66,127,64},{98,81,73,70},{34,65,73,54},{24,20,18,127},{39,69,69,57},{62,73,73,48},{1,113,13,3},{54,73,73,54},{6,73,73,62}};
      int v[]={h/10,h%10,mi/10,mi%10};
      for(int i=0;i<4;i++)for(int x=0;x<4;x++)for(int y=0;y<7;y++)
        if(digits[v[i]][x]&(1<<y))m.setPixel(5+i*5+(i>=2?3:0)+x,y);
      if(!(sec&1)){m.setPixel(15,2);m.setPixel(15,5);}
      m.setPixel(sec*32/60,7);
    }
    m.update();
  }
};

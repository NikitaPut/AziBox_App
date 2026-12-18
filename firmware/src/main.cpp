#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <DNSServer.h>
#include "pairing.h"
#include "sound.h"
#include "controls.h"
extern "C" {
#include <user_interface.h>
}
#include "model.h"
#include "arcade.h"
#include "display.h"
#include "generated_web.h"
ESP8266WebServer server(80);
azi::Arcade arcade;
Display screen;
uint32_t layoutPreviewUntil=0;
azi::SoundPlayer sound;azi::TouchControls touch;
bool displayOn=true,autoViews=false,brightnessUp=false,brightnessHeld=false;
uint8_t matrixBrightness=32;uint32_t lastAutoView=0,lastBrightness=0,overlayUntil=0;String overlay;
DNSServer dns;azi::PairingWindow pairingWindow;
const char* wifiPassword="azibox888";
uint8_t frames[azi::maxFrames][azi::frameBytes]={},gamePixels[64]={},saveBuffer[2600]={};
bool loaded[azi::maxFrames]={};
String id,ssid,secret,text;
bool playing=false,led=false,storage=false,dirty=true,ready=false;
unsigned count=1,current=0,intervalMs=250,viewMode=0;uint8_t lightR=255,lightG=190,lightB=100;
uint32_t lastFrame=0,lastRender=0,lastScroll=0;unsigned lastSoundScore=0;int scrollOffset=0;
void error(int code,const char* msg){server.send(code,"text/plain; charset=utf-8",msg);}
bool webOrigin(){String host=server.hostHeader();String origin=server.header("Origin");return (host=="192.168.4.1"||host=="192.168.4.1:80")&&(origin.length()==0||origin=="http://192.168.4.1"||origin=="http://192.168.4.1:80");}
bool browserCookie(){String cookies=server.header("Cookie");for(unsigned start=0;start<cookies.length();){int end=cookies.indexOf(';',start);if(end<0)end=cookies.length();String part=cookies.substring(start,end);part.trim();if(part=="azibox="+secret)return true;start=end+1;}return false;}
bool authorized(){if(!webOrigin()){error(403,"invalid_origin");return false;}if(server.header("X-AziBox-Key")!=secret&&!(server.header("X-AziBox-Client")=="web"&&browserCookie())){error(401,"pairing_required");return false;}return true;}
void webHeaders(){server.sendHeader("Cache-Control","no-store");server.sendHeader("Referrer-Policy","no-referrer");server.sendHeader("X-Content-Type-Options","nosniff");server.sendHeader("X-Frame-Options","DENY");server.sendHeader("Content-Security-Policy","default-src 'self'; script-src 'self'; style-src 'self'; connect-src 'self'; img-src 'self' blob:; object-src 'none'; base-uri 'none'; frame-ancestors 'none'");}
void serveWeb(const WebAsset& asset){if(!webOrigin()){server.sendHeader("Location","http://192.168.4.1/");server.send(302,"text/plain","");return;}webHeaders();server.sendHeader("Content-Encoding","gzip");server.send_P(200,asset.mime,reinterpret_cast<const char*>(asset.data),asset.size);}
void claimController(){if(server.arg("claim")=="1"){dirty=true;}}

void ok(){server.send(200,"application/json","{\"ok\":true}");}
bool argNumber(const char* name,unsigned min,unsigned max,unsigned &v){if(!azi::number(server.arg(name).c_str(),min,max,v)){error(400,"invalid_argument");return false;}return true;}
String pairing(){return "{\"v\":2,\"id\":\""+id+"\",\"ssid\":\""+ssid+"\",\"password\":\""+String(wifiPassword)+"\",\"host\":\"192.168.4.1\",\"key\":\""+secret+"\"}";}
void printPairing(){Serial.println("PAIRING: "+pairing());}
const char* gameLabel(){const char* n[]={"Змейка","Тетрис","Арканоид","Воздушный бой","Танки","Бегун"};return n[arcade.kind];}
bool atomicFile(const String& name,const uint8_t* data,size_t size){File f=LittleFS.open(name+".tmp","w");if(!f)return false;bool good=f.write(data,size)==size;f.close();return good&&LittleFS.rename(name+".tmp",name);}
void reveal(unsigned mode){layoutPreviewUntil=0;viewMode=mode;displayOn=true;overlay="";dirty=true;screen.invalidate();}
void showInfo(const String& message){arcade.pause();displayOn=true;overlay=message;overlayUntil=millis()+15000;scrollOffset=0;dirty=true;}
void touchAction(unsigned action){
 if(action==azi::TouchControls::Hold){brightnessHeld=true;lastBrightness=millis();brightnessUp=matrixBrightness<20;return;}
 if(action==1){if(arcade.active){if(arcade.paused){arcade.resume(millis());sound.play(azi::soundOn,millis(),2);}else{arcade.pause();sound.play(azi::soundOff,millis(),2);}}else{displayOn=!displayOn;dirty=true;sound.play(displayOn?azi::soundOn:azi::soundOff,millis(),2);}}
 else if(action==2){arcade.stop();reveal((viewMode+1)%3);sound.play(azi::soundDouble,millis(),2);lastAutoView=millis();}
 else if(action==3){arcade.stop();autoViews=!autoViews;displayOn=true;dirty=true;lastAutoView=millis();sound.play(azi::soundTriple,millis(),2);}
 else if(action==4)showInfo(WiFi.softAPIP().toString());
 else if(action==5){showInfo("AziBox 0.5.4");sound.play(azi::melody(os_random()%azi::melodyCount),millis(),2);}
}
void gameState(){
 String b="{\"game\":\""+String(azi::Arcade::name(arcade.kind))+"\",\"side\":8,\"active\":"+(arcade.active?"true":"false")+",\"paused\":"+(arcade.paused?"true":"false")+",\"over\":"+(arcade.over?"true":"false")+",\"won\":"+(arcade.won?"true":"false")+",\"score\":"+arcade.score+",\"level\":"+arcade.level+",\"lives\":"+arcade.lives+"}";server.send(200,"application/json",b);
}
void showDisplay(){
 if(pairingWindow.pending){if(millis()-lastRender>=80){lastRender=millis();screen.connectionStatus();}return;}
 if(layoutPreviewUntil){if(int32_t(millis()-layoutPreviewUntil)>=0){layoutPreviewUntil=0;dirty=true;}else{if(millis()-lastRender>=80){lastRender=millis();screen.calibration();}return;}}
 if(!displayOn){if(dirty){screen.light(0,0,0);dirty=false;}return;}
 if(overlay.length()){
  if(int32_t(millis()-overlayUntil)>=0){overlay="";scrollOffset=0;dirty=true;}
  else{if(dirty||millis()-lastScroll>90){lastScroll=millis();screen.message(overlay,scrollOffset++);if(scrollOffset>int(overlay.length()*7+8))scrollOffset=0;dirty=false;}return;}
 }
 if(arcade.active){if(millis()-lastRender>=80){lastRender=millis();arcade.render(gamePixels);screen.game(gamePixels,gameLabel(),arcade.score,arcade.paused,arcade.over);}return;}
 if(viewMode==1){if(dirty||millis()-lastScroll>90){lastScroll=millis();screen.message(text,scrollOffset++);unsigned glyphs=0;for(unsigned i=0;i<text.length();i++)if((uint8_t(text[i])&0xc0)!=0x80)glyphs++;if(scrollOffset>int(glyphs*7+8))scrollOffset=0;dirty=false;}return;}
 if(viewMode==2){if(dirty){screen.light(lightR,lightG,lightB);dirty=false;}return;}
 if(dirty){screen.pixels(frames[current]);dirty=false;}
}
void redirectPortal(){server.sendHeader("Location","http://192.168.4.1/");server.sendHeader("Cache-Control","no-store");server.send(302,"text/plain","");}
void setup(){
 pinMode(LED_BUILTIN,OUTPUT);digitalWrite(LED_BUILTIN,HIGH);pinMode(D6,INPUT);pinMode(D7,OUTPUT);digitalWrite(D7,LOW);Serial.begin(115200);storage=LittleFS.begin();
 if(!storage){Serial.println("Storage unavailable. Stopped to preserve credentials.");return;}
 id=String(ESP.getChipId(),HEX);ssid="AziBox-"+id;
 File f=LittleFS.open("/key","r");if(f){secret=f.readString();f.close();}
 if(secret.length()!=24){secret="";for(int i=0;i<3;i++){char buf[9];snprintf(buf,sizeof(buf),"%08x",static_cast<unsigned>(os_random()));secret+=buf;}if(!atomicFile("/key",reinterpret_cast<const uint8_t*>(secret.c_str()),secret.length()))return;}
 for(unsigned i=0;i<azi::maxFrames;i++){f=LittleFS.open("/m8frame"+String(i),"r");if(f&&f.size()==azi::frameBytes)loaded[i]=f.read(frames[i],azi::frameBytes)==azi::frameBytes;else if(f&&f.size()==768){uint8_t legacy[768];if(f.read(legacy,768)==768){azi::upgradeLegacy(legacy,frames[i]);loaded[i]=true;}}if(f)f.close();}
 f=LittleFS.open("/text","r");if(f){text=f.readString();f.close();}
 f=LittleFS.open("/m8playback","r");if(f){String a=f.readStringUntil(',');String b=f.readString();unsigned n,ms;if(azi::number(a.c_str(),1,8,n)&&azi::number(b.c_str(),100,2000,ms)){bool valid=true;for(unsigned i=0;i<n;i++)if(!loaded[i])valid=false;if(valid){count=n;intervalMs=ms;playing=true;}}f.close();}
 WiFi.persistent(false);WiFi.mode(WIFI_AP);if(!WiFi.softAP(ssid.c_str(),wifiPassword,1,false,2))return;
 dns.start(53,"*",IPAddress(192,168,4,1));screen.begin();f=LittleFS.open("/m8layout","r");if(f){unsigned r,z,m=0;String a=f.readStringUntil(','),b=f.readStringUntil(','),c=f.readString();if(azi::number(a.c_str(),0,3,r)&&azi::number(b.c_str(),0,1,z)&&(c.length()==0||azi::number(c.c_str(),0,1,m))){screen.rotation=r;screen.serpentine=z;screen.mirrorX=m;}f.close();}Serial.println("\nAziBox 0.5.4");printPairing();server.collectHeaders("X-AziBox-Key","X-AziBox-Client","Cookie","Origin");
 for(unsigned i=0;i<sizeof(webAssets)/sizeof(webAssets[0]);i++){const WebAsset* asset=&webAssets[i];server.on(asset->path,HTTP_GET,[asset]{serveWeb(*asset);});}
 server.on("/v1/browser",HTTP_POST,[]{if(!authorized())return;webHeaders();server.sendHeader("Set-Cookie","azibox="+secret+"; Path=/; HttpOnly; SameSite=Strict; Max-Age=31536000");ok();});
 server.on("/v1/state",HTTP_GET,[]{if(!authorized())return;claimController();
 const char* display="ws2812b";
 String body="{\"api\":1,\"id\":\""+id+"\",\"firmware\":\"0.5.4\",\"display\":\""+display+"\",\"frameSide\":8,\"games\":[\"snake\",\"tetris\",\"arkanoid\",\"air\",\"tanks\",\"runner\"],\"led\":"+(led?"true":"false")+",\"playing\":"+(playing?"true":"false")+",\"current\":"+current+",\"count\":"+count+",\"interval\":"+intervalMs+",\"heap\":"+ESP.getFreeHeap()+",\"rotation\":"+screen.rotation+",\"zigzag\":"+(screen.serpentine?"true":"false")+",\"mirrorX\":"+(screen.mirrorX?"true":"false")+"}";server.send(200,"application/json",body);});
 server.on("/v1/info",HTTP_GET,[]{if(!webOrigin()){error(403,"invalid_origin");return;}server.send(200,"application/json","{\"id\":\""+id+"\",\"ssid\":\""+ssid+"\",\"side\":8}");});
 server.on("/v1/pair/start",HTTP_POST,[]{if(!webOrigin()){error(403,"invalid_origin");return;}webHeaders();if(!pairingWindow.start((os_random()%2000000000u)+1,millis(),digitalRead(D6)==HIGH)){error(409,"pairing_busy");return;}arcade.pause();server.send(200,"application/json","{\"nonce\":"+String(pairingWindow.nonce)+"}");});
 server.on("/v1/pair/status",HTTP_GET,[]{if(!webOrigin()){error(403,"invalid_origin");return;}webHeaders();unsigned token;if(!argNumber("nonce",1,2000000000,token))return;if(!pairingWindow.matches(token,millis())){error(410,"pairing_expired");return;}if(!pairingWindow.confirmed){server.send(200,"application/json","{\"waiting\":true}");return;}webHeaders();server.sendHeader("Set-Cookie","azibox="+secret+"; Path=/; HttpOnly; SameSite=Strict; Max-Age=31536000");server.send(200,"application/json",pairing());});
 server.on("/v1/layout/test",HTTP_POST,[]{if(!authorized())return;arcade.pause();layoutPreviewUntil=millis()+30000;ok();});
 server.on("/v1/layout",HTTP_POST,[]{if(!authorized())return;unsigned r,z,m=screen.mirrorX;if(!argNumber("rotation",0,3,r)||!argNumber("zigzag",0,1,z)||(server.hasArg("mirror")&&!argNumber("mirror",0,1,m)))return;String cfg=String(r)+","+z+","+m;if(!atomicFile("/m8layout",reinterpret_cast<const uint8_t*>(cfg.c_str()),cfg.length())){error(500,"storage_failed");return;}screen.rotation=r;screen.serpentine=z;screen.mirrorX=m;dirty=true;ok();});
 server.on("/v1/led",HTTP_POST,[]{if(!authorized())return;unsigned v;if(!argNumber("on",0,1,v))return;led=v;digitalWrite(LED_BUILTIN,led?LOW:HIGH);ok();});
 server.on("/v1/light",HTTP_POST,[]{if(!authorized())return;unsigned r,g,b;if(!argNumber("r",0,255,r)||!argNumber("g",0,255,g)||!argNumber("b",0,255,b))return;lightR=r;lightG=g;lightB=b;arcade.stop();playing=false;reveal(2);sound.play(azi::soundDouble,millis(),2);ok();});
 server.on("/v1/text",HTTP_POST,[]{if(!authorized())return;String value=server.arg("plain");if(value.length()>160){error(413,"text_too_long");return;}if(!atomicFile("/text",reinterpret_cast<const uint8_t*>(value.c_str()),value.length())){error(500,"storage_failed");return;}text=value;scrollOffset=0;arcade.stop();playing=false;reveal(1);sound.play(azi::soundDouble,millis(),2);ok();});
 server.on("/v1/game",HTTP_GET,[]{if(!authorized())return;gameState();});
 server.on("/v1/game/save",HTTP_GET,[]{if(!authorized())return;if(!arcade.active){error(409,"game_not_running");return;}arcade.pause();unsigned n=arcade.save(saveBuffer,sizeof(saveBuffer));String b;b.reserve(n*2+60);b="{\"v\":1,\"game\":\""+String(azi::Arcade::name(arcade.kind))+"\",\"data\":\"";for(unsigned i=0;i<n;i++){b+="0123456789abcdef"[saveBuffer[i]>>4];b+="0123456789abcdef"[saveBuffer[i]&15];}b+="\"}";server.send(200,"application/json",b);});
 server.on("/v1/game/load",HTTP_POST,[]{if(!authorized())return;String b=server.arg("plain");if(b.length()%2||b.length()>sizeof(saveBuffer)*2){error(400,"invalid_save");return;}for(unsigned i=0;i<b.length();i++)if(azi::nibble(b[i])<0){error(400,"invalid_save");return;}for(unsigned i=0;i<b.length()/2;i++)saveBuffer[i]=(azi::nibble(b[i*2])<<4)|azi::nibble(b[i*2+1]);if(!arcade.load(saveBuffer,b.length()/2,millis())){error(400,"invalid_save");return;}playing=false;reveal(0);gameState();});
 server.on("/v1/game",HTTP_POST,[]{if(!authorized())return;String action=server.arg("action");
 if(action=="start"){unsigned ms;if(!argNumber("ms",200,800,ms))return;azi::Arcade::Kind k=azi::Arcade::SnakeGame;if(server.hasArg("name")&&!azi::Arcade::parse(server.arg("name").c_str(),k)){error(400,"invalid_game");return;}arcade.start(k,os_random(),millis(),ms);playing=false;reveal(0);}
 else if(action=="input"){unsigned d;if(!argNumber("dir",0,5,d))return;arcade.input(d);arcade.lastInput=millis();}
 else if(action=="ping"){arcade.lastInput=millis();}
 else if(action=="pause")arcade.pause();
 else if(action=="resume"){if(!arcade.active||arcade.over){error(409,"game_not_running");return;}arcade.resume(millis());reveal(0);}
 else if(action=="stop")arcade.stop();else{error(400,"invalid_action");return;}
 gameState();});
 server.on("/v1/frame",HTTP_GET,[]{if(!authorized())return;unsigned slot;if(!argNumber("slot",0,7,slot))return;String b;b.reserve(3850);b="{\"loaded\":"+String(loaded[slot]?"true":"false")+",\"pixels\":\"";if(loaded[slot])for(unsigned i=0;i<azi::frameBytes;i++){b+="0123456789abcdef"[frames[slot][i]>>4];b+="0123456789abcdef"[frames[slot][i]&15];}b+="\"}";server.send(200,"application/json",b);});
 server.on("/v1/frame",HTTP_POST,[]{if(!authorized())return;unsigned slot;if(!argNumber("slot",0,7,slot))return;String body=server.arg("plain");if(!azi::decode(body.c_str(),body.length(),frames[slot])){error(400,"invalid_frame");return;}loaded[slot]=true;arcade.stop();playing=false;current=slot;reveal(0);ok();});
 server.on("/v1/save",HTTP_POST,[]{if(!authorized())return;unsigned slot;if(!argNumber("slot",0,7,slot))return;if(!loaded[slot]){error(409,"empty_frame");return;}if(!atomicFile("/m8frame"+String(slot),frames[slot],azi::frameBytes)){error(500,"storage_failed");return;}ok();});
 server.on("/v1/play",HTTP_POST,[]{if(!authorized())return;unsigned n,ms;if(!argNumber("count",1,8,n)||!argNumber("ms",100,2000,ms))return;for(unsigned i=0;i<n;i++)if(!loaded[i]){error(409,"missing_frame");return;}if(server.arg("persist")=="1"){String cfg=String(n)+","+ms;if(!atomicFile("/m8playback",reinterpret_cast<const uint8_t*>(cfg.c_str()),cfg.length())){error(500,"storage_failed");return;}}arcade.stop();count=n;intervalMs=ms;current=0;lastFrame=millis();playing=true;reveal(0);sound.play(azi::soundDouble,millis(),2);ok();});
 server.on("/v1/stop",HTTP_POST,[]{if(!authorized())return;playing=false;ok();});
 for(const char* path:{"/generate_204","/hotspot-detect.html","/connecttest.txt","/ncsi.txt","/fwlink"})server.on(path,HTTP_GET,redirectPortal);
 server.onNotFound([]{if(!server.uri().startsWith("/v1/"))redirectPortal();else error(404,"not_found");});server.begin();ready=true;
 File brightnessFile=LittleFS.open("/m8brightness","r");if(brightnessFile){unsigned value;if(azi::number(brightnessFile.readString().c_str(),2,32,value))matrixBrightness=value;brightnessFile.close();}
 screen.brightness(matrixBrightness);sound.play(azi::melody(os_random()%azi::melodyCount),millis(),1);
}
void loop(){
 if(!ready){delay(10);return;}if(Serial.available()&&Serial.read()=='?'&&secret.length()==24)printPairing();dns.processNextRequest();server.handleClient();arcade.tick(millis());if(arcade.active&&arcade.score!=lastSoundScore){lastSoundScore=arcade.score;sound.play(azi::soundScore,millis(),0);}
 if(playing&&millis()-lastFrame>=intervalMs){lastFrame=millis();current=(current+1)%count;dirty=true;}
 bool down=digitalRead(D6)==HIGH;
 bool wasPending=pairingWindow.pending;
 pairingWindow.observe(millis(),down);
 if(wasPending){touch.cancel(down,millis());brightnessHeld=false;if(pairingWindow.confirmed)sound.play(azi::soundConnected,millis(),2);dirty=true;}
 else{
  unsigned action=touch.update(down,millis());if(action)touchAction(action);
  if(brightnessHeld&&touch.stable){if(millis()-lastBrightness>=80){lastBrightness=millis();if(brightnessUp&&matrixBrightness<32)matrixBrightness++;else if(!brightnessUp&&matrixBrightness>2)matrixBrightness--;if(matrixBrightness==32)brightnessUp=false;if(matrixBrightness==2)brightnessUp=true;screen.brightness(matrixBrightness);dirty=true;}}
  else if(brightnessHeld){brightnessHeld=false;String value=String(matrixBrightness);if(!atomicFile("/m8brightness",reinterpret_cast<const uint8_t*>(value.c_str()),value.length()))Serial.println("Brightness storage failed");}
 }
 if(autoViews&&!layoutPreviewUntil&&!arcade.active&&displayOn&&!pairingWindow.pending&&overlay.length()==0&&millis()-lastAutoView>=10000){lastAutoView=millis();unsigned next=(viewMode+1)%3;if(next==1&&text.length()==0)next=2;reveal(next);}
 sound.tick(millis(),[](unsigned hz){if(hz)tone(D7,hz);else noTone(D7);});
 showDisplay();delay(1);
}

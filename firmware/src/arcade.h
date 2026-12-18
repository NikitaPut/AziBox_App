#pragma once
#include <stdint.h>
#include <string.h>
namespace azi {
struct Arcade {
 enum Kind {SnakeGame,Tetris,Arkanoid,Air,Tanks,Runner};
 Kind kind=SnakeGame;bool active=false,paused=true,over=false,won=false;bool normalizedRotation=true,centeredRotation=true;
 unsigned score=0,level=1,lives=3;uint32_t lastInput=0,lastTick=0,seed=1;unsigned speed=350;
 uint8_t world[64]={},shots[64]={},body[64]={};unsigned length=3;int x=3,y=6,dx=1,dy=-1,enemy=3,enemyY=0,dir=0,nextDir=1,ballX=3,ballY=5;unsigned piece=0,rotation=0,ticks=0;
 static const char* name(Kind k){const char* n[]={"snake","tetris","arkanoid","air","tanks","runner"};return n[k];}
 static bool parse(const char* s,Kind& k){for(int i=0;i<6;i++)if(!strcmp(s,name(Kind(i)))){k=Kind(i);return true;}return false;}
 unsigned random(unsigned n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
 static bool inside(int a,int b){return a>=0&&a<8&&b>=0&&b<8;}
 void finish(bool victory=false){over=true;won=victory;paused=true;}
 void pause(){paused=true;}void resume(uint32_t now){if(active&&!over){paused=false;lastInput=lastTick=now;}}
 void stop(){active=false;paused=true;}
 void apple(){unsigned free[64],n=0;for(unsigned i=0;i<64;i++){bool used=false;for(unsigned j=0;j<length;j++)if(body[j]==i)used=true;if(!used)free[n++]=i;}if(n)world[free[random(n)]]=3;else finish(true);}
 uint16_t mask()const{
  const uint16_t shapes[]={0x000f,0x0033,0x0072,0x0036,0x0063,0x0071,0x0074};
  uint16_t m=shapes[piece];
  // New games rotate around a fixed centre: 3x3 for J/L/S/T/Z and 4x4 for I.
  // O stays in exactly the same four cells. Old saves retain their old geometry.
  if(centeredRotation){if(piece==1)return 0x0066;if(piece==0)m=0x00f0;}
  const int side=centeredRotation&&piece!=0?3:4;
  for(unsigned r=0;r<rotation;r++){uint16_t t=0;for(int j=0;j<side;j++)for(int i=0;i<side;i++)if(m&(1<<(j*4+i)))t|=1<<(i*4+side-1-j);m=t;}
  if(normalizedRotation&&!centeredRotation){while(m&&!(m&0x000f))m>>=4;while(m&&!(m&0x1111))m>>=1;}
  return m;
 }
 bool fits(int a,int b)const{if(a<0||b<0)return false;auto m=mask();for(int j=0;j<4;j++)for(int i=0;i<4;i++)if(m&(1<<(j*4+i))){if(!inside(a+i,b+j)||world[(b+j)*8+a+i])return false;}return true;}
 void spawn(){x=2;y=0;piece=random(7);rotation=0;if(!fits(x,y))finish();}
 void start(Kind k,uint32_t s,uint32_t now,unsigned ms=350){*this=Arcade();kind=k;seed=s;speed=ms;active=true;paused=false;lastInput=lastTick=now;
 if(k==SnakeGame){body[0]=27;body[1]=26;body[2]=25;dir=nextDir=1;apple();}
 if(k==Tetris)spawn();
 if(k==Arkanoid){x=2;for(int j=0;j<3;j++)for(int i=0;i<8;i++)world[j*8+i]=j%2?8:4;}
 if(k==Tanks){x=3;y=6;for(int j=2;j<6;j+=2)for(int i=0;i<8;i++)if(i!=3&&i!=4)world[j*8+i]=8;world[59]=7;}
 if(k==Runner){x=0;y=6;enemy=7;enemyY=6;for(int j=3;j<=7;j+=4)for(int i=0;i<8;i++)world[j*8+i]=8;for(int j=0;j<7;j++)world[j*8+3]=7;world[17]=world[22]=world[49]=world[54]=4;}}
 void lose(){if(lives>0)--lives;if(!lives)finish();}
 void fire(int a,int b,uint8_t v){if(!inside(a,b))return;int i=b*8+a;if(v>4&&a==x&&b==y){lose();return;}if(v<=4&&a==enemy&&b==enemyY){score+=20;enemy=random(8);enemyY=0;return;}if(world[i]){if(world[i]==7)finish();else world[i]=0;return;}if(!shots[i])shots[i]=v;}
 void input(unsigned d){if(!active||paused||over||d>5)return;
 if(kind==SnakeGame){if(d<4&&d!=(unsigned(dir)+2)%4)nextDir=d;return;}
 if(kind==Tetris){if(d==0||d==4){unsigned old=rotation;int oldX=x;rotation=(rotation+1)%4;
 const int offsets[]={0,-1,1,-2,2};bool rotated=false;
 for(int offset:offsets)if(fits(oldX+offset,y)){x=oldX+offset;rotated=true;break;}
 if(!rotated){rotation=old;x=oldX;}}else if(d==1||d==3){int nx=x+(d==1?1:-1);if(fits(nx,y))x=nx;}else if(d==5){while(fits(x,y+1))y++;tetrisStep();lastTick=lastInput;}else if(d==2&&fits(x,y+1))y++;return;}
 if(kind==Arkanoid){if(d==1&&x<5)x++;if(d==3&&x>0)x--;return;}
 const int ax[]={0,1,0,-1},ay[]={-1,0,1,0};
 if(d<4){int nx=x+ax[d],ny=y+ay[d];dir=d;if(!inside(nx,ny))return;if(kind==Air){if(ny>=4){x=nx;y=ny;}}else if(kind==Tanks){if(!world[ny*8+nx]){x=nx;y=ny;}}else{bool vertical=d==0||d==2;if(world[ny*8+nx]!=8&&(!vertical||world[y*8+x]==7||world[ny*8+nx]==7)){x=nx;y=ny;}}}
 else if(kind==Air)fire(x,y-1,1);
 else if(kind==Tanks)fire(x+ax[dir],y+ay[dir],1+dir);
 else if(kind==Runner){int a=x+(d==4?-1:1),b=y+1;if(inside(a,b)&&world[b*8+a]==8){world[b*8+a]=0;shots[b*8+a]=12;}}}
 void snakeStep(){dir=nextDir;const int ax[]={0,1,0,-1},ay[]={-1,0,1,0};int nx=body[0]%8+ax[dir],ny=body[0]/8+ay[dir];nx=(nx+8)%8;ny=(ny+8)%8;unsigned next=ny*8+nx;bool eat=world[next]==3;for(unsigned i=0;i<length-(eat?0:1);i++)if(body[i]==next){finish();return;}if(eat){world[next]=0;score+=10;if(length<64)length++;}for(unsigned i=length-1;i;i--)body[i]=body[i-1];body[0]=next;if(eat)apple();}
 void tetrisStep(){if(!fits(x,y)){finish();return;}if(fits(x,y+1)){y++;return;}auto m=mask();for(int j=0;j<4;j++)for(int i=0;i<4;i++)if(m&(1<<(j*4+i)))world[(y+j)*8+x+i]=2+piece%6;
 for(int row=7;row>=0;row--){bool full=true;for(int i=0;i<8;i++)if(!world[row*8+i])full=false;if(full){for(int j=row;j>0;j--)memcpy(world+j*8,world+(j-1)*8,8);memset(world,0,8);score+=100;row++;}}spawn();}
 void arkanoidStep(){int nx=ballX+dx,ny=ballY+dy;if(nx<0||nx>7){dx=-dx;nx=ballX+dx;}if(ny<0){dy=1;ny=1;}if(ny==7){if(nx>=x&&nx<x+3){dy=-1;ny=5;score++;}else{lose();ballX=x+1;ballY=5;dy=-1;return;}}if(inside(nx,ny)&&world[ny*8+nx]){world[ny*8+nx]=0;score+=10;dy=-dy;ny=ballY;}ballX=nx;ballY=ny;bool any=false;for(auto v:world)if(v)any=true;if(!any)finish(true);}
 void combatStep(){uint8_t next[64]={};const int ax[]={0,1,0,-1},ay[]={-1,0,1,0};for(int i=0;i<64;i++)if(shots[i]&&shots[i]<=8){unsigned d=(shots[i]-1)%4;bool hostile=shots[i]>4;int a=i%8+ax[d],b=i/8+ay[d];if(!inside(a,b))continue;int cell=b*8+a;if(hostile&&a==x&&b==y){lose();continue;}if(!hostile&&a==enemy&&b==enemyY){score+=20;enemy=random(8);enemyY=0;continue;}if(world[cell]){if(world[cell]==7)finish();else world[cell]=0;continue;}next[cell]=shots[i];}memcpy(shots,next,64);
 if(ticks%3==0){if(kind==Air){if(++enemyY>7){enemyY=0;enemy=random(8);lose();}if(enemy==x&&enemyY==y){lose();enemyY=0;}}else{int a=enemy+(enemy<x?1:enemy>x?-1:0);if(inside(a,enemyY)&&!world[enemyY*8+a])enemy=a;if(ticks%6==0&&enemyY<6&&!world[(enemyY+1)*8+enemy])enemyY++;}fire(enemy,enemyY+1,7);}}
 void runnerStep(){for(int i=0;i<64;i++)if(shots[i]){if(--shots[i]==0){world[i]=8;if(i==y*8+x)lose();}}if(world[y*8+x]==4){world[y*8+x]=0;score+=10;}if(y<7&&world[(y+1)*8+x]!=8&&world[y*8+x]!=7)y++;
 if(ticks%3==0){int a=enemy+(enemy<x?1:enemy>x?-1:0);if(inside(a,enemyY)&&world[enemyY*8+a]!=8)enemy=a;if(enemyY<7&&world[(enemyY+1)*8+enemy]!=8)enemyY++;}if(enemy==x&&enemyY==y){lose();x=0;y=6;}bool gold=false;for(auto v:world)if(v==4)gold=true;if(!gold)finish(true);}
 // Keep the existing 200/350/500 ms protocol values compatible with older apps and saves.
 // No score/level acceleration and no catch-up loop: every ball cell remains visible for a full step.
 unsigned stepMs()const{unsigned ms=speed*(kind==Tetris?3u:2u);unsigned minimum=kind==Tetris?900u:(kind==Arkanoid||kind==Air?600u:400u);return ms<minimum?minimum:ms;}
 void tick(uint32_t now){if(!active||over||paused)return;if(uint32_t(now-lastInput)>2500){pause();return;}unsigned step=stepMs();if(uint32_t(now-lastTick)<step)return;lastTick=now;ticks++;switch(kind){case SnakeGame:snakeStep();break;case Tetris:tetrisStep();break;case Arkanoid:arkanoidStep();break;case Air:case Tanks:combatStep();break;case Runner:runnerStep();break;}level=1+score/100;}
 void render(uint8_t* out)const{memcpy(out,world,64);if(!active)return;if(kind==SnakeGame){for(unsigned i=0;i<length;i++)out[body[i]]=i?2:5;}else if(kind==Tetris){auto m=mask();for(int j=0;j<4;j++)for(int i=0;i<4;i++)if((m&(1<<(j*4+i)))&&inside(x+i,y+j))out[(y+j)*8+x+i]=2+piece%6;}else if(kind==Arkanoid){for(int i=0;i<3;i++)out[56+x+i]=2;out[ballY*8+ballX]=5;}else{out[y*8+x]=2;out[enemyY*8+enemy]=3;for(int i=0;i<64;i++)if(shots[i]&&kind!=Runner)out[i]=5;}}
 unsigned save(uint8_t* out,unsigned cap)const{if(cap<300||!active)return 0;memset(out,0,300);out[0]='A';out[1]='8';out[2]=1;out[3]=kind;out[4]=over;out[5]=won;out[6]=lives;out[7]=length;
 unsigned values[]={score,level,seed,speed,(unsigned)x,(unsigned)y,(unsigned)(dx+1),(unsigned)(dy+1),(unsigned)enemy,(unsigned)enemyY,(unsigned)dir,(unsigned)ballX,(unsigned)ballY,piece,rotation,ticks};for(unsigned i=0;i<16;i++)for(unsigned b=0;b<4;b++)out[8+i*4+b]=values[i]>>(b*8);memcpy(out+72,world,64);memcpy(out+136,shots,64);memcpy(out+200,body,64);out[264]=nextDir;out[265]=centeredRotation?2:(normalizedRotation?1:0);uint32_t hash=2166136261u;for(unsigned i=0;i<296;i++)hash=(hash^out[i])*16777619u;for(unsigned b=0;b<4;b++)out[296+b]=hash>>(b*8);return 300;}
 bool load(const uint8_t* in,unsigned n,uint32_t now){if(n!=300||in[0]!='A'||in[1]!='8'||in[2]!=1||in[3]>5||in[4]>1||in[5]>1||in[6]>3||in[7]<3||in[7]>64||in[264]>3||in[265]>2)return false;uint32_t hash=2166136261u,expected=0;for(unsigned i=0;i<296;i++)hash=(hash^in[i])*16777619u;for(unsigned b=0;b<4;b++)expected|=uint32_t(in[296+b])<<(b*8);if(hash!=expected)return false;
 uint32_t v[16]={};for(unsigned i=0;i<16;i++)for(unsigned b=0;b<4;b++)v[i]|=uint32_t(in[8+i*4+b])<<(b*8);if(v[0]>10000000||v[1]>100001||v[3]<200||v[3]>800||v[4]>7||v[5]>7||v[6]>2||v[7]>2||v[8]>7||v[9]>7||v[10]>3||v[11]>7||v[12]>7||v[13]>6||v[14]>3)return false;for(unsigned i=0;i<64;i++)if(in[72+i]>10||in[136+i]>12||in[200+i]>63)return false;
 Arcade a;a.kind=Kind(in[3]);a.over=in[4];a.won=in[5];a.lives=in[6];a.length=in[7];a.score=v[0];a.level=v[1];a.seed=v[2];a.speed=v[3];a.x=v[4];a.y=v[5];a.dx=int(v[6])-1;a.dy=int(v[7])-1;a.enemy=v[8];a.enemyY=v[9];a.dir=v[10];a.ballX=v[11];a.ballY=v[12];a.piece=v[13];a.rotation=v[14];a.ticks=v[15];a.nextDir=in[264];a.normalizedRotation=in[265]!=0;a.centeredRotation=in[265]==2;memcpy(a.world,in+72,64);memcpy(a.shots,in+136,64);memcpy(a.body,in+200,64);if(a.kind==Arkanoid&&a.x>5)return false;if(a.kind==Tetris&&!a.over&&!a.fits(a.x,a.y))return false;a.active=true;a.paused=true;a.lastTick=a.lastInput=now;*this=a;return true;}
};
}

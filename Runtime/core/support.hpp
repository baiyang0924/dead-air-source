#pragma once
#include "base.hpp"
namespace tf {
// An arcade support pass. Host and renderer sample the same timeline.
// A painted structure shortens the pass without moving the player’s heading
// or snapping an airborne projectile to an explosion position.
struct Sortie {
 static constexpr int ROWS=14, COUNT=ROWS*4, FIRST=318, GAP=10, FALL=132, END=965;
 static constexpr float SPEED=48.f, OFFSET=15.f;
 int owner=-1,start=0;
 V center{};float yaw=0;
 U64 released=0,spent=0;
 int stage=-1; // local set-piece ID on the authority only
 U8 pattern=0;
 static bool validPattern(int p){return p==0||(p>=2&&p<=9);}
 bool active()const{return owner>=0;}
 int gap()const{return pattern?max(4,int(pattern)):GAP;}
 int dropAt(int n)const{
  int first=FIRST+(GAP-gap())*(ROWS-1)/2;
  return first+gap()*(n/4)+(n%4);
 }
 float middle()const{return (dropAt(0)+dropAt(COUNT-1))*.5f;}
 float tempo()const{return pattern?.575f+.043f*pattern:1.f;}
 float spacing()const{return SPEED*STEP*tempo()*gap();}
 float laneLength()const{return pattern?spacing()*(ROWS-1)+6.4f:112.f;}
 float halfWidth()const{return pattern?12.4f+.54f*pattern:17.5f;}
 float altitude()const{return owner%2?111.f:99.f;}
 float fallTime()const{
  if(!pattern)return float(FALL);
  float h=clamp(1.f-center.y/(altitude()-1.22f),.01f,1.f);
  return FALL*(std::sqrt(.015625f+3.5f*h)-.125f)/1.75f;
 }
 V ship(float frame)const{
  const float t=frame-middle();
  // Ease the animation into and out of the shorter bay-open section.
  const float a=std::abs(t),r=max(0.f,a-68.f),s=min(110.f,r);
  float distance=t*tempo()+std::copysign((1.f-tempo())*(s*s/220.f+r-s),t);
  return center.xz()+UP*altitude()+forward(yaw)*(distance*STEP*SPEED-OFFSET*tempo());
 }
 V rack(int n)const{return right(yaw)*((n&1?1.f:-1.f)*((n%4<2?1.48f:3.12f)+.11f*float(n/4%3)))-UP*1.22f;}
 V bomb(int n,float frame)const{
  const float age=max(0.f,frame-dropAt(n))/FALL;
  const float coast=1.f-sq(sq(1.f-age))*sq(1.f-age);
  V offset=rack(n);
  // Split the four painted rows as they leave the prop. The inner pair
  // follows the silhouette while the outer rows fill the sides of the frame.
  const bool outer=n%4>=2;
  const float drift=noise(U32(27+n*719));
  const float width=halfWidth()*(outer?.53f+.38f*drift:pattern?.026f+.196f*drift:.11f+.29f*drift);
  const float fan=smooth(.02f,.71f,age);
  const V along=forward(yaw);
  offset+=(right(yaw)*(n&1?width:-width)-offset.xz())*fan;
  if(pattern&&!outer)offset-=along*((dropAt(n)-middle())*STEP*SPEED*tempo()*fan*.40f);
  offset+=along*((noise(U32(n*943+519))-.5f)*fan*2.32f);
  return ship(float(dropAt(n)))+offset+forward(yaw)*(OFFSET*tempo()*coast)
            -UP*((altitude()-1.22f)*age*(.125f+.875f*age));
 }
 bool falling(int n)const{return ((released&~spent)&(U64(1)<<n))!=0;}
 float doors(float frame)const{return smooth(dropAt(0)-57.f,dropAt(0)-7.f,frame)*(1.f-smooth(dropAt(COUNT-1)+8.f,dropAt(COUNT-1)+54.f,frame));}
};
constexpr int SUPPORT_WEAPON=26;
constexpr int SUPPORT_RECHARGE=85*60,SUPPORT_TEAM=22*60;
} // tf

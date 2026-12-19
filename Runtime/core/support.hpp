#pragma once
#include "base.hpp"
namespace tf {
// An arcade support pass. Host and renderers sample one timeline, including
// door animation, paired release points and the short-lived wake of each pod.
struct Sortie {
 static constexpr int PAIRS=14, COUNT=PAIRS*2, FIRST=318, GAP=10, FALL=132, END=965;
 static constexpr float SPEED=48.f, SPACING=GAP*STEP*SPEED, OFFSET=15.f;
 int owner=-1,start=0;
 V center{};float yaw=0;
 U32 released=0,spent=0;
 bool active()const{return owner>=0;}
 static constexpr int dropAt(int n){return FIRST+GAP*(n/2)+(n%2)*2;}
 static constexpr float middle(){return FIRST+GAP*(PAIRS-1)*.5f+1.f;}
 float altitude()const{return owner%2?111.f:99.f;}
 V ship(float frame)const{
  return center.xz()+UP*altitude()+forward(yaw)*((frame-middle())*STEP*SPEED-OFFSET);
 }
 V rack(int n)const{return right(yaw)*((n&1?1.f:-1.f)*(2.75f+.36f*float(n/2%3)))-UP*1.22f;}
 V bomb(int n,float frame)const{
  const float age=max(0.f,frame-dropAt(n))/FALL;
  // Shed the initial forward speed progressively after separation.
  const float coast=1.f-sq(sq(1.f-age))*sq(1.f-age);
  return ship(float(dropAt(n)))+rack(n)+forward(yaw)*(OFFSET*coast)
            -UP*((altitude()-1.22f)*age*(.125f+.875f*age));
 }
 bool falling(int n)const{return ((released&~spent)&(1u<<n))!=0;}
 float doors(float frame)const{return smooth(FIRST-57.f,FIRST-7.f,frame)*(1.f-smooth(dropAt(COUNT-1)+8.f,dropAt(COUNT-1)+54.f,frame));}
};
constexpr int SUPPORT_WEAPON=26;
constexpr int SUPPORT_RECHARGE=85*60,SUPPORT_TEAM=22*60;
} // tf

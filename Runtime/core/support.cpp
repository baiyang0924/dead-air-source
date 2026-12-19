#include "sim.hpp"
namespace tf {
static V extentCenter(V point,float angle){
 // Keep the full painted lane on the play field even close to its bounds.
 const V along=forward(angle);
 float x=HW-10.f-std::abs(along.x)*55.f,z=HD-10.f-std::abs(along.z)*55.f;
 return {clamp(point.x,-x,x),0,clamp(point.z,-z,z)};
}
Sortie Sim::preview(const Player& p)const{
 Sortie plan;plan.yaw=p.supportAxis;plan.owner=p.id;plan.start=tick;
 if(p.designating()&&(p.commitTime>0||p.recovery>0)){plan.center=p.markedCenter;return plan;}
 auto hit=world.cast(p.eyes(),p.dir(),262.f);
 V mark=hit.hit()?hit.p:p.p+forward(p.yaw)*135.f;
 plan.center=extentCenter(mark,plan.yaw);plan.center.y=world.ground(plan.center);
 return plan;
}
int Sim::supportWait(const Player& p)const{
 return max(0,max(teamReady[p.team],p.nextSupport)-tick);
}
bool Sim::requestPass(Player& p,V point,float angle){
 if(phase!=Phase::Playing||!p.alive()||p.vehicle>=0||supportWait(p)||flights[p.team].active()||
    !point.finite()||!std::isfinite(angle))return false;
 auto& lane=flights[p.team];lane={};
 lane.owner=p.id;lane.yaw=std::remainder(angle,TAU);lane.start=tick;
 lane.center=extentCenter(point,lane.yaw);lane.center.y=world.ground(lane.center);
 p.nextSupport=tick+SUPPORT_RECHARGE;p.shield=0;
 teamReady[p.team]=tick+SUPPORT_TEAM;
 aiRequest[p.team]=tick+60*(96+int(scramble(U32(tick+p.id))%38));
 fx({Supply,lane.center,{},0,p.id,10});metrics.calls++;return true;
}
void Sim::airStep(){
 for(int side=0;side<2;side++){
  auto& lane=flights[side];
  if(!lane.active()){
   if(!rules.bots||rules.capacity<32||tick<aiRequest[side]||tick<teamReady[side])continue;
   aiRequest[side]=tick+60*8;
   // Pick a game marker from the ongoing round. No awareness of hidden enemies.
   for(auto& p:players)if(p.team==side&&p.alive()&&!p.human&&p.vehicle<0&&!p.carrying()&&
      !p.shield&&p.nextSupport<=tick&&brains[p.id].goal>=0){
    int slot=brains[p.id].goal;auto& mark=points[slot];
    if(rules.mode==Mode::Conquest&&mark.owner==side)continue;
    float axis=noise(tick+71*p.id)*TAU;
    if(requestPass(p,mark.p,axis))break;
   }
   continue;
  }
  const int frame=tick-lane.start;
  if(frame>=Sortie::END){lane={};continue;}
  for(int n=0;n<Sortie::COUNT;n++){
   int drop=Sortie::dropAt(n);
   if(frame<drop)break;
   U32 bit=1u<<n;
   if(lane.spent&bit)continue;
   if(!(lane.released&bit)){lane.released|=bit;metrics.payloads++;}
   if(frame==drop)continue;
   V a=lane.bomb(n,float(frame-1)),b=lane.bomb(n,float(frame));
   auto line=b-a;float len=line.len();V dir=line.unit();
   auto surface=world.cast(a,dir,len);
   float near=surface.t;
   for(auto& v:vehicles)if(v.live()&&(v.center()-a).len2()<sq(11.f))
    near=min(near,v.hull(v.p,v.yaw).ray(a,dir,near));
   if(near<len||b.y<=world.ground(b)||frame-drop>Sortie::FALL+7){
    // Retire the pod before applying damage. Hit scenery or the first vehicle
    // in the segment. Do not place an extra explosion at street level.
    lane.spent|=bit;metrics.landed++;
    boom(a+dir*(near-.14f),7.2f,470.f,lane.owner,SUPPORT_WEAPON,dir);
   }
  }
 }
}
} // tf

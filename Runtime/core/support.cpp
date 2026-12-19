#include "sim.hpp"
namespace tf {
static V extentCenter(V point,float angle){
 constexpr float half=55.f;
 // Keep the full painted lane on the play field even close to its bounds.
 const V along=forward(angle);
 float x=HW-10.f-std::abs(along.x)*half,z=HD-10.f-std::abs(along.z)*half;
 return {clamp(point.x,-x,x),0,clamp(point.z,-z,z)};
}
// Only a hit on solid scenery tagged as a building changes the reticle.
// Street furniture, terrain and empty sky keep the full-length ground pass.
static int roofGroup(const World& w,const Ray& hit){
 if(hit.id<0||hit.id>=w.masonry||hit.p.y<w.ground(hit.p)+2.75f)return 0;
 return max(0,int(w.parts[hit.id].building));
}
static Ray fromAbove(const World& w,V site){
 return w.cast(site.xz()+UP*94.f,-UP,101.f,-1,false);
}
static bool roofPlan(const World& w,Ray hit,Sortie& plan){
 const int group=roofGroup(w,hit);if(!group)return false;
 const auto axis=forward(plan.yaw);
 const V into=-hit.normal.xz().unit();
 Ray top;
 float best=-1e3f;
 // Centre the marker on the same visible game mesh. Do not jump across
 // to a different label, even when two pieces share a facade.
 for(float inset:{.0f,1.5f,3.15f,4.95f,6.2f,7.6f}){
  V probe=hit.p+into*inset;
  auto roof=fromAbove(w,probe);
  if(roofGroup(w,roof)==group){
   float score=roof.p.y-std::abs(inset-4.25f)*.59f;
   if(score>best){best=score;top=roof;}
  }
  if(into.len2()<.1f)break;
 }
 if(!top.hit())return false;
 float span[2]={};
 for(int n=0;n<2;n++){
  for(float k=1.75f;k<=42.1f;k+=1.75f){
   Ray q=fromAbove(w,top.p+axis*(n?k:-k));
   if(roofGroup(w,q)!=group)break;
   span[n]=k;
  }
 }
 // A little asymmetry helps when looking at the very edge of a roof.
 const float shift=clamp((span[1]-span[0])*.5f,-5.f,5.f);
 Ray middle=fromAbove(w,top.p+axis*shift);
 if(roofGroup(w,middle)==group&&middle.p.y>top.p.y-6.f)top=middle;
 plan.center=top.p;plan.pattern=2;
 for(int j=3;j<=9;j++){
  Sortie wide=plan;wide.pattern=U8(j);
  if(wide.laneLength()>span[0]+span[1]+4.f)break;
  plan.pattern=U8(j);
 }
 return true;
}
Sortie Sim::preview(const Player& p)const{
 Sortie plan;plan.yaw=p.supportAxis;plan.owner=p.id;plan.start=tick;
 if(p.designating()&&(p.commitTime>0||p.recovery>0)){plan.center=p.markedCenter;plan.pattern=p.markedPattern;return plan;}
 auto hit=world.cast(p.eyes(),p.dir(),262.f);
 if(roofPlan(world,hit,plan))return plan;
 V mark=hit.hit()?hit.p:p.p+forward(p.yaw)*135.f;
 plan.center=extentCenter(mark,plan.yaw);plan.center.y=world.ground(plan.center);
 return plan;
}
int Sim::supportWait(const Player& p)const{
 return max(0,max(teamReady[p.team],p.nextSupport)-tick);
}
bool Sim::requestPass(Player& p,V point,float angle,U8 pattern){
 if(phase!=Phase::Playing||!p.alive()||p.vehicle>=0||supportWait(p)||flights[p.team].active()||
    !point.finite()||!std::isfinite(angle)||!Sortie::validPattern(pattern))return false;
 auto& lane=flights[p.team];lane={};
 lane.owner=p.id;lane.yaw=std::remainder(angle,TAU);lane.start=tick;
 lane.pattern=pattern;
 lane.center=pattern?point:extentCenter(point,lane.yaw);
 lane.center.y=pattern?point.y:world.ground(lane.center);
 if(pattern){
  metrics.buildingPasses++;
  lane.stage=roofGroup(world,fromAbove(world,point));
 }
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
    Sortie plan;plan.yaw=axis;plan.center=mark.p;
    // Restrict automatic passes to scenery around the selected in-game
    // objective. No coordinates or preferred building identities are stored.
    Ray candidate;float best=0;
    for(int n=0;n<32;n++){
     V site=mark.p+forward(axis+n*2.39996f)*(5.5f*std::sqrt(float(n)));
     Ray q=fromAbove(world,site);
     if(!roofGroup(world,q))continue;
     float score=5.f+min(42.f,q.p.y)*.56f-(site-mark.p).flat()*.11f;
     if(score>best){best=score;candidate=q;}
    }
    if(candidate.hit())roofPlan(world,candidate,plan);
    if(requestPass(p,plan.center,axis,plan.pattern))break;
   }
   continue;
  }
  const int frame=tick-lane.start;
  if(frame>=Sortie::END){lane={};continue;}
  for(int n=0;n<Sortie::COUNT;n++){
   int drop=lane.dropAt(n);
   if(frame<drop)break;
   U64 bit=U64(1)<<n;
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
    if(surface.id>=0&&surface.id<world.masonry&&surface.t<=near+.0001f){
     int label=world.parts[surface.id].building;
     if(label>0&&label<int(metrics.impactGroup.size())){
      metrics.impactGroup[label]++;metrics.buildingImpacts++;
      // A marked facade must be touched. The clock and its attached hall
      // are two masks on one architectural set, with staggered timing.
      if(label==lane.stage&&players[lane.owner].human&&world.scenic(label)){
       if(world.stageRuin(label,tick+(label==10?0:22),clamp(119+int(world.ruins[label].height*1.22f),133,209))){
        if(label==10)world.stageRuin(11,tick+85,205);
        else if(label==11)world.stageRuin(10,tick+64,202);
       }
      }
     }
    }
    const float flourish=.89f+noise(U32(n*723)+19)*.21f;
    const float scale=lane.pattern?(n%4<2?.76f:1.12f):1.23f;
    boom(a+dir*(near-.14f),7.8f*scale*flourish,480.f*scale*flourish,lane.owner,SUPPORT_WEAPON,dir);
   }
  }
 }
}
} // tf

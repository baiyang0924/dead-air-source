#include "sim.hpp"
namespace tf {
void Sim::fire(Player& p){
 int slot=p.slot;auto& def=p.spec();
 p.fired=true;p.delay=def.interval;p.shield=0;
 if(!p.effect(NoSwap))p.ammo[slot]--;
 bool muzzle=!slot&&p.kit.muzzle==1;
 float cone=def.spread*(p.aim?.55f:1.95f)*(1+.075f*p.vel.flat())*(p.grounded?1.f:2.2f);
 if(p.height<1.4f)cone*=.74f;
 if(!slot&&p.kit.grip==1)cone*=.68f;
 if(!slot&&p.kit.muzzle==2)cone*=.84f;
 float recoil=def.recoil*(p.aim?.68f:1.05f)*(p.height<1.5f?.76f:1.f);
 if(muzzle)recoil*=.64f;
 if(!slot&&p.kit.grip==2)recoil*=.65f;
 if(!p.human)recoil*=.48f;
 float sound=!slot&&p.kit.muzzle==2?.55f:1.f;
 fx({Shot,p.eyes(),p.dir(),rng.next(),p.id,p.gun(),sound});
 if(sound>.8f)p.tag=max(p.tag,.84f);
 metrics.shots++;
 for(int k=0;k<def.pellets;k++){
  float spread=def.pellets>1?def.spread*(p.aim?.74f:1.1f):cone;
  V dir=forward(p.yaw+p.sway+rng.range(-spread,spread),p.pitch+p.kick+rng.range(-spread,spread));
  Bullet b{p.eyes(),dir*def.velocity,p.id,p.gun(),-1,def.pellets>1?Round::Scatter:Round::Pulse,
     def.damage,def.gravity,1.35f,0,0,0,rng.next()};
  bool alive=true;
  // Rewind is capped and tied to the server's measured latency.
  for(int j=clamp(p.lag,0,8);j>0&&alive;j--)alive=advance(b,STEP,j);
  if(alive)bullets.push_back(b);
 }
 if(!p.effect(Steady)){
  p.kick=clamp(p.kick+recoil,0.f,.14f);p.sway=clamp(p.sway+rng.range(-recoil,recoil)*.47f,-.047f,.047f);
 }
}
void Sim::damage(int target,float amount,int by,int source,V origin){
 if(target<0||target>=PLAYERS||amount<=0)return;
 auto& p=players[target];
 if(!p.alive()||p.effect(Shield)||p.shield>0||p.vehicle>=0)return;
 if(by>=0&&by!=target&&players[by].team==p.team)return;
 if(p.lastHitter!=by){p.prevHitter=p.lastHitter;p.lastHitter=by;}
 p.hp=max(0.f,p.hp-amount);p.injury=5.f;p.tookAngle=(origin-p.p).yaw();p.stun=.18f;
 if(by>=0&&by!=target){
  auto& who=players[by];who.hitFlash=.2f;who.stats.points+=int(min(amount,80.f)*.25f);
  fx({Hit,p.chest(),{},rng.next(),by,target,amount});metrics.hits++;
 }
 if(p.hp<=0){
  p.remoteReady=p.remoteOut=false;p.stats.deaths++;p.dead=RESPAWN_WAIT+RESCUE_TIME;p.resetMotion();
  // Same rescue + redeploy phases as a human. AI then take 3-6 s to select
  // the next spawn. This time is neither a rescue window nor skippable.
  p.reinforceTick=p.human?0:tick+15*60+int(scramble(U32(p.id+1)^U32(tick)^rules.seed)%181);
  p.vel={};p.fired=p.heldFire=false;
  brains[target].ride=brains[target].revive=-1;
  p.ready=!p.human;p.aim=false;p.load=0;p.shield=0;p.tag=0;
  if(by>=0&&by!=target){
   auto& who=players[by];who.stats.kills++;who.stats.points+=100;
   if(rules.mode==Mode::TeamMatch)score[who.team]++;
   if(p.prevHitter>=0&&p.prevHitter!=target&&players[p.prevHitter].team==who.team){
    players[p.prevHitter].stats.points+=45;players[p.prevHitter].stats.assists++;
   }
  }
  kills.push_front({by,target,source,time});if(kills.size()>15)kills.pop_back();
  fx({Kill,p.chest(),{},U32(source),by,target});
 }
}
void Sim::boom(V pos,float r,float power,int by,int source,V dir,bool dig){
 if(by>=0&&players[by].effect(Amplify)){r*=1.52f;power*=1.9f;}
 metrics.blast++;
 int prev=world.nBreak;
 for(auto& q:players)if(q.alive()&&q.vehicle<0){
  float d=(q.chest()-pos).len();
  if(d>=r*1.42f)continue;
  float amount=(power*.12f+97)*sat(1-d/(1.42f*r));
  if(!world.visible(pos,q.chest(),false))amount*=.17f;
  if(by==q.id)amount*=.54f;
  damage(q.id,amount,by,source,pos);
 }
 for(auto& v:vehicles)if(v.live()&&(by<0||v.team!=players[by].team)){
  float d=(v.hull(v.p,v.yaw).nearest(pos)-pos).len();
  if(d>=r)continue;
  float f=sat(1-d/r);if(!world.visible(pos,v.center(),false))f*=.35f;
  // These are game balance multipliers, independent of environment damage.
  float scale=source==20?.335f:source==21?.405f:.38f;
  damageVehicle(v.id,f*power*scale,by,pos);
 }
 world.explode(pos,r,power,rng.next(),dir,dig,source);
 if(world.nBreak>prev)metrics.breaches++;
}
bool Sim::advance(Bullet& b,float dt,int historyOffset){
 b.ttl-=dt;
 V diff=b.vel*dt-UP*(.5f*dt*dt*b.gravity);
 b.vel.y-=b.gravity*dt;
 float dist=diff.len();
 if(dist<1e-6f)return b.ttl>0;
 V dir=diff/dist;
 bool explosive=b.type==Round::Arc||b.type==Round::Pack||b.type==Round::Heavy||b.type==Round::Turret;
 Ray impact=world.cast(b.pos,dir,dist,b.last);
 int victim=-1,car=-1;float best=impact.t;bool high=false;
 V inv=inverse(dir);
 auto& source=players[b.from];
 if(b.type!=Round::Arc&&b.type!=Round::Pack){
  for(auto& q:players)if(q.alive()&&q.vehicle<0&&q.team!=source.team){
   int back=(tick-historyOffset+16)%16;
   V center=historyOffset?history[back][q.id]:q.p;
   if((center-b.pos).len2()>sq(dist+2.2f))continue;
   float h=historyOffset?historicHeight[back][q.id]:q.height;
   V lean=historyOffset?historicLean[back][q.id]:q.leanOffset();
   auto zone=[&](float low,float top,float amount,float width,bool head){
    Box part{center+UP*(h*(low+top)*.5f)+lean*amount,{width,h*(top-low)*.5f,width}};
    float t=part.ray(b.pos,inv,best);
    if(t<best){best=t;victim=q.id;high=head;}
   };
   if(lean.len2()<.00001f){
    Box body{center+UP*(h*.5f),{.31f,h*.5f,.31f}};
    float t=body.ray(b.pos,inv,best);
    if(t<best){best=t;victim=q.id;high=(b.pos.y+t*dir.y)-center.y>h*.83f;}
   }else{
    zone(0,.54f,0,.31f,false);zone(.49f,.84f,.5f,.30f,false);zone(.815f,1.f,1.f,.215f,true);
   }
  }
 }
 for(auto& v:vehicles)if(v.valid&&v.id!=source.vehicle&&(v.p-b.pos).len2()<sq(dist+6)){
  float t=v.hull(v.p,v.yaw).ray(b.pos,dir,best);
  if(t<best){best=t;car=v.id;victim=-1;}
 }
 V pos=b.pos+dir*best;b.travel+=best;
 bool struck=best<dist;
 // Keep the actual curved segments, including the last shortened one
 // at an impact. The renderer fades these independently of the tick rate.
 if(world.effects.size()<1400||source.human||explosive)
  fx({Tracer,b.pos,pos,b.seed,b.from,b.gun,b.travel});
 b.pos=pos;
 if(b.type==Round::Pack&&(std::abs(pos.x)>HW||std::abs(pos.z)>HD||pos.y< -8.f)){
  source.remoteReady=source.remoteOut=false;return false;
 }
 if(b.type==Round::Pack&&(struck||b.ttl<=0)){
  if(source.alive()&&source.remoteOut){
   Pack pack{Device::Charge,pos-dir*.065f,b.from,180};
   if(car>=0&&vehicles[car].live()){
    auto& v=vehicles[car];pack.vehicle=car;
    pack.offset=v.hull(v.p,v.yaw).local(pack.p-v.center());
   }
   devices.push_back(pack);source.remoteReady=true;
   fx({PickUp,pack.p,{},b.seed,b.from,12});
  }
  return false;
 }
 if(b.type==Round::Arc&&struck&&b.ttl>0&&car<0){
  V n=impact.normal;
  if(n.len2()<.2f)n=UP;
  b.vel=(b.vel-n*(2*dot(b.vel,n)))*.46f;b.pos+=n*.035f;
  if(b.vel.len2()<.12f)b.ttl=min(b.ttl,.15f);
  return true;
 }
 if(explosive&&(struck||b.ttl<=0)){
  boom(pos-dir*.12f,b.radius,b.power,b.from,b.gun,dir);return false;
 }
 if(victim>=0){
  float fade=b.gun==VEHICLE_MG?77.f:arsenal[b.gun].fade;
  float fall=mix(1.f,.48f,sat((b.travel-fade*.52f)/fade));
  damage(victim,b.damage*fall*(high?1.75f:1.f),b.from,b.gun,source.p);return false;
 }
 if(car>=0){
  if(vehicles[car].team!=source.team){
   float amount=b.damage*(b.gun==VEHICLE_MG?.072f:vehicles[car].kind==Drive::Crawler?.009f:.047f);
   damageVehicle(car,amount,b.from,pos);
  }
  fx({Impact,pos,-dir,b.seed,0,int(Mat::Steel)});return false;
 }
 if(impact.id>=0){
  auto& part=world.parts[impact.id];
  bool opened=world.impact(impact.id,pos,b.damage*.74f,b.seed,false,0,-dir);
  float absorb=resistance(part.mat);
  bool thin=part.mat==Mat::Glass||part.mat==Mat::Wood||part.mat==Mat::Plaster||part.mat==Mat::Fabric;
  if(thin&&(opened||b.damage*(b.gun==VEHICLE_MG?.78f:arsenal[b.gun].pierce)>absorb*.48f)&&b.damage>6){
   b.damage*=part.mat==Mat::Glass?.86f:.48f;b.last=impact.id;b.pos+=dir*.044f;return true;
  }
  return false;
 }
 if(impact.id==-2){
  fx({Impact,pos,impact.normal,b.seed,-1,int(Mat::Dirt),.35f});return false;
 }
 return b.ttl>0&&std::abs(pos.x)<HW+10&&std::abs(pos.z)<HD+10&&pos.y<115&&pos.y>-10;
}
void Sim::stepShots(){
 for(size_t i=0;i<bullets.size();){
  if(advance(bullets[i],STEP,0))i++;
  else{bullets[i]=bullets.back();bullets.pop_back();}
 }
}
} // tf

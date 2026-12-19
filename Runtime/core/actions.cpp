#include "sim.hpp"
namespace tf {
float Sim::clearLean(const Player& p,float desired)const{
 if(std::abs(desired)<.001f)return 0;
 V side=right(p.yaw);
 float accepted=0;
 // Sweep the head and shoulder from the neutral stance. A thin column
 // or a parked vehicle must block peeking through to its other side.
 for(int i=1;i<=6;i++){
  float k=desired*i/6;
  V offset=side*(.435f*k)-UP*(.105f*k*k);
  Box head{p.Body::eyes()+offset,{.15f,.118f,.15f}};
  Box shoulder{p.p+UP*(p.height*.715f)+offset*.63f,{.187f,.138f,.187f}};
  if(std::abs(head.c.x)>HW-.15f||std::abs(head.c.z)>HD-.15f||world.blocked(head)||world.blocked(shoulder))break;
  bool clear=true;
  for(auto& v:vehicles)if(v.valid&&(v.p-p.p).len2()<36){
   auto hull=v.hull(v.p,v.yaw);
   if(hull.overlap(head)||hull.overlap(shoulder)){clear=false;break;}
  }
  if(!clear)break;
  accepted=k;
 }
 return accepted;
}
void Sim::move(Player& p,const Command& c,float dt,bool prediction){
 p.yaw=c.yaw;p.pitch=c.pitch;p.aim=c.held(Zoom)&&!p.load&&(!p.carrying()||p.launcher()||p.designating())&&p.raiseTime<=0&&p.recovery<=0;
 if(p.vehicle>=0)return;
 V wish=forward(p.yaw)*c.drive+right(p.yaw)*c.strafe;
 if(wish.len2()>1)wish=wish.unit();
 float peek=float(c.held(LeanRight))-float(c.held(LeanLeft));
 bool run=c.held(Run)&&!p.aim&&c.drive>0&&peek==0&&!p.carrying();
 if(c.tap(Slide)&&p.grounded&&p.vel.flat()>4.6f)p.slide=.78f;
 float h=c.held(Prone)?.67f:c.held(Duck)||p.slide>0?1.18f:1.78f;
 float speed=(h<1.f?1.72f:h<1.5f?3.04f:run?7.9f:p.aim?3.5f:5.25f)*(p.effect(Speed)?p.moveScale*.1f:1.f);
 if(peek!=0)speed*=.73f;
 if(p.stun>0)speed*=.68f;
 wish=wish*speed;
 if(p.slide>0)wish=p.vel.xz().unit()*mix(3.f,10.f,sat(p.slide/.78f));
 // A press just before landing or on the descending edge of a step
 // survives the one-tick airborne gap. Only a fresh tap arms a jump.
 p.jumpBuffer=c.tap(Jump)?.15f:max(0.f,p.jumpBuffer-dt);
 p.coyote=p.grounded?.10f:max(0.f,p.coyote-dt);
 float jump=0;
 if(p.jumpBuffer>0&&p.coyote>0){
  bool climbed=false;
  if(p.grounded){
   Body test=p;climbed=vault(world,test,forward(p.yaw));
   if(climbed){
    for(auto& v:vehicles)if(v.valid&&(v.p-test.p).len2()<36&&
      v.hull(v.p,v.yaw).overlap({test.p+UP*(test.height*.5f),{BODY,test.height*.5f,BODY}})){climbed=false;break;}
    if(climbed)static_cast<Body&>(p)=test;
   }
  }
  if(!climbed){p.grounded=true;jump=p.effect(Leap)?12.6f:6.24f;}
  p.jumpBuffer=p.coyote=0;p.slide=0;
  if(!prediction)fx({Hop,p.p,{},0,p.id});
 }
 V start=p.p;float vy=p.vel.y;
 // Release should settle quickly. Slides, jumps and moving vehicles keep
 // their own inertia, including on the predicted local character.
 if(p.human&&p.grounded&&p.slide<=0&&wish.flat2()<1.e-6f&&jump==0){
  p.vel.x=approach(p.vel.x,0.f,dt*72.f);
  p.vel.z=approach(p.vel.z,0.f,dt*72.f);
 }
 stepBody(world,p,wish,dt,p.effect(Float)?7.f:19.6f,jump,h);
 for(auto& v:vehicles)if(v.valid&&(v.p-p.p).len2()<36){
  auto q=v.hull(v.p,v.yaw);
  V out{};
  if(q.overlap({p.p+UP*(p.height*.5f),{BODY,p.height*.5f,BODY}},&out)){
   if(start.y>=q.hi().y-.012f&&p.vel.y<=0){
    V top=p.p;top.y=q.hi().y+.002f;
    if(world.free(top,BODY,p.height)){
     p.p=top;p.vel.y=0;p.grounded=true;
     continue;
    }
   }
   if(start.y+p.height<=q.lo().y+.012f&&p.vel.y>0){
    p.p.y=start.y;p.vel.y=0;
    continue;
   }
   V n=out.unit();
   if(out.len2()<sq(.58f)){
    p.p+=out+n*.001f;p.vel-=n*min(0.f,dot(n,p.vel));
   }else p.p=start;
   if(!world.free(p.p,BODY,p.height))p.p=start;
  }
 }
 if(p.console()||!p.grounded||p.slide>0||c.held(Prone)||p.height<1.f)peek=0;
 p.lean=clearLean(p,approach(p.lean,peek,dt*6.5f));
 p.footPhase+=(start-p.p).flat()*2.15f;
 if(!prediction&&p.grounded&&vy<-14&&!p.effect(Leap))damage(p.id,(-vy-13)*5,p.id,24,start);
}
void Sim::stepPlayer(Player& p,Command c){
 c.clampInput();p.fired=false;
 auto dec=[](float& x){x=max(0.f,x-STEP);};
 dec(p.rescueCD);dec(p.revivedCD);dec(p.injury);dec(p.delay);dec(p.shield);dec(p.gadgetCD);dec(p.toolCD);dec(p.tag);dec(p.spotDelay);dec(p.hitFlash);dec(p.stun);dec(p.healGlow);
 if(!p.injury&&p.hp<100)p.hp=min(100.f,p.hp+STEP*9.f);
 p.kick*=.876f;p.sway*=.875f;
 if(p.load>0){
  dec(p.load);
  if(!p.load){
   int n=min(p.kit.capacity(p.slot)-p.ammo[p.slot],p.reserve[p.slot]);
   p.ammo[p.slot]+=n;if(!p.effect(Infinite))p.reserve[p.slot]-=n;
   fx({PickUp,p.p,{},0,p.id,8,.6f});
  }
 }
 move(p,c,STEP);
 if(!p.alive())return;
 const int previousVehicle=p.vehicle,previousSeat=p.seat;
 if(c.tap(UseKey))interact(p);
 if(p.vehicle>=0&&c.tap(Seat))switchSeat(p.id);
 // A held trigger belongs to the previous seat or to the carried item.
 // Do not spend a shell on entry or resume shooting on dismount.
 // A new physical down edge also proves that the previous press ended,
 // even if its key-up fell between ticks or the release packet was lost.
 if(!c.held(Fire)||c.tap(Trigger))p.releaseFirst=false;
 if(p.human&&c.held(Fire)&&(p.vehicle!=previousVehicle||p.seat!=previousSeat))p.releaseFirst=true;
 if(p.vehicle>=0){
  auto& v=vehicles[p.vehicle];
  if(v.controller()==p.id&&c.tap(Primary|Sidearm)){
   int next=c.tap(Primary)?0:1;
   if(v.weapon!=next){v.weapon=next;v.switchCD=.22f;v.service=0;fx({PickUp,p.p,{},0,p.id,3});}
  }
  input[p.id]=c;p.heldFire=c.held(Fire);
  return;
 }
 if(c.tap(Primary|Sidearm)){
  int slot=c.tap(Primary)?0:1;
  if(p.carrying()){p.stow();p.delay=.19f;p.releaseFirst=c.held(Fire);}
  if(slot!=p.slot){p.slot=slot;p.load=0;p.delay=.18f;p.style=p.spec().mode;p.burst=0;}
 }
 if(heldEquipment(p,c)){p.heldFire=c.held(Fire);return;}
 if(c.tap(FireMode)&&p.spec().mode!=1)p.style=(p.style+1)%3;
 useGear(p,c);
 auto& g=p.spec();
 int s=p.slot;
 if(p.effect(Infinite))p.reserve[s]=p.kit.capacity(s)*4;
 if(p.effect(NoSwap)){p.ammo[s]=p.kit.capacity(s);p.load=0;}
 if((c.tap(Reload)||p.ammo[s]<=0)&&p.load<=0&&p.reserve[s]&&p.ammo[s]<p.kit.capacity(s)){
  p.load=p.kit.reloadTime(s);p.burst=0;fx({PickUp,p.p,{},0,p.id,7,.6f});
 }
 if(!p.delay&&!p.load&&p.ammo[s]>0){
  bool trigger=!p.releaseFirst&&c.held(Fire)&&(!p.heldFire||c.tap(Trigger)||!p.human||p.style==0);
  if(p.style==2&&trigger&&!p.burst)p.burst=3;
  if(p.burst>0||trigger){
   fire(p);
   if(p.burst>0&&!--p.burst)p.delay=max(p.delay,.24f);
  }
 }
 p.heldFire=c.held(Fire);
}
void Sim::replenish(Player& p,bool full){
 for(int i=0;i<2;i++){
  if(full)p.ammo[i]=p.kit.capacity(i);
  p.reserve[i]=p.kit.capacity(i)*4;
 }
 p.grenades=2;p.special=p.kit.role==1?3:2;
}
void Sim::heal(Player& p,float amount){
 if(p.hp<=0||p.hp>=100)return;
 p.hp=min(100.f,p.hp+amount);p.healGlow=.6f;
}
int Sim::closestDown(const Player& p,float radius)const{
 if(p.rescueCD>0)return -1;
 int out=-1;float best=radius*radius;
 for(auto& q:players)if(q.team==p.team&&q.id!=p.id&&q.down()&&q.revivedCD<=0&&(p.human||(q.dead<RESPAWN_WAIT+3.25f&&(p.kit.role==2||p.squad==q.squad)))){
  float dist=(p.p-q.p).len2();
  if(dist<best&&world.visible(p.chest(),q.p+UP*.42f,false)){out=q.id;best=dist;}
 }
 return out;
}
void Sim::revive(int who,int by){
 auto& q=players[who];auto& helper=players[by];
 if(!q.down()||q.revivedCD>0||helper.rescueCD>0||!helper.alive()||helper.vehicle>=0||
    helper.team!=q.team||(q.p-helper.p).len2()>sq(2.7f)||!world.visible(helper.chest(),q.p+UP*.42f,false))return;
 q.reinforceTick=0;
 q.revivedCD=14;players[by].rescueCD=players[by].human?1.4f:players[by].kit.role==2?6.5f:13.f;
 q.dead=0;q.hp=65;q.injury=1;q.ready=true;q.shield=1.25f;q.healGlow=1.2f;
 q.load=q.stun=0;q.burst=0;q.resetMotion();q.heldFire=false;q.vel={};q.p=world.stand(q.p,BODY,1.78f);
 // Drop the previous engagement. A revived bot needs to see a target again
 // before firing, and should not immediately cancel its rescue protection.
 if(!q.human){
  auto& b=brains[who];b.target=b.ride=b.revive=-1;b.rethink=b.aimAge=0;
  b.path.clear();b.last=q.p;b.stuck=b.offCourse=0;
 }
 players[by].stats.revives++;players[by].stats.points+=85;metrics.revives++;
 fx({Revive,q.p,{},0,by,who});
}
void Sim::interact(Player& p){
 if(p.vehicle>=0){exit(p.id);return;}
 int down=closestDown(p);if(down>=0){revive(down,p.id);return;}
 int door=world.doorNear(p.eyes(),p.dir());
 if(door>=0){
  auto& d=world.parts[door];bool open=!d.state.open;
  if(!open)for(auto& q:players)if(q.alive()&&d.overlap({q.chest(),{BODY,q.height*.6f,BODY}}))return;
  world.openDoor(door,open);return;
 }
 int ride=nearestRide(p);
 if(ride>=0)enter(p.id,ride);
}
void Sim::scan(Player& p,V center,float r){
 int count=0;
 for(auto& q:players)if(q.team!=p.team&&q.alive()&&(q.p-center).len2()<sq(r)){
  q.tag=4.2f;count++;
 }
 if(count){metrics.scans++;fx({Beacon,center,{},0,p.id,count,r});}
}
// The player must see the item fully raised before a trigger edge can
// commit an action. Keep the legacy short grenade preparation window.
bool Sim::heldEquipment(Player& p,const Command& c){
 const bool endless=p.effect(Endless);
 // A one-off stage event. Only the local player hosting this simulation
 // can select it. Changing items or releasing the button cancels the hold.
 const bool selectFinale=c.tap(CallFinale)&&p.human&&p.id==localId&&!world.white.used();
 bool special=c.tap(Gadget)&&p.kit.role<=1;
 if(!c.tap(Primary|Sidearm)&&(selectFinale||c.tap(Grenade|CallAir)||special)){
  Equipment pick=selectFinale?Equipment::Finale:c.tap(CallAir)?Equipment::Designator:c.tap(Grenade)?Equipment::Grenade:
    p.kit.role==1?Equipment::Launcher:p.remoteOut?Equipment::Detonator:Equipment::Satchel;
  if(p.equipped==pick){
   p.stow();p.delay=.19f;p.releaseFirst=c.held(Fire);
  }else if(selectFinale||pick==Equipment::Designator||pick==Equipment::Detonator||
           (pick==Equipment::Grenade?p.grenades:p.special)>0||endless){
   p.stow();p.equipped=pick;p.raiseTime=p.raiseDuration();
   p.load=0;p.burst=0;p.aim=false;p.releaseFirst=c.held(Fire);
   if(p.designating())p.supportAxis=p.yaw;
   fx({PickUp,p.p,{},0,p.id,3});
  }
  return true;
 }
 if(!p.carrying())return false;
 if(p.recovery>0){
  p.recovery=max(0.f,p.recovery-STEP);
  if(!p.recovery){
   if(p.satchel()&&p.remoteOut){
    p.equipped=Equipment::Detonator;p.raiseTime=p.raiseDuration();
    fx({PickUp,p.p,{},0,p.id,3});
   }else if(!p.launcher())p.stow();
   p.releaseFirst=c.held(Fire);
  }
  return true;
 }
 if(p.finale()){
  if(world.white.used()||!p.human||p.id!=localId){p.stow();p.releaseFirst=c.held(Fire);return true;}
  if(p.raiseTime>0){
   p.raiseTime=max(0.f,p.raiseTime-STEP);p.releaseFirst=c.held(Fire);return true;
  }
  if(!c.held(Fire)||p.releaseFirst){p.commitTime=0;return true;}
  if(p.commitTime<=0){
   if(!c.tap(Trigger)&&p.heldFire)return true;
   p.commitTime=p.commitDuration();fx({PickUp,p.p,{},0,p.id,11});return true;
  }
  p.commitTime=max(0.f,p.commitTime-STEP);
  if(!p.commitTime){
   world.setFinale(tick,true);p.recovery=.64f;p.delay=.69f;p.releaseFirst=true;
   fx({Supply,p.p,{},0,p.id,10});
  }
  return true;
 }
 if(p.detonator()&&!p.remoteOut){p.stow();p.releaseFirst=c.held(Fire);return true;}
 const bool grenade=p.equipped==Equipment::Grenade;
 if(p.designating()&&!p.commitTime)
  p.supportAxis=std::remainder(p.supportAxis+STEP*1.58f*(int(c.held(LeanRight))-int(c.held(LeanLeft))),TAU);
 if(p.commitTime<=0){
  bool lifting=p.raiseTime>0;
  p.raiseTime=max(0.f,p.raiseTime-STEP);
  bool edge=!p.releaseFirst&&(c.tap(Trigger)||(c.held(Fire)&&!p.heldFire));
  if(edge&&grenade)p.queuedUse=true;
  bool ready=p.designating()?supportWait(p)==0:
    p.detonator()?p.remoteReady:p.gadgetCD<=0&&(endless||(grenade?p.grenades:p.special)>0);
  if((!lifting&&edge&&ready)||(p.queuedUse&&p.raiseTime<=0&&ready)){
   if(p.designating()){
    const auto plan=preview(p);
    p.markedCenter=plan.center;p.markedPattern=plan.pattern;
   }
   p.commitTime=p.commitDuration();p.queuedUse=false;
   fx({PickUp,p.p,{},0,p.id,p.detonator()?11:4});
  }else if(edge&&!grenade){
   // A press during the draw or recharge never queues a shot. A short
   // prompt on the HUD tells a player still holding fire how to retry.
   p.releaseFirst=c.held(Fire);
   if(!lifting&&!ready)fx({PickUp,p.p,{},0,p.id,10});
  }else if(!lifting&&edge&&!ready)fx({PickUp,p.p,{},0,p.id,10});
  return true;
 }
 p.commitTime=max(0.f,p.commitTime-STEP);
 if(p.commitTime>0)return true;
 p.releaseFirst=c.held(Fire);p.aim=false;
 if(p.designating()){
  if(requestPass(p,p.markedCenter,p.supportAxis,p.markedPattern)){p.recovery=.45f;p.delay=.56f;}
  return true;
 }
 if(p.detonator()){
  for(size_t i=0;i<devices.size();++i)if(devices[i].owner==p.id&&devices[i].kind==Device::Charge){
   V at=devices[i].p;
   devices[i]=devices.back();devices.pop_back();
   p.remoteReady=p.remoteOut=false;p.recovery=.39f;p.gadgetCD=.60f;p.delay=.43f;
   metrics.detonations++;p.shield=0;boom(at,7.3f,775,p.id,19,p.dir());return true;
  }
  p.remoteReady=false;
  return true;
 }
 int& count=grenade?p.grenades:p.special;
 if(count<=0&&!endless)return true;
 if(!endless)--count;
 p.shield=0;
 if(p.launcher()){
  // The tube stays on the shoulder throughout the reload. A fresh click
  // after the ready signal is required even when the button was held.
  p.gadgetCD=2.35f;p.recovery=p.gadgetCD;
  V at=p.eyes()+right(p.yaw)*.14f-UP*.11f;
  if(!world.visible(p.eyes(),at,false))at=p.eyes();
  bullets.push_back({at,p.dir()*53,p.id,20,-1,Round::Heavy,0,1.7f,5.5f,0,6.4f,600,rng.next()});
  fx({Shot,at,p.dir(),rng.next(),p.id,20,1});p.tag=max(p.tag,1.5f);
  if(!p.effect(Steady))p.kick+=.068f;
  metrics.rockets++;
 }else if(p.satchel()){
  p.remoteOut=true;p.remoteReady=false;p.recovery=.24f;p.gadgetCD=.48f;
  bullets.push_back({p.eyes(),p.dir()*15+UP*.85f,p.id,19,-1,Round::Pack,0,13,3,0,0,0,rng.next()});
  fx({PickUp,p.p,{},0,p.id,4});metrics.thrown++;
 }else{
  p.gadgetCD=1.15f;p.recovery=.335f;
  bullets.push_back({p.eyes(),p.dir()*21+UP*3.1f,p.id,18,-1,Round::Arc,0,16,1.7f,0,5.45f,290,rng.next()});
  fx({PickUp,p.p,{},0,p.id,4});metrics.grenades++;
 }
 p.delay=.40f;
 return true;
}
void Sim::clearCharges(int id){
 players[id].remoteReady=players[id].remoteOut=false;
 std::erase_if(devices,[id](const Pack& d){return d.kind==Device::Charge&&d.owner==id;});
 std::erase_if(bullets,[id](const Bullet& b){return b.type==Round::Pack&&b.from==id;});
}
void Sim::useGear(Player& p,const Command& c){
 if(c.tap(Ping)&&p.spotDelay<=0){
  p.spotDelay=.65f;int target=-1;float best=.96f;
  for(auto& q:players)if(q.alive()&&q.team!=p.team){
   V v=q.chest()-p.eyes();float d=dot(v.unit(),p.dir());
   if(d>best&&v.len2()<sq(180)&&world.visible(p.eyes(),q.chest())){
    best=d;target=q.id;
   }
  }
  if(target>=0){players[target].tag=6;fx({Beacon,players[target].chest(),{},0,p.id,1,2});}
 }
 bool endless=p.effect(Endless);
 if(c.tap(Gadget)&&p.kit.role>=2&&p.gadgetCD<=0&&(p.special||endless)){
  if(!endless)p.special--;
  p.gadgetCD=4.f;
  if(p.kit.role==2)devices.push_back({Device::Ammo,p.p,p.id,20});
  else devices.push_back({Device::Sensor,p.p,p.id,26});
  fx({Supply,p.p,{},0,p.id,p.kit.role});p.shield=0;
 }
 if((c.tap(Utility)||(p.kit.role==1&&c.held(Utility)))&&!p.toolCD){
  switch(p.kit.role){
   case 0:heal(p,46);p.injury=0;p.toolCD=13;break;
   case 1:{
    int id=nearestRide(p,4.2f);if(id<0){
     float d=8;for(auto& v:vehicles)if(v.live()&&v.team==p.team&&(v.center()-p.p).len()<d){id=v.id;d=(v.center()-p.p).len();}
    }
    if(id>=0){
     auto& v=vehicles[id];if(v.team!=p.team)return;
     v.hp=min(float(v.maxHp()),v.hp+28);v.wheels=min(100.f,v.wheels+14);v.mount=min(100.f,v.mount+14);
     p.toolCD=.34f;metrics.repairs++;fx({Supply,v.p,{},0,p.id,6});p.stats.points+=2;
    }break;
   }
   case 2:devices.push_back({Device::Medical,p.p,p.id,16});p.toolCD=19;break;
   case 3:scan(p,p.p+forward(p.yaw)*18,40);p.toolCD=15;break;
  }
  if(p.toolCD>0)fx({PickUp,p.p,{},0,p.id,5});
 }
}
void Sim::stepPacks(){
 for(size_t i=0;i<devices.size();){
  auto& d=devices[i];d.life-=STEP;d.pulse-=STEP;
  if(d.kind==Device::Charge){
   auto& owner=players[d.owner];
   if(!owner.alive()||!owner.remoteOut)d.life=0;
   if(d.vehicle>=0){
    auto& v=vehicles[d.vehicle];
    if(v.live())d.p=v.center()+v.hull(v.p,v.yaw).vec(d.offset);
    else d.life=0;
   }
   if(d.life<=0)owner.remoteReady=owner.remoteOut=false;
  }
  if(d.life<=0){
   devices[i]=devices.back();devices.pop_back();continue;
  }
  if(d.pulse<=0){
   d.pulse=.92f;
   auto& owner=players[d.owner];
   if(d.kind==Device::Sensor)scan(owner,d.p,34);
   if(d.kind==Device::Ammo||d.kind==Device::Medical)for(auto& q:players)
    if(q.alive()&&q.team==owner.team&&(q.p-d.p).len2()<sq(5.4f)){
     if(d.kind==Device::Ammo){
      if(q.reserve[0]<q.kit.capacity()*4||q.grenades<2||q.special<2){
       int spare=q.special;
       replenish(q,false);if(d.owner==q.id&&q.kit.role==2)q.special=spare;
       if(d.owner!=q.id){owner.stats.points+=4;metrics.resupply++;}
       fx({Supply,q.p,{},0,q.id,7});
      }
     }else{if(q.hp<100&&q.id!=owner.id)owner.stats.points+=3;heal(q,19);}
    }
  }
  i++;
 }
}
} // tf

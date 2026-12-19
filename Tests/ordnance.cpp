#include "common.hpp"
static void click(Sim& s,U32 edge,int frames=1,bool held=false){
 for(int i=0;i<frames;i++){
  auto& c=s.input[0];c.pressed=i?0:edge;c.buttons=held||(!i&&edge==Trigger)?Fire:0;
  s.update();s.world.effects.clear();
 }
}
static void prepare(Sim& s,int role){
 Rules r;r.capacity=4;r.bots=false;s.start(r,0);s.deploy(0,{U8(role),U8(4*role)});
 auto& p=s.players[0];p.p=s.world.stand(position(0,65));p.mods=Shield;
 s.input[0].yaw=0;s.input[0].pitch=-.07f;
}
// Opposing passes can coexist. A team-mate must wait only for the team
// interval even if both bombers have left and the caller is still on cooldown.
static void overlappingPasses(Sim& s){
 int total=0;
 for(int map=0;map<3;map++)for(int i=0;i<FLAGS;i++){
  Rules r;r.capacity=8;r.bots=false;r.map=map;r.mode=Mode::Conquest;
  s.start(r,0);
  for(int j=0;j<3;j++){
   if(j)s.setHuman(j,true);
   s.deploy(j,{});s.players[j].mods=Shield;
   check(s.players[j].alive(),"support crew deployed");
  }
  auto at=s.points[i].p;float turn=i*.67f;
  check(s.requestPass(s.players[0],at,turn)&&s.requestPass(s.players[1],at,turn+PI*.5f),"both teams can call");
  check(!s.requestPass(s.players[2],at,0),"team order reserved");
  check(s.flights[0].altitude()!=s.flights[1].altitude(),"separate aircraft levels");
  U64 released[2]{},spent[2]{};
  for(int tick=1;tick<SUPPORT_TEAM;tick++){
   s.update();s.world.effects.clear();
   if(tick>=Sortie::END)continue;
   for(int side=0;side<2;side++){
    auto& f=s.flights[side];
    check(f.active()&&f.owner==side,"independent flight identity");
    check((f.spent&~f.released)==0&&!(released[side]&~f.released)&&!(spent[side]&~f.spent),"monotonic release and impact");
    released[side]=f.released;spent[side]=f.spent;
   }
  }
  for(int side=0;side<2;side++)check(spent[side]==((U64(1)<<Sortie::COUNT)-1)&&!s.flights[side].active(),"both passes complete");
  check(s.metrics.payloads==2*Sortie::COUNT&&s.metrics.landed==s.metrics.payloads,"no duplicate impacts");
  check(s.supportWait(s.players[2])==1&&!s.requestPass(s.players[2],at,0),"one tick early");
  s.update();
  check(s.supportWait(s.players[0])==SUPPORT_RECHARGE-SUPPORT_TEAM&&!s.supportWait(s.players[2]),"independent recharge");
  check(s.requestPass(s.players[2],at,0),"team-mate can call after the team interval");
  total+=s.metrics.landed;
 }
 printf("Paired opposing flights, %d payloads at %d objectives and separate cooldowns PASS\n",total,3*FLAGS);
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);loadWorld();
 auto sim=std::make_unique<Sim>();auto& s=*sim;auto& p=s.players[0];
 prepare(s,1);
 click(s,Gadget,6);click(s,Trigger,90,true);
 check(p.launcher()&&p.special==3&&!p.raiseTime&&!p.commitTime&&!p.queuedUse&&p.releaseFirst&&s.metrics.rockets==0,"no buffered launcher fire");
 click(s,0);click(s,Trigger,3);check(p.commitTime>0&&s.bullets.empty(),"trigger windup");
 click(s,Primary,2);check(!p.carrying()&&p.special==3&&s.bullets.empty(),"cancel on switch");
 click(s,Gadget,55);click(s,Trigger,15,true);
 check(p.launcher()&&p.recovery>2&&p.special==2&&s.bullets.size()==1&&s.bullets[0].type==Round::Heavy,"one rocket from drawn tube");
 click(s,0,163,true);check(p.launcher()&&p.special==2&&s.metrics.rockets==1,"no held repeats");
 click(s,0);click(s,Trigger,20);check(s.metrics.rockets==2&&p.special==1&&p.launcher(),"second explicit trigger");
 click(s,Sidearm);check(!p.carrying()&&p.slot==1,"sidearm");
 click(s,Gadget,55);check(p.launcher()&&p.gadgetCD>.2f,"switch retains reload clock");
 click(s,Trigger,100,true);check(p.releaseFirst&&s.metrics.rockets==2&&p.special==1,"no queued shot after returning during cooldown");
 click(s,0);click(s,Trigger,20);check(s.metrics.rockets==3&&!p.special,"last rocket on fresh click");
 puts("Launcher select, early click ignored, cancel, one click per shot, stay shouldered, reload PASS");
 prepare(s,0);click(s,Gadget,42);
 check(p.satchel()&&p.special==2&&s.bullets.empty(),"kit draw");
 click(s,Trigger,9,true);check(p.commitTime>0&&s.bullets.empty(),"throw animation");
 click(s,0,20,true);check(s.metrics.thrown==1&&s.bullets.size()==1&&p.satchel()&&p.recovery>0,"throw release");
 click(s,0,130,true);
 check(p.detonator()&&p.remoteReady&&s.devices.size()==1&&s.metrics.blast==0,"hold must not detonate");
 click(s,0);click(s,Primary);check(!p.carrying()&&p.remoteReady,"holster and retain device");
 click(s,Gadget,4);click(s,Trigger,100,true);check(p.detonator()&&p.remoteReady&&!s.metrics.blast,"cannot click ahead");
 click(s,0);click(s,Trigger,5);check(s.devices.size()==1&&p.commitTime>0,"press animation");
 click(s,0,125,true);
 check(s.metrics.detonations==1&&!p.remoteOut&&!p.remoteReady&&s.devices.empty()&&s.metrics.blast==1,"manual detonation");
 check(s.metrics.shots==0&&!p.carrying(),"held trigger protected on return");
 click(s,0);click(s,Gadget,46);click(s,Trigger,122);
 check(p.detonator()&&s.devices.size()==1&&p.special==0,"last detonator even when out of packs");
 s.devices[0].life=.025f;click(s,0,8);
 check(s.devices.empty()&&!p.remoteOut&&!p.carrying()&&s.metrics.blast==1,"silent cleanup");
 prepare(s,0);click(s,Gadget,47);click(s,Trigger,124);check(p.detonator()&&s.devices.size()==1,"new owner ready");
 p.shield=0;p.mods=0;s.damage(0,140,-1,0,p.p);click(s,Trigger,8);
 check(s.devices.empty()&&!p.remoteOut&&!p.carrying()&&s.metrics.blast==0,"no unintended blast after death");
 prepare(s,0);p.remoteOut=true;p.equipped=Equipment::Detonator;
 s.bullets.push_back({{HW-.04f,31.f,0},{16,0,0},0,19,-1,Round::Pack,0,13,3,0,0,0,s.rng.next()});
 click(s,0,5);check(!p.remoteOut&&!p.carrying()&&s.bullets.empty()&&!s.metrics.blast,"off-map toss cleanup");
 puts("Satchel draw, release, hold, re-equip, press, silent expiry and death PASS");
 prepare(s,0);click(s,CallAir,41);check(p.designating(),"select support");
 auto angle=p.supportAxis;
 s.input[0].buttons=LeanLeft;for(int i=0;i<58;i++)s.update();
 check(p.lean==0&&std::abs(angleDelta(angle,p.supportAxis))>1.4f,"rotate lane without leaning");
 auto target=s.preview(p);click(s,Trigger,2);
 s.input[0].yaw+=1.9f;s.input[0].pitch=-.62f;
 check((s.preview(p).center-target.center).len()<.01f,"lock during confirmation");
 click(s,0,18);
 check(s.metrics.calls==1&&s.flights[0].active()&&s.supportWait(p)>80*60,"support cooldown");
 auto& order=s.flights[0];
 check((target.center-order.center).len()<.1f&&target.yaw==order.yaw,"painted line matches authorized order");
 check(!s.requestPass(p,{},0),"cannot double order");
 int impacts=0;float first=0,last=0;
 for(int t=0;t<Sortie::END+50;t++){
  s.world.effects.clear();s.update();
  if(order.active())for(int j=0;j<Sortie::COUNT;j++)if(order.falling(j)){
   float frame=float(s.tick-order.start);
   auto pos=order.bomb(j,frame);
   check(pos.finite()&&std::abs(dot(pos-order.center,right(order.yaw)))<order.halfWidth(),"under flight path");
   if(int(frame)==order.dropAt(j))check((pos-order.ship(frame)-order.rack(j)).len2()<.01f,"separation at modeled rack");
  }
  for(auto& e:s.world.effects)if(e.type==Blast){
   check(e.b==SUPPORT_WEAPON,"support effect classification");impacts++;
   float along=dot(e.p-target.center,forward(target.yaw));
   if(impacts==1)first=along;
   last=along;
   check(std::abs(dot(e.p-target.center,right(target.yaw)))<order.halfWidth()&&std::abs(along)<60,"all impacts inside line");
  }
 }
 printf("Air pass %d payloads, %d impacts over %.1f game units\n",s.metrics.payloads,impacts,last-first);
 check(!order.active()&&s.metrics.payloads==Sortie::COUNT&&s.metrics.landed==Sortie::COUNT&&impacts==Sortie::COUNT&&last-first>94,"dense swept line");
 p.shield=0;p.mods=0;s.damage(0,140,-1,0,p.p);click(s,0,725);s.deploy(0,{});
 check(s.supportWait(p)>0,"respawning does not bypass cooldown");
 prepare(s,1);check(s.supportWait(p)==0&&!s.flights[0].active()&&!p.remoteReady,"new round resets equipment and flight");
 overlappingPasses(s);
 puts("PASS");
}

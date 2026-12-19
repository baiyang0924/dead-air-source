// Real loopback UDP peers. Exercise the production command queue, pose bits,
// vehicle datagram split and the active pass seen by a late arrival.
#include "common.hpp"
#include "residence.hpp"
#include <thread>
using namespace tf::net;
int main(int argc,char** argv){
 const bool paired=argc==2&&std::string(argv[1])=="dual";
 setvbuf(stdout,nullptr,_IONBF,0);
 loadWorld();
 auto sim=std::make_unique<Sim>();auto& s=*sim;
 auto server=std::make_unique<Host>(s);auto& h=*server;h.autoRestart=false;
 Settings config;config.name="airlink";config.port=0;config.bind=0x7f000001u;
 config.rules.bots=false;config.rules.capacity=16;config.rules.maxHumans=8;
 config.rules.seed=184;config.rules.party=true;config.rules.seconds=3600;
 check(h.open(config,0),"open");s.deploy(0,{});
 std::unique_ptr<Sim> copies[4];std::unique_ptr<Remote> links[4];
 Command key[4];int n=0;
 auto join=[&](){
  int i=n++;
  copies[i]=std::make_unique<Sim>();
  links[i]=std::make_unique<Remote>(*copies[i]);
  check(links[i]->connect({{config.bind,h.io.port},0},"observer "+std::to_string(i)),"connect");
 };
 auto all=[&](auto fn){
  for(int i=0;i<n;i++)if(!fn(*links[i]))return false;
  return true;
 };
 auto pump=[&](int ticks=1){
  for(int j=0;j<ticks;j++){
   h.step();
   for(int i=0;i<n;i++){
    auto& r=*links[i];r.step(key[i]);r.advance(STEP);key[i].pressed=0;
    check(r.active,"active");r.s.world.effects.clear();r.s.world.partDirty.clear();
   }
   s.world.effects.clear();s.world.partDirty.clear();
   std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
 };
 auto until=[&](auto condition,int frames,const char* why){
  while(!condition()&&frames-->0)pump();
  if(!condition())for(int i=0;i<n;i++)printf("id %d at %d host %d applied %u/%zu\n",links[i]->id,copies[i]->tick,s.tick,links[i]->applied,s.world.changes.size());
  check(condition(),why);
 };
 auto ready=[&](){return all([&](Remote& r){return r.ready&&r.connected&&r.round==h.match;});};
 join();join();join();
 until(ready,600,"join");
 int id=links[0]->id,engineer=links[1]->id,pilot=links[2]->id;
 int jet=pilot%2?18:14;
 check(copies[2]->availableSpawn(copies[2]->players[pilot],VEHICLE_PICK+jet)==VEHICLE_PICK+jet,"client seat during staging");
 links[0]->deploy({},-1);links[1]->deploy({1,4},-1);links[2]->deploy({},VEHICLE_PICK+jet);
 until([&](){return all([&](Remote& r){return r.s.players[r.id].alive();});},360,"deployment");
 auto& user=s.players[id];auto& tech=s.players[engineer];
 check(s.players[pilot].vehicle==jet&&copies[2]->players[pilot].vehicle==jet&&s.vehicles[jet].occup[0]==pilot,"remote picked jet");
 user.mods=tech.mods=s.players[pilot].mods=Shield;
 home::Suite suite{2,3,1,10};user.p=suite.point(home::doorX,-home::hall);
 user.yaw=key[0].yaw=0;user.pitch=key[0].pitch=0;pump(12);
 const int door=s.world.doorNear(user.eyes(),user.dir());
 check(door>=s.world.masonry&&door<s.world.cellCount,"independent door");
 auto doorState=[&](bool open){
  return bool(s.world.parts[door].state.open)==open&&all([&](Remote& client){
   auto& d=client.s.world.parts[door];return bool(d.state.open)==open&&d.solid()!=open;
  });
 };
 key[0].pressed=UseKey;pump(5);
 until([&](){return doorState(true);},200,"remote unlock from hall");
 user.p=suite.point(home::doorX,-.212f);pump(8);key[0].pressed=UseKey;pump(15);
 check(doorState(true),"do not close through occupant");
 user.p=s.world.stand(position(0,68));tech.p=s.world.stand(position(9,66));
 key[0].pitch=-.082f;key[1].pitch=-.083f;key[2].drive=1;key[2].yaw=s.vehicles[jet].yaw;
 auto impair=[](Channel& ch){ch.delay=.004;ch.jitter=.002;ch.loss=.045;};
 impair(h.io);for(int i=0;i<n;i++)impair(links[i]->io);
 pump(25);
 key[0].pressed=key[1].pressed=Gadget;pump(7);
 key[0].buttons=key[1].buttons=Fire;key[0].pressed=key[1].pressed=Trigger;pump(68);
 check(user.satchel()&&tech.launcher()&&s.metrics.rockets==0&&s.metrics.thrown==0,"early trigger ignored");
 check(copies[0]->players[id].satchel()&&copies[0]->players[engineer].launcher(),"peer sees both props");
 key[0].buttons=key[1].buttons=0;pump(13);
 key[0].buttons=key[1].buttons=Fire;key[0].pressed=key[1].pressed=Trigger;pump(135);
 check(s.metrics.rockets==1&&s.metrics.thrown==1&&!s.metrics.detonations&&user.detonator()&&user.remoteReady,"only one release per down edge");
 check(all([&](Remote& r){return r.s.players[id].detonator()&&r.s.players[id].remoteReady&&!r.s.devices.empty();}),"ready charge replicated");
 key[0].buttons=key[1].buttons=0;pump(13);
 key[0].pressed=Primary;pump(24);
 check(!user.carrying()&&user.remoteReady,"holstered charge");
 key[0].pressed=Gadget;pump(48);
 key[0].pressed=Trigger;key[0].buttons=Fire;pump(49);
 check(!user.remoteOut&&s.metrics.detonations==1&&s.devices.empty(),"single manual explosion");
 key[0].buttons=0;
 until([&](){return all([&](Remote& r){return r.s.devices.empty()&&!r.s.players[id].remoteReady;});},160,"all devices removed");
 check(all([&](Remote& r){auto& v=r.s.vehicles[jet];return v.jet()&&v.occup[0]==pilot&&v.p.y>37.f;}),"airborne jet replicated");
 printf("Host + 3 remote clients with loss, duplicate-protected rocket, charge and jet PASS\n");
 key[2].drive=-1;key[0].pressed=CallAir;pump(48);key[0].buttons=LeanRight;pump(59);key[0].buttons=0;pump(15);
 check(user.designating()&&user.supportAxis>1.15f,"remote rotated preview");
 auto plan=s.preview(user);
 key[0].pressed=Trigger;key[0].buttons=Fire;pump(2);key[0].buttons=0;pump(42);
 auto& order=s.flights[user.team];int start=order.start;
 check(order.active()&&s.metrics.calls==1&&(plan.center-order.center).len()<.08f,"remote pass confirmed once");
 int opponent=-1;
 if(paired){
  // Ask for a second overlapping flight after the initial remote command.
  // Both sets of state must fit into the same snapshot for late joiners.
  for(auto& q:s.players)if(q.alive()&&q.team!=user.team&&q.vehicle<0){opponent=q.id;break;}
  check(opponent>=0&&s.requestPass(s.players[opponent],order.center,order.yaw+PI*.5f,4),"opposing pass");
 }
 until([&](){return order.released!=0;},380,"first release on host");
 check(order.released&&!order.spent,"pass flying before late join");
 // Joining must not depend on the first call effect or a previously seen pod.
 h.io.loss=0;join();until(ready,110,"late join in flight");pump(17);
 check(doorState(true),"late join receives door");
 U64 seen[4]={},opposed[4]={};
 if(paired){impair(h.io);impair(links[3]->io);}
 for(int f=0;f<(paired?355:305);f++){
  pump();
  for(int i=0;i<n;i++){
   auto& r=*links[i];auto& x=r.s.flights[user.team];
   check(x.active()&&x.owner==id&&x.start==start&&x.pattern==order.pattern,"same flight identity");
   check((x.center-order.center).len()<.03f&&std::abs(angleDelta(x.yaw,order.yaw))<.001f,"same line");
   if(paired){
    auto& y=r.s.flights[1-user.team];auto& ref=s.flights[1-user.team];
    check(y.active()&&y.owner==opponent&&y.start==ref.start&&y.pattern==4,"opposing call remains distinct");
    check((y.center-ref.center).len()<.03f&&std::abs(angleDelta(y.yaw,ref.yaw))<.001f,"opposing path");
    opposed[i]|=y.released&~y.spent;
   }
   for(int j=0;j<Sortie::COUNT;j++)if(x.falling(j)){
    seen[i]|=U64(1)<<j;
    check((x.bomb(j,float(r.s.tick-start))-order.bomb(j,float(r.s.tick-start))).len()<.04f,"same trajectory");
   }
  }
 }
 constexpr U64 mask=(U64(1)<<Sortie::COUNT)-1u;
 for(U64 bits:seen)check(bits==mask,"every client observed all payloads");
 const int count=Sortie::COUNT*(paired?2:1);
 if(paired){
  for(U64 bits:opposed)check(bits==mask,"every observer saw both sets of payloads");
  check(all([&](Remote& r){return r.s.flights[1-user.team].spent==mask;}),"opposing spent state");
 }
 check(s.metrics.landed==count&&s.metrics.payloads==count,"all landed");
 check(all([&](Remote& r){return r.s.flights[user.team].spent==mask;}),"spent state converges");
 check(copies[0]->supportWait(copies[0]->players[id])>0,"owner cooldown");
 printf("Host + 4 clients including late arrival saw %d trajectories each, all landed PASS\n",count);
 for(int i=BASE_VEH;i<MAX_VEH;i++){
  auto& v=s.vehicles[i];v=s.vehicles[0];v.id=i;v.bonus=true;
  v.p=s.world.stand(position(-180.f+(i-BASE_VEH)*13.f,96.f));v.spawn=v.p;
 }
 until([&](){return all([&](Remote& r){for(int j=0;j<MAX_VEH;j++)if(!r.s.vehicles[j].valid||r.s.vehicles[j].id!=j)return false;return true;});},300,"split vehicle records");
 until([&](){return s.tick>start+Sortie::END+20&&!order.active()&&all([&](Remote& r){
    return !r.s.flights[0].active()&&!r.s.flights[1].active()&&r.applied==s.world.changes.size()&&r.hold.empty();});},2200,"world changes replicated");
 printf("%d vehicles and %zu world changes synchronized after pass PASS\n",MAX_VEH,s.world.changes.size());
 user.p=suite.point(home::doorX,.82f);user.vel={};
 key[0].pitch=0;key[0].yaw=PI;pump(30);key[0].pressed=UseKey;pump(4);
 until([&](){return doorState(false);},240,"close from suite with packet loss");
 s.world.impact(door,s.world.parts[door].c,180,13);
 until([&](){return all([&](Remote& client){return !client.s.world.parts[door].live();});},230,"synchronized destruction");
 puts("Remote lock, occupancy, late join, close and destruction PASS");
 if(paired){
  s.players[0].mods=Shield;
  links[3]->disconnect();links[3].reset();copies[3].reset();--n;pump(5);
  s.input[0].pressed=CallFinale;pump(59);s.input[0].buttons=Fire;s.input[0].pressed=Trigger;
  pump(100);s.input[0].buttons=0;
  check(s.world.white.used(),"host finale");
  pump(421);check(s.world.swept>0,"live edit");
  join();until(ready,1400,"arrival mid-sequence");
  until([&](){return s.tick>s.world.white.start+Whiteout::IMPACT+590&&all([&](Remote& r){
   return r.applied==s.world.changes.size()&&r.hold.empty()&&r.s.world.white.start==s.world.white.start;
  });},3200,"replicate finale");
  check(s.world.razed==47,"all scenic groups");
  for(auto& copy:copies){
   check(copy->world.razed==s.world.razed,"distributed sweep");
   check(copy->world.digest()==s.world.digest(),"matching world after sweep");
  }
  printf("Host and four clients synchronized %d full structures after rejoin PASS\n",s.world.razed);
 }
 for(auto& link:links)link->disconnect();
 h.shutdown();puts("PASS");
}

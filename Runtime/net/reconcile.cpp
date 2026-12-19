#include "session.hpp"
namespace tf::net {
static void readPose(Data& d,Player& p){
 int bits=d.byte();
 p.equipped=Equipment(bits&7);p.queuedUse=bits&8;p.releaseFirst=bits&16;
 p.remoteOut=bits&64;p.remoteReady=bits&128;
 p.raiseTime=d.byte()*.01f;float action=d.byte()*.01f;p.recovery=bits&32?action:0;p.commitTime=bits&32?0:action;p.lean=clamp((d.byte()-128)/125.f,-1.f,1.f);
 if((bits&7)>int(Equipment::Designator))d.good=false;
}
void Remote::own(Data& d,U32 tick){
 U32 probe=d.u32(),inputAck=d.u32(),press=d.u32(),action=d.u32(),end=d.u32();
 if(tick<lastTick||inputAck<ack||inputAck>seq||probe<=remotePing||id<0||id>=PLAYERS)return;
 int phase=d.byte(),winner=d.byte()-1,stage=d.byte();
 Rules updated=s.rules;
 if(!readForecast(d,updated)||tick>60u*3600u+600u||updated.forecastStart>int(tick))return;
 int scores[2],counts[2];for(int i=0;i<2;i++){scores[i]=d.u16();counts[i]=d.byte();}
 auto flags=s.points;
 for(auto& f:flags){
  f.owner=d.byte()-1;f.enabled=d.byte()!=0;f.progress=clamp((d.byte()-128)/125.f,-1.f,1.f);
  f.units[0]=d.byte();f.units[1]=d.byte();
  if(f.owner>1)return;
 }
 auto& predicted=s.players[id];Player p=predicted;
 p.active=p.human=true;p.p=d.posRead();p.vel=d.posRead();p.yaw=d.angle();p.pitch=d.angle();p.height=d.byte()*.01f;
 int bits=d.byte();p.grounded=bits&1;p.ready=bits&2;p.aim=bits&4;p.fired=bits&8;p.hp=float(d.byte());
 p.vehicle=d.byte()-1;p.seat=d.byte();p.kit=readKit(d);p.slot=d.byte();p.style=d.byte();
 for(int i=0;i<2;i++){p.ammo[i]=d.byte();p.reserve[i]=d.u16();}
 p.grenades=d.byte();p.special=d.byte();p.mods=d.u16();p.moveScale=U8(d.byte());
 p.load=d.u16()*.01f;p.dead=d.u16()*.01f;p.gadgetCD=d.byte()*.1f;p.toolCD=d.byte()*.1f;
 p.injury=d.u16()*.01f;p.tookAngle=d.angle();p.kick=d.angle();p.sway=d.angle();p.delay=d.byte()*.01f;
 p.shield=d.byte()*.1f;p.tag=d.byte()*.1f;p.hitFlash=d.byte()*.01f;p.healGlow=d.byte()*.01f;
 p.lastHitter=d.byte()-1;p.slide=d.byte()*.01f;p.stun=d.byte()*.01f;
 readPose(d,p);p.jumpBuffer=d.byte()*.01f;p.coyote=d.byte()*.01f;
 p.nextSupport=int(d.u32());p.supportAxis=d.angle();p.markedCenter=d.posRead();p.markedPattern=U8(d.byte());
 if(!Sortie::validPattern(p.markedPattern))return;
 array<Sortie,2> passes{};int locks[2]{};
 for(int side=0;side<2;side++){
  auto& f=passes[side];locks[side]=int(d.u32());f.owner=d.byte()-1;
  if(locks[side]<0||locks[side]>int(tick)+SUPPORT_TEAM)return;
  if(f.active()){
   f.start=int(d.u32());f.center=d.posRead();f.yaw=d.angle();f.released=d.u32();f.spent=d.u32();f.pattern=U8(d.byte());
   if(!Sortie::validPattern(f.pattern))return;
   if(f.owner>=PLAYERS||f.owner%2!=side||f.start<0||f.start>int(tick)||int(tick)-f.start>=Sortie::END||
      (f.spent&~f.released)||f.released>>Sortie::COUNT)return;
  }
 }
 if(p.nextSupport<0||p.nextSupport>int(tick)+SUPPORT_RECHARGE)return;
 std::deque<LogEntry> recent;int n=d.byte();
 for(int i=0;i<n&&d.good;i++){
  LogEntry e{d.byte()-1,d.byte(),d.byte(),tick*STEP-d.byte()*.1f};
  if(e.from<PLAYERS&&e.to<PLAYERS)recent.push_back(e);
 }
 if(!d.good||stage>SECTORS||phase>2||winner>2||p.vehicle>=MAX_VEH||p.seat>2||p.slot>1||p.lastHitter>=PLAYERS||p.style>2||p.height<.4f||p.height>2.1f)return;
 if(inputAck>ack&&seq-inputAck<256&&times[inputAck%256]>0){
  double ms=(now()-times[inputAck%256])*1000;
  latencyLine.sample(ms);
 }
 if(remotePing&&probe>remotePing+1)lostWindows+=probe-remotePing-1;
 probes=probe;received++;latencyLine.sent=probes;latencyLine.received=received;remotePing=probe;
 s.rules=updated;s.tick=int(tick);s.time=tick*STEP;lastTick=tick;ack=inputAck;
 s.phase=Phase(phase);s.winner=winner;s.stage=stage;s.points=flags;s.kills=std::move(recent);
 for(int i=0;i<2;i++){s.score[i]=scores[i];s.controlled[i]=counts[i];s.teamReady[i]=locks[i];s.flights[i]=passes[i];}
 if(press>pressSeq&&press-pressSeq<=presses.size()){
  while(pressSeq<press){++pressSeq;presses.pop_front();}
 }
 while(!requests.empty()&&requests.front().id<=action){requests.pop_front();lastReq=0;}
 expected=max(expected,end);
 if(applied>=expected)ready=true;
 while(!inputs.empty()&&inputs.front().seq<=ack)inputs.pop_front();
 if(s.phase==Phase::Playing&&p.alive()&&predicted.alive()&&p.vehicle<0&&predicted.vehicle<0){
  float oldCycle=p.footPhase;
  for(auto& frame:inputs)s.move(p,frame.c,STEP,true);
  p.footPhase=oldCycle;
  V err=predicted.p-p.p;
  if(err.len2()<sq(1.8f)){
   visualError+=err;
   if(visualError.len()>.48f)visualError=visualError.unit()*.48f;
  }else{visualError={};corrections++;}
  p.yaw=current.yaw;p.pitch=current.pitch;
 }else{inputs.clear();visualError={};}
 predicted=p;
}
void Remote::updateOthers(Data& d,U32 tick){
 while(d.good&&d.left()>=30){
  int i=d.byte();if(i>=PLAYERS)return;
  Player q=s.players[i];V point=d.posRead();q.vel=d.posRead(20);float yaw=d.angle(),pitch=d.angle();
  q.height=d.byte()*.01f;q.hp=float(d.byte());q.dead=d.byte()*.1f;q.tag=d.byte()*.1f;
  q.vehicle=d.byte()-1;int bits=d.byte();q.seat=bits&3;q.aim=bits&4;q.fired=bits&8;q.slot=(bits>>4)&1;q.grounded=bits&32;
  q.kit=readKit(d);readPose(d,q);q.injury=d.byte()*.1f;auto& t=tween[i];
  if(!d.good||i==id||t.at>tick||q.vehicle>=MAX_VEH||q.seat>2)continue;
  q.active=true;
  if(!t.at||(point-q.p).len2()>sq(5)||!q.alive()){q.p=point;q.yaw=yaw;q.pitch=pitch;}
  t={point,q.vel,yaw,pitch,tick};
  s.players[i]=q;
 }
}
void Remote::motors(Data& d,U32 tick){
 U32 frame=d.u32(),active=d.u32();
 if(!d.good||(lastVehicles&&int32_t(frame-lastVehicles)<0))return;
 lastVehicles=frame;
 for(int i=0;i<MAX_VEH;i++)if(!(active&(U32(1)<<i))&&s.vehicles[i].valid){
  s.vehicles[i]={};s.vehicles[i].id=i;vtween[i]={};
 }
 while(d.good&&d.left()>=48){
  int i=d.byte();if(i>=MAX_VEH)return;
  auto v=s.vehicles[i];v.id=i;v.team=d.byte();int kind=d.byte();v.kind=Drive(kind);V pos=d.posRead();v.vel=d.posRead(50);
  float yaw=d.angle();v.pitch=d.angle();v.roll=d.angle();float turret=d.angle();v.tilt=d.angle();
  v.hp=float(d.u16());v.wheels=float(d.byte());v.mount=float(d.byte());v.speed=int16_t(d.u16())*.01f;
  v.cooldown=d.u16()*.01f;v.wreck=d.u16()*.01f;v.smoke=d.byte()*.1f;
  for(auto& u:v.occup){u=d.byte()-1;if(u>=PLAYERS)return;}
  v.weapon=d.byte();v.shells=d.byte();v.belt=d.u16();
  v.machineCD=d.byte()*.01f;v.switchCD=d.byte()*.01f;
  v.recoil=d.byte()*.01f;v.rattle=d.byte()*.01f;v.service=d.byte()*.1f;
  if(kind>=DRIVE_KINDS||v.weapon>1||v.shells>v.shellCapacity()||v.belt>v.beltCapacity())return;
  auto& t=vtween[i];
  if(!d.good||t.at>tick||v.team>1)continue;
  if(!v.valid||!t.at||(v.p-pos).len2()>sq(v.jet()?23.f:7.f)){v.p=pos;v.yaw=yaw;v.turret=turret;}
  t={pos,yaw,turret,tick};v.valid=true;s.vehicles[i]=v;
 }
}
void Remote::scenery(Data& d){
 U32 index=d.u32();vector<Change> list;
 while(d.good&&d.left()>=4){
  Change c=readChange(d);
  if(c.id>=int(s.world.parts.size()))return;
  list.push_back(c);
 }
 if(!d.good||d.left()||list.empty()||list.size()>128||index>applied+4096)return;
 if(index>applied){
  if(hold.size()<512)hold[index]=std::move(list);
  return;
 }
 applyBlock(index,list);
 while(!hold.empty()&&hold.begin()->first<=applied){
  auto it=hold.begin();applyBlock(it->first,it->second);hold.erase(it);
 }
}
void Remote::applyBlock(U32 index,const vector<Change>& list){
 if(index+list.size()<=applied){dupes++;return;}
 for(size_t j=applied-index;j<list.size();j++){
  s.world.apply(list[j]);applied++;
 }
}
void Remote::score(Data& d,U32 tick){
 if(tick<lastStats)return;lastStats=tick;
 U64 mask=d.u64();if(!d.good)return;
 for(auto& p:s.players)p.active=(mask&(U64(1)<<p.id))!=0;
 while(d.good&&d.left()>=20){
  int i=d.byte();if(i>=PLAYERS)return;
  bool human=d.byte()!=0;auto mods=d.u16();int scale=d.byte(),role=d.byte();
  Scores stats;stats.kills=d.u16();stats.deaths=d.u16();stats.points=int(d.u32());
  stats.caps=d.u16();stats.revives=d.u16();stats.assists=d.u16();
  string name0;if(human){name0=d.str();latency[i]=d.u16();}
  if(!d.good||role>3)return;
  auto& p=s.players[i];p.stats=stats;
  if(p.mods!=mods&&mods){lastEvent=now();}
  p.mods=mods;p.moveScale=U8(scale);p.kit.role=U8(role);p.human=human;names[i]=name0;
 }
}
void Remote::fx(Data& d,U32 tick){
 if(tick+9<lastFX)return;lastFX=max(lastFX,tick);
 while(d.good&&d.left()>=27){
  auto e=readFx(d);
  if(!d.good)return;
  // Fracture and fixture ids span the whole atlas. A single out-of-range
  // effect must not discard valid shots that follow it in the same packet.
  if(e.type>End||e.a>=int(s.world.parts.size())||e.a<-2||e.b>=int(s.world.parts.size())||e.b<-2)continue;
  if(e.type==FixtureFX&&!s.world.fixture(e.a))continue;
  if((e.type==Shot||e.type==Kill||e.type==Hit||e.type==Tracer)&&e.a>=PLAYERS)continue;
  if(e.type==Fall&&e.a>=0&&e.a<s.world.fixedCount)s.world.release(e.a,e.seed);
  if(s.world.effects.size()<1800)s.fx(e);
 }
}
} // tf::net

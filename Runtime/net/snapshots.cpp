#include "session.hpp"
namespace tf::net {
static int q10(float x){return clamp(int(std::round(x*10)),0,255);}
static int q100(float x){return clamp(int(std::round(x*100)),0,65535);}
static void pose(Data& d,const Player& p){
 d.byte(int(p.equipped)|(p.queuedUse<<3)|(p.releaseFirst<<4)|((p.recovery>0)<<5)|(p.remoteOut<<6)|(p.remoteReady<<7));
 d.byte(q100(p.raiseTime));d.byte(q100(p.recovery>0?p.recovery:p.commitTime));d.byte(int(std::round(p.lean*125))+128);
}
static U32 hashData(const Data& d){
 U32 h=2166136261u;for(size_t i=0;i<d.len;i++)h=(h^d.buf[i])*16777619;return h;
}
void Host::snapshot(Peer& peer){
 auto& p=s.players[peer.id];Data d(Snapshot);header(d,peer);
 U32 probe=++peer.pingNum;peer.pingSent[probe%64]=now();peer.ping.sent++;
 d.u32(probe);d.u32(peer.input);d.u32(peer.press);d.u32(peer.action);
 d.u32(U32(s.world.changes.size()));d.byte(int(s.phase));d.byte(s.winner+1);d.byte(s.stage);packForecast(d,s.rules);
 for(int i=0;i<2;i++){d.u16(s.score[i]);d.byte(s.controlled[i]);}
 for(auto& f:s.points){
  d.byte(f.owner+1);d.byte(f.enabled);d.byte(int(f.progress*125)+128);d.byte(f.units[0]);d.byte(f.units[1]);
 }
 d.pos(p.p);d.pos(p.vel);d.angle(p.yaw);d.angle(p.pitch);d.byte(int(p.height*100));
 d.byte(int(p.grounded)|(p.ready<<1)|(p.aim<<2)|(p.fired<<3));d.byte(int(std::ceil(p.hp)));
 d.byte(p.vehicle+1);d.byte(p.seat);packKit(d,p.kit);
 d.byte(p.slot);d.byte(p.style);
 for(int i=0;i<2;i++){d.byte(p.ammo[i]);d.u16(p.reserve[i]);}
 d.byte(p.grenades);d.byte(p.special);d.u16(p.mods);d.byte(p.moveScale);
 d.u16(q100(p.load));d.u16(q100(p.dead));d.byte(q10(p.gadgetCD));d.byte(q10(p.toolCD));
 d.u16(q100(p.injury));d.angle(p.tookAngle);d.angle(p.kick);d.angle(p.sway);d.byte(q100(p.delay));
 d.byte(q10(p.shield));d.byte(q10(p.tag));d.byte(q100(p.hitFlash));d.byte(q100(p.healGlow));
 d.byte(p.lastHitter+1);d.byte(q100(p.slide));d.byte(q100(p.stun));
 pose(d,p);d.byte(q100(p.jumpBuffer));d.byte(q100(p.coyote));
 d.u32(p.nextSupport);d.angle(p.supportAxis);d.pos(p.markedCenter);d.byte(p.markedPattern);
 for(int side=0;side<2;side++){
  const auto& f=s.flights[side];d.u32(s.teamReady[side]);d.byte(f.owner+1);
  if(f.active()){
   d.u32(f.start);d.pos(f.center);d.angle(f.yaw);d.u32(f.released);d.u32(f.spent);d.byte(f.pattern);
  }
 }
 d.byte(int(min(size_t(6),s.kills.size())));
 for(int i=0;i<min(6,int(s.kills.size()));i++){
  auto& k=s.kills[i];d.byte(k.from+1);d.byte(k.to);d.byte(k.weapon);d.byte(q10(s.time-k.time));
 }
 send(peer.dest,d);
}
void Host::actors(Peer& peer){
 Data d(Players);header(d,peer);
 auto& me=s.players[peer.id];
 // Per-peer interest and change suppression. Static records use a periodic keyframe.
 for(auto& p:s.players)if(p.id!=peer.id&&p.active){
  float d2=(p.p-me.p).len2();
  bool related=p.team==me.team&&p.squad==me.squad;
  int spacing=d2<sq(58.f)||related?3:d2<sq(119.f)?6:d2<sq(185.f)?12:30;
  if(spacing>3)spacing+=loadTier*(spacing>=12?6:3);
  if(s.phase==Phase::Results)spacing=6;
  int age=int(frame-peer.sentAt[p.id]);
  if(peer.sentAt[p.id]&&age<spacing)continue;
  Data item;item.byte(p.id);item.pos(p.p);item.pos(p.vel,20);item.angle(p.yaw);item.angle(p.pitch);
  item.byte(int(p.height*100));item.byte(int(std::ceil(p.hp)));item.byte(q10(p.dead));item.byte(q10(p.tag));
  item.byte(p.vehicle+1);item.byte(p.seat|(p.aim<<2)|(p.fired<<3)|(p.slot<<4)|(p.grounded<<5));
  packKit(item,p.kit);pose(item,p);item.byte(q10(p.injury));
  U32 hash=hashData(item);
  if(hash==peer.sentHash[p.id]&&age<(s.phase==Phase::Results?18:51))continue;
  if(d.len+item.len>=DATA_SIZE){send(peer.dest,d);d=Data(Players);header(d,peer);}
  peer.sentHash[p.id]=hash;peer.sentAt[p.id]=frame;d.nest(item);
 }
 if(d.len>21)send(peer.dest,d);
}
void Host::motors(Peer& peer){
 Data d(Vehicles);header(d,peer);
 static_assert(MAX_VEH<=32);
 static_assert(29+BASE_VEH*48<=DATA_SIZE,"standard fleet fits in one datagram");
 U32 active=0;
 for(int i=0;i<MAX_VEH;i++){
  if(s.vehicles[i].valid)active|=U32(1)<<i;
  else {peer.vat[i]=0;peer.vhash[i]=0;}
 }
 d.u32(frame);d.u32(active);
 auto& p=s.players[peer.id];
 for(auto& v:s.vehicles)if(v.valid){
  int age=int(frame-peer.vat[v.id]);
  if(!v.air()&&(v.p-p.p).flat2()>sq(130)&&peer.vat[v.id]&&age<15+loadTier*4)continue;
  Data item;item.byte(v.id);item.byte(v.team);item.byte(int(v.kind));item.pos(v.p);item.pos(v.vel,50);
  item.angle(v.yaw);item.angle(v.pitch);item.angle(v.roll);item.angle(v.turret);item.angle(v.tilt);
  item.u16(int(std::ceil(v.hp)));item.byte(int(v.wheels));item.byte(int(v.mount));item.u16(int(v.speed*100));
  item.u16(q100(v.cooldown));item.u16(q100(v.wreck));item.byte(q10(v.smoke));
  for(int k:v.occup)item.byte(k+1);
  item.byte(v.weapon);item.byte(v.shells);item.u16(v.belt);
  item.byte(q100(v.machineCD));item.byte(q100(v.switchCD));
  item.byte(q100(v.recoil));item.byte(q100(v.rattle));item.byte(q10(v.service));
  U32 hash=hashData(item);
  if(hash==peer.vhash[v.id]&&age<(s.phase==Phase::Results?18:50))continue;
  if(d.len+item.len>DATA_SIZE){
   send(peer.dest,d);d=Data(Vehicles);header(d,peer);d.u32(frame);d.u32(active);
  }
  peer.vhash[v.id]=hash;peer.vat[v.id]=frame;
  d.nest(item);
 }
 send(peer.dest,d);
}
void Host::scoreboard(Peer& peer){
 Data d(Stats);header(d,peer);
 U64 active=0;for(auto& p:s.players)if(p.active)active|=U64(1)<<p.id;
 d.u64(active);
 for(auto& p:s.players)if(p.active){
  if(d.len+24+MAX_NICK>=DATA_SIZE){send(peer.dest,d);d=Data(Stats);header(d,peer);d.u64(active);}
  d.byte(p.id);d.byte(p.human);d.u16(p.mods);d.byte(p.moveScale);d.byte(p.kit.role);
  d.u16(p.stats.kills);d.u16(p.stats.deaths);d.u32(U32(p.stats.points));d.u16(p.stats.caps);d.u16(p.stats.revives);d.u16(p.stats.assists);
  if(p.human){d.str(names[p.id]);d.u16(int(max(0.,peers[p.id].ping.rtt)));}
 }
 send(peer.dest,d);peer.lastStats=now();
}
void Host::supplies(Peer& peer){
 Data d(Devices);header(d,peer);
 for(auto& pack:s.devices){
  if(d.len+10>DATA_SIZE)break;
  d.byte(int(pack.kind));d.byte(pack.owner);d.pos(pack.p);d.u16(q100(pack.life));
 }
 send(peer.dest,d);
}
void Host::effects(Peer& peer,size_t from){
 Data d(Effects);header(d,peer);
 auto& me=s.players[peer.id];auto& list=s.world.effects;
 // Local and incoming effects take priority over distant scenery noise.
 // Keep consecutive large-projectile samples and nearby fly-bys. Ordinary
 // distant fire uses a stable subset of projectiles rather than random gaps.
 int packets=0;
 for(int pass=0;pass<2;pass++)for(size_t i=from;i<list.size();i++){
  auto& e=list[i];float dist=(me.p-e.p).len2();
  bool trace=e.type==Tracer;
  bool heavy=trace&&(e.b==20||e.b==21);
  bool local=(trace||e.type==Shot||e.type==Hit||e.type==PickUp||e.type==Supply)&&e.a==peer.id;
  bool main=e.type==Blast||(e.type==FixtureFX&&dist<sq(58.f))||e.type==FlagTaken||e.type==Destroyed||e.type==Kill||e.type==Revive;
  bool priority=local||main||heavy||(trace&&dist<sq(19.f));
  if(priority!=(pass==0))continue;
  if(trace&&!local){
   if(heavy){
    if(dist>sq(245.f)||(dist>sq(132.f)&&(s.tick+e.seed)%2))continue;
   }else if(e.b==18||e.b==19){
    if(dist>sq(54.f)||((s.tick+e.seed)&1))continue;
   }else if(dist>sq(48.f)&&(dist>sq(137-12.f*loadTier)||e.seed%(2+loadTier)!=0))continue;
  }
  if(!trace&&!main&&!local&&dist>sq(e.type==Shot?118.f:56.f))continue;
  if(d.len+27>DATA_SIZE){
   send(peer.dest,d);
   if(++packets>=3||pass>0)return;
   d=Data(Effects);header(d,peer);
  }
  packFx(d,e);
 }
 if(d.len>21)send(peer.dest,d);
}
void Host::changes(Peer& peer){
 U32 end=U32(s.world.changes.size());double t=now();
 // A cumulative ACK with an explicit offset makes retries and late joins idempotent.
 if(peer.tx<peer.acked)peer.tx=peer.acked;
 auto sendBlock=[&](U32 index){
  Data d(Scenery);header(d,peer);d.u32(index);
  U32 next=index;
  while(next<end&&d.len+14<=DATA_SIZE&&next-index<128)packChange(d,s.world.changes[next++]);
  send(peer.dest,d);return next;
 };
 // Keep sending new changes while selectively filling the oldest outstanding gap.
 int packets=2;
 double rto=clamp(.056+.001*(max(0.,peer.ping.rtt)+3.*peer.ping.jitter),.085,.58);
 if(peer.tx>peer.acked&&t-peer.lastScenery>rto){
  peer.tx=max(peer.tx,sendBlock(peer.acked));peer.lastScenery=t;packets--;
 }
 while(packets-->0&&peer.tx<end&&peer.tx-peer.acked<=2700){
  if(peer.tx==peer.acked)peer.lastScenery=t;
  peer.tx=sendBlock(peer.tx);
 }
}
} // tf::net

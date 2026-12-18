#include "session.hpp"
namespace tf::net {
int Host::count()const{
 int n=human>=0?1:0;for(auto& p:peers)if(p.taken)n++;return n;
}
bool Host::open(Settings settings,int localId){
 config=std::move(settings);config.rules.normalize();
 if(!io.open(config.port,config.bind))return false;
 config.port=io.port;human=localId;peers={};names={};started=true;
 s.start(config.rules,human,false);
 match=U32(randomKey())|1u;frame=0;listing=randomKey();
 if(human>=0)names[human]=config.name;
 return true;
}
void Host::send(RouteId dst,const Data& packet){
 io.send(dst.addr,packet);
}
void Host::header(Data& d,Peer& p){d.u64(p.token);d.u32(match);d.u32(s.tick);}
void Host::announce(Peer& p){
 Data d(Welcome);d.u64(p.nonce);d.u64(p.token);d.u32(match);d.u32(PROTOCOL);
 d.byte(p.id);packRules(d,s.rules);packForecast(d,s.rules);d.u32(U32(s.world.changes.size()));d.str(config.name,MAX_ROOM_NAME);
 send(p.dest,d);p.lastHello=now();
}
void Host::reject(RouteId src,Reason r,U64 nonce){
 Data d(Reject);d.u64(nonce);d.byte(r);send(src,d);denied++;
}
void Host::join(RouteId src,Data& d){
 U32 protocol=d.u32(),sig=d.u32();U64 nonce=d.u64(),proof=d.u64(),old=d.u64();string name=d.str();
 if(!nonce||!d.good)return;
 if(protocol!=PROTOCOL){reject(src,Version,nonce);return;}
 if(sig!=s.world.signature){reject(src,WrongMap,nonce);return;}
 int requested=d.byte()-1;
 if(!d.good||requested>1){reject(src,Invalid,nonce);return;}
 if(proof!=passwordKey(config.password,nonce)){reject(src,Password,nonce);return;}
 double t=now();
 for(auto& p:peers)if(p.taken&&p.nonce==nonce){
  if(old!=p.token&&!(p.dest==src))return;
  if(old&&old!=p.token)return;
  if(!p.alive||!(p.dest==src)||t-p.seen>1){reconnects++;p.sentHash={};p.vhash={};p.tx=p.acked;}
  p.seen=t;p.dest=src;p.alive=true;
  if(t-p.lastHello>.1)announce(p);return;
 }
 if(count()>=s.rules.maxHumans){reject(src,Full,nonce);return;}
 int slot=-1,n[2]={0,0};if(human>=0)n[human%2]++;
 for(auto& p:peers)if(p.taken)n[p.id%2]++;
 int fav=n[0]>n[1]?1:0;
 // In cooperative friend games AI fills both rosters. A requested side
 // never displaces a human, and competitive rooms retain auto balancing.
 if(s.rules.party&&s.rules.bots&&requested>=0)fav=requested;
 for(int pass=0;pass<2&&slot<0;pass++)for(int i=(fav^pass);i<s.rules.capacity;i+=2)
  if(i!=human&&!peers[i].taken){slot=i;break;}
 if(slot<0){reject(src,Full,nonce);return;}
 auto& p=peers[slot];p={};p.taken=p.alive=true;p.dest=src;p.nonce=nonce;p.token=randomKey();p.id=slot;
 for(auto& ch:name)if(U8(ch)<32)ch='_';
 p.name=name.empty()?fmt("Player %02d",slot+1):name;names[slot]=p.name;p.seen=t;p.lastControl=t;
 s.setHuman(slot,true);
 if(config.rules.party&&teamMods[slot%2])s.modify(3+slot,teamMods[slot%2],teamSpeed[slot%2]);
 joins++;announce(p);scoreboard(p);snapshot(p);
}
void Host::kick(int id){
 if(id<0||id>=PLAYERS||!peers[id].taken)return;
 peers[id]={};names[id].clear();s.setHuman(id,false);
 if(config.rules.party&&teamMods[id%2])s.modify(3+id,teamMods[id%2],teamSpeed[id%2]);
}
void Host::poll(){
 double t=now();io.flush();
 Data d;Address addr;
 for(int n=0;n<1800&&io.receive(addr,d);n++){
  RouteId src{addr};
  if(d.type()==Query){
   U64 key=d.u64();int seq=d.byte();d.u32();if(!d.good||seq>11)continue;
   Data ad(Advert);ad.u64(key);ad.byte(seq);ad.u32(PROTOCOL);ad.byte(count());ad.byte(!config.password.empty());
   packRules(ad,s.rules);ad.str(config.name,MAX_ROOM_NAME);ad.u64(listing);send(src,ad);continue;
  }
  if(d.type()==Hello){join(src,d);continue;}
  if(d.type()!=Control&&d.type()!=ActionRequest&&d.type()!=Disconnect&&d.type()!=Heart)continue;
  U64 token=d.u64();int id=d.byte();U32 game=d.u32();
  if(!d.good||id<0||id>=PLAYERS)continue;
  auto& p=peers[id];if(!p.taken||token!=p.token||!(p.dest==src))continue;
  if(d.type()==Disconnect){kick(id);continue;}
  if(game!=match){if(t-p.lastHello>.24)announce(p);continue;}
  handle(p,d);
 }
}
void Host::handle(Peer& p,Data& d){
 double t=now();
 if(d.type()==Control){
  U32 seq=d.u32(),ack=d.u32(),press=d.u32(),pong=d.u32();Command c=readCmd(d);
  int count=d.byte();array<U32,INPUT_WINDOW> edges{};
  if(count>INPUT_WINDOW||press>p.press||!d.good||seq<=p.input||seq>p.input+1000000u||ack>s.world.changes.size())return;
  for(int i=0;i<count;i++)edges[i]=d.u32()&(PRESS_MASK|Fire);
  if(!d.good||d.at!=d.len)return;
  p.seen=p.lastControl=t;p.alive=true;p.input=seq;
  if(ack>p.acked){p.acked=ack;p.lastScenery=t;}
  if(pong>p.pongNum&&pong<=p.pingNum&&p.pingNum-pong<64){
   double ms=(t-p.pingSent[pong%64])*1000;
   if(ms>0&&ms<4000){p.ping.sample(ms);s.players[p.id].lag=clamp(int(std::round(p.ping.rtt*.03)),0,8);}
   p.pongNum=pong;
  }
  // Each event is accepted once. A key-down and the following click can
  // arrive together without being collapsed into a single selection.
  for(int i=0;i<count;i++){
   if(press+U32(i)!=p.press)continue;
   if(p.pendingPresses.size()>=INPUT_WINDOW)break;
   ++p.press;
   if(edges[i]&PRESS_MASK)p.pendingPresses.push_back(edges[i]);
  }
  c.pressed=0;
  // Preserve a complete click received between two fixed simulation ticks.
  // Only the server interprets it, through the normal rate and ammo checks.
  if(c.held(Fire))p.triggerLatched=true;
  s.input[p.id]=c;
 }else if(d.type()==ActionRequest){
  U32 seq=d.u32();int kind=d.byte();int a=int16_t(d.u16()),b=d.u16(),c=d.u16();Kit kit=readKit(d);
  if(!d.good||seq!=p.action+1||t-p.lastAction<.035)return;
  p.action=seq;p.lastAction=t;p.seen=t;
  if(kind==Choose)s.deploy(p.id,kit,a);
  // Only the hosting player can change room modifiers or call extra vehicles.
 }else if(d.type()==Heart){p.seen=t;}
}
void Host::setMods(int target,U16 flags,int speed,int by){
 if(!config.rules.party)return;
 s.modify(target,flags,speed);modEvents++;
 for(int k=0;k<2;k++)if(!target||target==k+1){teamMods[k]=flags&1023;teamSpeed[k]=clamp(speed,5,30);}
 for(auto& p:peers)if(p.taken&&p.alive){
  Data msg(Notice);header(msg,p);msg.byte(by);msg.byte(target);msg.u16(flags);msg.byte(speed);
  send(p.dest,msg);scoreboard(p);
 }
}
void Host::step(bool run){
 if(!started)return;
 size_t first=s.world.effects.size();
 double start=now();poll();frame++;double t=now();
 U64 release=0,resume=0;
 for(auto& p:peers)if(p.taken){
  if(t-p.seen>15){timeouts++;kick(p.id);continue;}
  if(t-p.seen>3.6)p.alive=false;
  auto& c=s.input[p.id];
  if(t-p.lastControl>.32){
   c.buttons=c.pressed=0;c.drive=c.strafe=0;p.pendingPresses.clear();p.triggerLatched=false;
  }else if(run){
   bool held=c.held(Fire);
   if(!p.pendingPresses.empty()){
    auto event=p.pendingPresses.front();p.pendingPresses.pop_front();
    c.pressed=event&PRESS_MASK;
    c.buttons=(c.buttons&~Fire)|(event&Fire);
   }else if(p.triggerLatched)c.buttons|=Fire;
   if(!held&&c.held(Fire))release|=U64(1)<<p.id;
   if(held&&!c.held(Fire))resume|=U64(1)<<p.id;
   p.triggerLatched=false;
  }
 }
 if(run)s.update();
 while(resume){
  int id=int(std::countr_zero(resume));resume&=resume-1;
  s.input[id].buttons|=Fire;
 }
 while(release){
  int id=int(std::countr_zero(release));release&=release-1;
  s.input[id].buttons&=~Fire;
 }
 if(s.phase==Phase::Results&&!endAt){endAt=t;saveResult("result");}
 if(endAt&&human<0&&autoRestart&&t-endAt>18){nextMatch();first=0;}
 for(auto& p:peers)if(p.taken&&p.alive)serve(p,first);
 if(human<0){
  s.world.effects.clear();s.world.partDirty.clear();s.world.roadDirty.clear();
 }
 workMs=.94*workMs+.06*min(50.,(now()-start)*1000);
 if(frame%30==0){
  int users=count();
  loadTier=(users>=48||workMs>=10.5)?2:(users>=24||workMs>=6.7)?1:0;
 }
}
void Host::serve(Peer& p,size_t first){
 // Acknowledge the welcome with a valid control before sending large state batches.
 if(!p.input){if(now()-p.lastHello>.32)announce(p);return;}
 if(frame%3==0)snapshot(p);
 if((frame+p.id)%3==0)actors(p);
 if((frame+p.id)%4==0)motors(p);
 if((frame+p.id)%(24+4*loadTier)==0)scoreboard(p);
 if((frame+p.id)%(13+3*loadTier)==0)supplies(p);
 if(p.acked<s.world.changes.size())changes(p);
 if(first<s.world.effects.size())effects(p,first);
}
void Host::nextMatch(){
 config.rules.seed=s.rules.seed+137;s.start(config.rules,human,false);
 match++;endAt=0;lastRequest=0;teamMods[0]=teamMods[1]=0;
 for(auto& p:peers)if(p.taken){
  s.setHuman(p.id,true);
  p.tx=p.acked=p.input=p.action=p.press=p.pingNum=p.pongNum=0;p.triggerLatched=false;p.pendingPresses.clear();
  p.sentHash={};p.vhash={};p.vat={};p.sentAt={};p.lastScenery=0;
  announce(p);
 }
}
void Host::saveResult(std::string_view why){
 if(config.resultsFile.empty())return;
 std::ofstream out(config.resultsFile,std::ios::app);
 if(!out)return;
 out<<"game="<<match<<" reason="<<why<<" seconds="<<s.time<<" mode="<<int(s.rules.mode)<<" winner="<<s.winner<<" points="<<s.score[0]<<"/"<<s.score[1]<<"\n";
 for(auto& p:s.players)if(p.human)out<<p.id<<" "<<names[p.id]<<" team="<<p.team<<" K="<<p.stats.kills<<" D="<<p.stats.deaths<<" score="<<p.stats.points<<" caps="<<p.stats.caps<<" revives="<<p.stats.revives<<"\n";
}
void Host::shutdown(){
 if(!started)return;
 if(s.phase!=Phase::Results)saveResult("closed");
 for(auto& p:peers)if(p.taken){
  scoreboard(p);snapshot(p);
  Data d(Goodbye);header(d,p);d.byte(Closed);
  for(int i=0;i<4;i++)send(p.dest,d);
 }
 while(!io.q.empty()){io.sendNow(io.q.top().to,io.q.top().packet);io.q.pop();}
 io.close();started=false;
}
} // tf::net

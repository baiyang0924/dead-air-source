#include "session.hpp"
namespace tf::net {
bool Remote::connect(RoomId dest,string nickname,string pass){
 if(active)disconnect();
 if(dest.code||!dest.address.valid()||!localPeer(dest.address.ip)){fail=Invalid;return false;}
 if(!io.open()){fail=Transport;return false;}
 room=dest;name=std::move(nickname);password=std::move(pass);
 server={room.address};
 connected=ready=rejoining=false;active=true;began=seen=now();fail=None;
 helloSent=0;token=0;round=0;id=-1;nonce=randomKey();latencyLine={};
 probes=received=0;rejoins=0;corrections=0;dupes=0;
 hello();return true;
}
void Remote::send(const Data& d){
 if(!server.addr.valid())return;
 io.send(server.addr,d);
}
void Remote::hello(){
 double t=now();
 if(!server.addr.valid())return;
 Data d(Hello);d.u32(protocol);d.u32(s.world.signature);d.u64(nonce);d.u64(passwordKey(password,nonce));d.u64(token);d.str(name);d.byte(clamp(preferredTeam,-1,1)+1);
 send(d);helloSent=t;
}
void Remote::reset(U32 game,Rules r,int who){
 s.start(r,who,false);id=who;round=game;lastTick=lastStats=lastScore=lastVehicles=lastSupplies=lastFX=0;
 names={};names[id]=name;latency={};tween={};vtween={};current={};visualError={};
 inputs.clear();hold.clear();presses.clear();requests.clear();
 applied=seq=expected=ack=pressSeq=nextAction=remotePing=0;
 probes=received=lostWindows=0;latencyLine={};
 ready=false;
}
void Remote::accept(Data& d){
 if(d.u64()!=nonce)return;
 U64 auth=d.u64();U32 game=d.u32(),version=d.u32();int who=d.byte();Rules r=readRules(d);if(!readForecast(d,r))return;
 U32 end=d.u32();d.str(MAX_ROOM_NAME);
 if(!d.good||who>=r.capacity||version!=PROTOCOL||!auth)return;
 if(connected&&round!=game&&int32_t(game-round)<0)return;
 if(rejoining)rejoins++;
 if(game!=round||who!=id||auth!=token){reset(game,r,who);initialTarget=end;}
 token=auth;seen=now();connected=true;rejoining=false;fail=None;expected=max(end,expected);
}
void Remote::retry(){
 if(!active||!token)return;
 rejoining=true;connected=false;began=now();helloSent=0;
 hello();
}
void Remote::poll(){
 if(!active)return;
 double t=now();io.flush();
 Address from;Data d;
 for(int k=0;k<1600&&io.receive(from,d);k++){
  if(from!=server.addr)continue;
  if(d.type()==Reject&&d.u64()==nonce){
   auto why=Reason(d.byte());if(!d.good||connected)continue;
   fail=why;active=connected=false;break;
  }
  if(d.type()==Welcome){accept(d);continue;}
  if(!connected)continue;
  recv(d);
 }
 if(!active)return;
 if(connected&&t-seen>2.25){retry();}
 if(!connected){
  if(t-began>10){fail=Timeout;active=false;return;}
  if(t-helloSent>.48)hello();
 }else if(!requests.empty()&&t-lastReq>.12)sendRequest();
}
void Remote::recv(Data& d){
 if(d.u64()!=token||d.u32()!=round)return;
 U32 tick=d.u32();if(!d.good)return;
 seen=now();
 switch(d.type()){
 case Snapshot:own(d,tick);break;
 case Players:updateOthers(d,tick);break;
 case Vehicles:motors(d,tick);break;
 case Scenery:scenery(d);break;
 case Effects:fx(d,tick);break;
 case Stats:score(d,tick);break;
 case Devices:
  if(tick<lastSupplies)break;
  lastSupplies=tick;s.devices.clear();
  while(d.good&&d.left()>=10){
   int kind=d.byte(),owner=d.byte();V pos=d.posRead();float life=d.u16()*.01f;
   if(owner<PLAYERS&&kind<4)s.devices.push_back({Device(kind),pos,owner,life});
  }break;
 case Notice:
  modBy=d.byte();lastEvent=now();break;
 case Goodbye:
  active=connected=false;fail=Closed;break;
 default:break;
 }
}
void Remote::sendControl(Command c){
 if(!connected||!active||id<0)return;
 c.clampInput();
 double t=now();
 if(c.pressed&&presses.size()<INPUT_WINDOW)presses.push_back({c.pressed|(c.buttons&Fire),t});
 // Mirror every unconfirmed edge in chronological order. Losing a tap,
 // or the two datagrams for a quick switch + tap, costs one packet period.
 // Expired edges still advance the sequence after a reconnection.
 c.pressed=0;
 Data d(Control);d.u64(token);d.byte(id);d.u32(round);d.u32(++seq);d.u32(applied);
 d.u32(pressSeq);d.u32(remotePing);packCmd(d,c);
 d.byte(int(presses.size()));
 for(auto event:presses)d.u32(t-event.stamp<=.32?event.bits:0);
 send(d);
 times[seq%256]=now();lastCtrl=now();
}
void Remote::step(Command c){
 poll();if(!connected||id<0)return;
 current=c;
 sendControl(c);
 auto& p=s.players[id];
 if(p.alive()&&s.phase==Phase::Playing){
  s.move(p,c,STEP,true);
  inputs.push_back({seq,c});while(inputs.size()>90)inputs.pop_front();
 }else inputs.clear();
}
void Remote::advance(float dt){
 if(!connected)return;
 if(remotePing&&applied>=initialTarget&&(applied+160>=expected||now()-began>2.0))ready=true;
 visualError*=std::exp(-dt*16);
 if(!s.world.detached.empty()){
  for(float rest=min(dt,.25f);rest>.0001f;rest-=STEP)s.world.integrateFalls(min(rest,STEP),false);
 }
 for(auto& q:s.players)if(q.id!=id&&q.active){
  auto& t=tween[q.id];if(!t.at)continue;
  V prev=q.p;
  q.p=mix(q.p,t.dest,1-std::exp(-dt*20));
  q.yaw=angleLerp(q.yaw,t.yaw,1-std::exp(-dt*19));
  q.pitch=mix(q.pitch,t.pitch,1-std::exp(-dt*18));
  q.footPhase+=(q.p-prev).flat()*2.15f;
  if(lastTick<t.at+6&&s.phase==Phase::Playing){t.dest+=t.vel*min(dt,.033f);t.vel*=std::exp(-dt*12);}
 }
 for(auto& v:s.vehicles)if(v.valid){
  auto& t=vtween[v.id];if(!t.at)continue;
  float f=1-std::exp(-dt*18);
  V before=v.p;v.p=mix(v.p,t.dst,f);v.yaw=angleLerp(v.yaw,t.yaw,f);v.turret=angleLerp(v.turret,t.turret,f);
  if(v.air()&&s.phase==Phase::Playing&&lastTick<t.at+6)t.dst+=v.vel*min(dt,.033f);
  v.travel+=(v.p-before).flat();
  v.recoil=max(0.f,v.recoil-dt/.49f);v.rattle=max(0.f,v.rattle-dt/.117f);
 }
}
void Remote::queue(Request kind,int a,int b,int c,Kit kit){
 if(!connected||requests.size()>24)return;
 requests.push_back({++nextAction,kind,kit,a,b,c});
 if(requests.size()==1)sendRequest();
}
void Remote::sendRequest(){
 if(!connected||requests.empty())return;
 auto& q=requests.front();Data d(ActionRequest);d.u64(token);d.byte(id);d.u32(round);
 d.u32(q.id);d.byte(q.kind);d.u16(q.a);d.u16(q.b);d.u16(q.c);packKit(d,q.kit);send(d);lastReq=now();
}
void Remote::disconnect(){
 if(connected&&token&&id>=0){
  Data d(Disconnect);d.u64(token);d.byte(id);d.u32(round);
  for(int i=0;i<3;i++)send(d);
 }
 while(!io.q.empty()){io.sendNow(io.q.top().to,io.q.top().packet);io.q.pop();}
 io.close();active=connected=ready=false;fail=Left;token=0;id=-1;
}
} // tf::net

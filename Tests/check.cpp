#include "common.hpp"
#include <thread>
using namespace tf::net;
int main(){
 unsigned seen=0,firstRain=0,complete=0,totals[SKY_COUNT]{},fronts[SKY_COUNT]{};
 for(unsigned seed=0;seed<512;seed++){
  for(int i=0;i<SKY_COUNT;i++)check(skyAt(Weather(i),seed,60*245).current==Weather(i),"fixed weather");
  auto first=skyAt(Weather::Mixed,seed,0);
  check(first.current==Weather::Clear&&first.end>=43*60,"sunny start");
  Weather next=skyAt(Weather::Mixed,seed,first.end).current;
  firstRain+=next==Weather::Rain;
  fronts[int(next)]++;
  unsigned perSeed=0;
  for(int t=0;t<60*3600;){
   auto h=skyAt(Weather::Mixed,seed,t);
   check(h.begin==t&&h.end>t&&int(h.current)<SKY_COUNT,"bounded weather intervals");
   check(skyAt(Weather::Mixed,seed,h.end-1).current==h.current,"stable weather interval");
   if(h.end<60*3600){
    auto n=skyAt(Weather::Mixed,seed,h.end);
    check(n.current!=h.current&&n.previous==h.current,"weather transition");
    check((h.current==Weather::Rain)==(n.current==Weather::AfterRain),"post-rain front");
   }
   perSeed|=1u<<int(h.current);t=h.end;
  }
  seen|=perSeed;
  complete+=perSeed==1023;
  for(int s=0;s<SKY_COUNT;s++)totals[s]+=(perSeed>>s)&1u;
  int t=0;
  for(int i=0;i<9;i++){
   auto h=skyAt(Weather::Showers,seed,t);
   check(h.current==(i%3==0?Weather::Clear:i%3==1?Weather::Rain:Weather::AfterRain),"showers cycle");
   t=h.end;
  }
 }
 check(seen==1023&&firstRain>50&&firstRain<350,"varied weather");
 printf("Weather 512 seeds x 60 minutes. Hour sequences with all 10 skies %u/512. First front rain %u/512\n",complete,firstRain);
 for(int s=0;s<SKY_COUNT;s++)printf("weather=%d present=%u/512 first-front=%u/512\n",s,totals[s],fronts[s]);
 fflush(stdout);
 for(int from=0;from<SKY_COUNT;from++)for(int to=0;to<int(Weather::Count);++to)for(int speed=0;speed<3;speed++){
  Rules r;r.weather=Weather(from);
  constexpr int start=680;
  check(r.setForecast(Weather(to),speed,start),"commanded weather");
  auto a=r.weatherAt(start),b=r.weatherAt(start-1);
  check(b.current==Weather(from)&&a.previous==Weather(from)&&a.begin==start,"weather handoff");
  if(to<SKY_COUNT)check(int(a.current)==to&&a.end==0,"fixed target");
  if(a.blendTicks())check(!r.setForecast(Weather::Rain,1,start+2),"blend lock");
  if(to>=SKY_COUNT){
   check(a.end>start+a.blendTicks(),"sufficient dwell");
   auto c=r.weatherAt(a.end);
   if(a.current==Weather::Rain)check(c.current==Weather::AfterRain,"rain clears on resuming a timeline");
   if(to==int(Weather::Mixed))check(Weather(from)==a.current,"resume from current sky");
   if(a.current==Weather::Clear)check(a.end-start>=60*(speed==0?86:speed==1?43:21),"weather rate");
  }
  Data track;packForecast(track,r);Rules copy;
  check(readForecast(track,copy)&&copy.weather==r.weather&&copy.pace==speed&&copy.departure==r.departure&&copy.forecastStart==start,"forecast data");
  auto x=copy.weatherAt(4500),y=r.weatherAt(4500);
  check(x.begin==y.begin&&x.end==y.end&&x.current==y.current,"late weather");
 }
 printf("360 in-match switches and pace combinations OK\n");
 loadWorld();auto a=std::make_unique<Sim>(),b=std::make_unique<Sim>();auto& w=a->world;
 U64 first=w.digest();
 int n=0,opened=0,hit=0,collapsed=0;
 for(auto& group:w.lattice){
  if(group.ids.empty())continue;
  int k=group.ids.front();float best=-100;
  for(int i:group.ids){
   auto& p=w.parts[i];float score=-std::abs(p.c.y-2.0f)+p.h.y+min(p.h.x,p.h.z);
   if(score>best){best=score;k=i;}
  }
  auto q=w.parts[k];int breaks=w.nBreak;w.explode(q.c,5,475,76293);
  check(!w.parts[k].live()&&w.nBreak>breaks,"explosion affected real surface");
  n++;opened+=w.nBreak-breaks;
  int id=-1;
  if(!w.blocked(Box{q.c,{.04f,.04f,.04f}},-1,&id))hit++;
 }
 printf("STRUCTURES %d/%d blast holes %d nonblocking centers %d\n",n,int(w.lattice.size())-2,opened,hit);
 check(n>=52&&hit==n,"structure coverage");
 for(int i=0;i<300;i++)w.collapse(STEP);
 printf("Debris settled %d fallen %d\n",w.nResting,w.nCollapse);
 for(auto& h:w.changes)b->world.apply(h);
 check(b->world.digest()==w.digest(),"replay damage including rubble");
 w.reset();check(w.digest()==first,"pristine again");
 for(int i:w.lattice[10].ids)if(w.parts[i].level==10)w.impact(i,w.parts[i].c,500,3);
 for(int i=0;i<400;i++)w.collapse(STEP);
 printf("Severed test section released %d upper cells\n",w.nCollapse);
 check(w.nCollapse>80,"unsupported section detached");
 w.reset();
 for(int mode=0;mode<3;mode++)for(int map=0;map<3;map++){
  Rules r;r.map=map;r.mode=Mode(mode);a->start(r,0,false);a->deploy(0,{});
  for(auto& p:a->players)check(w.free(p.p)&&p.p.y>-.31f,"valid character start");
  int total=0;
  for(auto& v:a->vehicles)if(v.valid){
   total++;
   check(!w.blocked(v.hull(v.p,v.yaw))&&v.p.y>-.31f,"valid vehicle start");
   for(auto& t:a->vehicles)if(t.valid&&v.id!=t.id)check(!t.hull(t.p,t.yaw).overlap(v.hull(v.p,v.yaw)),"vehicles separated");
  }
  check(total==BASE_VEH,"complete fleet");
 }
 printf("64 players and %d vehicles x 9 starts OK\n",BASE_VEH);fflush(stdout);
 auto host=std::make_unique<Host>(*a);auto remote=std::make_unique<Remote>(*b);
 Settings cfg;cfg.name="Local";cfg.bind=0x7f000001;cfg.port=0;cfg.rules.party=true;cfg.rules.bots=false;cfg.rules.weather=Weather::Mixed;
 check(host->open(cfg,0),"local host");
 Address adr{cfg.bind,host->io.port};Browser browser;browser.scan({adr},false);
 for(int i=0;i<90&&browser.rows.empty();i++){browser.tick();host->poll();std::this_thread::sleep_for(std::chrono::milliseconds(2));}
 check(!browser.rows.empty()&&browser.rows[0].compatible,"discovery");
 // The new flag layout and world stream are incompatible with 2.1.1.
 // A stale connection must fail before a player slot is allocated.
 remote->protocol=PROTOCOL-1;
 check(remote->connect({adr,0},"PriorVersion"),"old protocol probe");
 for(int i=0;i<180&&remote->active;i++){
  host->poll();remote->poll();std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 check(!remote->active&&remote->fail==Version&&host->count()==1,"mismatched client rejected without taking a seat");
 remote->disconnect();remote->protocol=PROTOCOL;
 printf("Protocol mismatch rejected, seat free for current client\n");
 a->deploy(0,{});a->players[0].p=position(394,199,.13f);
 // Include changes above 65535 and a join after destruction.
 for(int i:w.lattice[38].ids)if(w.parts[i].c.y>24&&w.parts[i].c.y<27)w.impact(i,w.parts[i].c,900,2);
 check(w.changes.size()>60,"late join sample");
 int felled=-1;
 for(int i=w.cellCount;i<w.fixedCount;i++)if(w.parts[i].kind==Kind::Tree&&w.parts[i].live()){felled=i;break;}
 check(felled>100000,"large fixture id");
 w.topple(felled,X,5,1);
 check(remote->connect({adr,0},"Peer"),"join");
 auto pump=[&](int frames){
  for(int i=0;i<frames;i++){
   host->step();remote->step();remote->advance(STEP);
   a->world.effects.clear();b->world.effects.clear();
   std::this_thread::sleep_for(std::chrono::milliseconds(3));
  }
 };
 pump(180);check(remote->connected&&remote->ready,"connected");
 check(!b->world.parts[felled].live(),"late join tree state");
 remote->deploy({1,4},-1);pump(80);
 // Replay an authoritative cluster, including an invalid index in between
 // two valid effects. Later records in the datagram must still arrive.
 Data stream;
 V start=position(412,498,7),finish=start+V{-2,-.2f,1};
 packFx(stream,{FixtureFX,w.parts[felled].c,X,12,felled,0,1});
 packFx(stream,{FixtureFX,start,Z,14,w.fixedCount+10000,0,1});
 packFx(stream,{Tracer,start,finish,12345,0,21,39.75f});
 b->world.effects.clear();
 remote->fx(stream,a->tick);
 auto& fx=b->world.effects;
 check(fx.size()==2&&fx[0].type==FixtureFX&&fx[0].a==felled&&fx[1].type==Tracer,"fixture and shot in same packet");
 check(fx[1].seed==12345&&(fx[1].p-start).len()<.03f&&(fx[1].v-finish).len()<.03f&&std::abs(fx[1].strength-39.75f)<.02f,"trajectory id, ends and distance");
 fx.clear();
 int kinds=0,count=0;
 for(int i=w.cellCount;i<w.fixedCount;i++)if(w.parts[i].live()&&!(kinds&(1<<w.parts[i].style))){
  kinds|=1<<w.parts[i].style;w.topple(i,Z,6,1);count++;
 }
 pump(90);check(count==8&&w.digest()==b->world.digest(),"live changes of all street prop types");
 check(a->players[remote->id].alive()&&b->players[remote->id].alive(),"remote deployment");
 check(b->rules.weather==Weather::Mixed&&b->rules.seed==a->rules.seed,"weather");
 for(int i=0;i<6;i++){
  a->tick=a->rules.weatherAt(a->tick).end+10;
  pump(15);
  auto h=a->rules.weatherAt(a->tick),p=b->rules.weatherAt(b->tick);
  check(h.current==p.current&&h.begin==p.begin&&h.end==p.end,"weather synchronization");
 }
 for(int i=0;i<12;i++){
  a->tick+=15*60;
  auto active=a->rules.weatherAt(a->tick);a->tick+=active.blendTicks();
  check(a->rules.setForecast(Weather(i),i%3,a->tick),"switch while connected");
  pump(17);
  auto x=a->rules.weatherAt(a->tick),y=b->rules.weatherAt(b->tick);
  check(a->rules.pace==b->rules.pace&&a->rules.weather==b->rules.weather&&x.current==y.current&&x.previous==y.previous&&x.begin==y.begin&&x.end==y.end,"in-match weather synchronization");
 }
 check(std::abs(b->players[0].p.x-a->players[0].p.x)<.1f,"wide map coordinates");
 w.explode(w.parts[w.lattice[21].ids[24]].c,7.5f,512,975);
 pump(450);
 printf("LAN %d connected, world stream %u/%zu, digest %llx/%llx\n",host->count(),remote->applied,w.changes.size(),w.digest(),b->world.digest());fflush(stdout);
 check(w.digest()==b->world.digest(),"reliable destruction");
 host->nextMatch();pump(70);check(a->world.digest()==b->world.digest()&&w.digest()==first,"restart");
 remote->disconnect();host->poll();host->shutdown();
 printf("PASS\n");
}


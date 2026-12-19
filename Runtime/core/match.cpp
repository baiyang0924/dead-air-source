#include "sim.hpp"
namespace tf {
Sim::Sim(){stageMap();}
void Sim::layout(const Rules& config,array<V,2>& bases,array<V,FLAGS>& flags)const{
 // These non-physical game markers leave the campus assets and transforms untouched.
 struct Sector{V a,b;V pts[SECTORS];};
 static constexpr Sector routes[]={
  {{0,0,8},{92,0,450},{{0,0,72},{-89,0,154},{0,0,189},{-62,0,278},{36,0,384}}},
  {{-178,0,43},{-77,0,360},{{-183,0,89},{-268,0,136},{-201,0,188},{-137,0,265},{-80,0,301}}},
  {{140,0,14},{286,0,293},{{192,0,62},{254,0,116},{362,0,70},{357,0,152},{272,0,194}}}
 };
 // Each deployment direction has a near objective at either end. All three
 // include the opposite side of campus so a flank always has room to develop.
 // Check travel along navigable routes from both bases, not just straight lines.
 struct Front{V a,b;V pts[FLAGS];};
 static constexpr Front fronts[]={
  {{0,0,8},{99,0,449},{{0,0,66},{-216,0,152},{192,0,69},{-224,0,360},{-40,0,224},
    {368,0,112},{-72,0,336},{264,0,264},{151,0,403}}},
  {{-106,0,51},{-65,0,434},{{-82,0,108},{-227,0,143},{80,0,128},{-249,0,337},{-56,0,240},
    {248,0,248},{368,0,288},{169,0,376},{-67,0,379}}},
  {{178,0,52},{287,0,327},{{210,0,76},{-200,0,176},{344,0,112},{-240,0,296},{16,0,184},
    {240,0,192},{-40,0,392},{144,0,400},{335,0,269}}}
 };
 auto site=[&](V a){a.x-=32;a.z-=256;return world.stand(a,.56f,1.94f,12.f);};
 auto& front=fronts[config.map];auto& zone=routes[config.map];
 bool wide=config.mode==Mode::Conquest;
 bases={site(wide?front.a:zone.a),site(wide?front.b:zone.b)};
 flags={};
 for(int j=0;j<config.pointCount();j++)flags[j]=site(wide?front.pts[j]:zone.pts[j]);
 if(config.mode==Mode::TeamMatch){
  // Keep the vehicle parks a little farther behind the infantry. Choose
  // the spawn axis independently of the route used by Breakthrough so
  // the parks are less exposed to fire in the opening seconds.
  constexpr V skirmishes[]={{0,0,176},{-156,0,177},{201,0,153}};
  V center=site(skirmishes[config.map]);
  V north=config.map==0?(bases[1]-bases[0]).xz().unit():config.map==1?Z:forward(-60.f*DEG);
  float spacing=config.map==2?77.f:78.f;
  V east={north.z,0,-north.x};
  for(int j=0;j<SECTORS;j++)flags[j]=world.stand(center+north*float((j-2)*21)+east*(j%2?(j==1?-13.f:13.f):0.f));
  bases={world.stand(center-north*spacing),world.stand(center+north*spacing)};
 }
}
void Sim::stageMap(){
 layout(rules,world.bases,world.flags);
 for(int i=0;i<FLAGS;i++){
  auto& pt=points[i];pt={};pt.p=world.flags[i];
  if(i>=rules.pointCount()||rules.mode==Mode::TeamMatch)pt.enabled=false;
  else if(rules.mode==Mode::Breakthrough){
   pt.enabled=i==0;pt.owner=1;pt.progress=-1;
  }else if(i==0||i==FLAGS-1){pt.owner=i==0?0:1;pt.progress=i==0?1.f:-1.f;}
 }
}
void Sim::start(Rules config,int human,bool run){
 rules=config;rules.normalize();rng=Rng(rules.seed);world.reset();
 ++roundId;tick=stage=0;time=flagTime=0;winner=-1;
 metrics={};players={};brains={};input={};vehicles={};devices.clear();kills.clear();bullets.clear();history={};historicLean={};historicHeight={};
 flights={};teamReady[0]=teamReady[1]=0;
 aiRequest[0]=60*65;aiRequest[1]=60*96;
 phase=run?Phase::Playing:Phase::Staging;
 score[0]=score[1]=rules.mode==Mode::TeamMatch?0:rules.target();
 bleed[0]=bleed[1]=0;controlled[0]=controlled[1]=0;
 localId=human;
 stageMap();initVehicles();nav.rebuild(world);
 if(rules.bots)nav.prepare(points,rules.pointCount());
 for(int id=0;id<PLAYERS;id++){
  auto& p=players[id];p.id=id;p.team=id%2;p.squad=id/8;
  p.active=(id<rules.capacity&&rules.bots)||id==human;p.human=id==human;p.ready=!p.human;
  p.kit={U8((id/2)%4),U8(((id/2)%4)*4+(id/8)%4),U8((id/2)%2),U8((id/2/3)%3),U8((id/6)%3),U8((id/2)%3),U8((id/2)%3)};
  while(!(rules.roleMask&(1<<p.kit.role)))p.kit.role=(p.kit.role+1)%4;
  p.kit.normalize(false);p.p=world.bases[p.team];p.yaw=p.team?PI:0;
  if(p.active&&p.ready)spawn(id);
 }
}
int Sim::teamSize(int team)const{
 int n=0;for(auto& p:players)if(p.active&&p.team==team)n++;return n;
}
int Sim::humanCount()const{
 int n=0;for(auto& p:players)if(p.active&&p.human)n++;return n;
}
void Sim::setHuman(int id,bool human){
 if(id<0||id>=rules.capacity)return;
 auto& p=players[id];
 if(p.vehicle>=0)exit(id,true);
 
 clearCharges(id);p.nextSupport=0;p.human=human;p.active=human||rules.bots;p.ready=!human;p.hp=0;p.dead=0;p.stats={};p.reinforceTick=0;
 p.resetMotion();p.mods=0;p.moveScale=10;p.tag=p.injury=0;input[id]={};p.p=world.bases[p.team];
 if(!human&&p.active)spawn(id);
}
void Sim::deploy(int id,Kit kit,int at){
 if(id<0||id>=rules.capacity)return;
 auto& p=players[id];
 if(!p.active||p.alive()||phase==Phase::Results||p.dead>0)return;
 // Never silently reroute a lost spawn choice. Wait for a new selection.
 if(p.human&&at!=-1&&availableSpawn(p,at)!=at)return;
 int driver=at>=VEHICLE_PICK?at-VEHICLE_PICK:-1;
 if(driver>=0&&(!p.human||availableSpawn(p,at)!=at))return;
 kit.normalize(p.effect(AllKits));
 if(!(rules.roleMask&(1<<kit.role))){
  kit.role=U8(std::countr_zero(unsigned(rules.roleMask)));kit.main=kit.role*4;
 }
 p.kit=kit;p.ready=true;p.spawnChoice=driver<0?at:-1;
 spawn(id);
 if(driver>=0&&p.alive()){
  V fallback=p.p;p.p=vehicles[driver].p;
  if(!enter(p.id,driver,0))p.p=fallback;
  input[id].yaw=p.yaw;input[id].pitch=p.pitch;
 }
 if(phase==Phase::Staging)phase=Phase::Playing;
}
int Sim::availableSpawn(const Player& p,int choice)const{
 if(choice>=VEHICLE_PICK&&choice<VEHICLE_PICK+BASE_VEH){
  const auto& v=vehicles[choice-VEHICLE_PICK];
  if(v.live()&&v.home==p.team&&v.team==p.team&&v.empty()&&v.vel.len()<1.2f&&
     v.hp>.6f*v.maxHp()&&v.mount>6&&v.stock()>0&&((v.p-v.spawn).len()<7.f||(v.p-world.bases[p.team]).len()<22.f))return choice;
  return -1;
 }
 if(choice>=0&&choice<rules.pointCount()){
  auto& pt=points[choice];
  if(rules.mode!=Mode::TeamMatch&&pt.owner==p.team&&!pt.contested()&&
     (rules.mode!=Mode::Breakthrough||(p.team==0?choice<stage:choice>stage)))return choice;
 }else if(choice>=FLAGS&&choice<PLAYERS+FLAGS){
  auto& q=players[choice-FLAGS];
  if(q.alive()&&q.team==p.team&&q.squad==p.squad&&q.vehicle<0&&q.injury<2.5f&&q.id!=p.id&&q.grounded)return choice;
 }
 return -1;
}
V Sim::spawnPoint(int id,int choice){
 auto& p=players[id];V origin=world.bases[p.team];float spread=10;
 choice=availableSpawn(p,choice);
 if(!p.human&&tick>20&&brains[id].ride<0){
  if(rules.mode==Mode::Breakthrough)choice=availableSpawn(p,p.team?stage+1:stage-1);
  else if(rules.mode==Mode::Conquest){
   float best=1e6f;int goal=brains[id].goal;
   for(int i=0;i<FLAGS;i++)if(availableSpawn(p,i)>=0){
    float d=(points[goal].p-points[i].p).flat()+rng.range(0,45);
    if(d<best){best=d;choice=i;}
   }
  }else if(rules.mode==Mode::TeamMatch&&p.stats.deaths>0){
   // Distribute the returning team across open areas, avoiding an occupied
   // spawn when there is another sector with considerably lower pressure.
   float lowest=1e6f;
   // Move the respawn front as the combat area shifts. In deathmatch
   // either side may reinforce the quieter flank after the opening wave.
   int lo=score[0]+score[1]>rules.target()/3?0:p.team*2;
   int hi=score[0]+score[1]>rules.target()/3?SECTORS-1:lo+2;
   for(int i=lo;i<=hi;i++){
    V anchor=points[i].p;float pressure=rng.range(0,15);
    for(auto& q:players)if(q.alive()&&(q.p-anchor).flat2()<sq(22.f))
     pressure+=q.team==p.team?1.f:4.f;
    if(pressure<lowest){lowest=pressure;origin=anchor;}
   }
   spread=17;
  }
 }
 if(!p.human&&tick>20&&p.stats.deaths>0&&brains[id].ride<0){
  // Whenever a squad has a safe member nearer its current sector, some
  // returning players regroup there using the same checks as the map UI.
  bool attacking=rules.mode==Mode::Breakthrough&&p.team==0;
  // Both teams may regroup around a safe squad member. Reinforcements
  // still use a rear objective when the squad is under pressure.
  float chance=rules.mode==Mode::Breakthrough?(attacking?.57f:.49f):.49f;
  if(rng.f()<chance){
   V target=points[brains[id].goal].p;
   V base=choice>=0&&choice<FLAGS?points[choice].p:origin;
   float closest=(target-base).flat()-9;
   for(int mate=p.squad*8+p.team;mate<p.squad*8+8;mate+=2){
    auto& q=players[mate];if(availableSpawn(p,mate+FLAGS)<0||q.shield>0||q.injury>1)continue;
    float d=(target-q.p).flat();
    if(d<closest){closest=d;choice=mate+FLAGS;}
   }
  }
 }
 if(choice>=FLAGS){origin=players[choice-FLAGS].p;spread=1.8f;}
 else if(choice>=0){origin=points[choice].p;spread=6.5f;}
 else if(!p.human&&tick<20&&rules.mode==Mode::Breakthrough&&p.team){
  // Keep a group at the vehicle park. Spread the remaining initial defence
  // between the first sector and the next available deployment point.
  int drivers=clamp((rules.capacity/2+3)/4,1,9);
  if(id/2>=drivers){
   bool frontLine=(id/2-drivers)%3!=2;
   origin=frontLine?points[0].p+(points[1].p-points[0].p).xz().unit()*8.f:points[1].p;
   spread=frontLine?15.f:11.f;
  }
 }
 else if(!p.human&&tick<20&&rules.mode==Mode::TeamMatch){
  // Keep a small driver group near its vehicles at match start.
  if(id/2>=clamp((rules.capacity/2+3)/4,2,9)){
   origin=points[p.team?4:0].p;

   spread=12;
  }
 }
 if(!p.human&&tick<20&&rules.mode==Mode::Conquest&&id/2>=19&&choice<0){
  origin=points[p.team?FLAGS-1:0].p;spread=10.7f;
 }
 bool first=p.human&&choice<0&&rules.map==0&&p.stats.deaths==0;
 V safe=world.stand(origin);float rating=-1e6f;
 // Try the centre first for the opening view. Spread later arrivals across
 // the pad and then spiral outward if the immediate spawn area is occupied.
 for(int i=0;i<110;i++){
  V delta;
  if(i<14){
   V dir=rng.dir();float radius=rng.range(.1f,first&&i==0?.35f:spread);
   delta=dir*radius;
  }else{
   if(i==14&&rating>-29.f)break;
   delta=forward((i+id)*2.39996323f)*(.91f*std::sqrt(float(i-13)));
  }
  V sp=origin+delta;
  sp=bound(sp,1.5f);sp.y=world.floorAt(sp,.35f,origin.y+.28f);
  if(sp.y<-.32f||std::abs(sp.y-origin.y)>2.75f||!world.free(sp))continue;
  float test=0;
  if(!p.human&&tick<20){
   V home=sp-world.bases[p.team];
   if(home.flat2()<9.f || (std::abs(home.x)<1.4f && home.z*(p.team?-1.f:1.f)>0))test-=105;
  }
  for(auto& q:players)if(q.alive()&&q.id!=id){
   float d=(q.p-sp).len2();
   if(d<1.25f)test-=1800;
   if(q.team!=p.team&&d<19*19)test-=400/(d+1);
  }
  for(auto& v:vehicles)if(v.valid&&v.hull(v.p,v.yaw).overlap({sp+UP,{.5f,1,.5f}}))test-=3000;
  if(test>rating){safe=sp;rating=test;}
  if(rating>-.01f)break;
 }
 return safe;
}
void Sim::spawn(int id){
 auto& p=players[id];if(!p.active||phase==Phase::Results)return;
 if(p.dead>0||(!p.human&&tick<p.reinforceTick))return;
 auto& b=brains[id];b={};clearCharges(id);
 if(!p.human){
  b.goal=decideGoal(id);
  if(tick>20){
   b.ride=findRide(p,true);
   if(b.ride>=0)b.rideUntil=time+19;
  }
 }
 p.p=spawnPoint(id,p.spawnChoice);p.vel={};p.grounded=true;p.reinforceTick=0;
 p.resetMotion();p.hp=100;p.dead=p.injury=p.delay=p.load=p.kick=p.sway=p.tag=p.stun=p.slide=p.hitFlash=p.healGlow=0;
 p.height=1.78f;p.shield=2.45f;p.ready=true;p.fired=p.heldFire=p.aim=false;
 p.yaw=(points[rules.mode==Mode::Breakthrough?min(stage,SECTORS-1):rules.pointCount()/2].p-p.p).yaw();p.pitch=0;
 p.prevHitter=p.lastHitter=p.vehicle=-1;p.slot=p.burst=p.seat=0;
 p.style=p.spec().mode;p.revivedCD=p.rescueCD=p.gadgetCD=p.toolCD=p.spotDelay=0;
 replenish(p,true);input[id]={};input[id].yaw=p.yaw;
 b.last=p.p;b.courage=rng.range(.38f,.95f);b.bias=rng.range(-1,1);
 for(int j=0;j<16;j++){history[j][id]=p.p;historicLean[j][id]={};historicHeight[j][id]=p.height;}
 metrics.spawned++;metrics.idle[id]=0;
}
void Sim::modify(int scope,U16 flags,int speed){
 if(!rules.party&&localId<0)return;
 for(auto& p:players)if(p.active&&(scope==0||scope==p.team+1||scope==p.id+3)){
  p.mods=flags&1023;p.moveScale=U8(clamp(speed,5,30));
  if(!(p.mods&Speed))p.moveScale=10;
  if(p.effect(Infinite))replenish(p,false);
 }
}
void Sim::update(){
 if(phase!=Phase::Playing)return;
 tick++;time=tick*STEP;
 if(!nav.work.empty()||((tick%8)==0&&nav.consumed!=world.changes.size())){
  nav.update(world);metrics.navUpdates++;
 }
 for(auto& p:players)if(p.active){
  history[tick%16][p.id]=p.p;historicLean[tick%16][p.id]=p.leanOffset();historicHeight[tick%16][p.id]=p.height;
  if(!p.alive()){
   if(p.dead>0){
    if(p.down()){
     float floor=world.floorAt(p.p,.25f,p.p.y+.08f);
     p.vel.y=max(-22.f,p.vel.y-STEP*18.f);
     p.p.y=max(floor,p.p.y+p.vel.y*STEP);
     if(p.p.y<=floor)p.vel.y=0;
    }
    if(p.human&&p.down()&&input[p.id].tap(Skip))p.dead=RESPAWN_WAIT;
    p.dead=max(0.f,p.dead-STEP);
    if(p.dead<.0001f)p.dead=0;
    if(!p.dead){
     if(rules.mode==Mode::Conquest||(rules.mode==Mode::Breakthrough&&p.team==0))score[p.team]=max(0,score[p.team]-1);
    }
   }
   if(p.dead<=0&&p.ready&&tick>=p.reinforceTick)spawn(p.id);
   input[p.id].pressed=0;continue;
  }
  V last=p.p;
  Command c=p.human?input[p.id]:ai(p.id);
  stepPlayer(p,c);
  input[p.id].pressed=0;
  float moved=(p.p-last).len();metrics.distance[p.id]+=moved;
  if(p.vehicle>=0)metrics.driveTime[p.id]+=STEP;
  else if(world.inBuilding(p.p)>=0){
   metrics.indoors[p.id]+=STEP;if(p.p.y>3.31f&&p.grounded)metrics.upperTime[p.id]+=STEP;
  }
  if(moved<.005f&&p.vehicle<0&&!p.fired&&!p.aim&&!p.human){
   metrics.idle[p.id]+=STEP;metrics.worstIdle[p.id]=max(metrics.worstIdle[p.id],metrics.idle[p.id]);
  }else metrics.idle[p.id]=0;
  if(!p.p.finite()||p.p.y>85||p.p.y<-5){
   metrics.badPosition++;p.p=world.stand(world.bases[p.team]);p.vel={};
  }
 }
 for(auto& v:vehicles)if(v.valid)updateVehicle(v);
 stepShots();stepPacks();airStep();world.stageStep(tick);
 int previous=world.nResting;
 world.mobileHulls.clear();
 if(!world.detached.empty()||!world.falling.empty()){
  for(auto& v:vehicles)if(v.valid)world.mobileHulls.push_back(v.hull(v.p,v.yaw));
 }
 world.collapse(STEP);
 world.mobileHulls.clear();
 // Lift any occupant of a newly settled step onto its physical top. A low
 // overhead obstruction requires a nearby free fallback instead.
 for(int n=previous;n<world.nResting;n++){
  auto& piece=world.parts[world.fixedCount+n%World::MAX_RUBBLE];
  if(!piece.live())continue;
  for(auto& p:players)if(p.alive()&&p.vehicle<0&&
    piece.overlap({p.p+UP*(p.height*.5f),{BODY,p.height*.5f,BODY}})){
   V above=p.p;above.y=piece.hi().y+.006f;
   p.p=world.free(above,BODY,p.height)?above:world.stand(above,BODY,p.height,2.7f);
   p.vel.y=max(0.f,p.vel.y);p.grounded=true;
  }
 }
 separateOccupants();
 objectives();
 while(!kills.empty()&&time-kills.back().time>10)kills.pop_back();
}
void Sim::objectives(){
 if(rules.mode==Mode::TeamMatch){
  if(score[0]>=rules.target()||score[1]>=rules.target()||time>=rules.duration())
   end(score[0]==score[1]?2:score[0]>score[1]?0:1);
  return;
 }
 controlled[0]=controlled[1]=0;
 for(int i=0;i<FLAGS;i++){
  auto& pt=points[i];pt.units[0]=pt.units[1]=0;
  if(!pt.enabled)continue;
  for(auto& p:players)if(p.alive()&&(p.p-pt.p).flat2()<sq(OBJECTIVE_RADIUS)&&std::abs(p.p.y-pt.p.y)<6)pt.units[p.team]++;
  int diff=pt.units[0]-pt.units[1];
  if(diff){
   float sign=diff>0?1.f:-1.f;
   bool sector=rules.mode==Mode::Breakthrough;
   float rate=(sector?.153f+.036f*min(5,std::abs(diff)):.076f+.017f*min(5,std::abs(diff)))*STEP;
   if(!sector&&pt.contested())rate*=.45f;
   if(sector){
    rate*=diff>0?.365f:.39f;
    if(pt.contested())rate*=.71f;
   }
   // In Breakthrough neutralising the sector locks the first half of it.
   // The defence can still drain the remaining progress back to neutral.
   float minimum=sector&&pt.owner<0?0.f:-1.f;
   pt.progress=clamp(pt.progress+rate*sign,minimum,1.f);
   if((pt.owner==0&&pt.progress<=0)||(pt.owner==1&&pt.progress>=0))pt.owner=-1;
   if(std::abs(pt.progress)>=1&&pt.owner<0){
    pt.owner=diff>0?0:1;metrics.flagChanges++;
    fx({FlagTaken,pt.p,{},0,i,pt.owner});
    for(auto& p:players)if(p.alive()&&p.team==pt.owner&&(p.p-pt.p).len2()<sq(OBJECTIVE_RADIUS)){p.stats.points+=220;p.stats.caps++;}
    if(rules.mode==Mode::Breakthrough&&pt.owner==0){
     pt.enabled=false;stage++;score[0]=min(rules.target(),score[0]+max(4,rules.target()/8));
     if(stage==SECTORS){end(0);return;}
     points[stage].enabled=true;for(auto& b:brains)b.rethink=0;
     break;
    }
   }
  }
  if(pt.owner>=0)controlled[pt.owner]++;
 }
 if(rules.mode==Mode::Breakthrough){
  if(score[0]<=0||time>=rules.duration())end(1);
  return;
 }
 int lead=controlled[0]-controlled[1];
 if(lead){
  int team=lead>0?1:0;
  bleed[team]+=STEP*(.087f+.138f*std::abs(lead));
  while(bleed[team]>=1){score[team]=max(0,score[team]-1);bleed[team]-=1;}
 }
 if(score[0]<=0||score[1]<=0||time>=rules.duration())
  end(score[0]==score[1]?(lead==0?2:lead>0?0:1):score[0]>score[1]?0:1);
}
void Sim::end(int team){
 winner=team;phase=Phase::Results;
 fx({End,{}, {},0,team});
}
} // tf

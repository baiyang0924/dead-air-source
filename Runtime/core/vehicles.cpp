#include "sim.hpp"
namespace tf {
namespace {
template<class Shape> bool clearOfVehicles(const Sim& s,const Shape& space,int ignore){
 for(auto& q:s.vehicles)
  if(q.valid&&q.id!=ignore&&q.hull(q.p,q.yaw).overlap(space))return false;
 return true;
}
template<class Shape> bool clearOfPeople(const Sim& s,const Shape& space,int ignore=-1){
 for(auto& q:s.players)if(q.alive()&&q.id!=ignore&&q.vehicle<0){
  if(space.overlap({q.p+UP*(q.height*.5f),{BODY,q.height*.5f,BODY}}))return false;
 }
 return true;
}
// The ground footprint alone cannot catch a roof protruding above a pad.
bool openColumn(const Sim& s,const Vehicle& v,V at){
 if(!v.air())return true;
 float span=v.jet()?6.f:v.kind==Drive::Scout?4.45f:4.95f;
 Box column{at+UP*31.18f,{span,31.f,span}};
 return !s.world.blocked(column)&&clearOfVehicles(s,column,v.id);
}
// Keep the original pad where possible. When occupied, look for a level
// nearby surface and verify the actual rotated footprint before committing.
bool parkFree(const Sim& s,const Vehicle& v,V desired,float yaw,V& dst){
 for(int n=0;n<96;n++){
  V q=bound(desired+forward(n*2.399963f)*(2.16f*std::sqrt(float(n))),v.jet()?7.f:4.45f);
  q.y=s.world.ground(q);if(q.y<-.3f)continue;
  auto hull=v.hull(q,yaw);
  hull.h.x+=.16f;hull.h.z+=.16f;
  if(!openColumn(s,v,q)||s.world.blocked(hull)||!clearOfVehicles(s,hull,v.id)||!clearOfPeople(s,hull))continue;
  float delta=0;
  for(int x:{-1,1})for(int z:{-1,1})
   delta=max(delta,std::abs(s.world.ground(q+hull.vec({x*hull.h.x,0,z*hull.h.z}))-q.y));
  if(delta>.67f)continue;
  dst=q;return true;
 }
 return false;
}
}
bool Sim::landingPad(const Vehicle& aircraft,V& pad)const{
 // Stay inside the service area even when an occupied pad forces a diversion.
 float yaw=aircraft.home?PI:0;
 V q{};
 if(parkFree(*this,aircraft,aircraft.spawn,yaw,q)&&aircraft.home==aircraft.team&&
    ((q-aircraft.spawn).len()<5.f||(q-world.bases[aircraft.team]).len()<21.f)){pad=q;return true;}
 if(parkFree(*this,aircraft,world.bases[aircraft.team],yaw,q)){pad=q;return true;}
 return false;
}
void Sim::initVehicles(){
 vehicleCursor=BASE_VEH;
 for(int team=0;team<2;team++){
  float sign=team?-1.f:1.f;
  for(int k=0;k<10;k++){
   int index=k<6?team*6+k:12+team*4+k-6;
   auto& v=vehicles[index];
   static constexpr Drive fleet[]={Drive::Crawler,Drive::Infantry,Drive::Carrier,Drive::Rotor,Drive::Carrier,Drive::Crawler,Drive::Gunship,Drive::Scout,Drive::Jet,Drive::Jet};
   v.id=index;v.valid=true;v.kind=fleet[k];v.team=v.home=team;
   v.yaw=v.turret=team?PI:0;v.hp=float(v.maxHp());v.resetMount();
   V spots[]={{-6,0,5},{6,0,5},{-17,0,-1},{18,0,-3},{-34,0,11},{34,0,9},{-22,0,-14},{25,0,-16},{-43,0,-14},{43,0,-14}};
   V pos=world.bases[team]+spots[k]*sign;
   V dst{};
   if(k>=6){
    bool placed=false;
    for(int n=0;n<720;n++){
     V q=bound(pos+forward(2.399963f*n)*(2.35f*std::sqrt(float(n))),7.f);
     q.y=world.ground(q);
     if(q.y<-.3f||!openColumn(*this,v,q)||world.blocked(v.hull(q,v.yaw)))continue;
     bool separated=true;
     for(auto& other:vehicles)if(other.valid&&other.id!=index&&(other.p-q).flat2()<sq(other.air()?16.4f:11.9f)){separated=false;break;}
     if(!separated)continue;
     v.p=v.spawn=q;placed=true;break;
    }
    if(!placed)v.valid=false;
    continue;
   }
   dst=world.stand(pos,3.6f,3.2f,16);
   for(int n=0;n<50;n++){
    bool free=dst.y>-.31f&&openColumn(*this,v,dst)&&!world.blocked(v.hull(dst,v.yaw));
    for(auto& other:vehicles)if(other.valid&&other.id!=v.id&&(other.p-dst).flat2()<sq(7.4f))free=false;
    if(free)break;
    dst=world.stand(bound(pos+forward(n*2.39f)*(2+n*.5f),5),3.5f,3.2f,16);
   }
   if(dst.y<-.31f||!openColumn(*this,v,dst)||world.blocked(v.hull(dst,v.yaw))||
      !clearOfVehicles(*this,v.hull(dst,v.yaw),v.id)){
    if(!parkFree(*this,v,pos,v.yaw,dst)&&!parkFree(*this,v,world.bases[team],v.yaw,dst)){
     v.valid=false;continue;
    }
   }
   v.p=v.spawn=dst;
  }
 }
}
int Sim::nearestRide(const Player& p,float distance)const{
 int best=-1;
 for(auto& v:vehicles)if(v.live()&&(v.team==p.team||v.empty())&&v.hasSeat()){
  V pt=v.hull(v.p,v.yaw).nearest(p.chest());float d=(p.chest()-pt).len();
  if(d<distance&&world.visible(p.chest(),pt,false)){
   best=v.id;distance=d;
  }
 }
 return best;
}
bool Sim::enter(int id,int vid,int seat){
 if(id<0||id>=PLAYERS||vid<0||vid>=MAX_VEH)return false;
 auto& p=players[id];auto& v=vehicles[vid];
 if(!p.alive()||p.vehicle>=0||!v.live()||(!v.empty()&&p.team!=v.team))return false;
 V q=v.hull(v.p,v.yaw).nearest(p.chest());
 if((p.chest()-q).len()>3.86f||!world.visible(p.chest(),q,false))return false;
 if(seat<0){for(int i=0;i<v.seats();i++)if(v.occup[i]<0){seat=i;break;}}
 if(seat<0||seat>=v.seats()||v.occup[seat]>=0)return false;
 v.vacant=0;v.team=p.team;v.occup[seat]=id;p.vehicle=vid;p.seat=seat;p.load=0;p.p=v.center();p.vel={};p.shield=0;
 p.resetMotion();p.yaw=v.turret;p.pitch=v.tilt;p.kick=p.sway=0;p.burst=0;
 metrics.vehicleUse++;fx({PickUp,v.p,{},0,id,1});return true;
}
void Sim::exit(int id,bool force){
 auto& p=players[id];if(p.vehicle<0)return;
 auto& v=vehicles[p.vehicle];V dest{};
 bool ok=false;
 for(int i=0;i<16;i++){
  V pos=bound(v.p+forward(v.yaw+(i%2?1:-1)*(PI*.5f+i*.2f))*(v.dims().x+1.33f+i*.26f),1.f);
  pos.y=v.air()?v.p.y:world.floorAt(pos,BODY,v.p.y+.85f);
  Box landing{pos+UP*.9f,{.36f,.9f,.36f}};
  if(!clearOfVehicles(*this,landing,-1)||!clearOfPeople(*this,landing,id)||!world.free(pos))continue;
  if(!world.visible(v.center(),pos+UP,false))continue;
  dest=pos;ok=true;break;
 }
 if(!ok&&!force)return;
 v.occup[p.seat]=-1;p.vehicle=-1;p.seat=0;p.p=ok?dest:world.stand(v.p+X*4);
 p.vel=v.vel*.35f;p.grounded=!v.air();p.height=1.78f;p.aim=false;
 if(!force)fx({PickUp,p.p,{},0,id,2});
}
void Sim::switchSeat(int id){
 auto& p=players[id];if(p.vehicle<0)return;auto& v=vehicles[p.vehicle];
 for(int j=1;j<v.seats();j++){
  int seat=(p.seat+j)%v.seats();
  if(v.occup[seat]<0){v.occup[p.seat]=-1;v.occup[seat]=id;p.seat=seat;fx({PickUp,p.p,{},0,id,1});break;}
 }
}
void Sim::spawnVehicle(int id,int kind){
 if(id<0||id>=rules.capacity||!players[id].alive()||kind<0||kind>=DRIVE_KINDS)return;
 if(!rules.party&&localId<0)return;
 auto& p=players[id];int slot=-1;
 for(int i=0;i<MAX_VEH-BASE_VEH;i++){
  int k=BASE_VEH+(vehicleCursor-BASE_VEH+i)%(MAX_VEH-BASE_VEH);
  if(!vehicles[k].valid||vehicles[k].empty()){slot=k;break;}
 }
 if(slot<0)return;
 auto& v=vehicles[slot];
 Vehicle placed;placed.id=slot;placed.valid=placed.bonus=true;placed.team=placed.home=p.team;placed.kind=Drive(kind);
 placed.yaw=placed.turret=p.yaw;placed.hp=float(placed.maxHp());placed.resetMount();
 V center=p.p+forward(p.yaw)*(placed.air()?14.5f:7.f),pos;
 if(!parkFree(*this,placed,center,p.yaw,pos))return;
 placed.p=placed.spawn=pos;v=placed;
 vehicleCursor=slot+1;
 fx({Supply,pos,{},0,id,8});
}
void Sim::damageVehicle(int id,float amount,int from,V point){
 auto& v=vehicles[id];if(!v.live())return;
 for(int seat:v.occup)if(seat>=0&&players[seat].effect(Shield))return;
 float wear=amount*(v.kind==Drive::Crawler?.145f:.285f);
 if(point.y-v.p.y>v.dims().y*1.24f)v.mount=max(0.f,v.mount-min(42.f,wear));
 else v.wheels=max(0.f,v.wheels-min(44.f,wear*.88f));
 v.hp=max(0.f,v.hp-amount);
 if(amount>=4.f){v.smoke=1.f;v.service=0;}
 for(int rider:v.occup)if(rider>=0){
  auto& q=players[rider];q.injury=max(q.injury,amount>=4.f?5.f:1.35f);q.tookAngle=(point-v.center()).yaw();
 }
 if(from>=0){players[from].hitFlash=.24f;players[from].stats.points+=int(amount*.11f);}
 if(v.hp>0)return;
 v.wreck=26;v.speed=0;
 // A lost aircraft keeps its forward inertia. Stopping it in midair
 // turns it into a stationary obstacle directly in front of its pursuer.
 if(v.air()&&v.p.y>world.ground(v.p)+4.f)v.vel.y=-WRECK_FALL;
 else v.vel={};
 metrics.carDeaths++;
 fx({Destroyed,v.center(),{},rng.next(),id,from,4});
 for(int i=0;i<3;i++)if(v.occup[i]>=0){
  int k=v.occup[i];exit(k,true);players[k].shield=0;
  damage(k,160,from,22,point);
 }
 if(from>=0)players[from].stats.points+=180;
 world.explode(v.center(),5.5f,340,rng.next(),{},true);
}
void Sim::mountFire(Vehicle& v,Player& p){
 if(!v.live()||v.controller()!=p.id||v.cycle()>0||v.mount<=0||v.switchCD>0||v.stock()<=0)return;
 bool mg=v.weapon!=0,light=v.kind==Drive::Carrier,heavy=v.kind==Drive::Crawler;
 float interval=v.cadence()*(v.mount<28?1.6f:1.f);
 V port=v.port(mg),dir=v.bore(),pos=v.muzzle(mg);
 Ray wall=world.cast(port,dir,v.tubeLength(mg));
 if(wall.hit())pos=wall.p-dir*.065f;
 if(mg){
  --v.belt;v.machineCD=interval;v.rattle=1;
  dir=forward(v.turret+rng.range(-.005f,.005f),v.tilt+rng.range(-.005f,.005f));
  bullets.push_back({pos,dir*274.f,p.id,VEHICLE_MG,-1,Round::Pulse,22,9,1.6f,0,0,0,rng.next()});
 }else{
  --v.shells;v.cooldown=interval;v.recoil=1;
  bullets.push_back({pos,dir*v.mainVelocity(),p.id,21,-1,Round::Turret,0,heavy?5.f:2.9f,4.6f,0,
    heavy?7.5f:light?2.45f:v.jet()?4.95f:v.rotor()?4.36f:4.76f,
    heavy?760.f:light?105.f:v.jet()?335.f:v.kind==Drive::Gunship?346.f:v.kind==Drive::Scout?217.f:v.rotor()?287.f:360.f,rng.next()});
 }
 fx({Shot,pos,dir,rng.next(),p.id,mg?VEHICLE_MG:21,mg?.82f:heavy?1.45f:.95f});
 metrics.shots++;p.fired=true;p.tag=1.9f;
}
void Sim::updateVehicle(Vehicle& v){
 if(v.hp<=0){
  v.wreck-=STEP;
  if(v.air()&&v.vel.flat2()>.01f){
   V drift=bound(v.p+v.vel.xz()*STEP,7.f);
   auto sweep=v.hull(drift,v.yaw);
   bool stop=world.blocked(sweep);
   for(auto& other:vehicles)if(other.valid&&other.id!=v.id&&(other.p-v.p).len2()<sq(16.f)&&
       sweep.overlap(other.hull(other.p,other.yaw)))stop=true;
   if(stop)v.vel=UP*v.vel.y;
   else{
    v.p=drift;
    v.vel=v.vel.xz()*(1.f-.87f*STEP)+UP*v.vel.y;
    v.pitch=approach(v.pitch,-.65f,.35f*STEP);
    v.roll=approach(v.roll,v.id%2?1.33f:-1.33f,.91f*STEP);
   }
  }
  V next=v.p;next.y=max(world.ground(v.p),v.p.y-STEP*WRECK_FALL);
  auto body=v.hull(next,v.yaw);float clearance=body.lo().y-next.y;
  float floor=next.y;
  for(auto& other:vehicles)if(other.valid&&other.id!=v.id){
   auto q=other.hull(other.p,other.yaw);
   if(body.overlap(q)&&q.c.y<body.c.y)floor=max(floor,q.hi().y-clearance+.001f);
  }
  // A falling wreck can come to rest on a floor, a sloping debris pile
  // or another vehicle. Re-evaluate support after every structural change.
  if(next.y<v.p.y){
   world.nearBox(body.bounds(),[&](int id){
    auto& part=world.parts[id];
    if(!part.solid()||!moveObstruction(part.kind))return;
    world.fragments(id,[&](Box shape){
     if(body.overlap(shape)&&shape.hi().y<=v.p.y+clearance+.012f)
      floor=max(floor,shape.hi().y-clearance+.001f);
    });
   });
  }
  if(v.air()){
   if(floor>=v.p.y-.001f){
    if(v.vel.y< -6.f)fx({Blast,v.center(),{},scramble(U32(tick+v.id)),0,22,3.8f});
    v.vel={};
   }else v.vel.y=(floor-v.p.y)/STEP;
  }
  v.p.y=floor;
  if(v.wreck<=0){
   if(v.bonus){v.valid=false;return;}
   V dest;float heading=v.home?PI:0;
   if(!parkFree(*this,v,v.spawn,heading,dest)){v.wreck=1;return;}
   v.wreck=v.vacant=v.unavailable=0;v.team=v.home;v.hp=float(v.maxHp());v.wheels=v.mount=100;v.yaw=v.turret=heading;
   v.p=dest;v.pitch=v.roll=v.tilt=v.smoke=v.lastCrash=v.travel=0;v.vel={};v.resetMount();
  }return;
 }
 v.unavailable=max(0.f,v.unavailable-STEP);
 v.vacant=v.empty()?v.vacant+STEP:0.f;
 // Return abandoned vehicles to the pool only after a quiet interval.
 // Never recall a bonus vehicle, a reserved seat, or a vehicle near a person.
 if(rules.bots&&!v.bonus&&v.empty()&&v.vacant>=((!v.shells&&!v.belt)||v.mount<7||v.hp<42||v.unavailable>0?19.f:49.f)
    &&(v.hp<v.maxHp()||!v.stocked()||(v.p-v.spawn).flat2()>sq(5.f))&&(tick+v.id*7)%60==0){
  bool clear=true;
  for(auto& p:players)if(p.alive()){
   if(!p.human&&brains[p.id].ride==v.id){clear=false;break;}
   if((p.p-v.p).flat2()<sq(p.human?65.f:5.f)){clear=false;break;}
  }
  V dest;float heading=v.home?PI:0.f;
  if(clear&&parkFree(*this,v,v.spawn,heading,dest)){
   v.team=v.home;v.hp=float(v.maxHp());v.wheels=v.mount=100;v.yaw=v.turret=heading;
   v.vacant=v.unavailable=v.speed=0;v.p=dest;v.pitch=v.roll=v.tilt=v.smoke=v.lastCrash=v.travel=0;
   v.vel={};v.resetMount();return;
  }
 }
 v.cooldown=max(0.f,v.cooldown-STEP);v.lastCrash=max(0.f,v.lastCrash-STEP);v.smoke=max(0.f,v.smoke-STEP);
 v.machineCD=max(0.f,v.machineCD-STEP);v.switchCD=max(0.f,v.switchCD-STEP);
 v.recoil=max(0.f,v.recoil-STEP/.49f);v.rattle=max(0.f,v.rattle-STEP/.117f);
 int driver=v.occup[0],gunner=v.controller();
 if(gunner>=0){
  auto& q=players[gunner];float turn=v.mount>0?(v.mount<28?1.15f:3.7f):0;
  v.turret=angleApproach(v.turret,q.yaw,STEP*turn);
  v.tilt=approach(v.tilt,clamp(q.pitch,v.air()?-1.39f:-.53f,1.03f),STEP*turn);
  if(v.jet()){
   v.turret=v.yaw+clamp(angleDelta(v.yaw,v.turret),-.17f,.17f);
   v.tilt=clamp(v.tilt,v.pitch-.42f,v.pitch+.24f);
  }
  auto& control=input[gunner];
  if(control.held(Service)&&!control.held(Fire)&&v.canRestock(world.bases[v.team])){
   v.service+=STEP;
   if(v.service>=Vehicle::serviceTime){
    v.restock();fx({Supply,v.center(),{},0,q.id,9});
   }
  }else v.service=0;
  if(!q.releaseFirst&&control.held(Fire))mountFire(v,q);
 }else v.service=0;
 if(v.occup[2]>=0){
  auto& q=players[v.occup[2]];
  if(!q.releaseFirst&&input[q.id].held(Fire)&&!q.delay&&!q.load&&q.ammo[q.slot]>0)fire(q);
  if(!q.load&&!q.ammo[q.slot]&&q.reserve[q.slot])q.load=q.kit.reloadTime(q.slot);
 }
 Command c=driver>=0?input[driver]:Command{};
 if(v.jet()){jetMotion(v,c);return;}
 V prev=v.p;float a=v.yaw;
 bool hover=v.rotor(),small=v.kind==Drive::Carrier;
 float maxSpeed=hover?v.cruise():small?23.f:v.kind==Drive::Infantry?17.f:14.f;
 // A pilot lifting off while holding forward should not drift directly
 // into a nearby overhang. Only assist while ascending from the pad.
 if(hover&&driver>=0&&players[driver].human&&c.held(Jump)&&v.vel.flat()<7.f&&
    (v.p-v.spawn).flat2()<sq(11.f)&&v.p.y<min(31.f,nav.clearance(v.p,24.f)+3.25f)){
  c.drive=0;c.strafe=0;c.buttons|=Brake;
 }
 float goal=c.drive*maxSpeed*(.2f+.8f*sat(v.wheels/56));
 v.speed=approach(v.speed,goal,STEP*(c.held(Brake)?27:small||hover?12:9));
 if(hover&&driver>=0){
  a=angleApproach(a,players[driver].yaw,STEP*(v.kind==Drive::Scout?2.2f:v.kind==Drive::Gunship?1.42f:1.55f));
  v.vel.y=approach(v.vel.y,(c.held(Jump)?9.f:c.held(Duck)?-8.f:0.f),STEP*13);
 }else{
  float steer=small?1.8f:1.3f;
  a+=c.strafe*steer*STEP*(.58f+.42f*sat(std::abs(v.speed)/3))*(v.speed<-.1f?-1.f:1.f);
  v.vel.y=max(-17.f,v.vel.y-STEP*18);
 }
 V drive=forward(a)*v.speed;
 if(hover)drive+=right(a)*(c.strafe*v.sideSpeed());
 drive.y=v.vel.y;
 V to=bound(prev+drive*STEP,4.15f);
 float floor=world.floorAt(to,hover?1.12f:.66f,v.p.y+.41f);
 if(!hover){
  float road=world.ground(to);
  // The bridge deck is an authored mesh above the water bed.
  if(road<-.31f&&floor>-.31f&&floor-v.p.y<.43f)road=floor;
  floor=road;
 }
 // Snap only on contact or while descending. During takeoff the initial
 // upward displacement per tick is smaller than the ground tolerance.
 if(to.y<floor||(to.y<=floor+.06f&&v.vel.y<=0)){to.y=floor;v.vel.y=0;}
 to.y=min(53.f,to.y);
 if(!hover){
  V dz=forward(a)*1.95f,dx=right(a)*1.03f;
  float front=world.ground(to+dz),back=world.ground(to-dz),left=world.ground(to-dx),r=world.ground(to+dx);
  if(floor>-.31f){
   if(front<-.31f)front=floor;
   if(back<-.31f)back=floor;
   if(left<-.31f)left=floor;
   if(r<-.31f)r=floor;
  }
  to.y=max(to.y,(front+back+left+r)*.25f-.2f);
  v.pitch=mix(v.pitch,std::atan2(front-back,3.9f),.14f);
  v.roll=mix(v.roll,std::atan2(r-left,2.06f),.14f);
  if(std::abs(front-back)>.7f)v.speed*=.975f;
 }else{
  v.pitch=mix(v.pitch,-v.speed*.005f,.08f);v.roll=mix(v.roll,-c.strafe*.18f,.08f);
 }
 auto body=v.hull(to,a);int what=-1;
 if(!hover&&(std::abs(v.speed)>.01f||std::abs(a-v.yaw)>.0001f)){
  V motion=drive;
  if(motion.flat2()<.01f)motion=right(a)*(a>v.yaw?1.f:-1.f);
  metrics.crushed+=world.mow(body,motion,scramble(U32(tick)^U32(v.id*5741)));
 }
 bool obstacle=world.blocked(body,-1,&what);
 if(obstacle&&!hover&&what>=world.fixedCount){
  float climb=world.parts[what].hi().y-to.y;
  if(climb>0&&climb<.42f){
   V lifted=to+UP*(climb-.185f);auto top=v.hull(lifted,a);
   if(!world.blocked(top)){
    to=lifted;body=top;obstacle=false;v.speed*=.994f;
   }
  }
 }
 if(obstacle&&std::abs(v.speed)>3.4f&&v.lastCrash<=0&&what>=0){
  v.lastCrash=.31f;metrics.carHits++;metrics.terrainHits[v.id]++;
  V at=world.parts[what].nearest(v.center());
  float severity=std::abs(v.speed)*(small?7.8f:23.f);
  world.impact(what,at,severity,rng.next(),true,3.75f,forward(a));
  fx({Quake,at,{},rng.next(),v.id,what,1.4f});
  obstacle=world.blocked(body);
  if(obstacle||small)damageVehicle(v.id,std::abs(v.speed)*.65f,-1,v.p);
 }
 for(auto& q:vehicles)if(q.valid&&q.id!=v.id&&(q.p-to).len2()<125&&q.hull(q.p,q.yaw).overlap(body)){
  if((q.p-to).len2()<(q.p-prev).len2()||!q.hull(q.p,q.yaw).overlap(v.hull(prev,v.yaw))){
   obstacle=true;
   if(std::abs(v.speed)>3&&v.lastCrash<=0){
    metrics.carHits++;v.lastCrash=.4f;damageVehicle(q.id,std::abs(v.speed)*3.5f,driver,v.center());
   }
  }
 }
 if(!obstacle){v.p=to;v.yaw=std::remainder(a,TAU);}
 else{
  v.speed*=.45f;
  V onlyY{prev.x,to.y,prev.z};
  if(!world.blocked(v.hull(onlyY,v.yaw))&&clearOfVehicles(*this,v.hull(onlyY,v.yaw),v.id))v.p=onlyY;else v.vel.y=0;
  if(!world.blocked(v.hull(v.p,a))&&clearOfVehicles(*this,v.hull(v.p,a),v.id))v.yaw=a;
 }
 v.vel=(v.p-prev)/STEP;v.travel+=(v.p-prev).flat();
 if(v.p.y<=world.ground(v.p)+.05f)v.vel.y=max(0.f,v.vel.y);
 for(auto& p:players)if(p.alive()&&p.vehicle<0&&(p.p-v.p).len2()<32){
  if(v.hull(v.p,v.yaw).overlap({p.p+UP*(p.height*.5f),{BODY,p.height*.5f,BODY}})){
   if(p.team!=v.team&&std::abs(v.speed)>5)damage(p.id,100,driver,23,v.p);
  }
 }
 for(int k:v.occup)if(k>=0){auto& p=players[k];p.p=v.center();p.vel=v.vel;p.grounded=false;}
}
// Movement, vehicle motion, craters and settling happen at different
// points in the same tick. Resolve the final contacts before snapshots.
void Sim::separateOccupants(){
 for(auto& p:players)if(p.alive()&&p.vehicle<0){
  float half=p.height*.5f;
  auto space=[&](V at)->Box{return {at+UP*half,{BODY,half,BODY}};};
  float ground=world.ground(p.p);
  if(p.p.y<ground){
   V rise=p.p;rise.y=ground;
   if(world.free(rise,BODY,p.height)){p.p=rise;p.grounded=true;p.vel.y=max(0.f,p.vel.y);}
  }
  for(auto& v:vehicles){
   if(!v.valid||(v.p-p.p).len2()>65)continue;
   auto hull=v.hull(v.p,v.yaw);
   V away{};if(!hull.overlap(space(p.p),&away))continue;
   V hi=hull.hi(),before=p.p,best=p.p;
   float distance=1e6f;
   auto tryStep=[&](V proposed){
    float surface=world.floorAt(proposed,BODY,before.y+.42f);
    proposed.y=max(proposed.y,surface);
    float d=(proposed-before).len2();
    if(d>=distance||!world.free(proposed,BODY,p.height)||!clearOfVehicles(*this,space(proposed),-1))return;
    if(!world.visible(before+UP*half,proposed+UP*half,false))return;
    distance=d;best=proposed;
   };
   // Move a rider on the roof with its surface. For a side contact choose
   // the smallest translation that respects both walls and nearby vehicles.
   if(hi.y-before.y<.47f)tryStep({before.x,hi.y+.004f,before.z});
   tryStep(before+away+away.unit()*.004f);
   V local=hull.local(before-hull.c);
   float margin=BODY*(std::abs(hull.x.x)+std::abs(hull.x.z))+.008f;
   for(int n=0;n<=9;n++){
    float slide=n==0?0:n%2?.41f*((n+1)/2):-.41f*(n/2);
    if(slide*slide>distance)break;
    for(int sign:{-1,1}){
     tryStep(hull.c+hull.vec({sign*(hull.h.x+margin),local.y,local.z+slide}));
     tryStep(hull.c+hull.vec({local.x+slide,local.y,sign*(hull.h.z+margin)}));
    }
    if(n==0&&distance<.16f)break;
   }
   if(distance>1000){
    // A narrow pocket may close during a turn. Prefer stepping up to
    // the hull when every adjacent surface is obstructed.
    tryStep({before.x,hi.y+.004f,before.z});
    for(int n=1;n<=72&&distance>1000;n++)
     tryStep(before+forward(n*2.399963f)*(.455f*std::sqrt(float(n))));
   }
   if(distance>1000)continue;
   p.p=best;
   if(best.y>before.y+.02f){p.vel.y=max(0.f,p.vel.y);p.grounded=true;}
   if(std::abs(best.x-before.x)>.004f)p.vel.x=0;
   if(std::abs(best.z-before.z)>.004f)p.vel.z=0;
   break;
  }
 }
}
} // tf


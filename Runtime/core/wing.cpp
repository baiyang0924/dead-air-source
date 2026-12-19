#include "sim.hpp"
namespace tf {
// A short-field fantasy airframe for the compact play space. Vertical lift
// below transition altitude, continuous forward flight above it. No runway
// or added structures in the campus map.
void Sim::jetMotion(Vehicle& v,const Command& c){
 int pilot=v.occup[0];
 const bool flying=pilot>=0,human=flying&&players[pilot].human;
 float height=v.p.y;
 float speed=v.vel.flat();
 bool lift=flying&&(c.held(Jump)||c.drive>.38f);
 float desired=flying?players[pilot].yaw:v.yaw;
 float limit=min(HW-std::abs(v.p.x),HD-std::abs(v.p.z));
 bool safeReturn=false;
 auto ahead=v.p+forward(v.yaw)*clamp(1.33f*speed,18.f,112.f);
 if(flying&&speed>16&&(std::abs(ahead.x)>HW-14||std::abs(ahead.z)>HD-14)){
  desired=(-v.p).yaw();safeReturn=true;
 }
 float rate=height<18?1.37f:safeReturn?1.54f:mix(1.79f,.92f,sat(speed/72));
 float heading=angleApproach(v.yaw,desired,rate*STEP);
 float bank=clamp(angleDelta(v.yaw,heading)/(rate*STEP),-1.f,1.f);
 float goal=c.drive*v.cruise();
 if(human){
  if(!c.drive)goal=v.speed>18?43.f:0.f;
  if(c.drive<0)goal=0;
 }
 if(!flying)goal=0;
 if(safeReturn)goal=min(goal,40.f);
 if(limit<32&&dot(forward(heading),v.p.xz())>0)goal=min(goal,max(0.f,limit-10.f));
 if(height<35&&lift&&!c.held(Duck))goal=0;
 float bottom=world.ground(v.p);
 float heightGoal=0;
 if(!flying)heightGoal=-15;
 else if(c.held(Duck))heightGoal=-13.f;
 else if(c.held(Jump)||(lift&&height<55.f))heightGoal=17.f;
 else if(human&&speed>22)heightGoal=clamp(std::sin(players[pilot].pitch)*speed,-19.f,16.f);
 if(flying&&!human&&height>12){
  for(auto& o:vehicles)if(o.valid&&o.air()&&o.id!=v.id&&(o.p-v.p).len2()<sq(164.f)){
   V sep=o.p-v.p,rel=o.vel-v.vel;
   if(!o.live()){
    // Evaluate the closest approach against the same decaying forward
    // speed as updateVehicle. Use entry into the swept hull, well before
    // the two centres meet, and never descend into a falling wreck.
    float clearance=1e6f,entry=0;
    for(float at=.05f;at<1.65f;at+=.1f){
     float drift=(1.f-std::exp(-.87f*at))/.87f;
     V crossing=sep.xz()+o.vel.xz()*drift-v.vel.xz()*at;
     if(crossing.flat2()<clearance){clearance=crossing.flat2();entry=at;}
     if(clearance<sq(13.f))break;
    }
    if(clearance<sq(23.f)){
     float predicted=sep.y-(WRECK_FALL+v.vel.y)*entry;
     if(std::abs(predicted)<11.f){
      heightGoal=predicted<3.f||height<24.f?17.f:-13.f;
      if(entry>.18f&&std::abs(predicted)<5.f){
       goal=0;
       float side=dot(right(heading),sep+o.vel.xz()*entry);
       heading+=STEP*(side<0.f?1.f:-1.f)*.85f;
      }
     }
    }
    continue;
   }
   float t=clamp(-dot(sep,rel)/max(1.f,rel.len2()),0.f,1.22f);
   V closest=sep+rel*t;
   if(closest.flat2()>sq(22.f)||std::abs(closest.y)>3.7f)continue;
   if(sep.y<0||(std::abs(sep.y)<.12f&&v.id>o.id))heightGoal=16;
   else heightGoal=-13.f;
   if(t<.68f&&dot(sep,forward(heading))>0)goal=min(goal,14.f);
  }
 }
 // A vertical departure crosses all lower flight levels. Pause below
 // traffic instead of pushing an aircraft already at the ceiling upward.
 if(flying&&!human&&speed<9.f&&height>32.f&&heightGoal>0){
  for(auto& other:vehicles)if(other.live()&&other.jet()&&other.id!=v.id&&other.vel.flat()>13.f&&
       other.p.y>height+1.f&&other.p.y-height<31.f){
   V away=other.p-v.p;
   float dt=clamp(-dot(away.xz(),other.vel.xz())/max(1.f,other.vel.flat2()),0.f,1.85f);
   if((away+other.vel*dt).flat2()>sq(35.f))continue;
   if(height+max(0.f,v.vel.y)*max(.46f,dt)+4.f>=other.p.y-4.f){
    heightGoal=height>other.p.y-8.f?-10.f:0.f;goal=0;break;
   }
  }
 }
 if(flying&&(speed>13||(height>35&&speed>1.8f))){
  // A returning jet can be decelerating through 13 m/s beside the
  // tallest roof. Retain the climb and braking guard during that turn.
  float high=nav.clearance(v.p,8.9f);
  for(float n=8;n<=min(112.f,9+speed*1.45f);n+=7.5f)
   high=max(high,nav.clearance(v.p+forward(heading)*n,8.f));
  float margin=human||height<67.f?9.f:1.65f;
  if(height+min(0.f,v.vel.y)*.68f<high+margin){
   heightGoal=max(heightGoal,16.f);
   goal=min(goal,height<high+2.f?6.f:42.f);
   if(height<high+1.f&&nav.clearance(v.p+forward(heading)*9.f,8.8f)>height)goal=0;
  }
  if(height<16)goal=min(goal,5.f);
 }
 float accel=c.held(Brake)&&!c.held(Jump)?36.f:std::abs(goal)<std::abs(v.speed)?32.f:22.f;
 v.speed=approach(v.speed,goal*(.32f+.68f*sat(v.wheels/45)),STEP*accel);
 float vertical=approach(v.vel.y,heightGoal,STEP*23);
 V velocity=forward(heading)*v.speed;
 if(speed<17)velocity+=right(heading)*(c.strafe*9.f);
 velocity.y=vertical;
 V dest=bound(v.p+velocity*STEP,7.f);
 float floor=max(world.ground(dest),world.floorAt(dest,1.45f,height+.38f));
 dest.y=clamp(dest.y,floor,81.f);
 if(bottom<-.32f&&height<.19f)dest.y=max(.04f,dest.y);
 auto body=v.hull(dest,heading);
 bool stopped=world.blocked(body);
 for(auto& q:vehicles)if(q.valid&&q.id!=v.id&&(q.p-dest).len2()<sq(16.f)&&body.overlap(q.hull(q.p,q.yaw)))stopped=true;
 if(stopped){
  if(speed>3.4f&&!v.lastCrash){
   v.lastCrash=.42f;metrics.carHits++;metrics.terrainHits[v.id]++;
   damageVehicle(v.id,speed*.89f,-1,v.p);
  }
  v.speed=0;
  V above={v.p.x,dest.y,v.p.z};
  body=v.hull(above,v.yaw);
  bool clear=!world.blocked(body);
  for(auto& q:vehicles)if(q.valid&&q.id!=v.id&&body.overlap(q.hull(q.p,q.yaw)))clear=false;
  dest=clear?above:v.p;heading=v.yaw;
 }
 v.vel=(dest-v.p)/STEP;
 v.travel+=(dest-v.p).flat();v.p=dest;v.yaw=std::remainder(heading,TAU);
 const float attitude=pilot>=0?clamp(players[pilot].pitch,-.45f,.39f):0;
 float targetPitch=sat(speed/24.f)*(.6f*attitude+.4f*std::atan2(v.vel.y,max(18.f,speed)));
 v.pitch=mix(v.pitch,targetPitch,.117f);v.roll=mix(v.roll,.84f*bank*sat(speed/31.f),.071f);
 for(int k:v.occup)if(k>=0){auto& q=players[k];q.p=v.center();q.vel=v.vel;q.grounded=false;}
}
void Sim::flyWing(Player& p,Brain& b,Command& c,Vehicle& v){
 const bool returning=(!v.shells&&!v.belt)||v.mount<=6||v.hp<=40;
 const bool damaged=v.mount<=6||v.hp<=40;
 if(returning&&b.padUntil<=time){
  if(!landingPad(v,b.landing)){b.landing=v.spawn;b.padUntil=time+.22f;}
  else b.padUntil=time+1.6f;
 }else if(!returning)b.padUntil=0;
 V focus=returning?b.landing:points[clamp(b.goal,0,FLAGS-1)].p;
 V to=(focus-v.p).xz();float distance=to.flat();
 float height=v.p.y,speed=v.vel.flat();
 // Every fighter in the regular roster holds a distinct cruise level,
 // including both sides. Do not converge on a shared level over a flag.
 // Distinct levels above the intact skyline prevent two independent
 // roof-avoidance climbs from pushing adjacent flights into each other.
 float desiredHeight=67.3f+4.35f*((v.id&1)+2*v.home);
 c.yaw=v.yaw;c.pitch=.02f;
 const float future=height+v.vel.y*std::abs(v.vel.y)/46.f;
 auto changeHeight=[&](float h){
  if(future<h-.57f)c.buttons|=Jump;
  else if(future>h+.57f)c.buttons|=Duck;
 };
 if(returning){
  if(distance<2.f&&speed<1.6f&&height<focus.y+.3f){
   if(damaged){v.unavailable=30;b.avoidRide=24;c.pressed|=UseKey;b.goal=-1;}
   else c.buttons=Service|Brake;
   return;
  }
  bool descend=distance<.68f&&speed<1.34f;
  if(descend)changeHeight(focus.y-1);
  else changeHeight(desiredHeight);
  if(distance<14.f){
   c.yaw=v.home?PI:0;
   V velocity=to*1.4f;
   c.drive=clamp(dot(velocity,forward(v.yaw))/v.cruise(),-.12f,.12f);
   c.strafe=clamp(dot(velocity,right(v.yaw))/9.f,-1.f,1.f);
  }else{
   c.yaw=to.yaw();
   float targetSpeed=min(54.f,std::sqrt(max(0.f,40.f*(distance-11.f))));
   targetSpeed*=1-smooth(.22f,.98f,std::abs(angleDelta(v.yaw,c.yaw)));
   c.drive=targetSpeed/v.cruise();
  }
  if(speed>std::abs(c.drive*v.cruise())+1.f)c.buttons|=Brake;
  return;
 }
 if(height<desiredHeight-3.8f){c.buttons|=Jump;return;}
 // Separate outbound turns and ingress legs. An aircraft finishing a pass
 // leaves the circle before reacquiring it, rather than hovering over it.
 if(distance<53.f&&b.breakAway<=time){
  float left=angleDelta(v.yaw,(-v.p).yaw())>=0?1.f:-1.f;
  b.laneYaw=v.yaw+left*.48f;b.breakAway=time+2.4f;
 }
 bool leaving=b.breakAway>time;
 V desired=leaving?forward(b.laneYaw):to.unit();
 float spd=distance>155?59.f:46.f;
 V predict=v.p+forward(v.yaw)*max(80.f,speed*1.87f);
 bool turning=std::abs(predict.x)>HW-25||std::abs(predict.z)>HD-25;
 if(turning){
  desired=(-v.p).xz().unit();spd=42.f;b.breakAway=0;
 }
 c.yaw=desired.yaw();
 if(!turning&&!leaving&&b.target>=0&&players[b.target].alive()){
  auto& enemy=players[b.target];bool air=enemy.vehicle>=0&&vehicles[enemy.vehicle].air();
  V aim=enemy.vehicle>=0?vehicles[enemy.vehicle].center():enemy.chest();
  bool light=!v.shells||((air||enemy.vehicle<0)&&v.belt>0);
  V d=aim-v.port(light);
  float t=d.len()/(light?274.f:v.mainVelocity());
  d+=enemy.vel*t*.80f+UP*sq(t)*(light?4.5f:1.45f);
  float angle=std::abs(angleDelta(v.yaw,d.yaw()));
  if(angle<.75f&&d.flat()>43.f){
   c.yaw=d.yaw();c.pitch=clamp(d.pitch(),-.85f,.56f);
   if(v.weapon!=int(light))c.pressed|=light?Sidearm:Primary;
   if(b.aimAge>.25f&&std::abs(angleDelta(v.turret,d.yaw()))<.06f&&std::abs(v.tilt-d.pitch())<.073f&&
      world.visible(v.port(light),aim)&&(!light||(tick+31*p.id)%92<30))c.buttons|=Fire;
  }
 }
 // Resolve predicted crossings on vertical + horizontal axes.
 for(auto& q:vehicles)if(q.id!=v.id&&q.live()&&q.air()&&std::abs(v.p.y-q.p.y)<15.f){
  if(q.jet()&&std::abs(q.p.y-desiredHeight)>3.65f&&std::abs(q.vel.y)<.8f&&
     std::abs(v.p.y-desiredHeight)<1.45f)continue;
  auto gap=q.p-v.p;auto rel=q.vel-v.vel;
  float nearT=clamp(-dot(gap,rel)/max(1.f,rel.len2()),0.f,1.65f);
  if((gap+rel*nearT).flat2()<sq(22.f)&&std::abs((gap+rel*nearT).y)<6.1f&&gap.flat2()<sq(180.f)){
   bool above=v.p.y>q.p.y||(v.p.y==q.p.y&&v.id>q.id);
   desiredHeight=above?min(80.f,max(desiredHeight,q.p.y+9.f)):max(54.f,min(desiredHeight,q.p.y-9.f));
   c.yaw+=dot(right(v.yaw),gap)>0?-.52f:.52f;
   c.buttons&=~Fire;
  }
 }
 changeHeight(desiredHeight);c.drive=spd/v.cruise();
}
} // tf

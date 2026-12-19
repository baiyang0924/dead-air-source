#include "sim.hpp"
namespace tf {
void Sim::fly(Player& p,Brain& b,Command& c,Vehicle& v){
 // Follow a continuous world-space orbit. Yaw is used to look at a subject,
 // never to steer the planned velocity into it.
 bool returning=v.mount<=6||v.hp<42||(!v.shells&&!v.belt);
 bool padClear=true;
 if(returning&&b.padUntil<=time){
  padClear=landingPad(v,b.landing);
  if(!padClear)b.landing=v.spawn;
  b.padUntil=time+(padClear?.74f:0.f);
 }else if(!returning)b.padUntil=0;
 V focus=returning?b.landing:points[clamp(b.goal,0,FLAGS-1)].p;
 V to=(focus-v.p).xz();float distance=to.flat();
 bool land=returning&&padClear&&distance<.57f&&v.vel.flat()<1.24f;
 float height=v.p.y;
 if(land&&height<focus.y+.43f){
  if(v.mount>6&&v.hp>=42){c.buttons|=Service|Brake;}
  else{c.pressed|=UseKey;v.unavailable=30;b.avoidRide=24;b.goal=-1;}
  c.yaw=v.yaw;c.pitch=0;return;
 }
 b.airCheck-=STEP;
 if(b.airCheck<=0){
  b.airCheck=.105f;
  float radius=(v.kind==Drive::Scout?39.f:v.kind==Drive::Gunship?49.f:42.f)+float((p.id%4)*3);
  V dir=to.unit();
  if(dir.flat2()<.01f)dir=forward(v.yaw);
  V tangent=right(dir.yaw())*b.orbit;
  V desired=returning?dir*min(18.f,distance*.85f):
     dir*clamp((distance-radius)*.65f,-9.f,20.f)+tangent*(11.f*(1-smooth(60,105,distance)));
  if((!returning||distance>14.f)&&b.avoidUntil>time&&(b.detour-v.p).flat2()>sq(5.f))
   desired=(b.detour-v.p).xz().unit()*14.f;
  // Avoid other aircraft before they overlap. Different homes cruise at
  // slightly different levels even while travelling towards the same point.
  for(auto& other:vehicles)if(other.id!=v.id&&other.live()&&other.air()&&
      std::abs(other.p.y-v.p.y)<9.f){
   V separate=(v.p-other.p).xz();
   if(separate.flat2()<sq(34.f))desired+=separate.unit()*((34-separate.flat())*.68f);
  }
  if(v.p.x>HW-42)desired.x=min(desired.x,-6.f);
  if(v.p.z>HD-42)desired.z=min(desired.z,-6.f);
  if(v.p.x<-HW+42)desired.x=max(desired.x,6.f);
  if(v.p.z<-HD+42)desired.z=max(desired.z,6.f);
  V heading=desired.unit();
  float wanted=(v.kind==Drive::Scout?23.f:v.kind==Drive::Gunship?40.f:31.f)+v.home*4.f+2.f*std::sin(time*.23f+p.id);
  float top=nav.clearance(v.p,5.f),ahead=top,safeSpeed=21;
  bool routeAround=false;
  for(float reach=3;reach<=66;reach+=3){
   float h=nav.clearance(v.p+heading*reach,5.5f);
   if(h>48.f&&reach<42.f)routeAround=true;
   ahead=max(ahead,h-(reach>39.f?4.f:0.f));
   // The controller settles within 0.54 m of the ceiling. A request for
   // 5 m of headroom above a 47 m roof could otherwise brake forever.
   // Keep at least 3 m over a traversable roof and bypass taller obstructions.
   float crossing=h>48.f?h+5.f:min(h+5.f,51.1f);
   if(crossing>height){
    float desiredClimb=(crossing-height)/8.5f+.53f;
    safeSpeed=min(safeSpeed,max(0.f,(reach-3.f)/desiredClimb));
   }
  }
  if(routeAround&&!land&&b.avoidUntil<=time){
   V waypoint=v.p;float score=-1e8f;
   for(int j:{1,-1,2,-2,3,-3,4}){
    V side=forward(heading.yaw()+j*.74f);
    float peak=0;
    for(float h=6;h<=36;h+=5)peak=max(peak,nav.clearance(v.p+side*h,5.3f));
    float rating=dot(dir,side)*19-peak-(peak>48?200:0);
    if(rating>score){score=rating;waypoint=v.p+side*32;}
   }
   b.detour=bound(waypoint,7);b.avoidUntil=time+2.92f;
  }
  V momentum=v.vel.xz();
  float speed=momentum.flat();
  float brakeTop=nav.clearance(v.p+momentum.unit()*(4.f+speed*speed/43.f),5.f);
  b.airHeight=min(52.1f,max(wanted,max(brakeTop,ahead)+6.f));
  if(returning&&distance<8.f){
   // Centre the full hull over the clear column first. A premature descent
   // can leave its side balanced on the top of a post beside the pad.
   if(land)b.airHeight=focus.y-.8f;
   else b.airHeight=max(20.f,min(52.1f,top+4.f));
   safeSpeed=4;
  }
  if(!land&&height<min(22.f,b.airHeight-2.f))safeSpeed=0;
  if(brakeTop+2.3f>height&&!land)safeSpeed=0;
  if(land)desired={};
  b.flight=desired.unit()*min(safeSpeed,desired.flat());
 }
 float prediction=height+v.vel.y*std::abs(v.vel.y)/26.f;
 if(prediction<b.airHeight-.54f)c.buttons|=Jump;
 else if(prediction>b.airHeight+.54f)c.buttons|=Duck;
 if(returning&&distance<8.f)c.yaw=angleApproach(p.yaw,v.home?PI:0.f,.026f);
 else if(height<14.f&&!returning)c.yaw=v.yaw;
 else if(b.target<0||!players[b.target].alive()||returning)
  c.yaw=angleApproach(p.yaw,(distance>80?b.flight:to).yaw(),.029f);
 if(returning||height<15.f)c.buttons&=~Fire;
 // Project into the same body axes and acceleration limits as pilot input.
 V axis=forward(v.yaw);
 float wanted=dot(axis,b.flight);
 c.drive=clamp(wanted/v.cruise(),-1.f,1.f);
 c.strafe=clamp(dot(right(v.yaw),b.flight)/v.sideSpeed(),-1.f,1.f);
 if(std::abs(v.speed)>std::abs(wanted)+2.f||v.speed*wanted<0)c.buttons|=Brake;
}
} // tf

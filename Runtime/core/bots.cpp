#include "sim.hpp"
namespace tf {
int Sim::decideGoal(int id)const{
 auto& p=players[id];
 if(rules.mode==Mode::Breakthrough)return min(stage,FLAGS-1);
 if(rules.mode==Mode::TeamMatch){
  int ix=(id/4+int(time/18))%5;
  if(ix<=2)return 2;
  return ix==3?1:3;
 }
 int choice=2;float best=1e9f;
 int branch=(id/2+int(time/50))%7;
 for(int i=0;i<FLAGS;i++){
  auto& f=points[i];
  float d=(f.p-p.p).flat();
  float weight=f.owner==p.team?135.f:f.owner<0?0.f:12.f;
  if(f.units[1-p.team]&&f.owner==p.team)weight-=105.f;
  if(f.units[p.team]>6)weight+=min(58.f,float(f.units[p.team]-6)*5);
  if(branch%3+1==i)weight-=48;
  if(branch==0&&i==(p.team?4:0))weight-=35;
  if(p.vehicle>=0&&world.inBuilding(f.p)>=0)weight+=52;
  weight+=noise(991*i+id)*30.f+d*.85f;
  if(weight<best){best=weight;choice=i;}
 }
 return choice;
}
void Sim::route(Player& p,Brain& b,V goal,bool driving){
 b.objective=goal;b.cursor=0;b.nav=nav.version;
 if(driving&&vehicles[p.vehicle].rotor())b.path={goal};
 else b.path=nav.find(p.p,goal,driving);
 if(b.path.empty())b.path={goal};
 metrics.repaths++;
}
void Sim::decide(Player& p,Brain& b){
 auto& w=world;
 int previous=b.target;
 b.target=-1;b.revive=-1;
 float best=1e7f;
 V eye=p.eyes();bool driving=p.vehicle>=0;
 if(driving)eye=vehicles[p.vehicle].center()+UP*(vehicles[p.vehicle].dims().y*.68f);
 float sight=driving?137.f:(p.kit.role==3?115.f:87.f);
 for(auto& q:players)if(q.alive()&&q.team!=p.team&&q.shield<=0){
  V dest=q.vehicle>=0?vehicles[q.vehicle].center():q.chest();
  float d=(dest-eye).len2();if(d>sq(sight))continue;
  float score=d*(q.id==previous?.61f:1.f)*(q.vehicle>=0&&(p.kit.role==1||driving)?.44f:1.f)*(q.tag>0?.8f:1.f);
  if(score>=best)continue;
  if(!w.visible(eye,dest))continue;
  best=score;b.target=q.id;
 }
 if(previous!=b.target)b.aimAge=0;
 if(!driving&&b.visit>=0)return;
 if(!driving&&p.vehicle<0){
  if(p.grounded&&p.p.y>2.95f&&time>=b.nextVisit){
   int indoor=world.inBuilding(p.p-UP*.15f);
   if(indoor>=0&&levelTrip(p,b,indoor,world.buildings[indoor].center))return;
  }
  if(b.target<0||p.kit.role==2)b.revive=closestDown(p,p.kit.role==2?15.f:6.5f);
  if(b.revive>=0&&(players[b.revive].p-p.p).flat2()>5&&(players[b.revive].p-b.objective).flat2()>1)
   route(p,b,players[b.revive].p,false);
  int ordinal=(p.id/2)%32;
  if(b.ride>=0&&b.stuck>=.75f){b.ride=-1;b.avoidRide=12;b.goal=-1;b.evade=.78f;b.stuck=0;}
  if(b.ride>=0){
   auto& ride=vehicles[b.ride];
   if(!ride.live()||ride.occup[0]>=0||ride.team!=p.team||(ride.p-p.p).flat2()>sq(51.f))b.ride=-1;
  }
  if(b.ride<0&&b.avoidRide<=0&&b.target<0&&b.revive<0&&ordinal>=1&&ordinal<=5&&(time>6||ordinal>1)){
   int slot=p.team*6+ordinal;
   auto& ride=vehicles[slot];
   if(ride.live()&&(ride.shells||ride.belt)&&ride.mount>8&&ride.hp>40&&ride.empty()&&ride.team==p.team&&(ride.p-p.p).flat2()<sq(50.f))b.ride=slot;
  }
  if(b.ride>=0){
   auto& v=vehicles[b.ride];
   if(enter(p.id,v.id,0)){
    b.ride=-1;driving=true;b.path.clear();b.goal=-1;
   }else if((v.center()-b.objective).flat2()>3||b.path.empty())route(p,b,v.center(),false);
   if(!driving)return;
  }
 }
 int goal=decideGoal(p.id);V flag=points[goal].p;
 if(b.revive>=0)return;
 if(!driving&&b.target<0&&p.grounded&&time>b.nextVisit&&time>3.f&&p.p.y<.25f&&
    (p.id/2%4==3||p.id/2%8==2)){
  int building=w.inBuilding(p.p);
  if(building>=0){
   auto& block=w.buildings[building];
   if(block.levels>1&&std::abs(p.p.z-block.center.z)<2.46f){
    // Separate squads use different floors. Stay near the active objective
    // on contested sectors while allowing visits to higher floors elsewhere.
    int top=(block.center-flag).flat()<16?1:min(3,block.levels-1);
    int dest=1+(p.id/4+tick/211)%top;
    V target=block.center+V{rng.range(-7,6),dest*STORY,rng.range(-.8f,.79f)};
    if(levelTrip(p,b,building,target))return;
   }
  }
 }
 // When exposed, seek a nearby occluding face. Occlusion is checked on the
 // actual fractured geometry, so a missing section stops being useful cover.
 if(!driving&&b.target>=0&&p.injury>2.4f&&b.coverTime<=0&&rng.f()>.42f){
  V enemy=players[b.target].chest();
  for(int j=0;j<9;j++){
   V q=p.p+rng.dir()*rng.range(2.f,7.f);q.y=world.ground(q);
   if(world.free(q)&&!world.visible(enemy,q+UP*.91f)&&nav.line(nav.idx(p.p),nav.idx(q),false)){
    b.cover=q;b.coverTime=1.95f;metrics.covered++;break;
   }
  }
 }
 if(b.coverTime>0)return;
 bool pathDone=b.path.empty()||b.cursor>=b.path.size();
 bool changed=b.nav!=nav.version;
 bool needRoute=b.goal!=goal||b.patrol<=0||b.stuck>.64f||pathDone;
 if(!needRoute&&changed&&!driving&&b.cursor<b.path.size()){
  needRoute=!nav.line(nav.idx(p.p),nav.idx(b.path[b.cursor]),false);
  b.nav=nav.version;
 }
 if(needRoute){
  b.goal=goal;
  float rad=driving?rng.range(7.f,17.f):rng.range(1.3f,7.85f);
  V dst=flag+rng.dir()*rad;
  if(!driving&&world.inBuilding(flag)>=0)dst=flag+X*rng.range(-7,7)+Z*rng.range(-1.14f,1.14f);
  if(rules.mode==Mode::TeamMatch&&b.target>=0)dst=players[b.target].p;
  if(b.stuck>.64f){
   b.evade=.62f;b.stuck=0;b.bias=-b.bias;
  }
  route(p,b,dst,driving);
  b.patrol=rng.range(3.5f,7.f);
 }
}
void Sim::aiDrive(Player& p,Brain& b,Command& c){
 Vehicle& v=vehicles[p.vehicle];V to;
 while(b.cursor<b.path.size()&&(b.path[b.cursor]-p.p).flat2()<sq(4.2f))b.cursor++;
 if(b.cursor<b.path.size())to=b.path[b.cursor]-p.p;
 else to=b.objective-p.p;
 float delta=angleDelta(v.yaw,to.yaw());
 c.strafe=clamp(delta*1.85f,-1.f,1.f);
 c.drive=std::abs(delta)>1.f?.07f:std::abs(delta)>.48f?.44f:1.f;
 if(v.rotor()){
  c.yaw=angleApproach(p.yaw,to.yaw(),.034f);c.drive=to.flat()<11?0:.74f;c.strafe=0;
  if(v.p.y<20)c.buttons|=Jump;else if(v.p.y>28)c.buttons|=Duck;
 }else c.yaw=angleApproach(p.yaw,v.yaw,.038f);
 c.pitch=-.08f;
 if(b.target>=0&&players[b.target].alive()){
  auto& enemy=players[b.target];
  V aim=enemy.vehicle>=0?vehicles[enemy.vehicle].center():enemy.chest();
  bool light=!v.shells||(enemy.vehicle<0&&v.belt>0);
  if(v.weapon!=int(light))c.pressed|=light?Sidearm:Primary;
  V diff=aim-v.port(light);float flight=diff.len()/(light?274.f:99.f);
  diff+=enemy.vel*(flight*.49f)+UP*sq(flight)*1.8f;
  c.yaw=angleApproach(p.yaw,diff.yaw(),.066f);c.pitch=diff.pitch();
  c.drive*=.48f;
  if(std::abs(angleDelta(v.turret,diff.yaw()))<.08f&&std::abs(v.tilt-diff.pitch())<.09f&&
     b.aimAge>.61f&&world.visible(v.port(light),aim)&&(!light||(tick+13*p.id)%93<36))c.buttons|=Fire;
 }
 if(b.evade>0&&!v.rotor()){c.drive=-.94f;c.strafe=b.bias>0?1.f:-1.f;}
 if(v.mount<=0||v.hp<30||(!v.shells&&!v.belt)||(!v.rotor()&&b.offCourse>7)){c.pressed|=UseKey;b.avoidRide=18;b.goal=-1;}
 if(v.rotor()&&(v.mount<=0||v.hp<30||(!v.shells&&!v.belt))&&v.p.y>2){c.buttons=(c.buttons&~Jump)|Duck;c.pressed&=~UseKey;}
}
Command Sim::ai(int id){
 auto& p=players[id];auto& b=brains[id];Command c;
 b.avoidRide-=STEP;b.escape-=STEP;b.rethink-=STEP;b.patrol-=STEP;b.coverTime-=STEP;b.evade-=STEP;b.aimAge+=STEP;
 if(b.rethink<=0||(b.goal<0&&b.ride<0&&b.revive<0&&b.visit<0)){
  bool stalled=(b.last-p.p).flat2()<sq(.18f);
  b.stuck=stalled?b.stuck+.25f:0;
  b.offCourse=stalled?b.offCourse+.25f:0;
  b.last=p.p;decide(p,b);b.rethink=rng.range(.16f,.32f);
 }
 if(metrics.idle[id]>4.f&&p.vehicle<0){
  // Fail safe for a navigation island completely isolated by structural debris.
  metrics.rescues++;p.spawnChoice=-1;spawn(id);c.yaw=p.yaw;return c;
 }
 if(p.vehicle>=0){aiDrive(p,b,c);return c;}
 while(b.cursor<b.path.size()&&(b.path[b.cursor]-p.p).flat2()<sq(.75f))b.cursor++;
 V dest=b.cursor<b.path.size()?b.path[b.cursor]:b.objective;
 if(b.coverTime>0)dest=b.cover;
 if(metrics.idle[id]>.82f&&b.escape<=0&&b.visit<0){
  b.escape=1.18f;
  float best=-1e8f;
  for(int j=0;j<24;j++){
   V tryDir=forward(j*TAU/24);V q=p.p+tryDir*3.2f;q.y=world.ground(q);
   if(!world.free(q)||!world.visible(p.chest(),q+UP,false))continue;
   float score=dot(tryDir,(dest-p.p).xz().unit())+rng.f()*.5f;
   for(auto& v:vehicles)if(v.valid&&(q-v.p).flat2()<sq(4.2f))score-=6;
   if(score>best){best=score;b.cover=q;}
  }
  if(best<-1e7f)b.cover=p.p+rng.dir()*4;
 }
 if(b.escape>0){dest=b.cover;b.evade=0;b.coverTime=0;b.revive=-1;}
 if(b.revive>=0){
  auto& q=players[b.revive];
  if((q.p-p.p).len2()<sq(2.65f)&&q.down()){revive(q.id,p.id);b.revive=-1;b.rethink=0;}
 }
 V wish=(dest-p.p).xz().unit();
 if(b.evade>0){wish=(wish+right(wish.yaw())*(b.bias>0?1.75f:-1.75f)).unit();}
 if(b.visit<0&&(b.stuck>.31f||b.evade>0||b.escape>.65f)){
  int door=world.doorNear(p.eyes(),wish,2.8f);
  if(door>=0&&!world.parts[door].state.open)world.openDoor(door,true);
  else if((tick+id)%31==0)c.pressed|=Jump;
 }
 V push{};
 for(auto& other:players)if(other.alive()&&other.id!=id&&other.vehicle<0){
  V away=p.p-other.p;float len=away.len2();
  if(len<1.42f&&len>.0001f)push+=away.xz().unit()*(1.26f-len*.84f);
 }
 for(auto& v:vehicles)if(v.valid&&v.id!=b.ride&&std::abs(v.p.y-p.p.y)<3){
  V away=(p.p-v.p).xz();
  if(away.len2()<sq(5.f)&&dot(wish,away)<.1f){
   V turn=right(away.yaw());push+=turn*(dot(turn,wish)>.01f?1.7f:-1.7f);
  }
 }
 if(push.len2()>.001f&&b.escape<=0)wish=(wish+push).unit();
 float yaw=wish.yaw(),pitch=0,step=.118f;
 if(b.target>=0&&players[b.target].alive()){
  auto& q=players[b.target];V target=q.vehicle>=0?vehicles[q.vehicle].center():q.chest();
  V d=target-p.eyes();float distance=d.len();
  if(!world.visible(p.eyes(),target)){b.target=-1;b.rethink=0;}
  else{
   float t=distance/p.spec().velocity;
   V focus=d+q.vel*(t*.52f)+UP*(.45f*p.spec().gravity*t*t);
   float drift=(.018f+.049f*(1-b.courage))*min(1.f,22.f/max(distance,1.f)+.34f);
   yaw=focus.yaw()+std::sin(time*4.7f+id*2)*drift;
   pitch=focus.pitch()+std::cos(time*3.6f+id)*drift*.91f;
   if(p.equipped==Equipment::Grenade)pitch+=.24f;
   bool on=std::abs(angleDelta(p.yaw,yaw))<.07f&&std::abs(p.pitch-pitch)<.075f&&b.aimAge>.43f;
   if(p.carrying()){
    if(on&&p.raiseTime<=0&&!p.commitTime&&!p.queuedUse)c.buttons|=Fire;
   }else if(on&&p.kit.role==1&&p.special&&distance>10&&distance<80&&p.gadgetCD<=0&&b.aimAge>.75f&&
      (q.vehicle>=0||((tick+id*17)%138)==0))c.pressed|=Gadget;
   else if(on&&((tick+17*id)%74)<(p.spec().mode==1?40:28)){
    c.buttons|=Fire;
    if(p.spec().mode==1&&(tick+id)%5==0)c.buttons&=~Fire;
   }
   if(distance>17)c.buttons|=Zoom;
   if(!p.carrying()&&!c.tap(Gadget)&&on&&p.grenades&&distance>11&&distance<26&&p.gadgetCD<=0&&((tick+id*13)%237==0)){
    c.pressed|=Grenade;c.buttons&=~Fire;
   }
   if(b.coverTime<=0&&distance<27)wish=(wish*.65f+right(yaw)*(.85f*std::sin(.97f*time+id))).unit();
  }
 }
 if(b.target<0||!players[b.target].alive()){
  if(p.carrying())c.pressed|=Primary;
  if((dest-p.p).flat2()>sq(3.f))c.buttons|=Run;
  if(p.ammo[0]<p.kit.capacity(0)/3)c.pressed|=Reload;
 }
 c.yaw=angleApproach(p.yaw,yaw,step);c.pitch=approach(p.pitch,pitch,.094f);
 c.drive=dot(wish,forward(c.yaw));c.strafe=dot(wish,right(c.yaw));
 if(b.coverTime>0&&(dest-p.p).flat2()<sq(.85f)){c.drive=c.strafe=0;c.buttons|=Duck;}
 if(p.kit.role==2&&((tick+id*8)%300)==0&&p.special)c.pressed|=Gadget;
 if(p.kit.role==3&&((tick+id*8)%600)==0&&p.special)c.pressed|=Gadget;
 if((p.hp<68&&p.kit.role!=3)||((tick+id*6)%450)==0)c.pressed|=Utility;
 if(p.reserve[0]==0&&p.ammo[0]==0&&p.slot==0)c.pressed|=Sidearm;
 if(p.slot==1&&p.reserve[0]>0)c.pressed|=Primary;
 if(p.carrying())c.pressed&=~(Gadget|Grenade|Utility);
 if(b.visit>=0)stairStep(p,b,c);
 if(p.kit.role==0&&b.evade>0&&p.special&&p.gadgetCD<=0&&((tick+id)%17==0))c.pressed|=Gadget;
 return c;
}
} // tf

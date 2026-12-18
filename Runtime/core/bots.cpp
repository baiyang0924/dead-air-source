#include "sim.hpp"
namespace tf {
int Sim::decideGoal(int id)const{
 auto& p=players[id];
 if(rules.mode==Mode::Breakthrough)return min(stage,SECTORS-1);
 if(rules.mode==Mode::TeamMatch){
  int ix=(id/4+int(time/18))%5;
  if(ix<=2)return 2;
  return ix==3?1:3;
 }
 auto& b=brains[id];
 if(b.goal>=0&&time<b.orderUntil){
  auto& goal=points[b.goal];
  if(goal.owner!=p.team||goal.units[1-p.team]||goal.units[p.team]<=2)return b.goal;
 }
 // Count commitments as well as boots on the point. Counting only arrivals
 // makes an entire team run to the same empty circle on the opening tick.
 int assigned[FLAGS]={},alive=0;
 for(auto& q:players)if(q.alive()&&p.team==q.team&&q.id!=id){
  alive++;
  if(q.human){
   for(int i=0;i<FLAGS;i++)if((points[i].p-q.p).flat2()<sq(28.f))assigned[i]++;
  }else if(brains[q.id].goal>=0)assigned[brains[q.id].goal]++;
 }
 int load=max(1,(alive+6)/7);
 int choice=FLAGS/2;float best=1e9f;
 int focus=(p.squad*5+3*p.team+int(time/84))%FLAGS;
 for(int i=0;i<FLAGS;i++){
  auto& f=points[i];
  bool own=f.owner==p.team,defend=own&&f.units[1-p.team]>0;
  int committed=max(assigned[i],f.units[p.team]-int((f.p-p.p).flat2()<sq(OBJECTIVE_RADIUS)));
  int slots=defend?load+1:own?max(1,load/3):load;
  float d=(f.p-p.p).flat();
  float weight=own?(defend?-32.f:76.f):f.owner<0?-13.f:0.f;
  weight+=committed*14.f+max(0,committed-slots+1)*57.f;
  weight+=min(d,420.f)*(p.vehicle>=0?.19f:.31f);
  if(focus==i)weight-=38.f;
  if(i==b.goal)weight-=d<20?31.f:20.f;
  if(i==b.goal&&own&&!defend&&committed>=slots)weight+=33.f;
  if(p.vehicle>=0&&world.inBuilding(f.p)>=0)weight+=28.f;
  weight+=noise(991*i+id+rules.seed)*19.f;
  if(weight<best){best=weight;choice=i;}
 }
 return choice;
}
int Sim::findRide(const Player& p,bool atBase)const{
 if(p.human||p.vehicle>=0)return -1;
 bool claimed[BASE_VEH]={};int used=0;
 for(auto& q:players)if(q.alive()&&q.team==p.team&&q.id!=p.id){
  if(q.vehicle>=0&&q.seat==0)used++;
  else if(!q.human&&brains[q.id].ride>=0&&brains[q.id].ride<BASE_VEH&&brains[q.id].rideUntil>time){
   claimed[brains[q.id].ride]=true;used++;
  }
 }
 // Keep seats for people, and leave infantry on the ground in smaller games.
 int size=teamSize(p.team);
 int maxDrivers=clamp((size+4)/5,1,5);
 if(size<=5)maxDrivers=1;
 if(used>=maxDrivers)return -1;
 V start=atBase?world.bases[p.team]:p.p;
 int pick=-1;float best=1e6f;
 for(int i=0;i<BASE_VEH;i++){
  auto& v=vehicles[i];
  if(claimed[i]||v.unavailable>0||!v.live()||v.team!=p.team||!v.empty()||v.mount<=6||v.hp<42||(!v.shells&&!v.belt))continue;
  float d=(v.p-start).flat();
  if(d>(atBase?52.f:42.f)||std::abs(v.p.y-start.y)>3.15f||std::abs(v.speed)>4.f)continue;
  bool reserved=false;
  for(auto& q:players)if(q.active&&q.human&&q.team==p.team&&q.vehicle<0){
   if((q.alive()&&(v.p-q.p).flat2()<sq(8.5f))||((i%6==0||v.rotor())&&v.vacant<9.f)){reserved=true;break;}
  }
  if(reserved)continue;
  // In a four-person squad a single pilot could monopolise the only driver
  // slot. Rotate the preferred type at each vacancy without ejecting anyone.
  float bias=v.rotor()?-26:v.kind==Drive::Crawler?-10:v.kind==Drive::Carrier?8:0;
  if(size<=5){
   int preferred=(int(time/68.f)+p.team+int(rules.seed%4))%4;
   bias=int(v.kind)==preferred?-34.f:0.f;
  }
  float cost=d+bias-min(30.f,v.vacant*.64f)+noise(139*p.id+i)*6;
  if(cost<best){pick=i;best=cost;}
 }
 return pick;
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
 if(driving&&vehicles[p.vehicle].rotor()){
  int goal=decideGoal(p.id);
  if(goal!=b.goal||time>=b.orderUntil)b.orderUntil=time+19;
  b.goal=goal;b.objective=points[goal].p;return;
 }
 if(!driving&&p.vehicle<0){
  if(p.grounded&&p.p.y>2.95f&&time>=b.nextVisit){
   int indoor=world.inBuilding(p.p-UP*.15f);
   if(indoor>=0&&levelTrip(p,b,indoor,world.buildings[indoor].center))return;
  }
  if(b.ride<0&&(b.target<0||p.kit.role==2))b.revive=closestDown(p,p.kit.role==2?12.f:5.f);
  if(b.revive>=0&&(players[b.revive].p-p.p).flat2()>5&&(players[b.revive].p-b.objective).flat2()>1)
   route(p,b,players[b.revive].p,false);
  if(b.ride>=0){
   auto& v=vehicles[b.ride];
   if(!v.live()||!v.empty()||v.team!=p.team||time>b.rideUntil||b.stuck>1.5f||
      (v.p-p.p).flat2()>sq(65.f)||v.mount<=6||(!v.shells&&!v.belt)){
    b.ride=-1;b.avoidRide=3.4f;b.path.clear();b.stuck=0;
   }
  }
  if(b.ride<0&&b.avoidRide<=0&&b.target<0&&b.revive<0&&b.escape<=0){
   b.ride=findRide(p,false);
   if(b.ride>=0)b.rideUntil=time+13;
  }
  if(b.ride>=0){
   auto& v=vehicles[b.ride];
   if(enter(p.id,v.id,0)){
    b.ride=-1;driving=true;b.path.clear();b.stuck=b.offCourse=b.patrol=b.evade=b.coverTime=0;
    b.flight={};b.airCheck=0;b.orbit=noise(923*p.id+rules.seed)>.5f?1.f:-1.f;
   }else{
    if((v.center()-b.objective).flat2()>3||b.path.empty()||b.cursor>=b.path.size())
     route(p,b,v.center(),false);
    return;
   }
  }
 }
 int goal=decideGoal(p.id);V flag=points[goal].p;
 if(b.revive>=0)return;
 if(b.orderUntil<=time||b.goal!=goal)b.orderUntil=time+rng.range(12,23);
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
 bool needRoute=b.goal!=goal||(b.patrol<=0&&(flag-p.p).flat2()<sq(25.f))||b.stuck>.64f||pathDone;
 if(!needRoute&&changed&&!driving&&b.cursor<b.path.size()){
  needRoute=!nav.line(nav.idx(p.p),nav.idx(b.path[b.cursor]),false);
  b.nav=nav.version;
 }
 if(needRoute){
  b.goal=goal;
  float rad=driving?rng.range(6.f,13.f):rng.range(2.5f,11.9f);
  V dst=flag+rng.dir()*rad;
  if(!driving&&world.inBuilding(flag)>=0)dst=flag+X*rng.range(-7,7)+Z*rng.range(-1.14f,1.14f);
  if(rules.mode==Mode::Breakthrough&&!driving){
   float lane=(float((p.id/2)%7)-3)*3.45f;
   dst=flag+right((flag-world.bases[p.team]).yaw())*lane+rng.dir()*2.2f;
  }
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
 c.yaw=angleApproach(p.yaw,v.yaw,.038f);
 if(!v.rotor()){
  float cruise=v.kind==Drive::Carrier?23.f:v.kind==Drive::Crawler?14.f:17.f;
  float turn=std::abs(delta);
  float speed=turn>1.12f?.8f:turn>.64f?3.1f:turn>.31f?7.f:cruise*.85f;
  if(b.cursor+1<b.path.size()){
   float bend=std::abs(angleDelta(to.yaw(),(b.path[b.cursor+1]-b.path[b.cursor]).yaw()));
   if(bend>.43f)speed=min(speed,std::sqrt(12.f+15.f*max(0.f,to.flat()-4.f)));
  }else speed=min(speed,max(2.4f,to.flat()*.73f));
  for(auto& next:vehicles)if(next.valid&&next.id!=v.id&&std::abs(next.p.y-v.p.y)<3.2f){
   V rel=next.p-v.p;float front=dot(forward(v.yaw),rel);
   if(front<0||front>17||std::abs(dot(right(v.yaw),rel))>3.9f)continue;
   speed=min(speed,max(0.f,front-6.f));delta+=.72f;
   if(front<7.7f&&v.id>next.id)b.evade=max(.26f,b.evade);
  }
  c.strafe=clamp(delta*1.95f,-1.f,1.f);
  // Probe a short braking arc with the same oriented hull as the chassis.
  // A tree or railing is never a reason to brake or divert from the route.
  if(v.speed>2.55f&&(tick+v.id)%4==0){
   float look=v.speed*v.speed/54.f+v.speed*.13f+.65f;
   float turnRate=c.strafe*(v.kind==Drive::Carrier?1.8f:1.3f);
   float arc=turnRate*min(.36f,look/v.speed);
   for(float f:{.48f,1.f}){
    V next=v.p+forward(v.yaw+.5f*arc*f)*(look*f);
    auto predict=v.hull(next,v.yaw+arc*f);
    if(world.blocked(predict,-1,nullptr,true)){b.slowUntil=time+.16f;break;}
   }
  }
  if(time<b.slowUntil)speed=min(speed,2.25f);
  c.drive=speed/cruise;
  if(v.speed>speed+1.1f)c.buttons|=Brake;
 }
 c.pitch=-.08f;
 if(b.target>=0&&players[b.target].alive()){
  auto& enemy=players[b.target];
  V aim=enemy.vehicle>=0?vehicles[enemy.vehicle].center():enemy.chest();
  bool light=!v.shells||(enemy.vehicle<0&&v.belt>0);
  if(v.weapon!=int(light))c.pressed|=light?Sidearm:Primary;
  V diff=aim-v.port(light);float flight=diff.len()/(light?274.f:v.kind==Drive::Crawler?103.f:91.f);
  diff+=enemy.vel*(flight*(v.rotor()?.72f:.58f))+UP*sq(flight)*(light?4.5f:v.kind==Drive::Crawler?2.5f:1.45f);
  c.yaw=angleApproach(p.yaw,diff.yaw(),.066f);c.pitch=diff.pitch();
  c.drive*=.64f;
  if(std::abs(angleDelta(v.turret,diff.yaw()))<.08f&&std::abs(v.tilt-diff.pitch())<.09f&&
     b.aimAge>.61f&&world.visible(v.port(light),aim)&&(!light||(tick+13*p.id)%93<36))c.buttons|=Fire;
 }
 if(v.rotor()){fly(p,b,c,v);return;}
 if(b.evade>0){c.drive=-.51f;c.strafe=b.bias>0?1.f:-1.f;c.buttons|=Brake;}
 if((!v.shells&&!v.belt)&&v.atBase(world.bases[p.team])){
  c.buttons=Brake|Service;c.drive=c.strafe=0;return;
 }
 if(v.mount<=0||v.hp<35||(!v.shells&&!v.belt)||b.offCourse>7){
  c.pressed|=UseKey;b.avoidRide=18;b.goal=-1;v.unavailable=24;
 }
}
Command Sim::ai(int id){
 auto& p=players[id];auto& b=brains[id];Command c;
 if(p.revivedCD>13.25f&&p.vehicle<0){
  c.yaw=p.yaw;c.pitch=p.pitch;c.buttons=Duck;return c;
 }
 b.avoidRide-=STEP;b.escape-=STEP;b.rethink-=STEP;b.patrol-=STEP;b.coverTime-=STEP;b.evade-=STEP;b.aimAge+=STEP;
 if(b.rethink<=0||(b.goal<0&&b.ride<0&&b.revive<0&&b.visit<0)){
  bool stalled=(b.last-p.p).flat2()<sq(.18f);
  b.stuck=stalled?b.stuck+.25f:0;
  b.offCourse=stalled?b.offCourse+.25f:0;
  b.last=p.p;decide(p,b);b.rethink=rng.range(.16f,.32f);
 }
 if(metrics.idle[id]>3.2f&&p.vehicle<0&&b.escape<=0){
  // Retry locally. A stuck unit must never teleport, heal, refill, or skip a death.
  b.visit=b.ride=b.revive=b.goal=-1;b.patrol=b.orderUntil=b.rethink=0;
  b.path.clear();b.avoidRide=4;b.bias=-b.bias;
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

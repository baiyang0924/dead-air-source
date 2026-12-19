#include "common.hpp"

// These checks use the cooked campus, its actual grid and the same collision
// and damage entry points as a match. No test invulnerability is granted.
static void street(Sim& s){
 auto& w=s.world;auto first=w.digest();int totals[8]{},n=0;
 for(int id=w.cellCount;id<w.fixedCount;id++){
  auto& p=w.parts[id];
  check(p.style<8&&p.building<0&&p.live(),"street object index");
  totals[p.style]++;
 }
 for(int id=w.cellCount;id<w.fixedCount;id++){
  auto& p=w.parts[id];
  if(!p.live())continue;
  Footprint body{p.c,{.06f,.1f,.06f},.46f};
  n+=w.mow(body,X,108);
  check(!p.live()&&w.mow(body,X,109)==0,"one transition per prop");
 }
 check(n==w.fixedCount-w.cellCount&&n==6984&&w.changes.size()==n,"all street fixtures cleared");
 for(int i=0;i<8;i++)check(totals[i]>0,"all prop groups present");
 w.reset();
 check(w.digest()==first,"undo all fixture changes");
 printf("%d street fixtures all groups, exact reset\n",n);

 // Simulate repeated real contacts from both directions. Pick locations on
 // land with no overlapping hard wall or another vehicle in the swept volume.
 for(auto& other:s.vehicles)if(other.id!=0)other.valid=false;
 auto& v=s.vehicles[0];auto& p=s.players[0];
 int driven=0;
 for(Drive kind:{Drive::Crawler,Drive::Infantry,Drive::Carrier}){
  for(float speed:{.74f,12.f,-.74f,-12.f}){
   w.reset();int mask=0;
   for(int id=w.cellCount;id<w.fixedCount&&mask!=255;id++){
    auto& q=w.parts[id];int bit=1<<q.style;
    if(!q.live()||mask&bit)continue;
    v={};v.id=0;v.kind=kind;v.hp=float(v.maxHp());v.valid=true;
    float dir=speed<0?-1.f:1.f;
    V pos=q.c-Z*((v.dims().z+q.h.z-.025f)*dir);pos.y=w.ground(pos);
    V next=pos+Z*(speed*STEP);
    if(pos.y<-.18f||std::abs(w.ground(next)-pos.y)>.06f)continue;
    auto body=v.hull(next,0);auto sweep=body;sweep.h.y+=.11f;sweep.c.y-=.11f;
    if(!sweep.overlap(q)||w.blocked(body.bounds(),-1,nullptr,true))continue;
    v.p=v.spawn=pos;v.speed=speed;v.occup[0]=0;p.vehicle=0;p.mods=0;p.shield=0;p.hp=100;
    s.input[0].drive=dir;int hits=s.metrics.carHits;
    s.updateVehicle(v);
    check(!q.live(),"fixture removed on overlap");
    check(v.hp==v.maxHp()&&v.mount==100&&v.wheels==100&&s.metrics.carHits==hits,"soft contact preserves durability");
    check((v.p.z-pos.z)*dir>std::abs(speed)*STEP*.92f,"no stopping or slowing on soft contacts");
    mask|=bit;driven++;
   }
   if(mask!=255)printf("missing contact mask 0x%x vehicle %d speed %.1f\n",255^mask,int(kind),speed);
   check(mask==255,"all eight contact groups");
  }
 }
 w.reset();
 auto& rigid=w.parts[w.lattice[21].ids[24]];
 w.mow({rigid.c,{1,1,1},.4f},X*14.f,1);
 check(rigid.live(),"rigid geometry cannot be mown");
 w.reset();
 printf("%d actual vehicle contacts, forward/reverse, slow/fast, intact running gear\n",driven);
}
static void deployment(Sim& s){
 Rules r;r.capacity=16;s.start(r,-1);
 for(auto& p:s.players)if(p.id!=0)p.active=false;
 auto& p=s.players[0];p.shield=0;p.mods=0;
 s.damage(0,140,-1,0,p.p);
 int due=p.reinforceTick;
 check(p.down()&&due>=900&&due<=1080,"death sequence");
 int spawned=s.metrics.spawned,initial=s.score[0];
 for(int i=0;i<due;i++){
  if(i<357)check(p.down(),"rescue phase");
  if(i>364)check(!p.down(),"rescue phase elapsed");
  s.input[0].pressed|=Skip;
  s.spawn(0);s.deploy(0,{});
  check(!p.alive()&&s.metrics.spawned==spawned,"no early deployment");
  s.update();
 }
 check(p.alive()&&p.hp==100&&s.metrics.spawned==spawned+1&&s.score[0]==initial-1,"one deployment and one ticket");
 printf("AI down, wait and deploy at %.3fs, no early skip\n",s.tick*STEP);
 auto& helper=s.players[2];helper.active=true;helper.hp=100;
 p.p=s.world.stand(position(0,78));helper.p=p.p+X;
 p.shield=0;p.burst=2;s.damage(0,140,-1,0,p.p);
 helper.p+=X*6;s.revive(0,2);check(!p.alive(),"no remote revive");
 helper.p=p.p+X;s.revive(0,2);
 check(p.alive()&&p.hp==65&&p.reinforceTick==0&&p.revivedCD>0,"revive is different from respawn");
 check(!p.burst,"no stale burst after revive");
 auto after=s.ai(p.id);
 check(!after.held(Fire)&&!after.pressed&&s.brains[p.id].target<0,"reacquire after revive");
 p.shield=0;s.damage(0,140,-1,0,p.p);s.revive(0,2);check(p.down(),"no chain revives");
 s.start(r,-1);
 auto& a=s.players[4];a.hp=27;a.ammo[0]=1;a.shield=0;a.toolCD=3;a.gadgetCD=3;a.injury=2;
 for(auto& unit:s.players)if(unit.id!=a.id)unit.active=false;
 a.p=s.world.stand(position(0,78));s.metrics.idle[4]=6;V before=a.p;spawned=s.metrics.spawned;s.update();
 printf("recovery distance %.2f hp %.1f ammo %d spawns %d\n",(a.p-before).len(),a.hp,a.ammo[0],s.metrics.spawned-spawned);
 check((a.p-before).len()<2&&a.hp<30&&a.ammo[0]==1&&spawned==s.metrics.spawned,"unstick without free respawn");
 printf("Rescue range, cooldown and local reroute OK\n");
}
static void vehiclePriority(Sim& s){
 int checks=0;
 for(int team=0;team<2;team++)for(int index:{0,3})for(int map=0;map<3;map++){
  Rules r;r.capacity=16;r.mode=Mode::Conquest;r.map=map;
  s.start(r,-1);
  auto& person=s.players[team];auto& bot=s.players[team+2];
  auto& other=s.players[team+4];auto& car=s.vehicles[team*6+index];
  for(auto& item:s.vehicles)if(item.id!=car.id)item.valid=false;
  person.human=true;person.p=car.p+X*35.f;
  car.vacant=8.9f;
  check(s.findRide(bot,true)<0,"human's opening choice");
  car.vacant=9.1f;
  check(s.findRide(bot,true)==car.id,"expired grace period");
  person.p=car.p+X*6.f;
  check(s.findRide(bot,true)<0,"keep clear when a teammate approaches");
  person.p=car.p+X*35.f;
  auto& claim=s.brains[other.id];
  claim.ride=car.id;claim.rideUntil=s.time+1.f;
  check(s.findRide(bot,true)<0,"avoid duplicate reservations");
  claim.rideUntil=s.time;
  check(s.findRide(bot,true)==car.id,"expired reservation released");
  person.p=car.p+X*2.f;
  check(s.enter(person.id,car.id,0),"player boards");
  check(s.findRide(bot,true)<0&&car.occup[0]==person.id,"do not interrupt human driver");
  checks++;
 }
 printf("%d player priority and crew reservation scenarios OK\n",checks);
}
static void returnToService(Sim& s){
 Rules r;r.capacity=16;r.mode=Mode::Conquest;s.start(r,-1);
 for(auto& a:s.players)a.active=a.id==14;
 for(auto& v:s.vehicles)if(v.id!=0)v.valid=false;
 auto& p=s.players[14];auto& v=s.vehicles[0];auto& w=s.world;
 p.p=w.stand(position(0,78));p.shield=0;
 v.p=w.stand(position(0,107));s.damageVehicle(0,2000,-1,v.p);
 check(!v.live()&&v.wreck>=25.99f&&s.findRide(p,true)<0,"destroyed vehicle unavailable");
 s.tick=60*125;s.time=s.tick*STEP;
 for(int i=0;i<1550;i++)s.updateVehicle(v);
 check(!v.live(),"no early vehicle replacement");
 for(int i=0;i<18;i++)s.updateVehicle(v);
 check(v.live()&&v.stocked()&&v.hp==v.maxHp()&&s.findRide(p,true)==0,"vehicle replaced and selectable after two minutes");
 // A late bot that did not have a designated driving slot must return to base,
 // claim the replacement and reach its actual boarding radius.
 p.hp=0;p.dead=0;p.ready=true;p.reinforceTick=0;s.spawn(p.id);
 check(s.brains[p.id].ride==v.id,"new deployment claims vehicle");
 for(int i=0;i<1400&&p.vehicle<0;i++){s.update();w.effects.clear();}
 check(p.vehicle==v.id&&v.occup[0]==p.id,"return to driving");
 s.exit(p.id,true);p.p=w.stand(position(0,78));p.human=true;
 v.p=w.stand(position(0,87));v.vel={};v.speed=0;v.vacant=60;v.shells=v.belt=0;
 s.tick=60*145;V last=v.p;s.updateVehicle(v);
 check((v.p-last).len()<.08f&&!v.stocked(),"no recall near human");
 p.active=false;s.tick+=60;s.updateVehicle(v);
 check(v.stocked()&&(v.p-last).len()>6.f,"recall abandoned depleted vehicle");
 printf("Vehicle loss, wait, late deployment, boarding and recall OK\n");
}
static void capture(Sim& s){
 Rules r;r.bots=false;s.start(r,0);s.deploy(0,{});
 auto& p=s.players[0];auto& flag=s.points[4];p.p=flag.p;
 int n=0;while(n<1800&&flag.owner!=0){n++;s.objectives();}
 check(n>600&&n<700&&p.stats.caps==1,"measured neutral capture");
 auto& enemy=s.players[1];enemy.p=flag.p;enemy.active=true;enemy.hp=100;
 for(int i=0;i<300;i++)s.objectives();
 check(flag.owner==0&&flag.progress>.99f,"balanced contest");
 p.p=flag.p+X*(OBJECTIVE_RADIUS+1.f);
 int flip=0;while(flip<2100&&flag.owner!=1){flip++;s.objectives();}
 check(flip>1200&&flip<1400&&enemy.stats.caps==1,"neutralization and full flip");
 printf("1-player capture %.2fs, flip %.2fs, equal numbers contested\n",n*STEP,flip*STEP);
}
static void holdPosition(Sim& s){
 Rules rules;rules.bots=false;s.start(rules,0);s.deploy(0,{});
 auto& p=s.players[0];auto& input=s.input[0];
 for(auto& v:s.vehicles)v.valid=false;
 input={};input.yaw=.238f;input.pitch=.151f;
 p.mods=Shield;
 p.p=s.world.stand(position(0,65));p.grounded=true;p.vel={};
 for(int i=0;i<150;i++)s.update();
 V origin=p.p;
 check(p.human&&p.alive()&&p.grounded,"idle setup");
 for(int i=0;i<720;++i){
  s.update();
  check((p.p-origin).len2()<1.e-8f&&p.vel.flat2()<1.e-9f,"uncommanded movement");
  check(std::abs(p.yaw-.238f)<1.e-5f&&std::abs(p.pitch-.151f)<1.e-5f,"uncommanded aim");
 }
 p.vel=forward(input.yaw)*7.9f;
 int n=0;
 while(n<18&&p.vel.flat2()>1.e-8f){s.update();n++;}
 printf("Idle 720 frames, settle %d steps, travel %.4f, residual %.6f\n",n,(p.p-origin).flat(),p.vel.flat());
 check(n<=5&&(p.p-origin).flat()<.249f&&p.vel.flat2()<1.e-8f,"release settles");
 check(!s.metrics.shots,"no input no shooting");
 printf("12s idle no drift, release settles in %d steps, travel %.3f PASS\n",n,(p.p-origin).flat());
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 loadWorld();
 auto sim=std::make_unique<Sim>();auto& s=*sim;
 Rules r;r.bots=false;s.start(r,0);s.deploy(0,{});
 street(s);deployment(s);vehiclePriority(s);returnToService(s);capture(s);holdPosition(s);
 puts("PASS");
}

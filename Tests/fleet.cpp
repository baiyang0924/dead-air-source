#include "common.hpp"
// Vertical take-off, an uninterrupted flying pass and a return to the same
// pad with all the other parked aircraft present. No damage shield.
static void wingRoutes(Sim& s,bool details){
 int passed=0,total=0;float longest=0;
 for(int mode=0;mode<3;mode++)for(int map=0;map<3;map++){
  Rules r;r.mode=Mode(mode);r.capacity=16;r.map=map;s.start(r,-1);
  for(auto& q:s.players)q.active=false;
  for(auto& v:s.vehicles)if(v.live()&&v.jet()){
   Vehicle stop=v;int id=v.team;auto& p=s.players[id];auto& mind=s.brains[id];
   for(int goal=0;goal<r.pointCount();goal++){
    v=stop;p.active=true;p.hp=100;p.vehicle=-1;p.p=v.p;p.human=false;mind={};mind.goal=goal;
    check(s.enter(id,v.id,0),"board jet");s.metrics.carHits=0;s.tick=0;s.time=0;
    check(!v.hasSeat(),"single seat");s.switchSeat(id);check(p.seat==0,"jet seat");
    bool emptied=false;float closest=1e6f,peak=0,flyby=-1,returned=-1,leg=0;
    for(int f=0;f<60*95;f++){
     s.time=(++s.tick)*STEP;
     s.world.effects.clear();
     Command c;s.aiDrive(p,mind,c);s.input[id]=c;s.stepPlayer(p,c);s.updateVehicle(v);
     float d=(s.points[goal].p-v.p).flat();
     peak=max(peak,v.vel.flat());closest=min(closest,d);
     if(details&&total==0&&!(f%60))printf("t=%.2f alt=%.1f speed=%.1f gap=%.1f pad=%.1f yaw=%.2f drive=%.2f svc=%.1f\n",s.time,v.p.y,v.speed,d,(v.p-v.spawn).flat(),v.yaw,c.drive,v.service);
     if(p.vehicle<0||v.hp<v.maxHp()||s.metrics.carHits){
      int contact=-1;
      bool solid=s.world.blocked(v.hull(v.p+forward(v.yaw)*1.25f,v.yaw),-1,&contact);
      printf("leg t%.1f at %s clearance %.1f next %.1f world %d part %d vel %.1f\n",s.time,coord(v.p).c_str(),
        s.nav.clearance(v.p,7),s.nav.clearance(v.p+forward(v.yaw)*10.f,7),int(solid),contact,v.speed);break;
     }
     if(flyby<0){
      if(v.p.y>44.f&&v.vel.flat()>26&&d<83.f){flyby=s.time;leg=v.travel;}
     }else if(v.travel-leg>106&&!emptied){v.shells=0;v.belt=0;emptied=true;}
     else if(emptied&&v.stocked()){returned=s.time;break;}
    }
    bool ok=returned>0&&peak>31&&v.p.y<stop.p.y+1.f&&(v.p-stop.p).flat()<4.f&&!s.metrics.carHits;
    if(!ok)printf("MISS jet mode%d map%d id%d flag%c flyby %.1f return %.1f min %.1f pad %.1f h %.1f peak %.1f hits %d\n",mode,map,v.id,'A'+goal,flyby,returned,closest,(v.p-stop.p).flat(),v.p.y,peak,s.metrics.carHits);
    ++total;passed+=ok;longest=max(longest,returned);
   }
   v=stop;p.active=false;p.vehicle=-1;
  }
 }
 printf("Jet routes %d/%d, longest complete trip including service %.1fs\n",passed,total,longest);
 check(total==228&&passed==total,"VTOL, flyby and return");
}
static void fallingWreck(Sim& s){
 int count=0;
 // A flight from the traffic regression: the leading jet lost its crew,
 // and dropped into another jet's lane while crossing at cruise speed.
 for(float gap:{50.f,64.f,76.f})for(float diff:{4.f,7.f,11.f,15.f})for(float offset:{-3.f,2.f}){
  Rules r;r.bots=false;r.capacity=16;s.start(r,-1);
  auto& v=s.vehicles[15];auto& obstacle=s.vehicles[18];
  v.p={85.6f,65.9f,154.9f};v.yaw=v.turret=PI*.5f;v.vel={59.f,0,0};v.speed=59.f;
  auto& p=s.players[0];p.active=true;p.hp=100;p.vehicle=-1;p.p=v.p;p.human=false;
  check(s.enter(0,15,0),"pilot for crossing");
  obstacle.p=v.p+V{gap,diff,offset};obstacle.hp=0;obstacle.wreck=20;obstacle.vel={};
  float start=v.p.x;
  for(int j=0;j<155;j++){
   s.time=(++s.tick)*STEP;Command c;c.drive=.82f;c.yaw=PI*.5f;
   if(v.p.y<65.f)c.buttons=Jump;else if(v.p.y>66.f)c.buttons=Duck;
   s.input[0]=c;s.stepPlayer(p,c);s.updateVehicle(v);s.updateVehicle(obstacle);
  }
  if(v.hp<v.maxHp())printf("collision at gap %.1f height %.1f offset %.1f\n",gap,diff,offset);
  check(!s.metrics.carHits&&v.hp==v.maxHp()&&v.p.x-start>gap+8,"avoids falling debris");count++;
 }
 printf("Airborne wreck crossings %d/%d PASS\n",count,count);
}
static void departure(Sim& s){
 int n=0;
 for(int map=0;map<3;map++)for(int id:{3,9,12,13,14,15,16,17,18,19}){
  Rules r;r.bots=false;r.capacity=16;r.map=map;int team=(id==9||id>=16)?1:0;
  s.start(r,team,false);auto& v=s.vehicles[id];
  s.deploy(team,{},VEHICLE_PICK+id);auto& p=s.players[team];
  check(p.vehicle==id&&v.occup[0]==team,"human at controls");
  auto& c=s.input[team];c.yaw=v.yaw;c.drive=1.f;c.buttons=v.jet()?0:Jump;
  for(int i=0;i<240;i++){s.update();s.world.effects.clear();}
  if(!v.live()||v.p.y<23.f||s.metrics.carHits)printf("pad map%d id%d lift %.1f hits%d\n",map,id,v.p.y,s.metrics.carHits);
  check(v.live()&&v.p.y>23.f&&!s.metrics.carHits,"player forward and lift from pad");
  n++;
 }
 printf("Human simultaneous takeoff commands from all %d pads PASS\n",n);
}
static void selection(Sim& s){
 int n=0;
 for(int team=0;team<2;team++)for(int index=0;index<BASE_VEH;index++){
  Rules r;r.bots=false;r.capacity=16;r.map=index%3;s.start(r,team,false);
  auto& v=s.vehicles[index];auto& p=s.players[team];
  int which=VEHICLE_PICK+index;
  check(v.live(),"all vehicles at map start");
  if(v.team!=team){
   check(s.availableSpawn(p,which)<0,"no deployment in other team park");
   s.deploy(team,{},which);check(!p.alive(),"do not replace selection");
   continue;
  }
  check(s.availableSpawn(p,which)==which,"initial seat");
  s.deploy(team,{},which);check(p.alive()&&p.vehicle==index&&v.occup[0]==team,"deploy straight to driver");
  check(s.availableSpawn(s.players[team+2],which)<0,"no duplicate seat");
  check(!s.enter(team+2,index,0),"cannot take occupied seat");
  check(p.vehicle==index&&v.occup[0]==team,"driver retained");
  n++;
 }
 printf("%d direct seat choices, opposite side and duplicate reservations PASS\n",n);
}
static void smallTeams(Sim& s){
 for(int map=0;map<3;map++)for(int team=0;team<2;team++){
  Rules r;r.bots=true;r.capacity=8;r.map=map;s.start(r,-1);
  auto& p=s.players[team];
  for(auto& q:s.players){q.hp=100;q.vehicle=-1;s.brains[q.id].ride=-1;}
  int seen=0;bool last=false;
  for(int i=0;i<8;i++){
   s.time=68.f*i+1.f;
   int id=s.findRide(p,true);
   check(id>=0&&s.vehicles[id].team==team,"available small-team seat");
   auto& v=s.vehicles[id];seen|=1<<int(v.kind);
   check(!i||v.air()!=last,"alternate aircraft and ground");last=v.air();
   auto& mate=s.players[team+2];mate.vehicle=id;mate.seat=0;
   check(s.findRide(p,true)<0,"keep ground infantry");mate.vehicle=-1;
  }
  check(seen==(1<<DRIVE_KINDS)-1,"all seven in rotation");
 }
 puts("8-seat driver rotations, both teams, all layouts and seven types PASS");
}
static void airGround(Sim& s){
 for(int map=0;map<3;map++)for(int team=0;team<2;team++){
  Rules r;r.bots=true;r.capacity=16;r.map=map;r.mode=Mode::Conquest;s.start(r,-1);
  auto& p=s.players[team];auto& q=s.players[team+2];
  for(auto& x:s.players){
   x.vehicle=-1;x.hp=100;
   s.brains[x.id].ride=s.brains[x.id].goal=-1;
  }
  auto& mate=s.brains[q.id];int air=12+team*4;
  mate.ride=air;mate.rideUntil=s.time+10.f;
  int id=s.findRide(p,true);
  check(id>=0&&!s.vehicles[id].air(),"a pilot en route leaves a ground crew");
  for(auto& v:s.vehicles)if(v.valid&&!v.air())v.unavailable=2.f;
  id=s.findRide(p,true);
  check(id>=0&&id!=air&&s.vehicles[id].air(),"take another aircraft when ground vehicles are out");
  // One team-mate covering a flag from above must not fill its last ground slot.
  for(auto& x:s.players)x.active=(&x==&p||&x==&q);
  for(auto& f:s.points){f.owner=team;f.units[0]=f.units[1]=0;}
  p.p=s.points[2].p;
  s.points[2].owner=s.points[3].owner=-1;s.points[3].p=p.p+V{135,0,0};
  mate.ride=-1;mate.goal=2;q.vehicle=air;q.seat=0;q.p=p.p+UP*40;
  check(s.decideGoal(p.id)==2,"send a ground unit under air cover");
  q.vehicle=-1;q.p=p.p;s.points[2].units[team]=1;
  check(s.decideGoal(p.id)==3,"split up when a ground unit is committed");
 }
 puts("Air cover and ground allocation, claimed seats and alternative rides PASS");
}
static void traffic(Sim& s,int seconds){
 int openAir=0,busy=0,hits=0,airHits=0,failed=0;float slowest=1e6f;
 for(int mode=0;mode<3;mode++)for(int map=0;map<3;map++){
  Rules r;r.mode=Mode(mode);r.map=map;r.capacity=64;r.seed=340512;
  s.start(r,-1);
  int taken[BASE_VEH]{},flown[BASE_VEH]{},crew[BASE_VEH]{},used=0,lift=0,terr=0;
  float drive=0,flight=0,waiting=0,slowed[BASE_VEH]{},worst=0;
  for(int i=0;i<seconds*60&&s.phase!=Phase::Results;i++){
   s.update();s.world.effects.clear();s.world.partDirty.clear();
   for(int j=0;j<BASE_VEH;j++){
    auto& v=s.vehicles[j];
    if(v.occup[0]<0){slowed[j]=0;continue;}
    taken[j]=1;crew[j]++;flown[j]|=v.p.y>15;
    if(v.air()){flight+=STEP;continue;}
    drive+=STEP;
    auto& b=s.brains[v.occup[0]];
    if(v.vel.flat()<=.5f&&b.goal>=0&&(s.points[b.goal].p-v.p).flat()>14.f){
     slowed[j]+=STEP;waiting+=STEP;worst=max(worst,slowed[j]);
     if(int(slowed[j]*60)%360==359){
      auto next=b.cursor<b.path.size()?b.path[b.cursor]:b.objective;
      printf("queue %d %d t%.1f wait%.1f id%d pos%s gap%.1f turn%.2f stuck%.2f service%.1f blocked%.1f steer%.2f motion%.2f\n",mode,map,s.time,slowed[j],j,coord(v.p).c_str(),(s.points[b.goal].p-v.p).flat(),angleDelta(v.yaw,(next-v.p).yaw()),b.stuck,v.service,b.blockedFor,s.input[v.occup[0]].strafe,s.input[v.occup[0]].drive);
     }
    }else slowed[j]=0;
   }
  }
  for(int k=0;k<BASE_VEH;k++){
   used+=taken[k];lift+=flown[k];
   if(s.vehicles[k].air())terr+=s.metrics.terrainHits[k];
  }
  printf("mode%d map%d crew %d air %d attempts %d jet+heli %.1fs ground %.1fs stationary-away %.1f%% longest %.1fs impacts %d aircraft %d support %d/%d bad=%d [",mode,map,used,lift,s.metrics.vehicleUse,flight,drive,waiting*100/max(drive,1.f),worst,s.metrics.carHits,terr,s.metrics.calls,s.metrics.landed,s.metrics.badPosition);
  for(int j:crew)printf("%d ",j/60);
  puts("]");
  openAir+=lift;busy+=used;hits+=s.metrics.carHits;airHits+=terr;failed+=s.metrics.badPosition;
  slowest=min(slowest,drive);
 }
 printf("Combined seats %d airborne %d impacts %d aircraft %d malformed %d min ground time %.0f\n",busy,openAir,hits,airHits,failed,slowest);
 check(!failed&&slowest>0,"live traffic");
}
// The human can be waiting for a vehicle or exploring on foot. Exercise
// seat reservations on the same side, not just completely automated teams.
static void mixed(Sim& s,bool details){
 int types=0,later=0,turnovers=0,air=0,ground=0;
 for(int map=0;map<(details?1:3);map++){
  Rules r;r.capacity=64;r.bots=true;r.party=true;r.seed=184;r.map=map;r.weather=Weather::Sunset;
  s.start(r,0,false);s.deploy(0,{});auto& p=s.players[0];p.mods=Shield;
  int pilot[BASE_VEH];std::fill_n(pilot,BASE_VEH,-1);
  for(int i=0;i<(details?62:135)*60;i++){
   s.update();s.world.effects.clear();s.world.partDirty.clear();s.world.roadDirty.clear();
   int now=0;
   for(auto& v:s.vehicles)if(v.valid&&v.id<BASE_VEH){
    if(v.occup[0]>=0){
     auto& q=s.players[v.occup[0]];
     check(q.alive()&&q.vehicle==v.id&&q.seat==0&&v.live(),"valid driver");
     if(v.team==p.team&&pilot[v.id]!=q.id){
      types|=1<<int(v.kind);turnovers++;later+=s.time>45;
     }
     if(!v.air())ground+=v.vel.flat()>1;
     else if(v.p.y>14){air++;now++;}
     if(details&&i%60==59)
      printf("sec %d id%d %s speed %.1f yaw %.2f shots %d hp %.1f\n",i/60+1,v.id,coord(v.p).c_str(),v.vel.flat(),v.yaw,v.shells,v.hp);
    }
    pilot[v.id]=v.occup[0];
   }
   if(details&&i%60==59)printf("sec %d air %d events %d/%d hits %d\n",i/60+1,now,s.metrics.shots,s.metrics.blast,s.metrics.carHits);
  }
  check(!s.metrics.badPosition&&p.alive(),"mixed lobby");
 }
 printf("63 bots alongside local player, friendly driver changes %d after 45s %d classes 0x%x air %.1fs ground %.1fs\n",turnovers,later,types,air*STEP,ground*STEP);
 if(!details)check(later>=3&&types==(1<<DRIVE_KINDS)-1&&air>0&&ground>0,"AI variety alongside player");
}
int main(int argc,char** argv){
 setvbuf(stdout,nullptr,_IONBF,0);loadWorld();auto sim=std::make_unique<Sim>();
 if(argc>1&&atoi(argv[1])==-1){mixed(*sim,true);return 0;}
 if(argc>1&&atoi(argv[1])>1){traffic(*sim,atoi(argv[1]));return 0;}
 selection(*sim);smallTeams(*sim);airGround(*sim);departure(*sim);fallingWreck(*sim);wingRoutes(*sim,argc>1);mixed(*sim,false);puts("PASS");
}

// Record a whole round from the same shipping simulation, including late crew changes.
#include "common.hpp"
int main(int argc,char** argv){
 loadWorld();
 auto sim=std::make_unique<Sim>();auto& s=*sim;
 Rules r;r.capacity=argc>3?atoi(argv[3]):64;r.map=argc>1?atoi(argv[1]):0;
 r.mode=Mode(argc>2?atoi(argv[2]):0);
 if(argc>4)r.seed=atoi(argv[4]);
 s.start(r,-1);
 printf("map %d, mode %d, players %d, seed %u\n",r.map,int(r.mode),r.capacity,r.seed);
 printf("bases %s %s\n",coord(s.world.bases[0]).c_str(),coord(s.world.bases[1]).c_str());
 for(int i=0;i<FLAGS;i++)printf(" %c:%s",'A'+i,coord(s.points[i].p).c_str());
 printf("\n");
 int boards[BASE_VEH]{},late[BASE_VEH]{},airShots=0,airImpacts=0;
 int returned=0,maxDelay=0,seenDeaths[PLAYERS]={},due[PLAYERS]={};
 int ids[BASE_VEH],lost[PLAYERS]={},minDelay=99999,num=0,death=0;
 std::fill(ids,ids+BASE_VEH,-1);
 float drive[BASE_VEH]{},empty[BASE_VEH]{},high[BASE_VEH]{};
 double t=seconds(),goalCount=0,heavy=0,arrive=0,occupied=0,ms=0;
 int samples=0;bool enter[FLAGS]{};
 int shotsByFrame[DRIVE_KINDS]{},hitsByFrame[DRIVE_KINDS]{};
 array<int,MAX_VEH> previous{};
 for(int i=0;i<r.duration()*60+1&&s.phase==Phase::Playing;i++){
  double frame=seconds();
  s.update();ms=max(ms,(seconds()-frame)*1000.);
  if(argc>5&&std::abs(s.time-float(atof(argv[5])))<2.f&&s.tick%6==0){
   for(const auto& v:s.vehicles)if(v.jet()&&v.live()&&!v.empty()){
    auto& c=s.input[v.occup[0]];
    printf("wing %.2f %d (%.1f %.1f %.1f) v(%.1f %.1f %.1f) input %.2f %.2f %d stock %d %d hp%.1f\n",
     s.time,v.id,v.p.x,v.p.y,v.p.z,v.vel.x,v.vel.y,v.vel.z,c.drive,c.strafe,int(c.held(Jump))-int(c.held(Duck)),v.shells,v.belt,v.hp);
   }
  }
  for(auto& e:s.world.effects){
   if(e.type==Shot&&e.a>=0&&e.a<PLAYERS){
    auto& p=s.players[e.a];if(p.vehicle>=0){shotsByFrame[int(s.vehicles[p.vehicle].kind)]++;if(s.vehicles[p.vehicle].air())airShots++;}
   }else if(e.type==Hit&&e.a>=0&&e.a<PLAYERS){
    auto& p=s.players[e.a];if(p.vehicle>=0)hitsByFrame[int(s.vehicles[p.vehicle].kind)]++;
   }
  }
  s.world.effects.clear();
  for(auto& p:s.players)if(p.active){
   // A rescue followed by another defeat within one update starts a new
   // countdown even if there was no alive snapshot in between.
   if(p.stats.deaths>seenDeaths[p.id]){
    if(lost[p.id])printf("repeat death id=%d tick=%d previous=%d previousDue=%d nowDue=%d\n",p.id,s.tick,lost[p.id],due[p.id],p.reinforceTick);
    seenDeaths[p.id]=p.stats.deaths;lost[p.id]=s.tick;due[p.id]=p.reinforceTick;death++;
   }
   if(p.alive()&&lost[p.id]>0){
    if(p.shield>2.4f){
     int delay=s.tick-lost[p.id];if(due[p.id]!=s.tick)printf("unplanned redeploy id=%d death=%d due=%d returned=%d\n",p.id,lost[p.id],due[p.id],s.tick);
     check(due[p.id]==s.tick,"scheduled bot reinforcement");
     minDelay=min(minDelay,delay);maxDelay=max(maxDelay,delay);returned++;
    }
    lost[p.id]=0;
   }
  }
  for(auto& v:s.vehicles)if(v.valid&&v.id<BASE_VEH){
   int id=v.id;
   if(s.metrics.terrainHits[id]>previous[id]){
    previous[id]=s.metrics.terrainHits[id];
    float gap=1000;int close=-1;for(auto& q:s.vehicles)if(q.valid&&q.id!=id&&(v.p-q.p).len()<gap){gap=(v.p-q.p).len();close=q.id;}
    printf("contact t%.2f id%d pilot%d height%.1f near%d gap%.1f goal%d hp%.1f\n",s.time,id,v.occup[0],v.p.y,close,gap,v.occup[0]<0?-1:s.brains[v.occup[0]].goal,v.hp);
   }
   if(ids[id]!=v.occup[0]){
    ids[id]=v.occup[0];
    if(ids[id]>=0){
     boards[id]++;if(s.time>=60)late[id]++;
    }
   }
   if(v.occup[0]>=0){
    drive[id]+=STEP;
    if(v.air()&&v.p.y>12)high[id]+=STEP;
   }else if(v.live())empty[id]+=STEP;
  }
  if(s.tick%60==0){
   int counts[2][FLAGS]{},alive[2]{};
   for(auto& p:s.players)if(p.alive()){
    int a=s.brains[p.id].goal;
    if(a>=0&&a<FLAGS)counts[p.team][a]++;
    alive[p.team]++;
   }
   int here=0;
   for(int j=0;j<FLAGS;j++)if(s.points[j].units[0]+s.points[j].units[1]){
    enter[j]=true;here++;
   }
   if(s.tick>=60*20){
    samples++;arrive+=here;
    for(int j=0;j<2;j++){
     int most=0;
     for(int k:counts[j]){if(k>0)goalCount+=.5;most=max(most,k);}
     if(alive[j])heavy+=.5*most/alive[j];
    }
    for(auto& v:s.vehicles)if(v.occup[0]>=0)occupied++;
   }
   if(s.tick%1800==0){
    printf("%3.0fs  %d:%d alive %d:%d  goals",s.time,s.score[0],s.score[1],alive[0],alive[1]);
    for(auto& a:counts){printf(" |");for(int m:a)printf(" %d",m);}
    printf("  active=%d  rides=",here);
    for(auto& v:s.vehicles)if(v.valid)printf("%c",v.occup[0]>=0?(v.air()?'H':'#'):v.live()?'.':'-');
    printf("  uses=%d spawns=%d stuckReset=%d\n",s.metrics.vehicleUse,s.metrics.spawned,s.metrics.rescues);fflush(stdout);
   }
  }
 }
 for(int k=0;k<DRIVE_KINDS;k++)printf("Type %d shots %d hit events %d\n",k,shotsByFrame[k],hitsByFrame[k]);
 const auto& impacts=s.metrics.terrainHits;
 int lateCount=0;
 for(int i=0;i<BASE_VEH;i++){
  printf("slot %2d %d entries %d late %d used %3.0f empty %3.0f airborne %3.0f crashes %d\n",i,int(s.vehicles[i].kind),boards[i],late[i],drive[i],empty[i],high[i],impacts[i]);
  lateCount+=late[i];if(s.vehicles[i].air())airImpacts+=impacts[i];
 }
 int visited=0;for(bool b:enter)if(b)visited++;
 double batch=seconds()-t;double n=max(samples,1);
 printf("FINAL t=%.1fs score=%d:%d goals=%.2f maxShare=%.1f%% reached=%d active=%.2f crews=%.2f lateBoards=%d airShots=%d deaths=%d minRedeploy=%.2fs rescues=%d revives=%d stage=%d caps=%d carDeaths=%d\n",s.time,s.score[0],s.score[1],goalCount/n,heavy*100/n,visited,arrive/n,occupied/n,lateCount,airShots,death,minDelay*STEP,s.metrics.rescues,s.metrics.revives,s.stage,s.metrics.flagChanges,s.metrics.carDeaths);
 printf("airCalls=%d released=%d impactsGround=%d crashes=%d ",s.metrics.calls,s.metrics.payloads,s.metrics.landed,s.metrics.carHits);
 printf("winner=%d returns=%d longest=%.3f impacts=%d crushed=%d  ",s.winner,returned,maxDelay*STEP,airImpacts,s.metrics.crushed);
 printf("wall=%.2fs steps=%d mean=%.3fms max=%.2fms paths=%d badpos=%d\n",batch,s.tick,1000*batch/s.tick,ms,s.metrics.repaths,s.metrics.badPosition);
 check(s.phase==Phase::Results&&s.metrics.badPosition==0,"round");
 check(!returned||(minDelay>=15*60&&maxDelay<=18*60),"bot deployment delay bounds");
 if(r.mode==Mode::Conquest&&r.capacity==64){
  check(lateCount>0&&visited==FLAGS,"late boarding and objective visits");
  check(goalCount/n>6&&heavy/n<.39,"distributed orders");
 }
}

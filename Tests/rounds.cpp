#include "common.hpp"
int main(int argc,char** argv){
 double t=seconds();loadWorld();
 auto sim=std::make_unique<Sim>();auto& s=*sim;World& w=s.world;
 printf("world %.2fs cells=%d signature=%x\n",seconds()-t,w.cellCount,w.signature);
 int count=argc>1?atoi(argv[1]):60;
 const bool sweep=argc>2&&std::string(argv[2])=="sweep";
 for(int mode=0;mode<3;mode++)for(int map=0;map<3;map++){
  Rules r;r.map=map;r.mode=Mode(mode);r.capacity=64;
  double start=seconds();s.start(r,-1);double after=seconds();
  printf("mode=%d map=%d start=%.3f ",mode,map,after-start);
  printf("bases %s %s pts ",coord(w.bases[0]).c_str(),coord(w.bases[1]).c_str());
  for(auto& f:s.points)printf("%s ",coord(f.p).c_str());
  printf("\n");
  int cars=0,out=0,blocked=0;
  for(auto& v:s.vehicles)if(v.valid){
   if(w.blocked(v.hull(v.p,v.yaw))||v.p.y<-.3)cars++;
   if((v.p-w.bases[v.team]).flat()>50)out++;
  }
  for(auto& p:s.players)if(!w.free(p.p)||p.p.y<-.32)blocked++;
  printf("initial blocked=%d cars=%d far=%d\n",blocked,cars,out);fflush(stdout);
  int kills=0;vector<double> times;
  check(!w.white.used()&&!w.razed&&!w.swept,"fresh scene");
  const int startTick=(57+map*11+mode*5)*60;
  int atLaunch=-1;
  for(int i=0;i<count*60&&s.phase==Phase::Playing;i++){
   // The normal terminal and its permissions have dedicated input tests.
   // Inject the scene cue at different points in each fully populated match.
   if(sweep&&i==startTick){
    atLaunch=s.metrics.shots;
    w.setFinale(s.tick,true);
   }
   t=seconds();s.update();w.effects.clear();w.partDirty.clear();w.roadDirty.clear();
   times.push_back(1000*(seconds()-t));
  }
  std::sort(times.begin(),times.end());
  for(auto& p:s.players)kills+=p.stats.kills;
  auto& m=s.metrics;
  printf("%.1fs shots=%d hits=%d kills=%d stage=%d caps=%d score=%d:%d vehicleUse=%d breach=%d collapse=%d invalid=%d mean=%.3fms p99=%.3f max=%.3f\n",s.time,m.shots,m.hits,kills,s.stage,m.flagChanges,s.score[0],s.score[1],m.vehicleUse,w.nBreak,w.nCollapse,m.badPosition,1000*(seconds()-after)/times.size(),times[times.size()*99/100],times.back());fflush(stdout);
  check(m.badPosition==0,"invalid coordinate");
  if(sweep){
   check(atLaunch>=0&&w.razed==47&&w.swept>100000,"completed sweep");
   check(m.shots>atLaunch+100&&s.tick>startTick+Whiteout::END,"play continues");
   if(count>=900)check(s.phase==Phase::Results,"round concluded");
   printf("sweep %d/%d groups=%d edits=%d subsequent shots=%d ended=%d\n",
       mode,map,w.razed,w.swept,m.shots-atLaunch,s.phase==Phase::Results);fflush(stdout);
  }
 }
}

// Run each ground hull against every conquest destination. No clear-map overrides.
#include "common.hpp"
int main(int argc,char** argv){
 setvbuf(stdout,nullptr,_IONBF,0);
 loadWorld();auto sim=std::make_unique<Sim>();auto& s=*sim;
 int count=0,reached=0,crashed=0,hard=0,abandoned=0;float maxTime=0;
 for(int map=0;map<3;map++){
  Rules r;r.mode=Mode::Conquest;r.map=map;r.capacity=16;s.start(r,-1);
  auto parked=s.vehicles;
  for(auto& q:s.players)q.active=false;
  for(int vi=0;vi<12;vi++)if(vi%6!=3)for(int goal=0;goal<FLAGS;goal++){
   if(argc>=4&&(map!=atoi(argv[1])||vi!=atoi(argv[2])||goal!=atoi(argv[3])))continue;
   s.world.reset();s.nav.rebuild(s.world);s.vehicles=parked;
   s.rng=Rng(1041+vi*173+goal*19);s.metrics={};s.tick=0;s.time=0;
   auto& v=s.vehicles[vi];check(v.live(),"ground fleet present");
   auto& p=s.players[v.team];auto& b=s.brains[p.id];b={};b.goal=goal;b.orderUntil=999;b.bias=.7f;
   p.active=p.ready=true;p.human=false;p.hp=100;p.p=v.p;p.vehicle=-1;
   check(s.enter(p.id,vi,0),"enter vehicle");b.last=p.p;
   V dest=s.points[goal].p;s.route(p,b,dest,true);
   float last=1e8f,idle=0;
   for(int t=0;t<60*115;t++){
    s.tick++;s.time=s.tick*STEP;s.world.effects.clear();
    if((t%8)==0&&s.nav.consumed!=s.world.changes.size())s.nav.update(s.world);
    float dist=(v.p-dest).flat();last=min(last,dist);
    if(dist<=OBJECTIVE_RADIUS||p.vehicle<0||!v.live())break;
    auto c=s.ai(p.id);
    if(argc>=4&&t%30==0){
     auto next=b.cursor<b.path.size()?b.path[b.cursor]:b.objective;
     printf("%.1f %s %.1f yaw %.2f transit %s distance %.1f drive %.2f steer %.2f hit %d idle %.1f\n",s.time,coord(v.p).c_str(),v.speed,v.yaw,coord(next).c_str(),dist,c.drive,c.strafe,s.metrics.carHits,idle);
    }
    s.stepPlayer(p,c);s.updateVehicle(v);
    idle=std::abs(v.vel.flat())<.6f?idle+STEP:0;
    check(v.p.finite()&&s.metrics.badPosition==0,"vehicle coordinates");
   }
   bool ok=last<=OBJECTIVE_RADIUS;
   if(!ok||s.metrics.carHits>0)printf("%s %d %d %d gap=%.1f time=%.1f hits=%d at=%s goal=%s travel=%.1f driving=%d\n",ok?"HIT":"MISS",map,vi,goal,last,s.time,s.metrics.carHits,coord(v.p).c_str(),coord(dest).c_str(),v.travel,p.vehicle>=0);
   count++;reached+=ok;crashed+=s.metrics.carHits;hard+=s.metrics.carHits>0;abandoned+=p.vehicle<0;
   if(ok)maxTime=max(maxTime,s.time);p.active=false;
  }
  printf("map %d cumulative %d/%d hits=%d\n",map,reached,count,crashed);
 }
 printf("Ground driving %d/%d reach, %d hits across %d routes, abandoned %d, longest %.1fs\n",reached,count,crashed,hard,abandoned,maxTime);
 return reached==count&&crashed==0&&abandoned==0?0:1;
}

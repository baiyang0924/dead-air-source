#include "common.hpp"
// Rehearse each route with a real aircraft controller. Give it a destination
// and deplete both ammunition stores after reaching the orbit. Do not alter
// the pad, other parked vehicles, collision state or steering limits.
int main(){
 loadWorld();auto sim=std::make_unique<Sim>();auto& s=*sim;
 int passes=0,all=0;float maxLaunch=0,maxTrip=0,maxReturn=0;
 for(int mode=0;mode<3;mode++)for(int map=0;map<3;map++){
  Rules r;r.mode=Mode(mode);r.capacity=16;r.map=map;s.start(r,-1);
  for(auto& a:s.players)a.active=false;
  for(auto& v:s.vehicles)if(v.live()&&v.rotor()){
   Vehicle parked=v;int who=v.team+4;auto& p=s.players[who];auto& b=s.brains[who];
   for(int flag=0;flag<r.pointCount();flag++)for(int turn:{1,-1}){
    v=parked;p.active=p.ready=true;p.vehicle=-1;p.hp=100;p.p=v.p;p.human=false;
    b={};b.goal=flag;b.orbit=float(turn);
    b.objective=s.points[flag].p;
    s.tick=0;s.time=0;s.metrics.carHits=0;s.world.effects.clear();
    check(s.enter(who,v.id,0),"enter rotorcraft");
    float height=0,launch=-1,arrival=-1,service=-1,returnAt=0,distance=9999;
    int inside=0;V target=s.points[flag].p;
    for(int i=0;i<60*140;i++){
     s.tick++;s.time=s.tick*STEP;
     Command c{};s.aiDrive(p,b,c);s.input[who]=c;s.stepPlayer(p,c);s.updateVehicle(v);
     if(p.vehicle<0||!v.live()||s.metrics.carHits)break;
     height=max(height,v.p.y);
     if(launch<0&&v.p.y>22)launch=s.time;
     distance=min(distance,(v.p-target).flat());
     if(arrival<0){
      if(v.p.y>22&&(v.p-target).flat()<64.f&&v.vel.flat()>4)inside++;
      if(inside>=3*60){arrival=s.time;returnAt=s.time+3.7f;}
     }else if(returnAt>0&&s.time>=returnAt){
      v.shells=0;v.belt=0;returnAt=0;
     }else if(!returnAt&&v.stocked()){
      service=s.time;break;
     }
    }
    bool ok=launch>0&&arrival>0&&service>0&&v.p.y<v.spawn.y+1.2f&&
     (v.p-v.spawn).flat()<4.f&&v.hp==v.maxHp()&&!s.metrics.carHits;
    all++;if(ok)passes++;
    if(!ok)printf("FAIL route mode%d map%d team%d turn%d flag%c launch %.1f orbit %.1f service %.1f maxHeight %.1f minRange %.1f end %s home %s speed %.2f hits %d\n",
      mode,map,v.team,turn,'A'+flag,launch,arrival,service,height,distance,coord(v.p).c_str(),coord(v.spawn).c_str(),v.vel.flat(),s.metrics.carHits);
    maxLaunch=max(maxLaunch,launch);maxTrip=max(maxTrip,arrival);maxReturn=max(maxReturn,service-arrival);
   }
   v=parked;p.active=false;p.vehicle=-1;
  }
 }
 printf("Pilot routes %d/%d, longest takeoff %.1fs arrival %.1fs return + service %.1fs\n",passes,all,maxLaunch,maxTrip,maxReturn);
 check(passes==all&&all==228*3,"navigation and full service cycle");
}

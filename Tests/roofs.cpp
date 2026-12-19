#include "common.hpp"
static void step(Sim& s,int ticks,U32 tap=0){
 for(int i=0;i<ticks;i++){
  s.input[0].pressed=i?0:tap;
  s.world.effects.clear();s.update();
 }
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 loadWorld();auto sim=std::make_unique<Sim>();Sim& s=*sim;
 Rules r;r.capacity=8;r.bots=false;r.mode=Mode::Conquest;
 for(int n=0;n<6;n++){
  const int group=n<4?10:11;
  s.start(r,0);s.deploy(0,{});
  auto& p=s.players[0];p.mods=Shield;
  const auto& b=s.world.buildings[group];
  const auto model=b.center;
  // Frame the game mesh under test from the QA rig.
  p.p=s.world.stand(model-Z*89.f-X*(n%2?3.f:6.f));
  auto line=model+UP*(group==10?46.f:13.f)-p.eyes();
  p.yaw=s.input[0].yaw=line.yaw();p.pitch=s.input[0].pitch=line.pitch();
  auto hit=s.world.cast(p.eyes(),p.dir(),262.f);
  printf("Fixture %d group %d reticle %d\n",n,group,hit.id<0?-1:s.world.parts[hit.id].building);
  check(hit.id>=0&&s.world.parts[hit.id].building==group,"scene rig aimed at test mesh");
  step(s,45,CallAir);p.supportAxis=n*.67f;
  Sortie plan=s.preview(p);
  check(plan.pattern>0&&plan.center.y>2.75f,"placed on building");
  step(s,1,Trigger);
  s.input[0].pitch=-.49f;step(s,23);
  auto& f=s.flights[0];
  check(f.active()&&f.pattern==plan.pattern&&std::abs(angleDelta(f.yaw,plan.yaw))<.0001f&&(f.center-plan.center).len()<.025f,"locked compact pass");
  int count=0;float first=9999,last=-9999,high=0;int airborne=0;float left=0,rightmost=0;
  for(int t=0;t<800;t++){
   step(s,1);
   int visible=0;
   for(int j=0;j<Sortie::COUNT;j++){
    if(f.falling(j))visible++;
    if(s.tick-f.start==f.dropAt(j))
     check((f.bomb(j,float(f.dropAt(j)))-f.ship(float(f.dropAt(j)))-f.rack(j)).len2()<.00001,"rack");
   }
   airborne=max(airborne,visible);
   for(auto& e:s.world.effects)if(e.type==Blast&&e.b==SUPPORT_WEAPON){
    ++count;high=max(high,e.p.y);
    float along=dot(e.p-f.center,forward(f.yaw));first=min(first,along);last=max(last,along);
    float across=dot(e.p-f.center,right(f.yaw));left=min(left,across);rightmost=max(rightmost,across);
    check(std::abs(across)<f.halfWidth(),"lateral bounds");
   }
  }
  printf("Pattern %d, label hits %d, scenery %d of %d, visible %d, span %.1f/%.1f, FX peak %.1f, changes %d\n",
   int(plan.pattern),s.metrics.impactGroup[group],s.metrics.buildingImpacts,count,airborne,last-first,plan.laneLength(),high,int(s.world.changes.size()));
  check(s.world.changes.size()>100&&last-first<=plan.laneLength()+.45f,"changed the painted strip");
  check(count==Sortie::COUNT&&count==s.metrics.landed&&airborne>32&&s.metrics.payloads==56,"single explosion per bomb");
  check(s.metrics.impactGroup[group]>0&&high>10.f,"actual contact with an intact structure");
  check(rightmost-left>18.f&&last-first>21.f,"outer rows visible in both axes");
  check(s.world.razed==2&&s.world.ruins[10].gone()&&s.world.ruins[11].gone(),"complete fall of clock and attached hall only");
  check(s.world.ruins[group].start<s.world.ruins[21-group].start,"delayed adjoining section");
  for(int piece:{10,11})for(int id:s.world.ruins[piece].order)check(!s.world.parts[id].live(),"no floating parts");
  check(!s.metrics.badPosition,"game positions");
 }
 r.capacity=32;r.bots=true;s.start(r,0);s.deploy(0,{});
 auto& user=s.players[0];user.p=s.world.stand(position(0,65));user.pitch=-.37f;
 auto strip=s.preview(user);
 check(!strip.pattern&&strip.laneLength()==112.f,"explicit ground designations preserved");
 int bot=2;auto& p=s.players[bot];s.deploy(bot,{});p.shield=0;
 s.points[0].p=s.world.buildings[10].center;s.points[0].owner=-1;
 s.brains[bot].goal=0;s.aiRequest[0]=s.tick;
 s.airStep();check(s.flights[0].active()&&s.flights[0].pattern,"AI chose scenery near objective");
 puts("Building preview, confirmation, release, first collision and fragment changes PASS");
}

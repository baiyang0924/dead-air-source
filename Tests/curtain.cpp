#include "common.hpp"
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 loadWorld();auto sim=std::make_unique<Sim>();auto& s=*sim;auto& w=s.world;
 Rules r;r.bots=false;r.capacity=8;r.seconds=3600;
 s.start(r,0);s.deploy(0,{});auto& p=s.players[0];p.mods=Shield;
 check(w.ruins.size()==w.buildings.size()&&w.white.stage.y>3,"authored scenery cue");
 U64 intact=w.digest();
 int expected=0,units=0;
 for(int i=1;i<int(w.ruins.size());i++)if(w.scenic(i)){
  expected++;const auto& set=w.ruins[i];check(set.order.size()&&set.order.size()==set.edge.back(),"complete spans");
  units+=int(set.order.size());
  for(int j:set.order)check(w.parts[j].building==i,"correct group");
 }
 auto run=[&](int ticks,U32 tap=0,U32 held=0){
  for(int i=0;i<ticks;i++){
   s.input[0].pressed=i?0:tap;s.input[0].buttons=held;
   s.update();w.partDirty.clear();w.effects.clear();
  }
 };
 run(4);run(60,CallFinale,Fire);run(99,0,Fire);
 check(!w.white.used()&&p.finale()&&p.releaseFirst,"held fire on draw blocked");
 run(2);run(61,Trigger,Fire);check(p.commitTime>0,"countdown");run(3);
 check(!p.commitTime&&!w.white.used(),"release cancels");
 run(48,Trigger,Fire);run(3,Primary,Fire);run(25);
 check(!w.white.used()&&!p.carrying()&&!s.metrics.shots,"changing weapon cancels");
 run(47,CallFinale);run(96,Trigger,Fire);check(w.white.used(),"deliberate hold");
 int start=w.white.start;run(43,0,Fire);
 check(!s.metrics.shots&&!p.carrying(),"no accidental trigger after finale");
 check(w.white.prop(Whiteout::IMPACT).y==w.white.stage.y,"meets game model");
 int peak=0;double worst=0;int stages=0,previous=w.razed;
 while(s.tick<start+Whiteout::END){
  auto begin=std::chrono::steady_clock::now();s.update();
  double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
  worst=max(worst,elapsed);peak=max(peak,int(w.partDirty.size()));w.partDirty.clear();w.effects.clear();
  if(s.tick<start+Whiteout::IMPACT)check(!w.razed&&!w.nBreak,"no early edit");
  check(w.razed>=previous,"no completed group reappears before reset");
  if(w.razed>previous){previous=w.razed;stages++;}
 }
 check(stages>=15&&w.razed==expected&&w.swept==units,"staggered all sets cleared");
 check(w.changes.size()==size_t(1+expected*Ruin::BANDS),"compact progress ranges");
 for(int id=0;id<w.fixedCount;id++)check(w.parts[id].live()!=w.scenic(w.parts[id].building),"preserve non-building scenery");
 check(s.metrics.badPosition==0&&s.nav.work.empty(),"movement stable and paths updated");
 for(int i=0;i<Nav::N;i+=7){
  auto solid=s.nav.solid[i],room=s.nav.room[i],cost=s.nav.cost[i];s.nav.fill(w,i);
  check(solid==s.nav.solid[i]&&room==s.nav.room[i]&&cost==s.nav.cost[i],"incremental clearance equals full map");
 }
 run(50,CallFinale);check(!p.finale()&&w.white.start==start,"one use per round");
 printf("%d groups, %d cells, %zu replicated records, %d separate finishing ticks, peak changes %d, max frame %.2fms\n",
     w.razed,w.swept,w.changes.size(),stages,peak,worst);
 World copy;
 for(auto c:w.changes){copy.apply(c);copy.apply(c);}
 check(copy.digest()==w.digest()&&copy.white.start==start&&copy.razed==expected,"replay equivalent and idempotent");
 copy.apply({World::SWEEP,{~U64(0)}});copy.apply({World::CURTAIN,{~U64(0)}});
 check(copy.digest()==w.digest(),"out-of-range rejected");
 s.start(r,0);s.deploy(0,{});
 check(!w.white.used()&&!w.razed&&w.digest()==intact&&w.changes.empty(),"fresh round reset");
 s.setHuman(1,true);s.deploy(1,{});
 s.input[1].pressed=CallFinale;run(10);
 check(!s.players[1].finale(),"guest cannot change host scenery");
 // An ordinary local collapse during the opening shot must not hide a second launch.
 w.stageRuin(10,12,132);w.setFinale(13,true);run(1020);
 check(w.razed==expected,"pre-damaged round");
 copy.reset();for(auto& c:w.changes)copy.apply(c);
 check(copy.digest()==w.digest(),"combined damage replicated");
 puts("Finale confirmation, full campus, fixtures, network replay and reset PASS");
}

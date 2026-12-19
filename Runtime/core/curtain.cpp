#include "world.hpp"

namespace tf {
// Group numbers refer only to the authored district masks in FieldData.
// Keep the water crossings, roads, out-of-bounds backdrop and welcome set.
void World::indexRuins(){
 ruins.resize(buildings.size());
 array<int,256> counts{};
 for(int j=0;j<cellCount;j++){
  const auto& p=parts[j];
  if(!scenic(p.building))continue;
  auto& r=ruins[p.building];
  r.height=max(r.height,p.hi().y);counts[p.building]++;
 }
 // The opening of the set piece always uses the same piece of scenery.
 // The camera, a reticle and any aiming data cannot move this prop.
 if(scenic(11)){
  const V anchor=buildings[11].center;
  float cost=1e10f;
  for(int id:lattice[11].ids){
   const Part& p=parts[id];
   if(p.hi().y<ruins[11].height*.59f)continue;
   float q=(anchor-p.c).flat2()+sq((ruins[11].height-p.hi().y)*.68f);
   if(q<cost){cost=q;white.stage=p.c;white.stage.y=p.hi().y;}
  }
 }
 float last=1;
 for(size_t i=1;i<ruins.size();i++){
  if(!counts[i])continue;
  auto& r=ruins[i];r.order.resize(counts[i]);
  auto& b=buildings[i];r.reach=std::sqrt(float(b.w*b.w+b.d*b.d))*.5f;
  last=max(last,(white.stage-b.center).flat());
 }
 // Counting sort once. The house falls as interleaved, irregular vertical
 // sections. Every ID is assigned to exactly one band, including room doors.
 vector<U8> bins(cellCount);
 for(int i=0;i<cellCount;i++){
  auto& p=parts[i];int group=p.building;
  if(!scenic(group))continue;
  auto& r=ruins[group];const auto& b=buildings[group];
  float u=(p.c.x-b.center.x)/max(1.f,float(b.w)),v=(p.c.z-b.center.z)/max(1.f,float(b.d));
  float y=1.f-sat(p.c.y/max(.35f,r.height));
  U32 tile=U32(int((p.c.x+HW)*.175f))+211u*U32(int((p.c.z+HD)*.225f));
  float lean=(group&1?u:v)*.23f+(group&2?1.f:-1.f)*(group&1?v:u)*.11f;
  float slice=(noise(tile+319)-.5f)*.155f+(noise(i*13u+794)-.5f)*.045f;
  float t=y+(lean+slice)*(.54f+2.3f*y*(1.f-y));
  int band=clamp(int((.061f+.88f*t)*Ruin::BANDS),0,Ruin::BANDS-1);
  bins[i]=U8(band);r.edge[band+1]++;
 }
 for(int i=1;i<int(ruins.size());i++){
  auto& r=ruins[i];
  if(!counts[i])continue;
  std::partial_sum(r.edge.begin(),r.edge.end(),r.edge.begin());
  const auto& b=buildings[i];
  r.delay=i==11?0:std::max(8,int(340*(white.stage-b.center).flat()/last)+int(noise(i*97)*16.f));
 }
 vector<array<int,Ruin::BANDS+1>> cursor;
 for(auto& r:ruins)cursor.push_back(r.edge);
 for(int i=0;i<cellCount;i++){
  int id=parts[i].building;if(scenic(id))ruins[id].order[cursor[id][bins[i]]++]=i;
 }
}
bool World::stageRuin(int group,int start,int duration){
 if(!scenic(group)||start<0||duration<60||duration>255)return false;
 auto& r=ruins[group];
 if(r.order.empty()||r.gone()||(r.start>=0&&(r.step>0||r.start<=start)))return false;
 r.start=start;r.duration=duration;
 return true;
}
void World::setFinale(int tick,bool auth){
 if(white.used()||tick<0||tick>60*3600)return;
 white.start=tick;
 if(!auth)return;
 changes.push_back({CURTAIN,{U64(tick),0,0}});
}
void World::advanceRuin(int group,int step,bool auth){
 if(!scenic(group))return;
 auto& r=ruins[group];
 if(r.start<0||step<=r.step||step>Ruin::BANDS)return;
 const int end=r.edge[step];
 for(int i=r.edge[r.step];i<end;i++){
  int id=r.order[i];auto& p=parts[id];if(!p.live())continue;
  // This individual edit is deterministic on every peer. Do not send a
  // second, per-cell stream that can arrive after the new round.
  state(id,{p.full(),0,0},false);
  ++swept;++nCollapse;
  if(auth&&(!white.used()||white.start+Whiteout::IMPACT>r.start)&&i%79==1&&p.mat!=Mat::Glass)
    release(id,scramble(U32(id+group*593)));
 }
 r.step=step;if(r.gone())razed++;
 if(auth){
  U64 packet=U64(group)|(U64(step)<<8)|(U64(r.duration)<<16)|(U64(r.start)<<24);
  changes.push_back({SWEEP,{packet,0,0}});
 }
}
void World::stageStep(int tick){
 const bool cue=white.used()&&tick>=white.start+Whiteout::IMPACT;
 for(int i=1;i<int(ruins.size());i++){
  auto& r=ruins[i];if(r.gone()||r.order.empty())continue;
  if(cue&&tick==white.start+Whiteout::IMPACT+r.delay)
   stageRuin(i,tick,clamp(99+int(r.height*1.46f),105,189));
  if(r.start<0||r.start>tick)continue;
  int step=clamp(1+(tick-r.start)*Ruin::BANDS/r.duration,1,Ruin::BANDS);
  if(r.step<step)advanceRuin(i,step,true);
 }
}
} // tf

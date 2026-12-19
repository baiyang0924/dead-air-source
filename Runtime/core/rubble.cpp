#include "world.hpp"
namespace tf {
namespace {
U64 location(V pos,int source){
 auto encode=[](float f){return U64(clamp(int(std::round(f*32))+16384,0,32767));};
 return encode(pos.x)|(encode(pos.z)<<15)|(U64(clamp(int(std::round(pos.y*64))+512,0,8191))<<30)|(U64(source)<<43);
}
V fromLocation(U64 bits){
 return {(int(bits&32767)-16384)/32.f,(int((bits>>30)&8191)-512)/64.f,(int((bits>>15)&32767)-16384)/32.f};
}
V extents(const Part& src,int id){
 float width=.512f+.364f*noise(id*37+18),length=.343f+.206f*noise(id*7+108);
 float height=.113f+.036f*noise(id*27);
 if(src.kind==Kind::Tree){width=1.548f;length=.188f;height=.147f;}
 else if(src.support()){width=.729f;length=.239f;height=.142f;}
 else if(src.kind==Kind::Beam){width=.95f;length=.231f;height=.109f;}
 // Centimetre rounding makes step heights identical across compilers.
 auto q=[](float x){return std::round(x*100)*.01f;};
 if(scramble(U32(id))&1u)std::swap(width,length);
 return {q(width),q(height),q(length)};
}
}
void World::reserveRubble(){
 fixedCount=int(parts.size());resting.resize(MAX_RUBBLE);
 Part part;part.kind=Kind::Rubble;part.mat=Mat::Concrete;part.state={1,0,0};
 parts.resize(fixedCount+MAX_RUBBLE,part);
 detached.reserve(MAX_TUMBLE);
}
void World::removeRubble(int id){
 auto& p=parts[id];
 int a=cellX(p.lo().x-.02f),b=cellX(p.hi().x+.02f);
 int c=cellZ(p.lo().z-.02f),d=cellZ(p.hi().z+.02f);
 for(int z=c;z<=d;z++)for(int x=a;x<=b;x++){
  for(auto* list:{&grid,&walkGrid}){
   auto& bucket=(*list)[z*GX+x];
   auto it=std::find(bucket.begin(),bucket.end(),id);
   if(it!=bucket.end()){*it=bucket.back();bucket.pop_back();}
  }
 }
 p.state={1,0,0};resting[id-fixedCount]=0;
}
void World::settle(U64 bits,bool put){
 int source=int(bits>>43);
 if(source<0||source>=fixedCount)return;
 V pos=fromLocation(bits);
 if(std::abs(pos.x)>HW||std::abs(pos.z)>HD||pos.y>85.f||pos.y<-3.f)return;
 int slot=nResting%MAX_RUBBLE,id=fixedCount+slot;
 auto& p=parts[id];
 if(resting[slot]){
  if(put&&p.live())changes.push_back({-3,{resting[slot],0,0}});
  removeRubble(id);
 }
 nResting++;
 resting[slot]=bits;
 auto& origin=parts[source];p.c=pos;p.h=extents(origin,source);p.frag=-1;
 p.mat=origin.mat==Mat::Plant?Mat::Wood:origin.mat;
 p.style=U8(scramble(source)%251);p.state={0,132,0};
 int a=cellX(p.lo().x-.02f),b=cellX(p.hi().x+.02f);
 int c=cellZ(p.lo().z-.02f),d=cellZ(p.hi().z+.02f);
 for(int z=c;z<=d;z++)for(int x=a;x<=b;x++){
  grid[z*GX+x].push_back(id);if(p.lo().y<=WALK_CEILING)walkGrid[z*GX+x].push_back(id);
 }
 revision++;
 if(put)changes.push_back({-2,{bits,0,0}});
 else std::erase_if(detached,[&](const Tumble& chunk){return chunk.source==source;});
}
void World::release(int source,U32 seed){
 if(source<0||source>=fixedCount||detached.size()>=MAX_TUMBLE)return;
 auto& p=parts[source];
 if(p.kind!=Kind::Wall&&!p.floor()&&!p.support()&&p.kind!=Kind::Gate&&p.kind!=Kind::Clock&&p.kind!=Kind::Beam&&p.kind!=Kind::Tree&&p.kind!=Kind::Car&&p.kind!=Kind::Canopy)return;
 bool tree=p.kind==Kind::Tree;
 Rng rnd(seed+917u);
 V drift=rnd.dir();float spin=rnd.range(-2.5f,2.5f);
 float weight=clamp(p.h.x*p.h.y*p.h.z*8,.42f,17.f);
 V half=extents(p,source);
 V start=p.c+drift*min(p.h.x,p.h.z)*.31f;
 start.y=max(start.y,ground(start)+half.y+.034f);
 if(tree)drift=half.x>half.z?(spin>0?X:-X):(spin>0?Z:-Z);
 V velocity=drift*(tree?2.3f:rnd.range(.29f,1.33f));velocity.y=rnd.range(-1.2f,-.23f);
 detached.push_back({source,start,velocity,half,0,weight,spin,seed});
}
void World::integrateFalls(float dt,bool authority){
 if(authority&&nResting){
  for(int n=0;n<12;n++){
   int id=fixedCount+int(supportCheck++%MAX_RUBBLE);auto& p=parts[id];if(!p.live())continue;
   float surface=floorAt(p.c,.193f,p.lo().y+.056f);
   if(surface<p.lo().y-.184f){
    int source=int(resting[id-fixedCount]>>43);
    state(id,{1,0,0},true);
    if(detached.size()<MAX_TUMBLE)detached.push_back({source,p.c,{},p.h,0,.45f,.48f,scramble(id)});
   }
  }
 }
 for(size_t i=0;i<detached.size();){
  auto& chunk=detached[i];
  V last=chunk.p;chunk.life+=dt;
  chunk.v.y=max(-38.f,chunk.v.y-19.62f*dt);
  V next=bound(last+chunk.v*dt,1.8f);
  int target=-1;
  float hitY=floorAt(next,.204f,last.y-chunk.half.y+.086f,&target);
  if(next.y-chunk.half.y>hitY+.009f&&chunk.life<4.4f){
   if(blocked({next,{.167f,.072f,.167f}},chunk.source)){
    next.x=last.x;next.z=last.z;
    chunk.v.x*=-.28f;chunk.v.z*=-.28f;chunk.spin*=-.39f;
   }
   chunk.p=next;i++;continue;
  }
  auto block=chunk;detached[i]=detached.back();detached.pop_back();
  if(!authority)continue;
  V hit{next.x,hitY+.014f,next.z};
  float energy=clamp(std::abs(block.v.y)*block.weight*3.8f,1.f,224.f);
  if(effects.size()<1350)
   effects.push_back({Quake,hit,{},block.seed,block.source,int(parts[block.source].mat),clamp(energy*.034f,.35f,6.f)});
  if(target>=0&&target<fixedCount&&energy>22.f){
   nSecondary++;impact(target,hit,energy,block.seed,true,1.56f);
   // If the contact surface fractured, carry the principal fragment down
   // to the next floor instead of leaving it at the vanished surface.
   if(floorAt(hit,.196f,hitY+.06f)<hitY-.24f&&block.life<3.9f&&detached.size()<MAX_TUMBLE){
    block.v*=.62f;block.p={next.x,hitY+.06f,next.z};block.weight*=.68f;
    detached.push_back(block);continue;
   }
  }
  if(block.life>4.4f)continue;
  for(int k=0;k<7;k++){
   V at=hit;
   if(k)at+=forward(k*2.4f+block.spin)*(.21f+.15f*k);
   int floorId=-1;
   float base=floorAt(at,.19f,hitY+.154f,&floorId);
   if(base<hitY-.31f||base>hitY+.115f)continue;
   if(floorId>=0&&!parts[floorId].floor()&&parts[floorId].kind!=Kind::Stair)continue;
   at.y=base+block.half.y+.005f;
   if(std::abs(at.x)>HW-1.6f||std::abs(at.z)>HD-1.6f)continue;
   if(blocked({at,block.half-V{.025f,.012f,.025f}}))continue;
   Box atRest{at,block.half+V{.006f,.006f,.006f}};
   if(std::any_of(mobileHulls.begin(),mobileHulls.end(),[&](const Footprint& hull){return hull.overlap(atRest);}))continue;
   settle(location(at,block.source),true);break;
  }
 }
}
void World::refreshRubble(V pos,float radius){
 // The road can erode underneath a static prop. Unsupported objects are
 // detached on the authoritative side, recorded in the destruction stream.
 for(int id:unique({{pos.x,0,pos.z},{radius+1.4f,.22f,radius+1.4f}})){
  auto& p=parts[id];
  if(!p.live()||id>=fixedCount||p.lo().y<-.06f||p.lo().y>.13f)continue;
  if(!p.outsideProp()&&(p.kind==Kind::Wall||p.kind==Kind::Column||p.kind==Kind::Pier||
      p.kind==Kind::Door||p.kind==Kind::Stair||p.kind==Kind::Rail))continue;
  if(p.kind==Kind::Pier||p.kind==Kind::Gate)continue;
  bool restingOnEarth=false;
  for(int i:{-1,1})for(int j:{-1,1}){
   V at=p.c+V{.72f*p.h.x*i,0,.72f*p.h.z*j};
   if(ground(at)>=-.316f)restingOnEarth=true;
  }
  if(!restingOnEarth&&!queued[id]){queued[id]=2;falling.push_back({id,.071f+noise(id)*.16f,scramble(id+11)});}
 }
 if(!nResting)return;
 for(int id=fixedCount;id<int(parts.size());id++){
  auto& p=parts[id];if(!p.live()||(p.c-pos).flat2()>sq(radius+1.9f)||p.c.y>1.2f)continue;
  if(p.lo().y-ground(p.c)>.2f)state(id,{1,0,0},true);
 }
}
} // tf

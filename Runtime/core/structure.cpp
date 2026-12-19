#include "world.hpp"
namespace tf {
// A compact neighbourhood per original structure. The 1-cell border prevents
// horizontal wraparound. Every initially disconnected trim island is supported
// by its lowest point until that point is broken.
void World::structure(){
 lattice.resize(buildings.size());
 for(int i=0;i<masonry;i++){
  auto& p=parts[i];if(p.building<1||(p.style&4))continue;
  lattice[p.building].ids.push_back(i);
 }
 for(int i=1;i<int(lattice.size());i++){
  auto& l=lattice[i];if(l.ids.empty())continue;
  int x0=atlas::W,x1=0,z0=atlas::H,z1=0,y0=atlas::D,y1=0;
  for(int id:l.ids){
   auto& q=parts[id];int x=q.stampKey%atlas::W,z=q.stampKey/atlas::W%atlas::H;
   x0=min(x0,x);x1=max(x1,x);z0=min(z0,z);z1=max(z1,z);
   y0=min(y0,q.level);y1=max(y1,q.level);
  }
  l.dx=x1-x0+3;l.dh=l.dx*(z1-z0+3);
  l.cells.assign(l.dh*(y1-y0+3),-1);
  l.reached.resize(l.cells.size());l.work.reserve(l.ids.size());
  for(int id:l.ids){
   auto& q=parts[id];int x=q.stampKey%atlas::W,z=q.stampKey/atlas::W%atlas::H;
   int j=(x-x0+1)+(z-z0+1)*l.dx+(q.level-y0+1)*l.dh;
   l.cells[j]=id;q.node=j;
   if(q.lo().y<.235f)l.roots.push_back(j);
  }
  rebuildSupport(i,true);
 }
}
void World::rebuildSupport(int bid,bool initial){
 auto& l=lattice[bid];if(l.ids.empty())return;
 std::fill(l.reached.begin(),l.reached.end(),U8(0));l.work.clear();
 auto insert=[&](int j){
  int k=l.cells[j];if(k<0||l.reached[j]||!parts[k].live()||queued[k])return;
  l.reached[j]=1;l.work.push_back(j);
 };
 for(int j:l.roots)insert(j);
 size_t cursor=0;
 auto flood=[&](){
  while(cursor<l.work.size()){
   int j=l.work[cursor++];
   for(int dh=-1;dh<=1;dh++)for(int dz=-1;dz<=1;dz++){
    // Face and edge contacts bridge corners. A single vertex does not bear weight.
    int r=j+l.dx*dz+l.dh*dh;
    if(!dh||!dz){insert(r-1);insert(r+1);}
    if(dh||dz)insert(r);
   }
  }
 };
 flood();
 for(int id:l.ids){
  Part& q=parts[id];int j=q.node;
  if(l.reached[j]||!q.live()||queued[id])continue;
  if(initial){l.roots.push_back(j);insert(j);flood();continue;}
  queued[id]=2;
  falling.push_back({id,.065f+.017f*q.level+.205f*noise(id*37+9),scramble(id)});
 }
}
void World::checkSupports(int id){
 auto& q=parts[id];if(q.node<0||q.building<1)return;
 if(buildings[q.building].use==Use::Residence){
  nearBox({q.c,q.h+V{1,1,1}},[&](int k){
   if(k>=masonry&&k<cellCount&&parts[k].live()&&(q.c-parts[k].c).len2()<10.f)
    doorChecks.push_back(k);
  });
 }
 if(ruins[q.building].start>=0)return;
 auto& l=lattice[q.building];
 if(l.dirty<0)l.dirty=.165f;
 l.damage++;
}
void World::collapse(float dt){
 for(int i=1;i<int(lattice.size());i++){
  auto& l=lattice[i];
  if(l.dirty<0||ruins[i].start>=0)continue;
  l.dirty-=dt;if(l.dirty>0)continue;
  l.dirty=-1;rebuildSupport(i,false);
 }
 int budget=72;
 for(size_t j=0;j<falling.size();){
  Pending f=falling[j];falling[j].wait-=dt;
  if(f.wait>0||budget<=0){j++;continue;}
  falling[j]=falling.back();falling.pop_back();
  int id=f.id;queued[id]=0;auto& p=parts[id];if(!p.live())continue;
  budget--;nCollapse++;
  state(id,{1,0},true);
  if((nCollapse%4)==0||falling.size()<10){
   effects.push_back({Fall,p.c,p.h,f.seed,id,int(p.mat),clamp(p.h.x*p.h.y*p.h.z*8,.25f,12.f)});
   release(id,f.seed);
  }
 }
 // Destroy a detached leaf if both jambs and the threshold have gone.
 for(int id:doorChecks){
  auto& p=parts[id];
  if(!p.live())continue;
  bool supported=false;
  for(float dx:{-p.h.x-.067f,p.h.x+.067f})
   if(blocked({p.c+X*dx,{.047f,.84f,.045f}},id)){supported=true;break;}
  if(!supported)state(id,{1,0,0},true);
 }
 doorChecks.clear();
 integrateFalls(dt,true);
}
} // tf

#include "world.hpp"
#include "residence.hpp"
#include <stdexcept>
namespace tf {
namespace {
vector<U8> mapBytes,groveBytes;
struct PackedSource{
 const atlas::Header& head;
 const atlas::Label* labels;
 const int16_t* heights;
 const U8* surface;
 const atlas::Cell* keys;
 const atlas::Bounds* pieces;
 PackedSource():head(*reinterpret_cast<const atlas::Header*>(mapBytes.data())){
  labels=(const atlas::Label*)(&head+1);
  heights=(const int16_t*)(labels+head.nLabels);
  surface=(const U8*)(heights+atlas::GX*atlas::GZ);
  keys=(const atlas::Cell*)(surface+atlas::GX*atlas::GZ);
  pieces=(const atlas::Bounds*)(keys+head.nCells);
 }
};
inline V keyPosition(U32 k){
 return {atlas::OFFX-32+(k%atlas::W)*atlas::SIDE,atlas::OFFH+(k/(atlas::W*atlas::H))*atlas::SIDE,
         atlas::OFFN-256+(k/atlas::W%atlas::H)*atlas::SIDE};
}
inline Box decodeBox(V base,const atlas::Bounds& r){
 constexpr float mm=atlas::SIDE/255.f;
 V lo=base+V{float(r.lo[0]),float(r.lo[2]),float(r.lo[1])}*mm;
 V hi=base+V{float(r.hi[0]),float(r.hi[2]),float(r.hi[1])}*mm;
 return {(lo+hi)*.5f,(hi-lo)*.5f};
}
}
bool World::installAtlas(const void* map,size_t n,const void* trees,size_t t){
 if(!map||!trees||t<sizeof(atlas::FixtureHeader)||n<sizeof(atlas::Header))return false;
 atlas::FixtureHeader roots;std::memcpy(&roots,trees,sizeof(roots));
 if(roots.magic!=atlas::FIXTURE_MAGIC||roots.count>80000||
    t!=sizeof(roots)+roots.count*sizeof(atlas::Fixture))return false;
 for(size_t i=sizeof(roots);i<t;i+=sizeof(atlas::Fixture)){
  atlas::Fixture obj;std::memcpy(&obj,(const U8*)trees+i,sizeof(obj));
  if(obj.type>atlas::FixtureType::Sport)return false;
  for(int k=0;k<3;k++)if(!(std::abs(obj.center[k])<=600&&obj.half[k]>0&&obj.half[k]<32))return false;
 }
 atlas::Header head;std::memcpy(&head,map,sizeof(head));
 if(head.magic!=atlas::MAGIC||head.nCells>1500000||!head.nCells||!head.nLabels||head.nLabels>256||
    n!=sizeof(head)+sizeof(atlas::Label)*head.nLabels+3*atlas::GX*atlas::GZ+
      head.nCells*sizeof(atlas::Cell)+head.nDetail*sizeof(atlas::Bounds))return false;
 mapBytes.assign((const U8*)map,(const U8*)map+n);groveBytes.assign((const U8*)trees,(const U8*)trees+t);
 PackedSource src;
 size_t total=0;
 for(size_t i=0;i<head.nCells;i++){
  auto& k=src.keys[i];
  if(k.key>=atlas::W*atlas::H*atlas::D||k.building>=head.nLabels||k.material>9||k.kind>4||
      (i&&src.keys[i-1].key>=k.key)){unloadAtlas();return false;}
  total+=k.details;
 }
 if(total!=head.nDetail){unloadAtlas();return false;}
 return true;
}
void World::unloadAtlas(){vector<U8>().swap(mapBytes);vector<U8>().swap(groveBytes);}
World::World(){
 if(mapBytes.empty())throw std::runtime_error("Missing campus data");
 static_assert(TX+1==atlas::GX&&TZ+1==atlas::GZ);
 PackedSource src;
 masonry=cellCount=int(src.head.nCells);
 parts.reserve(cellCount+home::rooms+groveBytes.size()/sizeof(atlas::Fixture)+MAX_RUBBLE);
 grid.resize(GX*GZ);walkGrid.resize(grid.size());
 height.resize(atlas::GX*atlas::GZ);groundType.resize(height.size());
 for(int i=0;i<int(height.size());i++){
  height[i]=src.heights[i]*.001f;
  groundType[i]=src.surface[i];
 }
 int offset=0;
 buildings.resize(src.head.nLabels);
 vector<V> lo(buildings.size(),{1000,1000,1000}),hi(buildings.size(),{-1000,-1000,-1000});
 for(int j=0;j<cellCount;j++){
  const auto& k=src.keys[j];V base=keyPosition(k.key);Box m=decodeBox(base,k.box);
  int id=add(m.c,m.h*2,Kind(k.kind),Mat(k.material),int(k.building),int(k.key/(atlas::W*atlas::H)),k.flags);
  Part& p=parts[id];p.stampKey=int(k.key);
  if(k.details>0){
   p.frag=int(pieces.size());auto& detail=pieces.emplace_back();
   detail.reserve(k.details);
   for(int sub=0;sub<k.details;sub++)detail.push_back(decodeBox(base,src.pieces[offset++]));
  }
  if(k.building){lo[k.building]=vmin(lo[k.building],m.lo());hi[k.building]=vmax(hi[k.building],m.hi());}
 }
 for(int i=1;i<int(buildings.size());i++){
  auto& b=buildings[i];b.center=(lo[i]+hi[i])*.5f;b.center.y=0;
  auto size=hi[i]-lo[i];b.w=int(std::ceil(size.x));b.d=int(std::ceil(size.z));
  b.levels=max(1,int(std::ceil(hi[i].y/STORY)));
 }
 // Hinged doors have distinct replication IDs. Their open/closed state
 // must not punch through a whole stamp of the adjacent wall or deck.
 int houseIds[home::towerCount]={};
 for(int n=0;n<home::towerCount;++n){
  const auto& h=home::houses[n];
  for(int i=1;i<int(buildings.size());i++)if((buildings[i].center-h.at(0,0,0)).flat()<.7f){
   houseIds[n]=i;buildings[i].use=Use::Residence;break;
  }
 }
 home::each([&](home::Suite r,int){
  int group=houseIds[r.tower];
  if(!group)throw std::runtime_error("Residence group mismatch");
  add(r.point(home::doorX,0,1.095f),{home::doorWidth*r.house().width,2.18f*r.house().rise,.064f},
      Kind::Door,Mat::Wood,group,r.floor,r.side>0);
 });
 cellCount=int(parts.size());
 // Each group shares one authoritative state across every attached mesh.
 constexpr Kind kinds[]={Kind::Tree,Kind::Shrub,Kind::Sign,Kind::Rail,Kind::Fence,Kind::Lamp,Kind::Bench,Kind::Hoop};
 constexpr Mat mats[]={Mat::Wood,Mat::Plant,Mat::Steel,Mat::Steel,Mat::Steel,Mat::Steel,Mat::Steel,Mat::Steel};
 for(size_t i=sizeof(atlas::FixtureHeader);i<groveBytes.size();i+=sizeof(atlas::Fixture)){
  atlas::Fixture obj;std::memcpy(&obj,&groveBytes[i],sizeof(obj));
  int k=int(obj.type);auto c=obj.center,h=obj.half;
  add({c[0],c[1],c[2]},V{h[0],h[1],h[2]}*2,kinds[k],mats[k],-1,0,k);
 }
 reserveRubble();stamps.resize(parts.size());queued.resize(parts.size());
 structure();indexRuins();
 signature=2166136261u;
 for(auto* bytes:{&mapBytes,&groveBytes})for(U8 v:*bytes)signature=(signature^v)*16777619u;
}
int World::add(V center,V size,Kind k,Mat m,int bid,int level,int style){
 Part p;p.c=center;p.h=size*.5f;p.kind=k;p.mat=m;p.level=level;p.building=int16_t(bid);p.style=U8(style);
 int id=int(parts.size());parts.push_back(p);
 int x0=cellX(p.lo().x-.012f),z0=cellZ(p.lo().z-.012f);
 int x1=cellX(p.hi().x+.012f),z1=cellZ(p.hi().z+.012f);
 for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
  grid[z*GX+x].push_back(id);
  if(p.lo().y<=WALK_CEILING)walkGrid[z*GX+x].push_back(id);
 }
 return id;
}
Road World::zone(V p)const{return zoneAt(p.x,p.z);}
Road World::zoneAt(float x,float z)const{
 return Road(groundType[clamp(int((z+HD)/TILE),0,TZ)*(TX+1)+clamp(int((x+HW)/TILE),0,TX)]);
}
int World::inBuilding(V p,float ext)const{
 for(int i=1;i<int(buildings.size())-1;i++){
  auto& b=buildings[i];V d=vabs(p-b.center);
  if(d.x<=b.w*.5f+ext&&d.z<=b.d*.5f+ext&&p.y<b.levels*STORY)return i;
 }
 return -1;
}
} // tf

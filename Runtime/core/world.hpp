#pragma once
#include "base.hpp"
#include "../field_file.hpp"

namespace tf {
// All distances are in game metres. Common collision geometry is also the render source.
enum class Mat:U8 {Brick,Stone,Glass,Wood,Steel,Plaster,Fabric,Plant,Concrete,Dirt};
enum class Kind:U8 {Wall,Pane,Column,Beam,Slab,Stair,Rail,Door,
 Desk,Seat,Bookcase,Counter,Bed,Locker,Board,Lamp,Light,Bench,Tree,
 Planter,Car,Fence,Gate,Crate,Hoop,Canopy,Unit,Sign,Pier,Roof,Clock,Balcony,Rubble,Shrub};
enum class Use:U8 {Academy,Library,Canteen,Residence,Studio,Gym,Works,Gate};
enum class Road:U8 {Lawn,Asphalt,Path,Track,Turf,Plaza,Interior,Water};
enum FX:U8 {Impact,Shatter,Blast,Quake,Fall,CraterFX,DoorFX,Tracer,Shot,
 EngineFire,Destroyed,Hit,Kill,PickUp,Beacon,Revive,FlagTaken,Hop,Skid,Supply,FixtureFX,End};
struct Effect {
 FX type=Impact; V p{},v{};
 U32 seed=0; int a=0,b=0; float strength=1;
};
struct Building {
 V center;
 int w=0,d=0,levels=0;
 Use use=Use::Academy;
 const wchar_t* name=L"";
 int theme=0;
 vector<V> doors;
 vector<V> stairStarts;
 int first=0,last=0;
 Box footprint(float extra=0)const{return {center+UP*(levels*STORY*.5f),{w*.5f+extra,levels*STORY*.5f,d*.5f+extra}};}
};
struct Patch {V center; V half;Road type;};
struct CellState {U64 missing=0; U8 hp=255,open=0;};
struct Part:Box {
 CellState state;
 int16_t building=-1;
 Kind kind=Kind::Wall;Mat mat=Mat::Brick;
 U8 a=0,b=1,u=1,v=1; // fracture plane axes and resolution
 U8 style=0; // creation-time orientation or color variant
 int level=0;
 int frag=-1;
 int stampKey=-1;
 int node=-1;
 U64 full()const{return u*v==64?~U64(0):(U64(1)<<(u*v))-1;}
 bool live()const{return state.missing!=full();}
 bool solid()const{return live()&&!state.open;}
 float lost()const{return float(std::popcount(state.missing))/(u*v);}
 bool support()const{return kind==Kind::Column||kind==Kind::Pier;}
 bool floor()const{return kind==Kind::Slab||kind==Kind::Balcony||kind==Kind::Roof;}
 bool outsideProp()const{return building<0;}
 Box region(int i,int j,int w=1,int l=1)const{
  Box q=*this;
  q.h[a]=h[a]*w/u;q.c[a]=lo()[a]+h[a]*(2*i+w)/u;
  q.h[b]=h[b]*l/v;q.c[b]=lo()[b]+h[b]*(2*j+l)/v;
  return q;
 }
};
struct Ray {
 float t=1e6f;int id=-1; V p{},normal{};
 bool hit()const{return id!=-1;}
};
struct Change {
 int id=-1; CellState state{};
 // Terrain updates reuse the record, packed deterministically in 'missing'.
};
struct Pit {V p;float r,depth;};
struct Pending {int id;float wait;U32 seed;};
struct Tumble {int source=-1;V p{},v{},half{};float life=0,weight=0,spin=0;U32 seed=0;};
struct Lattice {
 vector<int> cells,ids,roots;
 vector<U8> reached;
 vector<int> work;
 int dx=0,dh=0;
 float dirty=-1;
 int damage=0;
};
// The edit cursor is replicated once per changed band. A band contains all
// the facade, interior and door IDs of one portion of an authored building.
struct Ruin {
 static constexpr int BANDS=96;
 vector<int> order;
 array<int,BANDS+1> edge{};
 float height=0,reach=0;
 int start=-1,duration=0,step=0,delay=0;
 void clear(){start=-1;duration=step=0;}
 bool gone()const{return step==BANDS;}
 float amount()const{return step/float(BANDS);}
};
struct Whiteout {
 // Timings belong to the fictional in-game cut, in simulation frames.
 static constexpr int RELEASE=118,IMPACT=335,END=1575;
 int start=-1;
 V stage{};
 bool used()const{return start>=0;}
 bool visible(int tick)const{return used()&&tick>=start&&tick-start<END;}
 V prop(float frame)const{
  float t=sat((frame-RELEASE)/float(IMPACT-RELEASE));
  return stage+UP*(214.f*(1.f-t*(.38f+.62f*t)))+V{17.f,0,-12.f}*sq(1.f-t);
 }
};
struct World {
 static constexpr int GS=2,GX=448,GZ=320;
 static constexpr float TILE=.5f;
 static constexpr int TX=1792,TZ=1280;
 vector<Building> buildings;
 vector<Patch> roads;
 vector<Part> parts;
 vector<vector<Box>> pieces;
 // Keep ground clearance queries independent of how many upper floors
 // overlap a tile, even after every one of those floors has been removed.
 static constexpr float WALK_CEILING=3.65f;
 vector<vector<int>> grid,walkGrid;
 vector<float> height;
 vector<U8> groundType;
 vector<Pit> pits;
 vector<Change> changes;
 vector<Effect> effects;
 vector<Pending> falling;
 static constexpr int MAX_RUBBLE=512,MAX_TUMBLE=120;
 vector<Tumble> detached;
 vector<Footprint> mobileHulls; // reserved during the authoritative settling pass
 int fixedCount=0,nResting=0,nSecondary=0;
 U32 supportCheck=0;
 vector<U64> resting;
 void reserveRubble();
 void removeRubble(int id);
 void release(int source,U32 seed);
 void integrateFalls(float dt,bool authoritative);
 void settle(U64 packet,bool authoritative);
 void refreshRubble(V c,float radius);

 vector<Lattice> lattice;
 vector<Ruin> ruins;
 Whiteout white;
 static constexpr int SWEEP=-4, CURTAIN=-5;
 int razed=0,swept=0;
 void indexRuins();
 bool stageRuin(int group,int start,int duration);
 void advanceRuin(int group,int step,bool auth);
 void setFinale(int tick,bool auth);
 void stageStep(int tick);
 bool scenic(int group)const{return group>=1&&group+1<int(buildings.size())&&(group<3||group>=10);}
 static bool installAtlas(const void* map,size_t n,const void* trees,size_t t);
 static void unloadAtlas();
 void rebuildSupport(int bid,bool initial);
 int masonry=0,cellCount=0; // Independent doors follow the damage atlas, before fixtures.
 vector<int> doorChecks;
 vector<int> toCheck;
 vector<U8> queued;
 vector<int> roadDirty;
 vector<int> partDirty;
 int revision=1,terrainRev=1;
 U32 signature=0;
 mutable vector<U32> stamps;
 mutable U32 serial=1;
 int nCollapse=0,nBreak=0,nDoor=0,nBlast=0;
 array<V,FLAGS> flags{};
 array<V,2> bases={V{0,0,-144},V{0,0,144}};
 World();
 void reset();

 int add(V center,V size,Kind k,Mat m,int bid=-1,int level=0,int style=0);

 void structure();
 int cellX(float x)const{return clamp(int((x+HW)/GS),0,GX-1);}
 int cellZ(float z)const{return clamp(int((z+HD)/GS),0,GZ-1);}
 template<class F> void nearBox(Box b,F&& fn)const{
  const int x0=cellX(b.c.x-b.h.x),x1=cellX(b.c.x+b.h.x);
  const int z0=cellZ(b.c.z-b.h.z),z1=cellZ(b.c.z+b.h.z);
  for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++)for(int id:grid[z*GX+x])fn(id);
 }
 vector<int> unique(Box b)const;
 template<class F> void fragments(int id,F&& fn)const{
  auto& p=parts[id];if(!p.solid())return;
  if(p.frag<0)fn((const Box&)p);
  else if(p.frag>=0)for(auto& b:pieces[p.frag])fn(b);
 }
 int inBuilding(V pos,float ext=0)const;
 float ground(float x,float z)const;
 float ground(V p)const{return ground(p.x,p.z);}
 float groundAt(int x,int z)const{return height[clamp(z,0,TZ)*(TX+1)+clamp(x,0,TX)];}
 Road zone(V p)const;
 Road zoneAt(float x,float z)const;
 bool fixture(int id)const{return id>=cellCount&&id<fixedCount;}
 int mow(const Footprint& hull,V motion,U32 seed);
 void topple(int id,V direction,U32 seed,float strength);
 bool blocked(Box b,int except=-1,int* what=nullptr,bool rigidOnly=false)const;
 bool blocked(const Footprint& hull,int except=-1,int* what=nullptr,bool rigidOnly=false)const;
 bool free(V foot,float radius=.35f,float h=1.8f,int except=-1)const;
 float floorAt(V p,float r,float maxY,int* part=nullptr)const;
 V stand(V p,float radius=.38f,float h=1.8f,float search=7)const;
 Ray cast(V o,V d,float dist,int except=-1,bool terrain=true,bool see=false)const;
 bool visible(V a,V b,bool glass=true)const;
 int doorNear(V eye,V dir,float dist=3.f)const;
 bool openDoor(int id,bool open);
 void rebuild(int id);
 void state(int id,CellState value,bool local);
 void apply(Change change);
 void checkSupports(int id);
 void collapse(float delta);
 void crater(V pos,float radius,float depth);
 void carve(U64 data);
 bool impact(int id,V pos,float amount,U32 seed,bool splash=false,float radius=0,V dir={});
 void explode(V pos,float radius,float power,U32 seed,V dir={},bool dig=true,int source=0);
 U64 digest()const;
};
float resistance(Mat m);
inline bool moveObstruction(Kind k){return k!=Kind::Light&&k!=Kind::Sign&&k!=Kind::Shrub;}
} // tf

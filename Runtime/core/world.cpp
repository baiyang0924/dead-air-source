#include "world.hpp"
namespace tf {
void World::reset(){
 for(int j=0;j<fixedCount;j++){parts[j].state={};}
 for(int j=fixedCount;j<int(parts.size());j++){
  if(resting[j-fixedCount])removeRubble(j);
  parts[j].state={1,0,0};
 }
 std::fill(resting.begin(),resting.end(),0);nResting=nSecondary=0;supportCheck=0;detached.clear();
 white.start=-1;razed=swept=0;
 for(auto& r:ruins)r.clear();
 for(auto& l:lattice){l.damage=0;l.dirty=-1;}std::fill(queued.begin(),queued.end(),U8(0));
 doorChecks.clear();pits.clear();changes.clear();falling.clear();effects.clear();toCheck.clear();
 nBlast=nBreak=nCollapse=nDoor=0;revision++;terrainRev++;
 roadDirty.clear();partDirty.clear();
}
vector<int> World::unique(Box b)const{
 vector<int> ids;
 if(++serial==0){std::fill(stamps.begin(),stamps.end(),0);serial=1;}
 nearBox(b,[&](int i){
  if(stamps[i]==serial)return;
  stamps[i]=serial;
  if(parts[i].overlap(b))ids.push_back(i);
 });
 return ids;
}
float World::ground(float x,float z)const{
 float fx=clamp((x+HW)/TILE,0.f,TX-.001f),fz=clamp((z+HD)/TILE,0.f,TZ-.001f);
 int ix=int(fx),iz=int(fz);fx-=ix;fz-=iz;
 auto g=height.data()+iz*(TX+1)+ix;
 // Same diagonal as the terrain vertex indices.
 if(fx+fz<=1)return g[0]+fx*(g[1]-g[0])+fz*(g[TX+1]-g[0]);
 return g[TX+2]+(1-fx)*(g[TX+1]-g[TX+2])+(1-fz)*(g[1]-g[TX+2]);
}
bool World::blocked(Box b,int except,int* what,bool rigidOnly)const{
 int x0=cellX(b.lo().x),x1=cellX(b.hi().x),z0=cellZ(b.lo().z),z1=cellZ(b.hi().z);
 const auto& buckets=b.hi().y<=WALK_CEILING?walkGrid:grid;
 for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++)for(int id:buckets[z*GX+x]){
  auto& p=parts[id];
  if(!b.overlap(p)||id==except||!p.solid()||!moveObstruction(p.kind))continue;
  if(rigidOnly&&fixture(id))continue;
  if(p.frag>=0){
   bool match=false;
   fragments(id,[&](Box q){if(b.overlap(q))match=true;});
   if(!match)continue;
  }
  if(what)*what=id;
  return true;
 }
 return false;
}
bool World::blocked(const Footprint& hull,int except,int* what,bool rigidOnly)const{
 auto b=hull.bounds();
 int x0=cellX(b.lo().x),x1=cellX(b.hi().x),z0=cellZ(b.lo().z),z1=cellZ(b.hi().z);
 const auto& buckets=b.hi().y<=WALK_CEILING?walkGrid:grid;
 for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++)for(int id:buckets[z*GX+x]){
  auto& p=parts[id];
  if(!b.overlap(p)||id==except||!p.solid()||!moveObstruction(p.kind))continue;
  if(rigidOnly&&fixture(id))continue;
  bool contact=false;
  fragments(id,[&](Box shape){if(hull.overlap(shape))contact=true;});
  if(!contact)continue;
  if(what)*what=id;
  return true;
 }
 return false;
}
bool World::free(V foot,float radius,float h,int except)const{
 return std::abs(foot.x)<HW-radius&&std::abs(foot.z)<HD-radius&&
  !blocked({foot+UP*(.5f*h+.013f),{radius,h*.5f-.012f,radius}},except);
}
float World::floorAt(V p,float r,float maxY,int* part)const{
 float best=ground(p);int id=-1;
 Box area{{p.x,(maxY+best)*.5f,p.z},{r,.01f+std::abs(maxY-best)*.5f,r}};
 nearBox(area,[&](int i){
  auto& it=parts[i];if(it.c.y-it.h.y>maxY||it.c.y+it.h.y<best||!it.solid()||!moveObstruction(it.kind))return;
  if(std::abs(it.c.x-p.x)>=r+it.h.x||std::abs(it.c.z-p.z)>=r+it.h.z)return;
  fragments(i,[&](Box q){
   float top=q.hi().y;
   if(top<=maxY&&top>best&&std::abs(q.c.x-p.x)<r+q.h.x&&std::abs(q.c.z-p.z)<r+q.h.z){
    best=top;id=i;
   }
  });
 });
 if(part)*part=id;
 return best;
}
V World::stand(V p,float r,float h,float search)const{
 p=bound(p,r+.1f);V best=p;
 for(int i=0;i<=int(sq(search/.43f));i++){
  float len=.43f*std::sqrt(float(i));
  V t=p+forward(2.39996323f*i)*len;
  t.y=floorAt(t,r,p.y+.46f);
  if(free(t,r,h))return t;
 }
 // Wider rescue spiral is reserved for extremely crowded spawn areas.
 for(int i=0;i<400;i++){
  V q=bound(p+forward(i*2.39996f)*(search+.1f*i),r+.1f);q.y=ground(q);
  if(free(q,r,h))return q;
 }
 best.y=floorAt(best,r,60.f);return best;
}
Ray World::cast(V o,V d,float dist,int except,bool terrain,bool see)const{
 Ray res;res.t=dist;V inv=inverse(d);
 int x=cellX(o.x),z=cellZ(o.z);
 int sx=d.x<0?-1:1,sz=d.z<0?-1:1;
 float dx=GS*std::abs(inv.x),dz=GS*std::abs(inv.z);
 float nx=std::abs(d.x)<1e-8f?1e10f:((x+(sx>0))*GS-HW-o.x)*inv.x;
 float nz=std::abs(d.z)<1e-8f?1e10f:((z+(sz>0))*GS-HD-o.z)*inv.z;
 float t=0;
 if(++serial==0){std::fill(stamps.begin(),stamps.end(),0);serial=1;}
 while(t<res.t&&x>=0&&x<GX&&z>=0&&z<GZ){
  float end=min(res.t,min(nx,nz));
  float ya=o.y+t*d.y,yb=o.y+end*d.y,ymin=min(ya,yb)-.001f,ymax=max(ya,yb)+.001f;
  for(int id:grid[z*GX+x]){
   auto& p=parts[id];
   if(p.c.y-p.h.y>ymax||p.c.y+p.h.y<ymin||id==except||!p.solid()||p.kind==Kind::Shrub||(see&&p.mat==Mat::Glass)||stamps[id]==serial)continue;
   stamps[id]=serial;
   float nearT=p.ray(o,inv,res.t);
   if(nearT>=res.t)continue;
   if(p.frag<0){res.id=id;res.t=nearT;res.normal=p.normal(o+d*nearT);}
   else fragments(id,[&](Box q){
    float u=q.ray(o,inv,res.t);
    if(u<res.t){res.id=id;res.t=u;res.normal=q.normal(o+d*u);}
   });
  }
  if(nx<nz){t=nx;nx+=dx;x+=sx;}else{t=nz;nz+=dz;z+=sz;}
 }
 if(terrain&&min(o.y,o.y+d.y*res.t)<.25f){
  float begin=d.y<-.00001f?max(0.f,(o.y-.25f)/-d.y):0;
  float prev=begin;
  for(float u=begin;u<res.t+.24f;u+=.24f){
   float l=min(u,res.t);V pos=o+d*l;
   if(pos.y<=ground(pos)){
    float lo=prev,hi=l;
    for(int k=0;k<8;k++){float mid=(lo+hi)*.5f;V s=o+d*mid;if(s.y<ground(s))hi=mid;else lo=mid;}
    if(hi>=res.t)break;
    res.t=hi;res.id=-2;
    V b=o+d*hi;
    res.normal=V{ground(b-X*.1f)-ground(b+X*.1f),.2f,ground(b-Z*.1f)-ground(b+Z*.1f)}.unit();
    break;
   }
   prev=l;
  }
 }
 res.p=o+d*res.t;return res;
}
bool World::visible(V a,V b,bool glass)const{
 V d=b-a;float l=d.len();
 return l<.04f||!cast(a,d/l,l-.02f,-1,true,glass).hit();
}
int World::doorNear(V eye,V dir,float dist)const{
 int found=-1;float best=min(dist,1.95f);
 dist=best;
 nearBox({eye,{dist,dist,dist}},[&](int i){
  auto& p=parts[i];if(p.kind!=Kind::Door||!p.live())return;
  V gap=p.nearest(eye)-eye;float l=gap.len();
  if(l>=best||dot((p.c-eye).unit(),dir)<(l<.55f?.12f:.48f))return;
  if(l<.15f||!cast(eye,gap/l,l,i,false).hit()){found=i;best=l;}
 });
 return found;
}
bool World::openDoor(int id,bool open){
 if(id<0||id>=int(parts.size()))return false;
 auto& p=parts[id];
 if(p.kind!=Kind::Door||!p.live()||bool(p.state.open)==open)return false;
 auto value=p.state;value.open=U8(open);
 state(id,value,true);effects.push_back({DoorFX,p.c,{},U32(id),id});nDoor++;return true;
}
void World::rebuild(int id){
 auto& p=parts[id];
 if(!p.state.missing||!p.live())return;
 if(p.frag<0){p.frag=int(pieces.size());pieces.emplace_back();}
 auto& output=pieces[p.frag];output.clear();
 U64 covered=p.state.missing;
 for(int j=0;j<p.v;j++)for(int i=0;i<p.u;i++){
  U64 bit=U64(1)<<(i+j*p.u);
  if(covered&bit)continue;
  int w=1,l=1;U64 row=bit;
  while(i+w<p.u&&!(covered&(bit<<w))){row|=(bit<<w);w++;}
  covered|=row;
  while(j+l<p.v&&!(covered&(row<<(l*p.u)))){
   covered|=row<<(l*p.u);l++;
  }
  output.push_back(p.region(i,j,w,l));
 }
}
void World::state(int id,CellState s,bool local){
 auto& p=parts[id];s.missing&=p.full();
 if(s.missing==p.state.missing&&s.hp==p.state.hp&&s.open==p.state.open)return;
 bool structural=p.state.missing!=s.missing;
 if(structural&&s.missing==p.full())nBreak++;
 bool geometry=structural||p.state.open!=s.open;
 bool cosmetic=(p.state.hp>=245)!=(s.hp>=245)||
   ((p.kind==Kind::Car||p.kind==Kind::Door)&&p.state.hp/64!=s.hp/64);
 p.state=s;if(geometry){revision++;}
 if(geometry||cosmetic)partDirty.push_back(id);
 if(local){
  changes.push_back({id,s});
  if(structural)checkSupports(id);
 }
}
void World::apply(Change c){
 if(c.id==CURTAIN){
  if(!white.used()&&c.state.missing<=60u*3600u)setFinale(int(c.state.missing),false);
  return;
 }
 if(c.id==SWEEP){
  const U64 data=c.state.missing;
  const int id=int(data&255),step=int((data>>8)&255),duration=int((data>>16)&255);
  if(!scenic(id)||step<1||step>Ruin::BANDS||duration<60||(data>>24)>60u*3600u+600u)return;
  stageRuin(id,int(data>>24),duration);
  advanceRuin(id,step,false);return;
 }
 if(c.id==-1)return;
 else if(c.id==-2)settle(c.state.missing,false);
 else if(c.id>=0&&c.id<int(parts.size()))state(c.id,c.state,false);
}
void World::carve(U64 data){
 V p{int16_t(data&65535)*.01f,0,int16_t((data>>16)&65535)*.01f};
 float radius=U16(data>>32)*.01f,depth=U16(data>>48)*.01f;
 if(radius<=0||radius>14||depth>5)return;
 pits.push_back({p,radius,depth});
 int cx=int((p.x+HW)/TILE),cz=int((p.z+HD)/TILE),r=int(radius*1.4f/TILE)+1;
 for(int z=max(0,cz-r);z<=min(TZ,cz+r);z++)for(int x=max(0,cx-r);x<=min(TX,cx+r);x++){
  float u=std::sqrt(sq(x*TILE-HW-p.x)+sq(z*TILE-HD-p.z))/radius;
  if(u>1.37f)continue;
  // Small deterministic undulations break up the edge without creating
  // impassable lips. The terrain mesh and foot contacts share this data.
  float jag=noise(U32(data)^(U32(z*907+x)*0x659372B1u));
  float ridge=noise(U32(data>>32)+U32(z*581+x)*0x34582221u);
  u*=.938f+.124f*jag;
  if(u>1.28f)continue;
  float& y=height[z*(TX+1)+x];
  float disp=-depth*sq(sat(1-u*u))*(.972f+.051f*ridge)+(.068f+.081f*ridge)*depth*sat(1-std::abs(u-1)*4.2f);
  if(disp<0)y=max(-2.55f,min(y,disp)+min(0.f,y)*.08f);
  else if(y>=0)y=min(.23f,max(y,disp));
  y=std::round(y*1000.f)*.001f;
 }
 roadDirty.push_back(int(pits.size())-1);
 terrainRev++;revision++;
}
void World::crater(V p,float r,float depth){
 U64 packed=U16(int(std::round(p.x*100)))|(U64(U16(int(std::round(p.z*100))))<<16)
    |(U64(U16(int(std::round(r*100))))<<32)|(U64(U16(int(std::round(depth*100))))<<48);
 carve(packed);changes.push_back({-1,{packed}});
 refreshRubble(p,r);
 effects.push_back({CraterFX,p,{},U32(packed),0,0,r});
}
U64 World::digest()const{
 U64 hash=1469598103934665603ull;
 auto put=[&](U64 k){hash=(hash^k)*1099511628211ull;};
 put(signature);
 for(U64 raw:resting)if(raw)put(raw);
 for(auto& p:parts){put(p.state.missing);put(U32(p.state.hp)+256*p.state.open);}
 for(float y:height)put(U32(int(std::round(y*1000))));
 return hash;
}
} // tf

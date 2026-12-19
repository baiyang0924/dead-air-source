#include "sim.hpp"
namespace tf {
Nav::Nav():solid(N),cost(N),mark(N),room(N),traffic(N),parent(N),g(N),visited(N),closed(N){}
void Nav::fill(const World& w,int id){
 V p=pos(id);room[id]=0;
 if(id<NX||id>=N-NX||id%NX==0||id%NX==NX-1){solid[id]=1;cost[id]=255;return;}
 p.y=w.ground(p);
 float step=std::abs(p.y);
 if(p.y<-.31f){
    float bridge=w.floorAt(p,.34f,.6f);
    if(bridge<-.31f){solid[id]=1;cost[id]=255;return;}
    p.y=bridge;step=.08f;
 }
 Box q{p+UP*1.0f,{.485f,.79f,.485f}};
 int what=-1;
 solid[id]=w.blocked(q,-1,&what)?1:0;
 bool door=what>=0&&w.parts[what].kind==Kind::Door;
 if(door)solid[id]=0;
 if(what>=w.fixedCount&&w.parts[what].hi().y-p.y<=.335f){
  q.c.y=w.parts[what].hi().y+1.0f;
  solid[id]=w.blocked(q)?1:0;
  step+=.18f;
 }
 bool narrow=w.blocked({p+UP*1.4f,{2.6f,1.18f,2.6f}},-1,nullptr,true);
 if(!narrow){
  // A pivoting hull needs more room than a vehicle on a straight. Keep
  // narrow roads usable but prefer turns with real clearance.
  room[id]=w.blocked({p+UP*1.4f,{3.55f,1.21f,3.55f}},-1,nullptr,true)?1:
    w.blocked({p+UP*1.4f,{4.68f,1.21f,4.68f}},-1,nullptr,true)?2:3;
 }
 int extra=door?13:step>.48f?int(10*step+2):w.zoneAt(p.x,p.z)==Road::Lawn?1:0;
 cost[id]=U8(extra|(narrow?128:0));
}
float Nav::clearance(V p,float radius)const{
 if(roof.empty())return 0;
 int left=clamp(int((p.x-radius+HW)/World::GS),0,World::GX-1);
 int right=clamp(int((p.x+radius+HW)/World::GS),0,World::GX-1);
 int back=clamp(int((p.z-radius+HD)/World::GS),0,World::GZ-1);
 int front=clamp(int((p.z+radius+HD)/World::GS),0,World::GZ-1);
 float top=0;
 for(int z=back;z<=front;z++)for(int x=left;x<=right;x++)top=max(top,roof[z*World::GX+x]);
 return top;
}
void Nav::rebuild(const World& w){
 for(int i:work)mark[i]=0;
 work.clear();
 if(roof.empty()){
  // Conservative upper envelope. Flying clear of the intact skyline stays
  // safe after demolition and avoids scanning every floor in flight.
  roof.resize(w.grid.size());
  for(int gidx=0;gidx<int(w.grid.size());gidx++)for(int id:w.grid[gidx]){
   const auto& item=w.parts[id];
   float height=item.kind==Kind::Tree?item.lo().y+item.h.y*5.65f:item.hi().y;
   roof[gidx]=max(roof[gidx],height);
  }
 }
 consumed=w.changes.size();version++;
 if(!pristineSolid.empty()&&w.changes.empty()){solid=pristineSolid;cost=pristineCost;room=pristineRoom;return;}
 for(int i=0;i<N;i++)fill(w,i);
 if(w.changes.empty()){pristineSolid=solid;pristineCost=cost;pristineRoom=room;}
}
void Nav::update(const World& w){
 if(consumed>w.changes.size()){rebuild(w);return;}
 for(;consumed<w.changes.size();consumed++){
  auto& c=w.changes[consumed];V p,h;
  if(c.id==World::CURTAIN)continue;
  if(c.id==World::SWEEP){
   const int n=int(c.state.missing&255);
   if(!w.scenic(n)||int((c.state.missing>>8)&255)!=Ruin::BANDS)continue;
   auto box=w.buildings[n].footprint();
   p=box.c;h=box.h;
  }else if(c.id<0){
   U64 b=c.state.missing;p={(int(b&32767)-16384)/32.f,0,(int((b>>15)&32767)-16384)/32.f};
   h.x=h.z=c.id==-1?U16(b>>32)*.0145f:2.14f;
  }else{
   auto& q=w.parts[c.id];if(q.lo().y>3.1f||(!c.state.missing&&q.kind!=Kind::Door))continue;
   p=q.c;h=q.h;
  }
  int a=idx(p-h-V{5.6f,0,5.6f}),b=idx(p+h+V{5.6f,0,5.6f});
  for(int z=a/NX;z<=b/NX;z++)for(int x=a%NX;x<=b%NX;x++){
   int i=z*NX+x;if(!mark[i]){work.push_back(i);mark[i]=1;}
  }
 }
 // Sweep large nav edits over successive ticks. Direct gameplay collision
 // is already current, so a path is never permitted to ignore a live wall.
 if(!work.empty())version++;
 int budget=672;
 while(budget-->0&&!work.empty()){
  int i=work.back();work.pop_back();mark[i]=0;fill(w,i);
 }
}
bool Nav::open(int i,bool car)const{
 return i>=0&&i<N&&(car?(!(cost[i]&128)&&i%NX>3&&i%NX<NX-4&&i>3*NX&&i<N-3*NX):!solid[i]);
}
int Nav::nearest(int i,bool car)const{
 if(open(i,car))return i;
 for(int r=1;r<=32;r++){
  int best=-1,dist=INT32_MAX;
  for(int x=-r;x<=r;x++)for(int k:{-1,1})for(int side:{-1,1}){
   int n=i+(k==1?x*NX+side*r:side*r*NX+x);
   if(open(n,car)&&std::abs(n%NX-i%NX)<=r&&x*x+r*r<dist){best=n;dist=x*x+r*r;}
  }
  if(best>=0)return best;
 }
 return -1;
}
bool Nav::line(int a,int b,bool car)const{
 int x=a%NX,z=a/NX,dx=b%NX-x,dz=b/NX-z,len=max(std::abs(dx),std::abs(dz)),old=a;
 for(int i=1;i<=len;i++){
  int nx=x+int(std::round(i*dx/float(len))),nz=z+int(std::round(i*dz/float(len))),id=nz*NX+nx;
  if(!open(id,car))return false;
  if(id%NX!=old%NX&&id/NX!=old/NX&&(!open(old/NX*NX+nx,car)||!open(nz*NX+old%NX,car)))return false;
  old=id;
 }
 return true;
}
// Share the long routes across all squads. A reverse flood gives each grid
// cell a distance to each sector, including ways around the canal and lake.
// Use the original grid for this hint; check actual clearance at every step
// so a newly blocked route can use the local search instead.
void Nav::prepare(const array<Point,FLAGS>& points,int count){
 vector<int> queue;queue.reserve(N);
 for(int v=0;v<2;v++)for(int k=0;k<FLAGS;k++){
  auto& field=fields[v][k];
  int goal=k<count?nearest(idx(points[k].p),v!=0):-1;
  if(field.origin==goal)continue;
  field.origin=goal;
  if(goal<0)continue;
  queue.clear();queue.push_back(goal);
  auto& d=field.steps;d.assign(N,65535);d[goal]=0;
  for(size_t i=0;i<queue.size();i++){
   int at=queue[i];
   for(int b:{at-NX,at+NX,at-1,at+1}){
    if(d[b]!=65535||!open(b,v!=0))continue;
    d[b]=d[at]+1;queue.push_back(b);
   }
  }
 }
}
bool Nav::corridor(int& start,int end,bool car,vector<V>& out)const{
 const Field* field=nullptr;float closest=sq(36.f);
 for(auto& entry:fields[car])if(entry.origin>=0&&entry.steps[start]!=65535){
  float gap=(pos(entry.origin)-pos(end)).flat2();
  if(gap<closest){closest=gap;field=&entry;}
 }
 if(!field)return false;
 const auto& d=field->steps;
 int a=start,at=a,hops=0,origin=field->origin;
 while(d[at]>13&&hops++<1800){
  V to=pos(origin)-pos(at);
  int best=-1;float score=-1e6f;
  for(int step:{-NX,NX,-1,1}){
   int b=at+step;
   if(d[b]>=d[at]||!open(b,car))continue;
   float rank=dot(to,pos(b)-pos(at))-.3f*(cost[b]&127);
   if(rank>score){best=b;score=rank;}
  }
  if(best<0)break;
  if((pos(best)-pos(a)).flat2()>sq(25.f)||!line(a,best,car)){
   if(at==a)break;
   out.push_back(pos(at));a=at;
  }
  at=best;
  if((pos(at)-pos(end)).flat2()<sq(28.f))break;
 }
 if(at!=a)out.push_back(pos(at));
 start=at;return !out.empty();
}
vector<V> Nav::find(V start,V end,bool car){
 int a=nearest(idx(start),car),b=nearest(idx(end),car);
 if(a<0||b<0)return {};
 vector<V> path;
 if(a==b||line(a,b,car))return {pos(b)};
 if((pos(a)-pos(b)).flat2()>sq(45.f)){
  corridor(a,b,car,path);
  if(a==b||line(a,b,car)){path.push_back(pos(b));return path;}
 }
 if(epoch>=2100000000){epoch=0;std::fill(visited.begin(),visited.end(),0);std::fill(closed.begin(),closed.end(),0);}
 epoch++;
 auto estimate=[&](int i){int x=std::abs(b%NX-i%NX),z=std::abs(b/NX-i/NX);return max(x,z)*12+min(x,z)*5;};
 struct Node{int f,id;bool operator<(const Node& v)const{return f>v.f;}};
 std::priority_queue<Node> heap;
 heap.push({estimate(a),a});g[a]=0;visited[a]=epoch;parent[a]=-1;
 int best=a,closest=estimate(a),n=0;
 while(!heap.empty()&&n<19000){
  int i=heap.top().id;heap.pop();if(closed[i]==epoch)continue;
  closed[i]=epoch;n++;
  if(i==b){best=i;break;}
  if(estimate(i)<closest){closest=estimate(i);best=i;}
  for(int dz=-1;dz<=1;dz++)for(int dx=-1;dx<=1;dx++){
   int k=i+dx+dz*NX;
   if(!open(k,car)||closed[k]==epoch)continue;
   if(dx&&dz&&(!open(i+dx,car)||!open(i+dz*NX,car)))continue;
   int step=(dx&&dz?14:10)+(cost[k]&127);
   if(!car&&!open(k,true))step+=1;
   int ng=g[i]+step;
   if(visited[k]==epoch&&ng>=g[k])continue;
   visited[k]=epoch;g[k]=ng;parent[k]=i;
   heap.push({ng+estimate(k),k});
  }
 }
 vector<int> route;
 for(int i=best;i>=0;i=parent[i])route.push_back(i);
 for(int j=int(route.size())-1;j>0;){
  int k=max(0,j-24);
  while(k<j-1&&!line(route[j],route[k],car))k++;
  path.push_back(pos(route[k]));j=k;
 }
 return path;
}
} // tf

#include "sim.hpp"
namespace tf {
Nav::Nav():solid(N),cost(N),mark(N),parent(N),g(N),visited(N),closed(N){}
void Nav::fill(const World& w,int id){
 V p=pos(id);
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
 bool narrow=solid[id]||w.blocked({p+UP*1.4f,{2.6f,1.18f,2.6f}});
 int extra=door?13:step>.48f?int(10*step+2):w.zoneAt(p.x,p.z)==Road::Lawn?1:0;
 cost[id]=U8(extra|(narrow?128:0));
}
void Nav::rebuild(const World& w){
 consumed=w.changes.size();version++;
 if(!pristineSolid.empty()&&w.changes.empty()){solid=pristineSolid;cost=pristineCost;return;}
 for(int i=0;i<N;i++)fill(w,i);
 if(w.changes.empty()){pristineSolid=solid;pristineCost=cost;}
}
void Nav::update(const World& w){
 if(consumed>w.changes.size()){rebuild(w);return;}
 work.clear();
 for(;consumed<w.changes.size();consumed++){
  auto& c=w.changes[consumed];V p,h;
  if(c.id<0){
   U64 b=c.state.missing;p={(int(b&32767)-16384)/32.f,0,(int((b>>15)&32767)-16384)/32.f};
   h.x=h.z=c.id==-1?U16(b>>32)*.0145f:2.14f;
  }else{
   auto& q=w.parts[c.id];if(q.lo().y>3.1f||(!c.state.missing&&q.kind!=Kind::Door))continue;
   p=q.c;h=q.h;
  }
  int a=idx(p-h-V{3.6f,0,3.6f}),b=idx(p+h+V{3.6f,0,3.6f});
  for(int z=a/NX;z<=b/NX;z++)for(int x=a%NX;x<=b%NX;x++){
   int i=z*NX+x;if(!mark[i]){work.push_back(i);mark[i]=1;}
  }
 }
 for(int i:work){mark[i]=0;fill(w,i);}
 if(!work.empty())version++;
}
bool Nav::open(int i,bool car)const{
 return i>=0&&i<N&&!solid[i]&&(!car||(!(cost[i]&128)&&i%NX>3&&i%NX<NX-4&&i>3*NX&&i<N-3*NX));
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
vector<V> Nav::find(V start,V end,bool car){
 int a=nearest(idx(start),car),b=nearest(idx(end),car);
 if(a<0||b<0)return {};
 if(a==b||line(a,b,car))return {pos(b)};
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
 vector<V> path;
 for(int j=int(route.size())-1;j>0;){
  int k=max(0,j-24);
  while(k<j-1&&!line(route[j],route[k],car))k++;
  path.push_back(pos(route[k]));j=k;
 }
 return path;
}
} // tf

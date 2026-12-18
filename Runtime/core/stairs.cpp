#include "sim.hpp"
namespace tf {
namespace {
// A transient 50 cm grid is used for indoor routes. Generate only queried
// cells. Live collision, missing decks, and recently opened doors are used
// directly. Ground-level navigation remains on the large outdoor grid.
struct Deck {
 const World& w;
 const Building& block;
 int nx,nz;
 V origin;
 vector<U8> used;
 vector<int> previous,dist;
 Deck(const World& w,const Building& b,int floor):w(w),block(b),nx(b.w*2-1),nz(b.d*2-1),
  origin(b.center+V{-.5f*b.w+.5f,floor*STORY,-.5f*b.d+.5f}),used(nx*nz,0),previous(nx*nz,-1),dist(nx*nz,INT32_MAX){}
 int index(V pos)const{
  V d=(pos-origin)*2;
  return clamp(int(std::round(d.x)),0,nx-1)+nx*clamp(int(std::round(d.z)),0,nz-1);
 }
 V point(int i)const{return origin+V{(i%nx)*.5f,0,(i/nx)*.5f};}
 bool pass(V pos)const{
  float floor=w.floorAt(pos,BODY,pos.y+.333f);
  if(std::abs(floor-pos.y)>.076f)return false;
  int hit=-1;Box body{pos+UP*.92f,{.323f,.89f,.323f}};
  return !w.blocked(body,-1,&hit)||(hit>=0&&w.parts[hit].kind==Kind::Door&&!w.blocked(body,hit));
 }
 bool valid(int at){
  if(at<0||at>=nx*nz)return false;
  auto& u=used[at];if(!u)u=pass(point(at))?1:2;
  return u==1;
 }
 int nearby(V p,float radius){
  int ix=index(p);if(valid(ix))return ix;
  int delta=int(std::ceil(radius*2));int best=-1;float distance=sq(radius);
  for(int y=-delta;y<=delta;y++)for(int x=-delta;x<=delta;x++){
   int q=ix+nx*y+x;float d=(point(q)-p).flat2();
   if(d<distance&&valid(q)){best=q;distance=d;}
  }
  return best;
 }
 bool straight(V start,V end)const{
  int steps=max(1,int(std::ceil((end-start).flat()*6)));
  for(int j=1;j<=steps;j++)if(!pass(mix(start,end,float(j)/steps)))return false;
  return true;
 }
 bool plan(V a,V b,vector<V>& result){
  if(straight(a,b)){result.push_back(b);return true;}
  int begin=nearby(a,1.34f),goal=nearby(b,1.86f);
  if(begin<0||goal<0)return false;
  struct Node{int i,cost;bool operator<(const Node& o)const{return cost>o.cost;}};
  auto estimate=[&](int i){
   int x=std::abs(i%nx-goal%nx),z=std::abs(i/nx-goal/nx);return 10*max(x,z)+4*min(x,z);
  };
  std::priority_queue<Node> todo;todo.push({begin,estimate(begin)});dist[begin]=0;
  bool found=false;
  while(!todo.empty()){
   int i=todo.top().i;todo.pop();if(used[i]==3)continue;
   if(i==goal){found=true;break;}
   used[i]=3;
   for(int z=-1;z<=1;z++)for(int x=-1;x<=1;x++){
    int j=i+z*nx+x;if(j<0||j>=nx*nz||std::abs(j%nx-i%nx)>1||!valid(j))continue;
    int cost=dist[i]+(x&&z?14:10);if(cost>=dist[j])continue;
    if(x&&z&&(!pass(point(i+x))||!pass(point(i+z*nx))))continue;
    dist[j]=cost;previous[j]=i;todo.push({j,cost+estimate(j)});
   }
  }
  if(!found)return false;
  vector<V> route;
  for(int i=goal;i>=0;i=previous[i])route.push_back(point(i));
  V pos=a;
  for(int next=int(route.size())-1;next>=0;){
   int best=next;
   while(best>0&&straight(pos,route[best-1]))--best;
   result.push_back(route[best]);pos=route[best];next=best-1;
  }
  if((pos-b).flat()>.049f&&straight(pos,b))result.push_back(b);
  return true;
 }
};
bool climb(const World& w,V lower,bool up,vector<V>& path){
 // The path follows both real runs. Test the entire transition instead of
 // assuming that a staircase that existed at level load is still intact.
 V left=lower-Z*.754f,right=left+X*1.88f+UP*STORY;
 V a=lower+Z*4.44f+UP*1.8f,b=a+X*1.88f;
 V route[]={left,a,b,right};Body body;
 body.p=up?left:right;
 if(!w.free(body.p)||std::abs(w.floorAt(body.p,BODY,body.p.y+.031f)-body.p.y)>.05f)return false;
 for(int i=1;i<4;i++){
  V to=route[up?i:3-i],d=to-body.p;
  int n=int(std::ceil(d.flat()*9)),axis=std::abs(d.x)>.2f?0:2;
  for(int j=0;j<n;j++){
   if(!walkAxis(w,body,axis,d[axis]/n))return false;
   float y=w.floorAt(body.p,BODY,body.p.y+.034f);
   if(body.p.y-y>.34f)return false;
  }
  if(std::abs(body.p.y-to.y)>.065f)return false;
  path.push_back(to);
 }
 return true;
}
} // namespace
bool Nav::internal(const World& w,int house,V from,V to,vector<V>& path)const{
 if(house<0||house>=int(w.buildings.size()))return false;
 auto& b=w.buildings[house];
 int a=int(std::round(from.y/STORY)),goal=int(std::round(to.y/STORY));
 if(a<0||goal<0||a>b.levels||goal>b.levels||std::abs(from.y-a*STORY)>.41f)return false;
 if(a!=goal&&int(b.stairStarts.size())<max(a,goal))return false;
 vector<V> plan;
 while(a!=goal){
  bool up=a<goal;V step=b.stairStarts[up?a:a-1];
  V approach=step-Z*.754f+(up?V{}:X*1.88f+UP*STORY);
  Deck deck(w,b,a);
  if(!deck.plan(from,approach,plan)||plan.empty()||(plan.back()-approach).flat()>.148f)return false;
  if(!climb(w,step,up,plan))return false;
  from=plan.back();a+=up?1:-1;
 }
 Deck deck(w,b,a);
 if(!deck.plan(from,to,plan)||plan.empty()||(plan.back()-to).flat()>1.96f)return false;
 path.insert(path.end(),plan.begin(),plan.end());return true;
}
bool Sim::levelTrip(Player& p,Brain& b,int house,V dest){
 b.nextVisit=time+17;
 vector<V> path;
 if(!nav.internal(world,house,p.p,dest,path))return false;
 // End at the main corridor so the unit can resume outdoor navigation.
 V landing=world.buildings[house].center;
 if(!nav.internal(world,house,path.back(),landing,path))return false;
 b.tour.swap(path);b.stop=0;b.visit=house;b.nextVisit=time+57;
 b.coverTime=b.escape=b.evade=b.offCourse=b.stuck=0;
 b.ride=b.revive=-1;b.visitLimit=time+62;
 b.distLeft=1e5f;b.lastProgress=time;
 metrics.stairPlans++;return true;
}
bool Sim::stairStep(Player& p,Brain& b,Command& c){
 if(b.visit<0)return false;
 while(b.stop<b.tour.size()){
  V diff=b.tour[b.stop]-p.p;
  if(diff.flat()>.155f||std::abs(diff.y)>.383f)break;
  b.stop++;b.distLeft=1e5f;b.lastProgress=time;
 }
 if(b.stop==b.tour.size()||time>b.visitLimit||time-b.lastProgress>1.48f){
  if(b.stop==b.tour.size())metrics.stairReturns++;
  else metrics.stairInterrupts++;
  b.visit=-1;b.tour.clear();b.goal=-1;b.rethink=b.patrol=0;
  b.stuck=b.coverTime=0;b.ride=b.revive=-1;b.path.clear();b.objective=p.p;
  if(p.p.y>2.9f)b.nextVisit=time+1.3f;
  return false;
 }
 V diff=(b.tour[b.stop]-p.p).xz();float dist=diff.len();
 if(dist<b.distLeft-.09f){b.distLeft=dist;b.lastProgress=time;}
 V wish=diff.unit();int door=world.doorNear(p.eyes(),wish,1.76f);
 if(door>=0&&!world.parts[door].state.open)world.openDoor(door,true);
 float speed=clamp(dist*1.85f,.081f,dist>3.1f?1.f:.705f);
 c.drive=dot(wish,forward(c.yaw))*speed;
 c.strafe=dot(wish,right(c.yaw))*speed;
 c.buttons&=~(Run|Duck|Prone);c.pressed&=~(Jump|Slide);
 if(b.target<0){c.yaw=angleApproach(p.yaw,wish.yaw(),.141f);c.drive=dot(wish,forward(c.yaw))*speed;c.strafe=dot(wish,right(c.yaw))*speed;}
 return true;
}
} // tf

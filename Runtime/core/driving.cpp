#include "sim.hpp"
namespace tf {
vector<V> Nav::road(const Vehicle& v,const array<Vehicle,MAX_VEH>& fleet,V target){
 // Temporary per-route costs. Never alter infantry navigation or the map
 // when a driver yields, parks or comes to a stop in a bottleneck.
 for(int i:markedTraffic)traffic[i]=0;
 markedTraffic.clear();
 for(auto& q:fleet)if(q.id!=v.id&&q.valid&&q.p.y<4.f&&q.vel.flat2()<sq(3.7f)){
  auto shape=q.hull(q.p,q.yaw);
  int c=idx(q.p);
  for(int x=-10;x<=10;x++)for(int z=-10;z<=10;z++){
   int i=c+x+z*NX;
   if(i<0||i>=N||!room[i])continue;
   float gap=(pos(i)-shape.nearest(pos(i))).flat();
   int cost0=gap<2.6f?167:gap<4.25f?79:gap<5.3f?26:gap<6.4f?4:0;
   if(cost0>traffic[i]){
    if(!traffic[i])markedTraffic.push_back(i);
    traffic[i]=U8(cost0);
   }
  }
 }
 int start=nearest(idx(v.p),true),goal=nearest(idx(bound(target,6)),true);
 if(start<0||goal<0)return {};
 // Choose a reachable centre with enough room to stop, rather than a
 // geometrically closer cell embedded behind a parked vehicle or wall.
 int end=goal;float bestEnd=1e8f;
 for(int dz=-9;dz<=9;dz++)for(int dx=-9;dx<=9;dx++){
  int j=goal+dx+dz*NX;if(!open(j,true))continue;
  float penalty=(pos(j)-target).flat2()+traffic[j]*1.7f+(room[j]<2?58.f:room[j]<3?14.f:0.f);
  if(penalty<bestEnd){end=j;bestEnd=penalty;}
 }
 if(epoch>=2100000000){epoch=0;std::fill(visited.begin(),visited.end(),0);std::fill(closed.begin(),closed.end(),0);}
 ++epoch;
 struct Node{int f,id;bool operator<(const Node& b)const{return f>b.f;}};
 auto h=[&](int i){
  int x=std::abs(i%NX-end%NX),z=std::abs(i/NX-end/NX);
  return max(x,z)*14+min(x,z)*6;
 };
 int best=start,left=h(best);
 std::priority_queue<Node> queue;
 queue.push({left,start});g[start]=0;parent[start]=-1;visited[start]=epoch;
 for(int iter=0;!queue.empty()&&iter<53000;){
  int i=queue.top().id;queue.pop();
  if(closed[i]==epoch)continue;
  closed[i]=epoch;iter++;
  if(i==end){best=i;break;}
  if(h(i)<left){best=i;left=h(i);}
  // Avoid a long search for one particular obstructed parking spot.
  if(iter>3800&&left<89)break;
  for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){
   int j=i+dx+dz*NX;
   if(!open(j,true)||closed[j]==epoch)continue;
   if(dx&&dz&&(!open(i+dx,true)||!open(i+dz*NX,true)))continue;
   int weight=room[j]==3?0:room[j]==2?13:45;
   int ng=g[i]+(dx&&dz?14:10)+weight+traffic[j]+(cost[j]&127);
   if(visited[j]==epoch&&ng>=g[j])continue;
   g[j]=ng;visited[j]=epoch;parent[j]=i;queue.push({ng+h(j),j});
  }
 }
 if(best==start)return {pos(best)};
 vector<int> path;
 for(int i=best;i>=0;i=parent[i])path.push_back(i);
 // Pull the path taut but never cut across a clearance band at a corner.
 auto passable=[&](int a,int b,int minRoom,int maxCost){
  int dx=b%NX-a%NX,dz=b/NX-a/NX,len=max(std::abs(dx),std::abs(dz));
  for(int n=1;n<=len;n++){
   int i=a+int(std::round(float(dx*n)/len))+NX*int(std::round(float(dz*n)/len));
   if(room[i]<minRoom||traffic[i]>maxCost)return false;
  }
  return true;
 };
 vector<V> result;
 for(int i=int(path.size())-1;i>0;){
  int k=i-1;
  for(int j=i-2;j>=max(0,i-38);--j){
   int q=path[j],a=path[i];
   int minRoom=max(1,min(int(room[a]),int(room[q]))),maxCost=max(int(traffic[a]),int(traffic[q]));
   if(minRoom<3||maxCost>4){
    // When escaping a tight spot, follow successive edges until clear.
    if(i-j>9)continue;
   }
   if(passable(a,q,minRoom,maxCost))k=j;
  }
  result.push_back(pos(path[k]));i=k;
 }
 return result;
}
void Sim::roadDrive(Player& p,Brain& b,Command& c,Vehicle& v){
 const float cruise=v.kind==Drive::Carrier?23.f:v.kind==Drive::Crawler?14.f:17.f;
 const float steer=v.kind==Drive::Carrier?1.8f:1.3f;
 auto steerTo=[&](float angle){return clamp(angle*3.65f,-1.f,1.f);};
 bool atCircle=b.goal>=0&&(points[b.goal].p-v.p).flat2()<sq(11.6f)&&
    (points[b.goal].p-b.objective).flat2()<sq(18.f);
 if((atCircle||(b.objective-v.p).flat2()<sq(3.25f))&&b.goal>=0){
  b.blockedFor=b.reverseUntil=b.stuck=b.offCourse=0;
  b.failedTurns=0;b.parking=time+1;b.cursor=b.path.size();c.buttons|=Brake;return;
 }
 if(b.reverseUntil>time){
  c.drive=-.24f;c.strafe=v.speed<-.1f?-b.blockedSide:b.blockedSide;
  c.buttons|=Brake;return;
 }
 if(b.reverseUntil>0){
  b.reverseUntil=0;b.stuck=0;route(p,b,b.objective,true);
 }
 auto current=[&](){return b.cursor<b.path.size()?b.path[b.cursor]:b.objective;};
 while(b.cursor<b.path.size()&&(current()-v.p).flat2()<sq(1.25f+sat(v.speed/9.f)*.58f))b.cursor++;
 V to=(current()-v.p).xz();float dist=to.flat();
 float delta=angleDelta(v.yaw,to.yaw());
 float speed=cruise*.91f;
 // Brake for a bend before the pivot point. A near-right-angle turn is
 // taken in place. Turning while reversing uses the opposite wheel input.
 float turn=std::abs(delta),bend=0;
 if(b.cursor+1<b.path.size()){
  bend=std::abs(angleDelta(to.yaw(),(b.path[b.cursor+1]-current()).yaw()));
  if(bend>.22f){
   float exitSpeed=clamp(3.1f/bend-1.8f,1.25f,cruise*.8f);
   speed=min(speed,std::sqrt(sq(exitSpeed)+31.f*max(0.f,dist-1.6f)));
  }
 }else speed=min(speed,max(1.5f,dist*.85f));
 speed=min(speed,cruise*mix(.92f,0.f,smooth(.08f,.93f,turn)));
 if(turn>.30f)speed=min(speed,3.25f/turn);
 if(turn>.57f)speed=0;
 float desired=steerTo(delta);
 // Predict clearance using the same oriented boxes as updateVehicle.
 // A soft prop is intentionally transparent to this query.
 if(time>=b.nextScan){
  b.nextScan=time+.084f;
  float horizon=clamp(4.2f+v.speed*v.speed/32.f+max(0.f,v.speed)*.23f,4.2f,23.f);
  float allowed=cruise,correction=0;
  bool obstacle=false,traffic=false;
  V facing=forward(v.yaw);
  for(auto& q:vehicles)if(q.valid&&q.id!=v.id&&std::abs(q.p.y-v.p.y)<3.5f){
   V diff=(q.p-v.p).xz();
   if(diff.len2()>sq(horizon+26))continue;
   // Yield to a crossing allied driver, even before the other hull
   // enters this lane. Break a tie between two bots by vehicle id.
   if(q.team==v.team&&q.occup[0]>=0&&q.vel.flat()>1.3f&&
      (players[q.occup[0]].human||q.id<v.id)){
    V rel=q.vel.xz()-facing*max(2.f,v.speed);
    float nearT=clamp(-dot(diff,rel)/max(1.f,rel.len2()),0.f,1.63f);
    float ahead=dot(diff,facing);
    if(nearT>.04f&&ahead>0&&(diff+rel*nearT).flat2()<sq(8.2f)){
     float room=max(0.f,ahead-v.dims().z-q.hull(q.p,q.yaw).span(facing)-2.5f);
     allowed=min(allowed,min(room/max(.28f,nearT),std::sqrt(27.f*room)));traffic=true;
    }
   }
   if(diff.len2()>sq(horizon+17))continue;
   float front=dot(facing,diff),side=dot(right(v.yaw),diff);
   float half=v.dims().z+q.hull(q.p,q.yaw).span(facing);
   float lateral=v.dims().x+q.hull(q.p,q.yaw).span(right(v.yaw));
   if(front<.2f||std::abs(side)>lateral+1.1f)continue;
   if(front>horizon+half+4.f)continue;
   if(turn>.48f&&std::abs(angleDelta(to.yaw(),diff.yaw()))>.83f)continue;
   float following=dot(q.vel,facing),gap=front-half;
   if(following>1.6f&&std::abs(side)<lateral){
    allowed=min(allowed,max(0.f,following+(gap-3.f)*.68f));continue;
   }
   if(following<-1.5f&&gap<19.f)correction=.68f;
   if(gap<8.f&&std::abs(side)>1.8f)correction=side>0?-.54f:.54f;
   if(std::abs(side)<lateral+.45f){
    traffic=true;allowed=min(allowed,std::sqrt(28.f*max(0.f,gap-1.65f)));
   }
  }
  float arc=clamp(delta,-.65f,.65f);
  for(float d=.56f;d<horizon;d+=d<5?.82f:1.58f){
   float a=arc*min(1.f,d*steer/max(2.f,v.speed));
   V predicted=v.p+forward(v.yaw+a*.55f)*d;
   predicted.y=max(-.14f,world.ground(predicted));
   auto hull=v.hull(predicted,v.yaw+a);
   if((world.ground(predicted)<-.31f&&world.floorAt(predicted,.66f,v.p.y+.41f)<-.31f)||world.blocked(hull,-1,nullptr,true)){
    allowed=min(allowed,std::sqrt(31.f*max(0.f,d-1.04f)));obstacle=true;break;
   }
  }
  b.desiredTurn=correction;b.desiredSpeed=allowed;
  if((traffic||obstacle)&&b.rethinkDrive<=time&&turn<.63f){
   if(traffic||dist>5.f||b.stuck>.69f)route(p,b,b.objective,true);
  }
 }
 speed=min(speed,b.desiredSpeed);
 if(b.desiredTurn!=0&&turn<.42f)desired=clamp(desired+b.desiredTurn,-1.f,1.f);
 if(std::abs(v.speed)<.62f&&v.vel.flat()<.68f)b.blockedFor+=STEP;
 else if(std::abs(v.speed)>1.5f)b.blockedFor=max(0.f,b.blockedFor-STEP*2.4f);
 if((b.stuck>1.15f&&(turn<.36f||b.stuck>1.7f))||(b.blockedFor>3.8f&&b.stuck>.81f)){
  b.stuck=0;b.failedTurns++;
  // Pick a short reversing arc whose full swept hull is free. Never warp
  // to a waypoint or trade the vehicle for another driver during a turn.
  float best=-100.f;
  for(float turnBack:{0.f,.8f,-.8f}){
   float room=0;
   for(float d=.38f;d<4.8f;d+=.38f){
    float a=turnBack*d*.3f;
    V back=v.p-forward(v.yaw+a*.52f)*d;
    if(world.ground(back)<-.31f&&world.floorAt(back,.66f,v.p.y+.41f)<-.31f)break;
    back.y=max(-.14f,world.ground(back));
    auto rear=v.hull(back,v.yaw+a);
    if(world.blocked(rear,-1,nullptr,true))break;
    bool busy=false;
    for(auto& q:vehicles)if(q.valid&&v.id!=q.id&&rear.overlap(q.hull(q.p,q.yaw))){busy=true;break;}
    if(busy)break;
    room=d;
   }
   float rank=room+.57f*turnBack*((b.failedTurns%2)?1.f:-1.f);
   if(rank>best&&room>.32f){
    best=rank;b.reverseUntil=time+min(1.05f,room/(cruise*.24f)+.04f);b.blockedSide=turnBack;
   }
  }
  if(best<0)route(p,b,b.objective,true);
 }
 c.drive=speed/cruise;
 c.strafe=v.speed<-.1f?-desired:desired;
 if(v.speed>speed+.34f||v.speed<-.12f)c.buttons|=Brake;
}
} // tf

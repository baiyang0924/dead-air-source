#include "common.hpp"
#include "residence.hpp"
using namespace tf::home;
namespace {
int moves=0;
void go(const World& w,Body& b,V dest,float tol=.12f){
 V original=b.p;
 for(int axis:{0,2}){
  float len=dest[axis]-b.p[axis];int n=int(std::ceil(std::abs(len)/.09f));
  for(int j=0;j<n;j++){
   if(!walkAxis(w,b,axis,len/n)){
    int id=-1;
    w.blocked({b.p+UP*.91f+(axis?Z:X)*(len/n),{.3f,.877f,.3f}},-1,&id);
    printf("blocked %s to %s at %s id=%d\n",coord(original).c_str(),coord(dest).c_str(),coord(b.p).c_str(),id);
    if(id>=0)w.fragments(id,[&](Box q){printf("  %s (%.2f x %.2f x %.2f)\n",coord(q.c).c_str(),q.h.x*2,q.h.z*2,q.h.y*2);});
    check(false,"walk");
   }
   ++moves;
  }
 }
 if(std::abs(b.p.y-dest.y)>tol)printf("altitude %s to %s at %s\n",coord(original).c_str(),coord(dest).c_str(),coord(b.p).c_str());
 check(std::abs(b.p.y-dest.y)<tol,"height");
 check(w.free(b.p,BODY,1.78f),"clear");
}
void stairs(World& w,const House& h,int slot,bool up){
 float x=axis(slot);
 auto path=[&](int k){
  float y=levels[k],z=levels[k+1],m=(y+z)*.5f;
  return vector<V>{h.at(x-.88f,0,y),h.at(x-.88f,5.947f,m),h.at(x+.88f,5.947f,m),h.at(x+.88f,0,z)};
 };
 Body b;
 b.p=h.at(x+(up?-.88f:.88f),0,levels[up?0:storeys-1]);
 for(int step=0;step<storeys-1;step++){
  auto track=path(up?step:storeys-2-step);
  if(!up)std::reverse(track.begin(),track.end());
  for(auto p:track)go(w,b,p);
 }
}
}
int main(){
 loadWorld();World w;
 check(w.cellCount-w.masonry==rooms,"door count");
 check(std::count_if(w.buildings.begin(),w.buildings.end(),[](const auto& h){return h.use==Use::Residence;})==towerCount,"scope");
 for(auto& h:houses){
  for(int side:{-1,1}){
   Body b;b.p=w.stand(h.at(0,side*12.23f,0));
   go(w,b,h.at(0,0,levels[0]));
   go(w,b,h.at(0,-side*12.23f,0),.26f);
  }
  for(int j:{3,14})for(bool up:{true,false})stairs(w,h,j,up);
  for(int f=0;f<storeys;f++){
   Body b;b.p=h.at(-32.25f,0,levels[f]);go(w,b,h.at(32.25f,0,levels[f]));
  }
  printf("Residence %d both entrances, corridors %d and two stairs both directions PASS\n",h.number,storeys);
 }
 int count=0;
 each([&](Suite r,int i){
  const int id=w.masonry+i;
  auto& q=w.parts[id];
  check(q.kind==Kind::Door&&q.solid()&&q.building>0&&q.stampKey<0,"door id");
  Body b;b.p=r.point(doorX,-hall);V d=Z*float(r.side);
  check(w.free(b.p,BODY),"hall");
  check(w.doorNear(b.eyes(),d)==id,"interact from hall");
  check(w.cast(b.eyes(),d,2).id==id,"closed protects");
  check(w.openDoor(id,true)&&!q.solid(),"open");
  go(w,b,r.point(doorX,1.015f));
  go(w,b,r.point(.51f,1.015f));
  go(w,b,r.point(doorX,1.015f));
  go(w,b,r.point(doorX,2.836f));
  go(w,b,r.point(0,2.836f));
  go(w,b,r.point(0,6.389f));
  go(w,b,r.point(.429f,6.389f));
  go(w,b,r.point(.429f,7.439f));
  go(w,b,r.point(0,7.439f));
  check(w.cast(b.p+UP*.73f,d,1.25f).hit(),"parapet");
  check(!w.cast(b.eyes(),d,1.38f).hit(),"balcony is open");
  go(w,b,r.point(.429f,7.439f));
  go(w,b,r.point(.429f,6.389f));
  go(w,b,r.point(0,6.389f));go(w,b,r.point(0,2.792f));
  go(w,b,r.point(doorX,2.792f));go(w,b,r.point(doorX,.814f));
  check(w.doorNear(b.eyes(),-d)==id,"interact from suite");
  go(w,b,r.point(doorX,-hall));
  check(w.openDoor(id,false)&&q.solid(),"close");
  ++count;
 });
 printf("Walked %d suites with hall, lock, sink, ladder gap and loggia / %d steps PASS\n",count,moves);
 w.reset();
 World peer;
 const auto base=w.digest();
 for(int j=0;j<rooms;j+=7)w.openDoor(w.masonry+j,true);
 for(int j=0;j<rooms;j+=17){
  int id=w.masonry+j;w.impact(id,w.parts[id].c,120.f,13);
 }
 for(auto change:w.changes){
  net::Data buf(net::Scenery);net::packChange(buf,change);
  buf.begin();peer.apply(net::readChange(buf));
 }
 check(w.digest()==peer.digest()&&w.digest()!=base,"peer door state");
 w.reset();check(base==w.digest(),"reset");
 puts("Door state, break and reset PASS");
}

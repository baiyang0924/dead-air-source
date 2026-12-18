#pragma once
#include "world.hpp"
namespace tf {
constexpr float BODY=.30f;
struct Body {
 V p,vel;
 float height=1.78f;
 bool grounded=true;
 float slide=0;
 float eye()const{return height-.13f;}
 V eyes()const{return p+UP*eye();}
};
inline bool walkAxis(const World& w,Body& b,int axis,float step,float lift=.34f){
 if(std::abs(step)<.00001f)return true;
 V target=b.p;target[axis]+=step;
 if(std::abs(target.x)>HW-BODY-.01f||std::abs(target.z)>HD-BODY-.01f)return false;
 float floor=w.floorAt(target,BODY,b.p.y+(b.grounded?lift:.08f));
 if(floor>b.p.y+lift)return false;
 if(floor>target.y||((target.y-floor)<.335f&&b.grounded&&b.vel.y<=0))target.y=floor;
 if(w.free(target,BODY,b.height)){b.p=target;return true;}
 return false;
}
inline bool vault(const World& w,Body& b,V dir,float limit=1.36f){
 if(!b.grounded)return false;
 dir=dir.xz().unit();
 V edge=b.p+dir*.68f;
 float top=w.floorAt(edge,BODY,b.p.y+limit);
 if(top<b.p.y+.31f||top>b.p.y+limit)return false;
 V lifted=b.p;lifted.y=top+.03f;
 // Test the exact destination before committing it. Even a small gap
 // after the last intermediate sample can reach a taller adjacent prop.
 constexpr float reach=.7f;
 const V travel=dir*reach,landing=lifted+travel;
 if(!w.free(landing,BODY,b.height))return false;
 for(int i=0;i<7;i++)if(!w.free(lifted+travel*(i/7.f),BODY,b.height))return false;
 b.p=landing;b.vel.y=1.5f;b.grounded=false;return true;
}
inline void stepBody(const World& w,Body& b,V wish,float dt,float gravity,float jump=0,float targetHeight=1.78f){
 if(targetHeight<b.height||w.free(b.p,BODY,targetHeight))b.height=approach(b.height,targetHeight,dt*6.1f);
 if(jump>0&&b.grounded){b.vel.y=jump;b.grounded=false;b.slide=0;}
 float rate=b.grounded?(b.slide>0?8.f:43.f):13.f;
 b.vel.x=approach(b.vel.x,wish.x,dt*rate);
 b.vel.z=approach(b.vel.z,wish.z,dt*rate);
 b.slide=max(0.f,b.slide-dt);
 int n=max(1,int(std::ceil(max(std::abs(b.vel.x),std::abs(b.vel.z))*dt/.115f)));
 for(int i=0;i<n;i++){
  if(!walkAxis(w,b,0,b.vel.x*dt/n))b.vel.x=0;
  if(!walkAxis(w,b,2,b.vel.z*dt/n))b.vel.z=0;
 }
 b.vel.y=max(-32.f,b.vel.y-dt*gravity);
 float floor=w.floorAt(b.p,BODY,b.p.y+.036f);
 float ny=b.p.y+b.vel.y*dt;
 if(ny<=floor+.001f&&b.vel.y<=0){b.p.y=floor;b.vel.y=0;b.grounded=true;}
 else{
  b.grounded=false;
  V q=b.p;q.y=ny;
  if(w.free(q,BODY,b.height))b.p=q;
  else if(b.vel.y>0)b.vel.y=0;
  else {
   float y=w.floorAt(b.p,BODY,b.p.y+.38f);b.p.y=y;b.vel.y=0;b.grounded=true;
  }
 }
 if(b.p.y<-5.f||!b.p.finite()){
  b.p=w.stand(b.p.finite()?bound(b.p):w.bases[0]);b.vel={};b.grounded=true;
 }
}
} // tf

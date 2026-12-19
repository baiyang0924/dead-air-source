#pragma once
#include "base.hpp"
namespace tf::home {
// Module-local x is always right when facing the loggia. Mirroring the
// opposite wing would put cupboards opposite the recorded wall.
struct House {
 int number;
 float x,z,width,rise;
 constexpr V at(float across,float depth,float level)const{
  return {x+across*width,level*rise,z+depth};
 }
};
#include "east_layout.inl"
constexpr int towerCount=int(std::size(houses)), storeys=int(std::size(levels))-1;
constexpr float axis(int bayId){return (bayId-8.5f)*bay;}
constexpr bool room(int side,int j){return masks[side>0]&(1u<<j);}
constexpr int perFloor=std::popcount(masks[0])+std::popcount(masks[1]);
constexpr int rooms=towerCount*(storeys-2)*perFloor;
struct Suite {
 int tower,floor,side,slot;
 const House& house()const{return houses[tower];}
 V point(float right=0,float depth=0,float above=0)const{
  return house().at(side*(axis(slot)+right),side*(hall+depth),levels[floor]+above);
 }
 V center()const{return point(0,4,1.4f);}
 V hinge()const{return point(doorX-doorWidth*.5f,0);}
};
template<class F> inline void each(F&& action){
 int seq=0;
 for(int b=0;b<towerCount;b++)for(int f=2;f<storeys;f++)
  for(int s:{-1,1})for(int j=0;j<18;j++)if(room(s,j))action(Suite{b,f,s,j},seq++);
}
inline int find(V p,float extra=0.f){
 for(int n=0;n<towerCount;n++){
  auto& b=houses[n];
  if(std::abs(p.x-b.x)<33.18f*b.width+extra&&std::abs(p.z-b.z)<9.32f+extra&&
     p.y>=-.3f-extra&&p.y<levels[storeys]*b.rise+extra)return n;
 }
 return -1;
}
inline int story(const House& b,float eye){
 int f=0;
 while(f+1<storeys&&eye>=b.rise*levels[f+1])f++;
 return f;
}
} // tf::home

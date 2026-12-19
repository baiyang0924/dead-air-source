#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <chrono>
#include <cwchar>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <limits>
#include <memory>
#include <numeric>
#include <queue>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace tf {
using std::vector;
using std::array;
using std::string;
using std::min;
using std::max;
using std::clamp;
using U8 = uint8_t;
using U16 = uint16_t;
using U32 = uint32_t;
using U64 = uint64_t;
constexpr float PI = 3.14159265359f, TAU = 2*PI, DEG=PI/180.f;
constexpr float STEP=1.f/60.f, HW=448, HD=320, STORY=3.6f;
constexpr int PLAYERS=64, MAX_VEH=32, BASE_VEH=20, FLAGS=9, SECTORS=5;
template<class T> inline T mix(T a,T b,float k){return a+(b-a)*k;}
inline float sat(float x){return clamp(x,0.f,1.f);}
inline float sq(float a){return a*a;}
inline float smooth(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
inline float approach(float x,float target,float step){return x+clamp(target-x,-step,step);}
inline float angleDelta(float a,float b){return std::remainder(b-a,TAU);}
inline float angleLerp(float a,float b,float t){return a+angleDelta(a,b)*t;}
inline float angleApproach(float x,float target,float step){return x+clamp(angleDelta(x,target),-step,step);}
struct V {
 float x=0,y=0,z=0;
 constexpr V()=default;
 constexpr V(float x,float y,float z):x(x),y(y),z(z){}
 constexpr V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
 constexpr V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
 constexpr V operator-()const{return {-x,-y,-z};}
 constexpr V operator*(float f)const{return {x*f,y*f,z*f};}
 constexpr V operator*(V v)const{return {x*v.x,y*v.y,z*v.z};}
 constexpr V operator/(float f)const{return *this*(1/f);}
 V& operator+=(V v){return *this=*this+v;}
 V& operator-=(V v){return *this=*this-v;}
 V& operator*=(float f){return *this=*this*f;}
 float& operator[](int i){return i==0?x:i==1?y:z;}
 float operator[](int i)const{return i==0?x:i==1?y:z;}
 float len2() const{return x*x+y*y+z*z;}
 float len() const{return std::sqrt(len2());}
 float flat2()const{return x*x+z*z;}
 float flat()const{return std::sqrt(flat2());}
 V unit()const{float l=len();return l>1e-6f?*this/l:V{};}
 V xz()const{return {x,0,z};}
 float yaw()const{return std::atan2(x,z);}
 float pitch()const{return std::atan2(y,flat());}
 bool finite()const{return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
};
constexpr V UP{0,1,0}, X{1,0,0}, Z{0,0,1};
inline V forward(float y,float p=0){float c=std::cos(p);return {std::sin(y)*c,std::sin(p),std::cos(y)*c};}
inline V right(float y){return {std::cos(y),0,-std::sin(y)};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V vmin(V a,V b){return {min(a.x,b.x),min(a.y,b.y),min(a.z,b.z)};}
inline V vmax(V a,V b){return {max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)};}
inline V vabs(V a){return {std::abs(a.x),std::abs(a.y),std::abs(a.z)};}
inline V vclamp(V a,V l,V h){return vmin(h,vmax(a,l));}
inline V inverse(V d){auto inv=[](float f){return std::abs(f)>1e-8f?1.f/f:1e12f;};return {inv(d.x),inv(d.y),inv(d.z)};}
struct Box {
 V c,h;
 V lo()const{return c-h;}
 V hi()const{return c+h;}
 V nearest(V p)const{return vclamp(p,lo(),hi());}
 bool overlap(Box b)const{V d=vabs(c-b.c)-(h+b.h);return d.x<0&&d.z<0&&d.y<0;}
 bool inside(V p)const{V d=vabs(c-p)-h;return d.x<=0&&d.y<=0&&d.z<=0;}
 float ray(V o,V inv,float far)const{
  V a=(lo()-o)*inv,b=(hi()-o)*inv;
  V n=vmin(a,b),f=vmax(a,b);
  float t=max(max(n.x,n.z),max(n.y,0.f));
  return t<=min(min(f.x,f.z),f.y)&&t<far?t:far;
 }
 V normal(V p)const{
  V d=p-c,m=vabs(d)-h;
  int i=(m.x>=m.y&&m.x>=m.z)?0:m.y>=m.z?1:2;
  V n;n[i]=d[i]<0?-1.f:1.f;return n;
 }
};
// Upright oriented footprint. Only bounds() is an AABB, used to find
// candidates in the level grid. Contacts use both pairs of local axes.
struct Footprint {
 V c,h,x,z;
 Footprint(V center,V half,float angle):c(center),h(half),x(right(angle)),z(forward(angle)){}
 V local(V d)const{return {dot(d,x),d.y,dot(d,z)};}
 V vec(V q)const{return x*q.x+UP*q.y+z*q.z;}
 Box bounds()const{return {c,vabs(x)*h.x+UP*h.y+vabs(z)*h.z};}
 V lo()const{return bounds().lo();}
 V hi()const{return bounds().hi();}
 V nearest(V p)const{return c+vec(vclamp(local(p-c),-h,h));}
 float ray(V origin,V direction,float far)const{
  return Box{{},h}.ray(local(origin-c),inverse(local(direction)),far);
 }
 float span(V axis)const{return h.x*std::abs(dot(x,axis))+h.z*std::abs(dot(z,axis));}
 bool overlap(const Footprint& b)const{
  V d=b.c-c;
  if(std::abs(d.y)>=b.h.y+h.y)return false;
  return std::abs(dot(d,x))<h.x+b.span(x)&&std::abs(dot(d,z))<h.z+b.span(z)&&
         std::abs(dot(d,b.x))<b.h.x+span(b.x)&&std::abs(dot(d,b.z))<b.h.z+span(b.z);
 }
 bool overlap(Box b,V* separate=nullptr)const{
  if(!bounds().overlap(b))return false;
  V d=b.c-c;
  float best=1e8f;
  for(V a:{x,z,X,Z}){
   float delta=dot(d,a);
   float pen=span(a)+dot(vabs(a),b.h)-std::abs(delta);
   if(pen<=0)return false;
   if(separate&&pen<best){best=pen;*separate=a*(delta<0?-pen:pen);}
  }
  return true;
 }
};
inline U32 scramble(U32 x){
 x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;
}
inline float noise(U32 x){return (scramble(x)>>8)*(1.f/16777216);}
struct Rng {
 U32 state;
 explicit Rng(U32 seed=77):state(seed?seed:42){}
 U32 next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
 float f(){return float(next()>>8)*(1.f/16777216);}
 float range(float a,float b){return mix(a,b,f());}
 int index(int n){return int(next()%max(1,n));}
 V dir(){return forward(range(-PI,PI));}
};
inline V bound(V p,float r=.4f){p.x=clamp(p.x,-HW+r,HW-r);p.z=clamp(p.z,-HD+r,HD-r);return p;}
inline string fmt(const char* f,auto...args){
 char s[512];std::snprintf(s,sizeof(s),f,args...);return s;
}
inline std::wstring wf(const wchar_t* f,auto...args){
 wchar_t s[512]={};std::swprintf(s,512,f,args...);return s;
}
inline double seconds(){
 using namespace std::chrono;
 return duration<double>(steady_clock::now().time_since_epoch()).count();
}
} // tf

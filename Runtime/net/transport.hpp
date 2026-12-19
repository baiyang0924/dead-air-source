#pragma once
#include "sim.hpp"
#include <map>
#include <chrono>
#include <span>
namespace tf::net {
constexpr U32 MAGIC=0x32514654u,PROTOCOL=0x0200001b;
constexpr int MAX_NICK=40,MAX_ROOM_NAME=64;
inline size_t textBytes(std::string_view value,size_t cap){
 size_t n=min(value.size(),cap);
 while(n&&n<value.size()&&(U8(value[n])&0xc0)==0x80)--n;
 return n;
}
constexpr U16 ROOM_PORT=28460,SERVER_PORT=28460;
constexpr int MTU=1340,DATA_SIZE=1190;
enum Msg:U8 {Query=1,Advert,Hello,Welcome,Reject,Control,Snapshot,Players,Vehicles,Effects,Scenery,
    ActionRequest,Disconnect,Goodbye,Restart,Heart,Stats,Devices,Notice};
enum Reason:U8 {None,Version,Password,Full,Timeout,Left,Closed,Invalid,WrongMap,NotFound,Transport,Busy};
enum Request:U8 {Choose=1,Modify,CreateVehicle,Again};
struct Address{
 U32 ip=0;U16 port=0;
 bool valid()const{return ip!=0&&port!=0;}
 bool operator==(const Address& a)const{return ip==a.ip&&port==a.port;}
 bool operator<(const Address& a)const{return ip==a.ip?port<a.port:ip<a.ip;}
 string str(bool withPort=true)const;
 static Address parse(string input,U16 fallback=SERVER_PORT);
};
struct RouteId{
 Address addr{};
 bool operator==(const RouteId&)const=default;
};
struct RoomId{Address address{};U32 code=0;};
Address localAddress(U16 port);
vector<Address> localAddresses(U16 port);
vector<Address> broadcasts(U16 port);
bool localPeer(U32 ip);
U64 randomKey();
U64 passwordKey(std::string_view s,U64 nonce);
double now();
struct Data{
 array<U8,MTU> buf{};
 size_t len=0,at=0;bool good=true;
 Data()=default;
 explicit Data(Msg m){u32(MAGIC);byte(m);}
 U8 type()const{return len>=5&&buf[0]==U8(MAGIC&255)&&buf[1]==U8((MAGIC>>8)&255)&&buf[2]==U8((MAGIC>>16)&255)&&buf[3]==U8(MAGIC>>24)?buf[4]:0;}
 void begin(){at=5;good=type()!=0;}
 void push(const void* src,size_t count){
  if(len+count>MTU){good=false;return;}
  std::memcpy(buf.data()+len,src,count);len+=count;
 }
 void pop(void* dst,size_t count){
  if(at+count>len){good=false;std::memset(dst,0,count);return;}
  std::memcpy(dst,buf.data()+at,count);at+=count;
 }
 size_t left()const{return at<=len?len-at:0;}
 void byte(int k){if(len<MTU)buf[len++]=U8(k);else good=false;}
 void u16(int k){U16 v=U16(k);push(&v,2);}
 void u32(U32 k){push(&k,4);}
 void u64(U64 k){push(&k,8);}
 void angle(float a){u16(int(std::round(std::remainder(a,TAU)*10430.f)));}
 void pos(V v,float scale=64){u16(int(std::round(v.x*scale)));u16(int(std::round(v.y*scale)));u16(int(std::round(v.z*scale)));}
 void addr(Address a){u32(a.ip);u16(a.port);}
 void str(std::string_view name,int maxLen=MAX_NICK){int n=int(textBytes(name,maxLen));byte(n);if(n)push(name.data(),n);}
 void nest(const Data& p){if(!p.good){good=false;return;}push(p.buf.data(),p.len);}
 int byte(){if(at>=len){good=false;return 0;}return buf[at++];}
 U16 u16(){U16 k;pop(&k,2);return k;}
 U32 u32(){U32 k;pop(&k,4);return k;}
 U64 u64(){U64 k;pop(&k,8);return k;}
 float angle(){return int16_t(u16())/10430.f;}
 V posRead(float scale=64){return {int16_t(u16())/scale,int16_t(u16())/scale,int16_t(u16())/scale};}
 Address addr(){return {u32(),u16()};}
 string str(int maxLen=MAX_NICK){int n=byte();if(n>maxLen||at+n>len){good=false;return {};}
  string s((const char*)&buf[at],n);at+=n;return s;}
 Data extract(){
  Data p;if(good&&left()>=5){p.push(buf.data()+at,left());p.begin();}else p.good=false;return p;
 }
};
static_assert(std::endian::native==std::endian::little);
struct StatsLine{
 double rtt=-1,jitter=0;U32 sent=0,received=0;
 void sample(double ms){
  if(rtt<0)rtt=ms;
  else{jitter+=.24*(std::abs(ms-rtt)-jitter);rtt+=.2*(ms-rtt);}
  received++;
 }
 double lost()const{return sent?100.0*(1.-min(sent,received)/double(sent)):0;}
};
struct Channel{
 uintptr_t fd=~uintptr_t(0);U16 port=0;
 U64 bytesIn=0,bytesOut=0;
 // Packet impairment is used exclusively by local integration tests.
 struct Delayed{double at;Address to;Data packet;bool operator<(const Delayed& b)const{return at>b.at;}};
 std::priority_queue<Delayed> q;
 double delay=0,jitter=0,loss=0;Rng rng;
 int dropped=0;
 Channel();~Channel();
 Channel(const Channel&)=delete;Channel& operator=(const Channel&)=delete;
 bool open(U16 number=0,U32 ip=0);
 void close();
 void send(Address dest,const Data& d);
 void sendNow(Address dest,const Data& d);
 bool receive(Address& src,Data& d);
 void flush();
};
void packForecast(Data&,const Rules&);
bool readForecast(Data&,Rules&);
void packRules(Data&,const Rules&);
Rules readRules(Data&);
void packKit(Data&,const Kit&);
Kit readKit(Data&);
void packCmd(Data&,const Command&);
Command readCmd(Data&);
void packChange(Data&,const Change&);
Change readChange(Data&);
inline void packFx(Data& d,const Effect& e){
 d.byte(e.type);d.pos(e.p);d.pos(e.v,50);d.u32(e.seed);d.u32(U32(e.a));d.u32(U32(e.b));d.u16(int(clamp(e.strength,0.f,655.f)*100));
}
inline Effect readFx(Data& d){
 Effect e;e.type=FX(d.byte());e.p=d.posRead();e.v=d.posRead(50);e.seed=d.u32();e.a=int32_t(d.u32());e.b=int32_t(d.u32());e.strength=d.u16()*.01f;return e;
}
} // tf::net

#include "transport.hpp"
#include <cctype>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <bcrypt.h>
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/random.h>
#endif
namespace tf::net {
#ifdef _WIN32
using Handle=SOCKET;
using AddrLen=int;
static void startup(){static bool ok=[](){WSADATA data{};return WSAStartup(MAKEWORD(2,2),&data)==0;}();(void)ok;}
#else
using Handle=int;
using AddrLen=socklen_t;
static void startup(){}
#endif
U64 randomKey(){
 U64 k=0;
#ifdef _WIN32
 if(BCryptGenRandom(nullptr,(PUCHAR)&k,sizeof(k),BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0&&k)return k;
#else
 if(getrandom(&k,sizeof(k),0)==sizeof(k)&&k)return k;
#endif
 std::random_device dev;return ((U64(dev())<<32)^dev())|1;
}
double now(){return seconds();}
static sockaddr_in native(Address a){
 sockaddr_in sa{};sa.sin_family=AF_INET;sa.sin_port=htons(a.port);sa.sin_addr.s_addr=htonl(a.ip);return sa;
}
static Address readNative(const sockaddr_in& sa){return {ntohl(sa.sin_addr.s_addr),ntohs(sa.sin_port)};}
string Address::str(bool withPort)const{
 return fmt("%u.%u.%u.%u",ip>>24,(ip>>16)&255,(ip>>8)&255,ip&255)+(withPort?fmt(":%u",port):"");
}
Address Address::parse(string s,U16 fallback){
 startup();
 if(s.empty()||s.size()>180)return {};
 U16 port=fallback;
 auto i=s.rfind(':');
 if(i!=string::npos){
  string part=s.substr(i+1);s.resize(i);
  if(part.empty()||part.size()>5||part.find_first_not_of("0123456789")!=string::npos)return {};
  int n=std::atoi(part.c_str());if(n<1||n>65535)return {};port=U16(n);
 }
 if(s.empty())return {};
 if(s=="localhost")return {0x7f000001,port};
 in_addr ip{};
 if(inet_pton(AF_INET,s.c_str(),&ip)==1)return {ntohl(ip.s_addr),port};
 return {}; // Literal IPv4 only. Never resolve names for a local game.
}
static vector<std::pair<U32,U32>> interfaces(){
 startup();vector<std::pair<U32,U32>> out;
#ifdef _WIN32
 ULONG sz=16384;
 vector<U8> data(sz);
 ULONG r=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_DNS_SERVER|GAA_FLAG_INCLUDE_GATEWAYS,nullptr,(IP_ADAPTER_ADDRESSES*)data.data(),&sz);
 if(r==ERROR_BUFFER_OVERFLOW){
  data.resize(sz);r=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_DNS_SERVER|GAA_FLAG_INCLUDE_GATEWAYS,nullptr,(IP_ADAPTER_ADDRESSES*)data.data(),&sz);
 }
 if(r==NO_ERROR)for(auto it=(IP_ADAPTER_ADDRESSES*)data.data();it;it=it->Next){
  if(it->OperStatus!=IfOperStatusUp||it->IfType==IF_TYPE_SOFTWARE_LOOPBACK)continue;
  for(auto u=it->FirstUnicastAddress;u;u=u->Next){
   if(u->Address.lpSockaddr->sa_family!=AF_INET)continue;
   U32 ip=readNative(*(sockaddr_in*)u->Address.lpSockaddr).ip;
   U32 mask=(u->OnLinkPrefixLength>0&&u->OnLinkPrefixLength<32)?0xffffffffu<<(32-u->OnLinkPrefixLength):0xffffffffu;
   if(it->FirstGatewayAddress&&(it->IfType==IF_TYPE_IEEE80211||it->IfType==IF_TYPE_ETHERNET_CSMACD))out.insert(out.begin(),{ip,mask});
   else out.push_back({ip,mask});
  }
 }
#else
 ifaddrs *list=nullptr;
 if(getifaddrs(&list)==0){
  for(auto it=list;it;it=it->ifa_next)if(it->ifa_addr&&it->ifa_netmask&&it->ifa_addr->sa_family==AF_INET&&
    !(it->ifa_flags&IFF_LOOPBACK)&&(it->ifa_flags&IFF_UP)){
   out.push_back({readNative(*(sockaddr_in*)it->ifa_addr).ip,readNative(*(sockaddr_in*)it->ifa_netmask).ip});
  }
  freeifaddrs(list);
 }
#endif
 return out;
}
vector<Address> localAddresses(U16 port){
 vector<Address> result;
 for(auto [ip,mask]:interfaces()){
  if(!ip||ip>>28>=14||mask==~0u||!mask)continue;
  Address here{ip,port};
  if(std::find(result.begin(),result.end(),here)==result.end())result.push_back(here);
 }
 if(result.empty())result.push_back({0x7f000001u,port});
 return result;
}
Address localAddress(U16 port){return localAddresses(port).front();}
vector<Address> broadcasts(U16 port){
 vector<Address> dest{{0xffffffffu,port},{0x7f000001u,port}};
 for(auto [ip,mask]:interfaces())if(mask!=~0u&&mask)dest.push_back({ip|~mask,port});
 return dest;
}
// Restrict discovery and play to loopback and directly connected networks.
// Keep link-local APIPA support for a pair of PCs connected without a router.
bool localPeer(U32 ip){
 if((ip>>24)==127)return true;
 if(!ip||ip>>28>=14)return false;
 static thread_local auto nets=interfaces();
 static thread_local double next=now()+10;
 if(now()>next){nets=interfaces();next=now()+10;}
 for(auto [local,mask]:nets)if(mask&&(local&mask)==(ip&mask))return true;
 return false;
}
Channel::Channel(){startup();}
Channel::~Channel(){close();}
bool Channel::open(U16 number,U32 ip){
 close();Handle s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);if(s==Handle(-1))return false;
 fd=uintptr_t(s);
#ifdef _WIN32
 u_long nonblock=1;ioctlsocket(s,FIONBIO,&nonblock);
#else
 fcntl(s,F_SETFL,fcntl(s,F_GETFL)|O_NONBLOCK);
#endif
 int one=1,bytes=4*1024*1024;
 setsockopt(s,SOL_SOCKET,SO_BROADCAST,(const char*)&one,sizeof(one));
 setsockopt(s,SOL_SOCKET,SO_RCVBUF,(const char*)&bytes,sizeof(bytes));
 setsockopt(s,SOL_SOCKET,SO_SNDBUF,(const char*)&bytes,sizeof(bytes));
 sockaddr_in sa=native({ip,number});
 if(bind(s,(sockaddr*)&sa,sizeof(sa))){close();return false;}
 AddrLen n=sizeof(sa);getsockname(s,(sockaddr*)&sa,&n);port=ntohs(sa.sin_port);
 return true;
}
void Channel::close(){
 if(fd!=~uintptr_t(0)){
#ifdef _WIN32
  closesocket(Handle(fd));
#else
  ::close(Handle(fd));
#endif
  fd=~uintptr_t(0);
 }
 port=0;q={};
}
void Channel::send(Address dest,const Data& d){
 if(!d.good||!dest.valid()||!d.len||d.len>MTU)return;
 if(loss>0&&rng.f()<loss){dropped++;return;}
 if(delay>0||jitter>0){
  q.push({now()+max(0.,delay+rng.range(-float(jitter),float(jitter))),dest,d});return;
 }
 sendNow(dest,d);
}
void Channel::sendNow(Address dest,const Data& d){
 if(dest.ip!=0xffffffffu&&!localPeer(dest.ip))return;
 auto sa=native(dest);
 int n=int(sendto(Handle(fd),(const char*)d.buf.data(),int(d.len),0,(sockaddr*)&sa,sizeof(sa)));
 if(n>0)bytesOut+=n;
}
void Channel::flush(){
 double t=now();
 while(!q.empty()&&q.top().at<=t){sendNow(q.top().to,q.top().packet);q.pop();}
}
bool Channel::receive(Address& src,Data& d){
 sockaddr_in from{};AddrLen n=sizeof(from);
 for(int i=0;i<40;i++){
  int got=int(recvfrom(Handle(fd),(char*)d.buf.data(),MTU,0,(sockaddr*)&from,&n));
  if(got<0)return false;
  bytesIn+=got;
  d.len=size_t(got);d.begin();if(!d.good)continue;
  src=readNative(from);if(localPeer(src.ip))return true;
 }
 return false;
}
void packForecast(Data& d,const Rules& r){
 d.byte(int(r.weather));d.byte(int(r.departure)|(r.pace<<4));d.u32(U32(r.forecastStart+1));
}
bool readForecast(Data& d,Rules& r){
 int mode=d.byte(),bits=d.byte();U32 start=d.u32();
 if(!d.good||mode>=int(Weather::Count)||(bits&15)>=SKY_COUNT||(bits>>4)>2||start>60*3600+1){
  d.good=false;return false;
 }
 r.weather=Weather(mode);r.departure=Weather(bits&15);r.pace=bits>>4;r.forecastStart=int(start)-1;
 return true;
}
void packRules(Data& d,const Rules& r){
 d.byte(int(r.mode));d.byte(int(r.weather));d.byte(r.map);d.byte(r.capacity);d.byte(r.maxHumans);
 d.byte(r.roleMask);d.byte(r.bots);d.byte(r.party);d.u16(r.limit);d.u16(r.seconds);d.u32(r.seed);
}
Rules readRules(Data& d){
 Rules r;r.mode=Mode(d.byte());r.weather=Weather(d.byte());r.map=d.byte();r.capacity=d.byte();r.maxHumans=d.byte();
 r.roleMask=d.byte();r.bots=d.byte()!=0;r.party=d.byte()!=0;r.limit=d.u16();r.seconds=d.u16();r.seed=d.u32();r.normalize();return r;
}
void packKit(Data& d,const Kit& k){
 d.byte(k.role|(k.main<<2)|(k.pistol<<6));d.byte(k.scope|(k.muzzle<<2)|(k.grip<<4)|(k.mag<<6));
}
Kit readKit(Data& d){
 int a=d.byte(),b=d.byte();Kit k{U8(a&3),U8((a>>2)&15),U8((a>>6)&1),U8(b&3),U8((b>>2)&3),U8((b>>4)&3),U8((b>>6)&3)};
 k.normalize();return k;
}
void packCmd(Data& d,const Command& c){
 d.angle(c.yaw);d.angle(c.pitch);d.byte(int(c.drive*120)+128);d.byte(int(c.strafe*120)+128);d.u32(c.buttons);d.u32(c.pressed);
}
Command readCmd(Data& d){
 Command c;c.yaw=d.angle();c.pitch=d.angle();c.drive=(d.byte()-128)/120.f;c.strafe=(d.byte()-128)/120.f;
 c.buttons=d.u32();c.pressed=d.u32();c.clampInput();return c;
}
void packChange(Data& d,const Change& c){
 d.u32(U32(c.id));
 U8 type=c.state.missing?1:0;if(c.state.open)type|=2;
 d.byte(type);d.byte(c.state.hp);
 if(type&1)d.u64(c.state.missing);
}
Change readChange(Data& d){
 int i=int32_t(d.u32());U8 t=d.byte();U8 hp=d.byte();
 return {i,{t&1?d.u64():0,hp,U8((t>>1)&1)}};
}
} // tf::net

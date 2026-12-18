#include "session.hpp"
#include <stdexcept>
#include <charconv>
namespace tf::net {
// Single-block SHA-256 of the room nonce and the optional lobby password.
// This is a join check for a private game. The datagrams do not provide transport encryption.
U64 passwordKey(std::string_view pass,U64 nonce){
 if(pass.empty())return 0;
 constexpr U32 k[64]={
 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
 0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
 0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
 0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
 0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
 0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
 0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
 0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
 U8 block[64]={};int n=8+min(40,int(pass.size()));
 std::memcpy(block,&nonce,8);std::memcpy(block+8,pass.data(),n-8);
 block[n]=128;block[62]=U8(n>>5);block[63]=U8(n*8);
 U32 w[64]={};
 for(int i=0;i<16;i++)for(int j=0;j<4;j++)w[i]=(w[i]<<8)|block[i*4+j];
 for(int i=16;i<64;i++){
  U32 u=w[i-15],v=w[i-2];
  w[i]=w[i-16]+(std::rotr(u,7)^std::rotr(u,18)^(u>>3))+w[i-7]+(std::rotr(v,17)^std::rotr(v,19)^(v>>10));
 }
 U32 a=0x6a09e667,b=0xbb67ae85,c=0x3c6ef372,d=0xa54ff53a,e=0x510e527f,f=0x9b05688c,g=0x1f83d9ab,h=0x5be0cd19;
 for(int i=0;i<64;i++){
  U32 t=h+(std::rotr(e,6)^std::rotr(e,11)^std::rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
  U32 u=(std::rotr(a,2)^std::rotr(a,13)^std::rotr(a,22))+((a&b)^(a&c)^(b&c));
  h=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+u;
 }
 return (U64(a+0x6a09e667u)<<32)|(b+0xbb67ae85u);
}
string reasonString(Reason r){
 switch(r){
  case None:return "";
  case Version:return "版本不一致，请使用同一版本";
  case Password:return "房间密码不正确";
  case Full:return "房间已满";
  case Timeout:return "连接超时，未能重新加入";
  case Left:return "已离开对局";
  case Closed:return "房主已关闭房间";
  case Invalid:return "请输入同一局域网内的 IPv4 地址";
  case WrongMap:return "地图版本不一致";
  case NotFound:return "没有找到局域网房间";
  case Transport:return "无法打开网络端口";
  case Busy:return "请求过于频繁";
 }
 return "连接中断";
}
} // tf::net

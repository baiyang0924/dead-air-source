#include "session.hpp"
namespace tf::net {
void Browser::scan(vector<Address> extras,bool lan){
 if(!io.port&&!io.open())return;
 key=randomKey();targets.clear();rows.clear();sent.fill(0);round=0;next=0;running=true;
 if(lan){
  auto addresses=broadcasts(ROOM_PORT);
  for(int p=ROOM_PORT;p<=ROOM_PORT+4;p++)for(auto a:addresses){
   a.port=U16(p);if(std::find(targets.begin(),targets.end(),a)==targets.end())targets.push_back(a);
  }
 }
 for(auto a:extras)if(a.valid()&&std::find(targets.begin(),targets.end(),a)==targets.end())targets.push_back(a);
}
void Browser::tick(){
 if(!io.port)return;double t=now();io.flush();
 if(running&&t>=next){
  if(round<int(sent.size())){
   sent[round]=t;Data d(Query);d.u64(key);d.byte(round);d.u32(PROTOCOL);
   if(round==0||round==5)for(auto a:targets)io.send(a,d);
   else for(auto& r:rows)io.send(r.dest,d);
   for(auto& row:rows)row.line.sent++;
   round++;next=t+.14;
  }else if(t-next>.5)running=false;
 }
 Address from;Data d;
 while(io.receive(from,d)){
  if(d.type()!=Advert||d.u64()!=key)continue;
  int seq=d.byte();if(seq>=round||seq>=int(sent.size()))continue;
  U32 version=d.u32();int users=d.byte();bool locked=d.byte()!=0;Rules rules=readRules(d);string title=d.str(MAX_ROOM_NAME);U64 room=version==PROTOCOL?d.u64():0;
  if(!d.good)continue;
  auto it=std::find_if(rows.begin(),rows.end(),[&](auto& r){return (room&&r.listing==room)||r.dest==from;});
  if(it==rows.end()){
   if(rows.size()>=120)continue;
   rows.push_back({});it=rows.end()-1;it->dest=from;it->line.sent=1;
  }
  it->listing=room;
  if((it->dest.ip>>24)==127&&(from.ip>>24)!=127)it->dest=from;
  if(it->mask&(1u<<seq))continue;
  it->mask|=1u<<seq;it->lastSeen=t;it->line.sample((t-sent[seq])*1000);
  it->title=title;it->users=users;it->locked=locked;it->rules=rules;it->compatible=version==PROTOCOL;
 }
 // Keep rows stable while a player is moving the pointer to a room.
}
} // tf::net

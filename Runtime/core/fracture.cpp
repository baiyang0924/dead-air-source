#include "world.hpp"
namespace tf {
float resistance(Mat m){
 constexpr float hp[]={84,138,5,26,210,48,17,42,166,12};
 return hp[int(m)];
}
void World::topple(int id,V dir,U32 seed,float strength){
 auto& p=parts[id];if(!fixture(id)||!p.live())return;
 if(dir.flat2()<.0001f)dir=forward(noise(seed)*TAU);
 state(id,{p.full(),0,0},true);
 V at={p.c.x,p.lo().y,p.c.z};
 effects.push_back({FixtureFX,at,dir.xz().unit(),seed,id,int(p.style),strength});
}
int World::mow(const Footprint& body,V motion,U32 seed){
 // Sweep everything touched by the footprint before testing rigid geometry.
 // Repeat references in the spatial grid are harmless after the first change.
 Footprint sweep=body;sweep.h.y+=.11f;sweep.c.y-=.11f;
 int count=0;
 nearBox(sweep.bounds(),[&](int id){
  if(!fixture(id))return;
  const auto& q=parts[id];
  if(!q.live()||!sweep.overlap(q))return;
  V dir=motion.xz().unit();
  if(q.kind==Kind::Tree){
   // Fend the crown out of the lane on the side of contact. Use the same
   // impulse in every client, including observers of another driver's car.
   V normal=right(dir.yaw());
   float side=dot(q.c-body.c,normal)>=0?1.f:-1.f;
   dir=dir*.27f+normal*side;
  }
  topple(id,dir,scramble(seed^U32(id)),clamp(motion.flat()*.1f,.52f,2.4f));
  count++;
 });
 return count;
}
bool World::impact(int id,V pos,float amount,U32 seed,bool splash,float radius,V dir){
 if(id<0||id>=int(parts.size()))return false;
 auto& p=parts[id];if(!p.live()||amount<.15f)return false;
 if(fixture(id)){
  float limit=p.kind==Kind::Tree?96.f:p.kind==Kind::Shrub?6.f:p.kind==Kind::Lamp?85.f:48.f;
  if(splash&&amount>limit){topple(id,dir,seed,clamp(amount/160,.48f,2.4f));return true;}
  if(!splash&&p.kind!=Kind::Shrub)effects.push_back({Impact,pos,dir,seed,id,int(p.mat),.6f});
  return false;
 }
 auto s=p.state;
 float hp=resistance(p.mat);
 if(p.support())hp*=1.5f;
 if(p.kind==Kind::Car)hp*=.68f;
 if(p.kind==Kind::Lamp||p.kind==Kind::Fence||p.kind==Kind::Rail)hp*=.32f;
 if(p.kind==Kind::Column||p.kind==Kind::Pier)hp*=1.08f;
 if(p.kind==Kind::Stair)hp*=.75f;
 if((!splash||p.kind==Kind::Pane)&&effects.size()<1024)effects.push_back(
   {p.mat==Mat::Glass?Shatter:Impact,pos,dir,seed,id,int(p.mat),clamp(amount/50,.15f,2.5f)});
 float level=amount/hp;
 int loss=clamp(int(level*255),1,5000);
 if(loss<s.hp){
  s.hp=U8(s.hp-loss);state(id,s,true);return false;
 }
 s.missing=p.full();s.hp=0;
 if(id<cellCount&&p.mat!=Mat::Glass){
  effects.push_back({Fall,p.c,p.h,seed,id,int(p.mat),clamp(p.h.x*p.h.y*p.h.z*8,.2f,3.f)});
  if((seed%4)==0||!splash) release(id,seed);
 }
 state(id,s,true);
 return true;
}
void World::explode(V pos,float radius,float power,U32 seed,V dir,bool dig,int source){
 nBlast++;effects.push_back({Blast,pos,dir,seed,0,source,radius});
 struct Imp{int id;V p;float amount,r;};
 vector<Imp> hits;
 for(int id:unique({pos,{radius,radius,radius}})){
  auto& p=parts[id];if(!p.live())continue;
  V target=p.nearest(pos);float minDist=(target-pos).len();
  if(p.state.missing){
   minDist=1e7f;fragments(id,[&](Box b){
    V q=b.nearest(pos);float d=(q-pos).len();if(d<minDist){minDist=d;target=q;}
   });
  }
  if(minDist>=radius)continue;
  float falloff=sat(1-minDist/radius),shield=1;
  V ray=(target-pos).unit();
  if(minDist>.22f){
   Ray h=cast(pos,ray,minDist-.05f,id,false);
   if(h.id>=0){
    Mat m=parts[h.id].mat;
    shield=m==Mat::Glass?.85f:m==Mat::Wood||m==Mat::Plant?.61f:m==Mat::Plaster?.42f:(minDist<2.65f?.72f:.245f);
   }
  }
  float directional=dir.len2()>.3f?.88f+.22f*dot(ray,dir):1.f;
  float amount=power*falloff*(.74f+.26f*falloff)*shield*directional;
  hits.push_back({id,target,amount,radius*std::sqrt(falloff*shield)});
 }
 for(auto h:hits)impact(h.id,h.p,h.amount,seed+scramble(h.id),true,h.r,fixture(h.id)?(parts[h.id].c-pos).unit():dir);
 // Roads and the original terrain keep the same elevation throughout a round.
 (void)dig;
}
} // tf

#include "common.hpp"
int main(){
 loadWorld();
 auto sim=std::make_unique<Sim>();auto& s=*sim;auto& n=s.nav;bool good=true;
 for(int mode=0;mode<3;mode++)for(int zone=0;zone<3;zone++){
  Rules r;r.map=zone;r.mode=Mode(mode);
  s.start(r,-1);
  int team=0,bad=0;
  for(auto& p:s.points)if(p.enabled)team++;
  if(team!=(mode==0?FLAGS:mode==1?1:0))good=false;
  float nearest=1e5f;
  for(int a=0;a<r.pointCount();a++){
   auto& f=s.points[a];
   for(int b=0;b<a;b++)nearest=min(nearest,(f.p-s.points[b].p).flat());
   if(!s.world.free(f.p)||f.p.y<-.32f){printf("wet or blocked %d, %d, %c  %s\n",mode,zone,'A'+a,coord(f.p).c_str());good=false;}
  }
  if(mode==0&&nearest<110.f)good=false;
  printf("mode %d map %d shortest gap %.1fm. Nearest connected grid cells in metres\n",mode,zone,nearest);
  for(bool car:{false,true}){
   vector<int> region(Nav::N,-1),q;
   for(int i=0;i<Nav::N;i++){
    if(!n.open(i,car)||region[i]>=0)continue;
    q.clear();q.push_back(i);region[i]=i;
    for(int k=0;k<int(q.size());k++)for(int step:{1,-1,Nav::NX,-Nav::NX}){
     int j=q[k]+step;
     if(n.open(j,car)&&region[j]<0){region[j]=i;q.push_back(j);}
    }
   }
   float distances[2]={};
   for(int side=0;side<2;side++){
    auto home=s.world.bases[side];int base=n.nearest(n.idx(home),car);
    printf(" %s %d",car?"car":"foot",side);
    for(int a=0;a<r.pointCount();a++){
     V at=s.points[a].p;int id=n.idx(at);
     float best=999;
     for(int dx=-24;dx<=24;dx++)for(int dz=-24;dz<=24;dz++){
      int j=id+dx+dz*Nav::NX;
      if(j>=0&&j<Nav::N&&base>=0&&region[j]==region[base])best=min(best,(at-n.pos(j)).flat());
     }
     if((!car&&best>5.f)||(mode==0&&car&&best>OBJECTIVE_RADIUS)){bad++;good=false;}
     auto path=n.find(home,at,car);
     float d=path.empty()?999:(path.back()-at).flat();
     if(mode==0&&d>OBJECTIVE_RADIUS)good=false;
     V prev=home;
     for(auto step:path){distances[side]+=(step-prev).flat();prev=step;}
     distances[side]+=(prev-at).flat();
     printf(" %c=%.0f%s",'A'+a,best,d>OBJECTIVE_RADIUS?"!":"");
    }
    printf("\n");
   }
   if(mode==0&&!car){
    float gap=std::abs(distances[0]-distances[1])/FLAGS;
    printf(" Mean route length by foot %.1fm vs %.1fm (gap %.1fm)\n",distances[0]/FLAGS,distances[1]/FLAGS,gap);
    if(gap>30.f)good=false;
   }
  }
 }
 check(good,"objectives reachable");
}

#include "../Runtime/field_file.hpp"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <unordered_map>
#include <memory>
#include <array>
#include <vector>
#include <cstring>
using namespace atlas;
namespace {
struct Pt {
    float e,n,h;
    float &operator[](int i){return i==0?e:i==1?n:h;}
    Pt operator-(Pt b) const {return {e-b.e,n-b.n,h-b.h};}
    Pt operator+(Pt b) const {return {e+b.e,n+b.n,h+b.h};}
    Pt operator*(float k)const{return {e*k,n*k,h*k};}
    Pt cross(Pt b)const{return {n*b.h-h*b.n,h*b.e-e*b.h,e*b.n-n*b.e};}
    float norm()const{return std::sqrt(e*e+n*n+h*h);}
};
struct Rect {
    float lo[3]={2,2,2},hi[3]={-1,-1,-1};
    void add(Pt p) {
        for(int d=0;d<3;d++){lo[d]=std::min(lo[d],p[d]);hi[d]=std::max(hi[d],p[d]);}
    }
    Bounds toBox()const{
        Bounds b;
        for(int d=0;d<3;d++){
            int l=std::clamp(int(std::floor(lo[d]*(255/SIDE))),0,250),r=std::clamp(int(std::ceil(hi[d]*(255/SIDE))),5,255);
            if(r-l<5){l=std::max(0,(l+r-5)/2);r=l+5;}
            b.lo[d]=uint8_t(l);b.hi[d]=uint8_t(r);
        }
        return b;
    }
};
struct Bin{
    Rect r;float biggest=0,flat=0,wall=0;int label=0,material=0,flags=0;
    std::unique_ptr<std::array<Rect,16>> sub;
};
std::unordered_map<int,Bin> bins;
std::vector<int16_t> level(GX*GZ,-2200);
std::vector<uint8_t> ground(GX*GZ,0);
void terrain(Pt a,Pt b,Pt c,int kind){
    int x0=std::max(0,int(std::ceil((std::min({a.e,b.e,c.e})+416)*2)));
    int x1=std::min(GX-1,int(std::floor((std::max({a.e,b.e,c.e})+416)*2)));
    int z0=std::max(0,int(std::ceil((std::min({a.n,b.n,c.n})+64)*2)));
    int z1=std::min(GZ-1,int(std::floor((std::max({a.n,b.n,c.n})+64)*2)));
    Pt u=b-a,v=c-a;float det=u.e*v.n-u.n*v.e;
    if(std::abs(det)<1e-8f)return;
    for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
        float e=x*.5f-416-a.e,n=z*.5f-64-a.n,r=(e*v.n-n*v.e)/det,s=(u.e*n-u.n*e)/det;
        if(r<-.00001f||s<-.00001f||r+s>1.00001f)continue;
        auto y=int16_t(std::round((a.h+r*u.h+s*v.h)*1000));
        auto index=z*GX+x;
        if(y>=level[index]){level[index]=y;ground[index]=uint8_t(kind);}
    }
}
int clip(Pt* p,int n,Pt* q,int k,float plane,float sign){
    if(n==0)return 0;
    int m=0;Pt a=p[n-1];float da=(a[k]-plane)*sign;
    for(int i=0;i<n;i++){
        Pt b=p[i];float db=(b[k]-plane)*sign;
        if((da<0)!=(db<0))q[m++]=a+(b-a)*(da/(da-db));
        if(db>=0)q[m++]=b;
        a=b;da=db;
    }
    return m;
}
void raster(Pt* p,int n,int axis,int idx,Pt origin,int label,int mat,int flags,bool flat){
    if(n<3)return;
    if(axis<3){
        constexpr int dim[]={W,H,D}, stride[]={1,W,W*H};
        float mn=p[0][axis],mx=mn;
        for(int i=1;i<n;i++){mn=std::min(mn,p[i][axis]);mx=std::max(mx,p[i][axis]);}
        int l=std::max(0,int(std::floor((mn-origin[axis])/SIDE)));
        int r=std::min(dim[axis]-1,int(std::floor((mx-origin[axis])/SIDE)));
        if(l>r)return;
        if(l==r){origin[axis]+=l*SIDE;raster(p,n,axis+1,idx+l*stride[axis],origin,label,mat,flags,flat);return;}
        for(int j=l;j<=r;j++){
            Pt a[16],b[16],off=origin;off[axis]+=j*SIDE;
            int m=clip(p,n,a,axis,off[axis],1);
            m=clip(a,m,b,axis,off[axis]+SIDE,-1);
            raster(b,m,axis+1,idx+j*stride[axis],off,label,mat,flags,flat);
        }
        return;
    }
    float area=0;
    for(int i=2;i<n;i++)area+=(p[i-1]-p[0]).cross(p[i]-p[0]).norm();
    if(area<=.00000001f)return;
    auto& bin=bins[idx];
    Pt loc[16];
    for(int i=0;i<n;i++){loc[i]=p[i]-origin;bin.r.add(loc[i]);}
    float weight=area*((flags&1)?1:.3f);
    if(weight>bin.biggest||(!bin.label&&label)){
        bin.label=label;bin.material=mat;bin.biggest=weight;
    }
    if(flat)bin.flat+=weight;else bin.wall+=weight;
    bin.flags|=flags;
    if(flags&2){
        if(!bin.sub)bin.sub=std::make_unique<std::array<Rect,16>>();
        for(int x=0;x<4;x++){
            Pt a[20],b[20];int m=clip(loc,n,a,0,x*SIDE/4,1);m=clip(a,m,b,0,(x+1)*SIDE/4,-1);
            if(!m)continue;
            for(int z=0;z<4;z++){
                Pt c[20],d[20];
                int k=clip(b,m,c,1,z*SIDE/4,1);k=clip(c,k,d,1,(z+1)*SIDE/4,-1);
                for(int i=0;i<k;i++)(*bin.sub)[z*4+x].add(d[i]);
            }
        }
    }
}
}
extern "C" __declspec(dllexport) void stamp(Pt* points,uint32_t* faces,uint32_t* slots,int n,int* materials,int label,int flags,int gr){
    for(int i=0;i<n;i++){
        Pt a=points[faces[i*3]],b=points[faces[i*3+1]],c=points[faces[i*3+2]];
        if(gr>=0){terrain(a,b,c,gr);continue;}
        Pt p[]={a,b,c},v=(b-a).cross(c-a);
        raster(p,3,0,0,{OFFX,OFFN,OFFH},label,materials[slots[i]],flags,std::abs(v.h)>.78f*v.norm());
    }
}
extern "C" __declspec(dllexport) int writeAtlas(const char* name,const char* raw,int count){
    std::vector<int> sorted;
    sorted.reserve(bins.size());
    for(auto& [idx,b]:bins)sorted.push_back(idx);
    std::sort(sorted.begin(),sorted.end());
    std::vector<Bounds> detail;
    std::vector<Cell> cells;
    for(int idx:sorted){
        auto& b=bins[idx];
        Cell c={uint32_t(idx),b.r.toBox(),uint16_t(b.label),uint8_t(b.material),uint8_t(b.wall>b.flat*.45f?0:4),0,uint8_t(b.flags)};
        if(c.material==2)c.kind=1;
        if(b.sub){
            float hi=-1,lo=5;
            for(auto& r:*b.sub)if(r.lo[0]<2){hi=std::max(hi,r.hi[2]);lo=std::min(lo,r.hi[2]);}
            if(hi-lo>.033f)for(auto& r:*b.sub)if(r.lo[0]<2){detail.push_back(r.toBox());c.details++;}
        }
        cells.push_back(c);
    }
    Header header{MAGIC,uint32_t(cells.size()),uint32_t(detail.size()),uint32_t(count)};
    FILE* f=nullptr;fopen_s(&f,name,"wb");
    if(!f)return -1;
    fwrite(&header,sizeof(header),1,f);
    fwrite(raw,sizeof(Label),count,f);
    fwrite(level.data(),2,level.size(),f);
    fwrite(ground.data(),1,ground.size(),f);
    fwrite(cells.data(),sizeof(Cell),cells.size(),f);
    fwrite(detail.data(),sizeof(Bounds),detail.size(),f);
    return fclose(f)?-1:int(cells.size());
}


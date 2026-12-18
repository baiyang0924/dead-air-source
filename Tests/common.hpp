#pragma once
#include "session.hpp"
#include <iostream>
using namespace tf;
inline vector<U8> readfile(std::string name){
 std::ifstream f("Game/Content/FieldData/"+name,std::ios::binary);
 if(!f)throw std::runtime_error("Missing "+name);
 return vector<U8>(std::istreambuf_iterator<char>(f),{});
}
void check(bool truth,const char* why){if(!truth){fprintf(stderr,"FAIL %s\n",why);std::exit(2);}}
inline void loadWorld(){
 auto a=readfile("atlas.tfq"),b=readfile("grove.tfq");
 check(World::installAtlas(a.data(),a.size(),b.data(),b.size()),"load");
}
inline V position(float x,float z,float h=0){return {x-32,h,z-256};}
inline std::string coord(V p){return fmt("(%.1f,%.1f,%.2f)",p.x+32,p.z+256,p.y);}


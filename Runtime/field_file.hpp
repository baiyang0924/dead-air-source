#pragma once
#include <cstdint>
namespace atlas {
// ZQB east, north, altitude. Simulation east-32, altitude, north-256. Unreal east,-north,altitude.
constexpr int W=720,H=512,D=64,TS=8,TW=W*TS,TH=H*TS;
constexpr float OFFX=-418.f,OFFN=-64.f,OFFH=-5.41f,SIDE=1.25f;
constexpr int GX=1793,GZ=1281;
constexpr uint32_t MAGIC=0x34515a54;
inline int pixel(uint32_t key){
    const int i=key%W,j=(key/W)%H,k=key/(W*H);
    return i+(k%8)*W+(j+(k/8)*H)*TW;
}
struct Header {uint32_t magic,nCells,nDetail,nLabels;};
struct Bounds{uint8_t lo[3],hi[3];};
struct Cell {uint32_t key; Bounds box;uint16_t building;uint8_t material,kind,details,flags;};
static_assert(sizeof(Cell)==16);
constexpr uint32_t FIXTURE_MAGIC=0x3246475a;
enum class FixtureType:uint32_t { Tree, Shrub, Board, Rail, Fence, Post, Street, Sport };
struct FixtureHeader {uint32_t magic,count;};
struct Fixture {float center[3],half[3];FixtureType type;};
static_assert(sizeof(Fixture)==28);
struct Label {char name[56];};
}

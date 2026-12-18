#pragma once
#include "base.hpp"
namespace tf {
// Both peers reconstruct the weather front from the authoritative match tick.
// This stream never advances combat RNG and is independent of rendering speed.
enum class Weather:U8 {
 Clear,Morning,Afternoon,Overcast,Sunset,Snow,Moon,Mist,Rain,AfterRain,Mixed,Showers,Count
};
inline constexpr int SKY_COUNT=int(Weather::Mixed);
struct SkyState {
 Weather current=Weather::Clear,previous=Weather::Clear;
 int begin=0,end=0;
 int blendTicks()const{
  if(previous==current)return 0;
  if(current==Weather::Rain)return 4*60;
  if(current==Weather::Moon||previous==Weather::Moon)return 12*60;
  return 8*60;
 }
};
inline SkyState skyAt(Weather rule,U32 seed,int tick,int pace=1,Weather first=Weather::Clear){
 using W=Weather;
 if(int(rule)<SKY_COUNT)return {rule,rule,0,0};
 // Each row describes plausible successors, with repeats to bias probabilities.
 // Rain always gives way to damp sunlight. Snow thaws through cloud or mist.
 static constexpr W choices[SKY_COUNT][8]={
  {W::Overcast,W::Rain,W::Afternoon,W::Mist,W::Rain,W::Overcast,W::Afternoon,W::Rain},
  {W::Clear,W::Mist,W::Clear,W::Overcast,W::Mist,W::Clear,W::Afternoon,W::Overcast},
  {W::Clear,W::Rain,W::Overcast,W::Sunset,W::Overcast,W::Sunset,W::Sunset,W::Rain},
  {W::Rain,W::Snow,W::Mist,W::Rain,W::Snow,W::Clear,W::Afternoon,W::Snow},
  {W::Moon,W::Moon,W::Overcast,W::Mist,W::Moon,W::Moon,W::Moon,W::Overcast},
  {W::Overcast,W::Mist,W::Morning,W::Overcast,W::Mist,W::Overcast,W::Mist,W::Overcast},
  {W::Mist,W::Morning,W::Morning,W::Mist,W::Morning,W::Mist,W::Morning,W::Morning},
  {W::Morning,W::Snow,W::Clear,W::Overcast,W::Morning,W::Snow,W::Overcast,W::Clear},
  {W::AfterRain,W::AfterRain,W::AfterRain,W::AfterRain,W::AfterRain,W::AfterRain,W::AfterRain,W::AfterRain},
  {W::Clear,W::Afternoon,W::Sunset,W::Clear,W::Afternoon,W::Sunset,W::Afternoon,W::Overcast}
 };
 tick=clamp(tick,0,60*3600);
 SkyState state{first,first};
 for(U32 n=1;;++n){
  U32 v=scramble(seed+n*0x9e3779b9u);
  int seconds=state.current==W::Rain?38+int(v%25):state.current==W::AfterRain?49+int(v%37):43+int(v%45);
  // Short matches can use half-length intervals. Do not speed up the
  // actual crossfade, or the recovery of rain-darkened surfaces.
  seconds=pace==0?seconds*2:pace==2?seconds/2:seconds;
  state.end=state.begin+60*seconds;
  if(tick<state.end)return state;
  W after;
  if(rule==W::Showers)after=state.current==W::Clear?W::Rain:state.current==W::Rain?W::AfterRain:W::Clear;
  else{
   unsigned index=(v>>16)&7u;
   const auto& row=choices[int(state.current)];
   after=row[index];
   // Suppress back-and-forth flicker where another transition is available.
   for(int k=1;k<8&&after==state.previous;++k)after=row[(index+k)&7u];
  }
  state={after,state.current,state.end,0};
 }
}
} // tf

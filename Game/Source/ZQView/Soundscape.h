#pragma once
#include "CoreMinimal.h"

namespace ZQ
{
    // Original stereo synthesis. The same generator is used for the film soundtrack.
    struct Listener
    {
        float Air=0,Leaves=0,Wildlife=0,Brook=0,Road=0,Inside=0,Master=0;
        float Rain=0,Drips=0,Crickets=0;
    };
    struct AmbienceMix
    {
        static constexpr int32 Hz=32000;
        uint32 Seed=121351u;
        float Noise()
        {
            Seed^=Seed<<13;Seed^=Seed>>17;Seed^=Seed<<5;
            return (float(int32(Seed))/2147483648.f);
        }
        float Range(float A,float B){return A+(Noise()+1.f)*.5f*(B-A);}
        struct Channel
        {
            float Wind0=0,Wind1=0,Wind2=0,Wind3=0,Air0=0,Air1=0,Floor=0;
            int32 NextTap=0;
            float Tap=0,TapDecay=0;
        };
        Channel Sides[2];
        Listener Input,State;
        float Time=0;
        int64 Samples=0;
        float ChirpPhase=0,ChirpRate=0,ChirpBase=2100,ChirpRun=0,ChirpDur=.16f,BirdAmp=.016f,BirdPan=.5f;
        int32 ChirpsLeft=0,NextChirp=Hz*2;
        float Spritz=0,Plink=0,Bubble=0,BubbleRate=770,WetPan=0;
        int32 NextPlink=Hz/4;
        float Low=0,Mid=0,High=0,StepRelative=0,StepTime=50,StepPower=0,StepPitch=.97f;
        float Soft=0,StepPan=.20f;
        float ChirpYaw=0,PhaseStart=.0f;
        float Wind=0,Leaf=0,Transit=0,Slip=0;
        bool Dawn=false,OnSnow=false,SnowStep=false;
        float Crunch=0;
        int32 PulsesLeft=0,NextPulse=0;
        float TrillHz=0,TrillPan=0,TrillAge=0,TrillLength=0,TrillLevel=0;
        int32 NextDrop=0;
        float DropHz=0,DropPan=0,DropAge=0,DropLevel=0;
        float InsectCall();
        float Runoff();
        void UpdateSources(FVector P,int Daylight,float Volume,bool Attenuate,float Shelter=-1.f);
        void Footfall(FVector P,float Speed);
        void Render(int16* Interleaved,int Frames);
    };
}

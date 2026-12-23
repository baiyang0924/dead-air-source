#include "Soundscape.h"
#include "NoelCampus.h"
#include "Promenade.h"
#include "FieldScene.h"
#include "Places.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"

void ZQ::AmbienceMix::UpdateSources(FVector P,int Daylight,float Volume,bool Attenuate,float Shelter)
{
    // Metric distances in the same local frame as the river bends.
    static const FVector2D Banks[]={
        {-117,-33},{-114.6,50},{-115.6,145},{-111,189},{-124,218},{-145,231},{-216,234},
        {-264,234},{-291,238},{-323,269},{-350,293},{-391,274}
    };
    const FVector2D L(P.X,P.Y);
    double Water=1000;
    for(int I=1;I<int(UE_ARRAY_COUNT(Banks));I++){
        const auto D=Banks[I]-Banks[I-1];
        const auto K=FMath::Clamp(FVector2D::DotProduct(L-Banks[I-1],D)/D.SizeSquared(),0.,1.);
        Water=FMath::Min(Water,(L-(Banks[I-1]+D*K)).Size());
    }
    auto Near=[](double D,double Full,double Far){return float(1.-FMath::SmoothStep(Full,Far,D));};
    const float Ground=Near(P.Z,4.,85.);
    const bool Sports=P.Z<17.7&&P.X>73.6&&P.X<134.9&&P.Y>301.5&&P.Y<408.9;
    const bool Refectory=P.Z<4.8&&P.X<-171.65&&P.X>-200.7&&FMath::Abs(P.Y-269.39)<24.65;
    const bool Plaza=P.Z<5.26&&P.X>295.8&&P.X<335.95&&P.Y>206.16&&P.Y<230.61;
    const bool Study=P.Z<8.34&&P.X>118.6&&P.X<144.1&&P.Y>83.48&&P.Y<100.161;
    const float Room=Shelter>=0.f?Shelter:Sports||Refectory||Plaza||Study||(P.Z<19.5&&P.X>153&&P.X<223&&P.Y>203&&P.Y<260)?1.f:0.f;
    const float TreeRow=Near(FMath::Abs(P.X)-15,10.,30.)*Near(FMath::Abs(P.Y-95.),78.,106.);
    const float Open=1.f-.9f*Room;
    const float Trees=.39f+.61f*FMath::Max(TreeRow,Near(Water,11,31));
    Input.Wildlife=Ground*Open*(Daylight==4?.29f:Daylight==3?.34f:Daylight==1?1.f:.77f)*(.5f+.5f*Trees);
    Input.Air=Open*(.63f+.44f*(1.f-Ground))*(Daylight==3?1.31f:1.f);
    Input.Leaves=Ground*Trees*Open*(Daylight==3?1.22f:.86f);
    const float Pond=Near(FMath::Sqrt(FMath::Square(P.X-195.)+FMath::Square(P.Y-332.)),32.,61.)*.57f;
    Input.Brook=Sports&&P.Y>374.?.51f:Ground*Open*FMath::Max(Pond,Near(Water,6.6,19.));
    Input.Inside=Room;
    Input.Road=Near(FMath::Abs(P.Y+38.),2.,164.)*Open*Ground;
    Input.Master=FMath::Clamp(Volume,0.f,1.f)*(Attenuate?.56f:1.f);

    // Existing film presets retain their original levels and random sequence.
    Input.Rain=Input.Drips=Input.Crickets=0;
    OnSnow=Daylight==ZQ::Snow&&Room==0.f;
    if(!Dawn&&Daylight==ZQ::Mist&&(ChirpRate==0.f||ChirpRun>=ChirpDur))
        NextChirp=FMath::Min(NextChirp,Hz/2);
    Dawn=Daylight==ZQ::Mist;
    switch(Daylight){
    case ZQ::Snow: // Fresh snow muffles traffic and foliage.
        Input.Wildlife*=.06f;Input.Leaves*=.12f;Input.Road*=.23f;
        Input.Air*=.59f;Input.Brook*=.41f;
        break;
    case ZQ::Moonlight: // Camphor avenue, river bends and the lake edge.
        Input.Wildlife=0;Input.Road*=.31f;Input.Air*=.64f;Input.Leaves*=.54f;
        Input.Crickets=Ground*(1.f-Room)*FMath::Max3(TreeRow,Near(Water,9.,35.),Pond*1.6f);
        break;
    case ZQ::Mist:
        Input.Wildlife*=1.34f;Input.Air*=.57f;Input.Leaves*=.46f;Input.Road*=.38f;
        break;
    case ZQ::Rain:
        Input.Wildlife=0;Input.Air*=1.18f;
        Input.Rain=(.52f+.48f*Ground)*(1.f-.78f*Room);
        Input.Drips=Ground*Open*(.31f+.34f*Trees);
        break;
    case ZQ::AfterRain:
        Input.Leaves*=.67f;
        Input.Drips=Ground*Open*Trees;
        break;
    }
}
void ZQ::AmbienceMix::Footfall(FVector P,float Speed)
{
    Soft=(FMath::Abs(P.X)<16.22&&P.Y>11&&P.Y<172)||(P.X< -27.&&P.X>-97.&&P.Y>287.&&P.Y<393.)?.96f:.04f;
    StepPower=FMath::Clamp(Speed/270.f,.19f,1.3f)*Range(.74f,1.16f);
    StepTime=0;StepPitch=Range(.88f,1.21f);StepPan=-StepPan;
    Low=Mid=High=Slip=0;
    SnowStep=OnSnow;Crunch=0;
}
float ZQ::AmbienceMix::InsectCall()
{
    if(State.Crickets<.0001f)return 0;
    // One position and carrier per burst, with several short wing strokes.
    if(--NextPulse<=0){
        if(PulsesLeft==0){
            PulsesLeft=int(Range(3.f,6.99f));
            TrillHz=Range(3450.f,4580.f);TrillPan=Range(-.83f,.83f);
            TrillLevel=Range(.0038f,.0107f);
        }
        TrillLength=Range(.014f,.024f);TrillAge=0;
        NextPulse=int(Hz*(--PulsesLeft?Range(.032f,.051f):Range(.43f,2.37f)));
    }
    if(TrillAge>=TrillLength)return 0;
    const float U=TrillAge/TrillLength;
    const float Env=FMath::Sin(UE_PI*U);
    const float Phase=2.f*UE_PI*TrillHz*TrillAge*(1.f-.014f*U);
    TrillAge+=1.f/Hz;
    return State.Crickets*TrillLevel*Env*Env*FMath::Sin(Phase);
}
float ZQ::AmbienceMix::Runoff()
{
    if(State.Drips<.0001f)return 0;
    // A drop strikes a wet leaf or puddle, followed by a rising resonance.
    if(--NextDrop<=0){
        DropHz=Range(620.f,2170.f);DropPan=Range(-.81f,.81f);
        DropAge=0;DropLevel=Range(.009f,.037f);
        NextDrop=int(Hz*(State.Rain>.1f?Range(.081f,.37f):Range(.19f,1.57f)));
    }
    if(DropAge>.077f)return 0;
    const float Phase=2.f*UE_PI*DropHz*DropAge*(1.f+2.1f*DropAge);
    const float Impact=FMath::Exp(-DropAge*336.f)*Noise();
    const float Note=FMath::Sin(Phase)+.19f*FMath::Sin(1.74f*Phase);
    const float Env=FMath::Min(1.f,DropAge*880.f)*FMath::Exp(-DropAge*74.f);
    DropAge+=1.f/Hz;
    return State.Drips*DropLevel*(Impact+Note*Env);
}
void ZQ::AmbienceMix::Render(int16* Out,int Frames)
{
    constexpr float Pi2=2*UE_PI, Dt=1.f/Hz;
    auto LP=[](float& Acc,float Amp,float Rate){Acc+=(Amp-Acc)*Rate;return Acc;};
    auto Ramp=[](float& V,float Target,float Rate){V+=(Target-V)*Rate;};
    for(int Frame=0;Frame<Frames;Frame++,++Samples){
        Time=float(Samples*double(Dt));
        if((Samples&127)==0){
            Ramp(State.Master,Input.Master,.112f);
            Ramp(State.Air,Input.Air,.013f);Ramp(State.Leaves,Input.Leaves,.013f);
            Ramp(State.Wildlife,Input.Wildlife,.02f);Ramp(State.Brook,Input.Brook,.018f);
            Ramp(State.Road,Input.Road,.012f);Ramp(State.Inside,Input.Inside,.028f);
            Ramp(State.Rain,Input.Rain,.022f);Ramp(State.Drips,Input.Drips,.02f);
            Ramp(State.Crickets,Input.Crickets,.015f);
            Wind=(.77f+.14f*FMath::Sin(Time*.816f)+.085f*FMath::Sin(1.717f*Time+1.2f)+.18f*FMath::Sin(.273f*Time))*State.Air;
            Leaf=State.Leaves*(.73f+.27f*FMath::Sin(.87f*Time+.41f*FMath::Cos(Time*1.12f))+.2f*FMath::Sin(Time*2.416f)+.079f*FMath::Sin(Time*4.6f));
            Transit=.5f+.25f*FMath::Cos(Time*.417f)+.25f*FMath::Sin(.23f*Time);
        }
        // Short calls separated by long, irregular silences. Restore phase at each onset.
        if(--NextChirp<=0){
            if(ChirpsLeft<=0){
                ChirpsLeft=int(Range(2.0f,5.97f));ChirpBase=Range(1780,3040);BirdPan=Range(-.72f,.73f);
                BirdAmp=Range(.013f,.039f);ChirpYaw=Range(-.31f,.35f);
                if(Dawn){
                    ChirpsLeft=int(Range(3.f,6.95f));ChirpBase=Range(1320.f,2520.f);
                    ChirpYaw=Range(.04f,.38f);BirdAmp*=.81f;
                }
            }
            ChirpRun=0;ChirpPhase=0;PhaseStart=Range(-1.2f,2.21f);
            ChirpRate=ChirpBase*Range(.89f,1.123f);ChirpDur=Range(.083f,.235f);
            --ChirpsLeft;
            NextChirp=int(Hz*(ChirpsLeft?ChirpDur+Range(.046f,.29f):Dawn?Range(2.2f,6.8f):Range(5.2f,14.2f)));
        }
        float Voice=0;
        if(ChirpRate>0&&ChirpRun<ChirpDur){
            float U=ChirpRun/ChirpDur;
            float F=ChirpRate*(1.f+ChirpYaw*U+.083f*FMath::Sin(PhaseStart+U*6.03f)+.043f*FMath::Sin(14.f*U+.3f)+.006f*Noise());
            ChirpPhase+=F*Dt;
            ChirpPhase-=FMath::FloorToFloat(ChirpPhase);
            const float Wave=FMath::Sin(Pi2*ChirpPhase)+.133f*FMath::Sin(Pi2*2.f*ChirpPhase);
            const float Env=FMath::Sin(U*UE_PI);
            Voice=State.Wildlife*Wave*Env*(.3f+.7f*Env)*BirdAmp;
            ChirpRun+=Dt;
        }
        float Ripple=0;
        if(--NextPlink<=0){
            Spritz=0;Plink=0;Bubble=Range(.0032f,.013f);BubbleRate=Range(660,1960);
            NextPlink=int(Range(.043f,.269f)*Hz);WetPan=Range(-.72f,.71f);
        }
        if(Spritz<.06f&&Bubble>.00001f){
            Plink+=BubbleRate*(1.+Spritz*4.)*Dt;
            Ripple=FMath::Sin(Pi2*Plink)*Bubble*State.Brook;
            Bubble*=.996f;Spritz+=Dt;
        }
        float Foot=0;
        if(StepTime<.31f){
            const float T=StepTime,Toe=FMath::Max(0.f,T-.063f);
            float G=Noise(),Thump=LP(Low,G,.039f),Sole=LP(Mid,G,.224f)-Thump;
            float Grain=LP(High,G,.67f)-Mid;
            float Note=(FMath::Sin(Pi2*T*(103.f-100.f*T))+.244f*FMath::Sin(Pi2*T*246.f))*FMath::Exp(-T*52);
            float Push=FMath::Min(1.f,T*541.f)*FMath::Exp(-26.f*T), Roll=FMath::Min(1.f,Toe*121.f)*FMath::Exp(-29.f*Toe);
            float Contact=(.61f*Thump+.101f*Note+.123f*Sole)*Push+.071f*Sole*Roll;
            Slip=.985f*Slip+.015f*FMath::Square(G);
            float Grit=(.073f+.41f*Soft)*(.29f+Slip)*(Grain+.77f*Sole)*(Push+.67f*Roll);
            Foot=StepPower*(Contact*(1.f-.54f*Soft)+Grit);
            if(SnowStep){
                // The packed layer breaks in short grains under heel and toe.
                if(G>.979f)Crunch=Range(.31f,1.f);
                Crunch*=.981f;
                const float Pack=(.32f*Sole+.17f*Grain)*(.48f+Crunch)*(Push+1.08f*Roll);
                Foot=StepPower*(.49f*Contact+Pack);
            }
            StepTime+=Dt*StepPitch;
        }
        const float Insect=InsectCall(),Drop=Runoff();
        const float Shared=Noise();
        for(int K=0;K<=1;K++){
            float S=K?1.f:-1.f;
            auto& Ch=Sides[K];
            const float N=Noise(),M=Shared*.62f+N*.72f;
            const float Breeze=LP(Ch.Wind1,M,.035f)-LP(Ch.Wind0,M,.010f);
            const float Foliage=LP(Ch.Wind2,N,.337f)-LP(Ch.Wind3,N,.094f);
            const float Rush=LP(Ch.Air1,N,.614f)-LP(Ch.Air0,N,.292f);
            float Outside=.126f*Wind*Breeze+(.024f*Foliage+.009f*Rush)*Leaf+.004f*Wind*Foliage;
            float City=State.Road*(.218f*Transit*Breeze+.083f*LP(Ch.Floor,M,.013f)+.0032f*Foliage);
            float Quiet=State.Inside*(.037f*Breeze+.002f*Foliage);
            float Water=State.Brook*(.052f*Foliage+.033f*Rush)+Ripple*(1.f+WetPan*S);
            float Weather=Insect*(1.f+TrillPan*S)+Drop*(1.f+DropPan*S);
            if(State.Rain>.0001f){
                // Independent small taps over diffuse rain. Walls absorb treble.
                if(--Ch.NextTap<=0){
                    Ch.NextTap=int(Hz*Range(.008f,.069f));
                    Ch.Tap=Range(.021f,.097f);Ch.TapDecay=Range(.982f,.996f);
                }
                Ch.Tap*=Ch.TapDecay;
                const float Patter=(.054f+Ch.Tap)*Foliage+(.035f+.77f*Ch.Tap)*Rush;
                Weather+=State.Rain*(.074f*Breeze+(1.f-.78f*State.Inside)*Patter);
            }
            float Mix=State.Master*(Outside+City+Quiet+Water+Voice*(1.f+BirdPan*S)+Foot*(1.f+StepPan*S)+Weather);
            Out[Frame*2+K]=int16(FMath::Clamp(Mix,-.94f,.94f)*32767.f);
        }
    }
}

void APromenadePawn::StartAmbience()
{
    if(IsSurveying()||FParse::Param(FCommandLine::Get(),TEXT("nosound")))return;
    SoundMix=MakeShared<ZQ::AmbienceMix>();
    Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(ZQ::AmbienceMix::Hz);
    Wave->NumChannels=2;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->bLooping=false;
    Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Voice=UGameplayStatics::CreateSound2D(this,Wave,1,1,0,nullptr,false,false);
    if(Voice){PumpAudio();Voice->Play();}
}
void APromenadePawn::UpdateListener()
{
    if(!SoundMix)return;
    const auto SitePosition=Local(GetActorLocation());
    const float RoofCover=Tide&&Tide->Scene?Tide->Scene->ShelterAt(SitePosition):-1.f;
    SoundMix->UpdateSources(SitePosition,Light,Ambience?Volume*.1f:0.f,Menu||Guiding,RoofCover);
    if(!Tide&&Christmas&&Light==ZQ::Moonlight)SoundMix->OnSnow=SoundMix->Input.Inside<.5f;
    if(Tide&&Tide->Scene){
        const auto& Fx=*Tide->Scene;
        const float AtOpen=.52f+.48f*SoundMix->Input.Leaves;
        if(Light==ZQ::Rain)SoundMix->Input.Rain*=Fx.RainWeight;
        else if(Fx.RainWeight>0)SoundMix->Input.Rain=Fx.RainWeight*AtOpen*(1.f-.78f*SoundMix->Input.Inside);
        SoundMix->OnSnow=Fx.SnowWeight>.56f&&SoundMix->Input.Inside<.5f;
    }
    if(!Menu&&!Aerial&&!Guiding&&Distance>NextHeel&&VelocityWS.Size2D()>32.){
        SoundMix->Footfall(SitePosition,float(VelocityWS.Size2D()));
        NextHeel=Distance+FMath::Clamp(float(VelocityWS.Size2D())*.197f+51.f,61.f,155.f);
    }
}
void APromenadePawn::GameSamples(int16* Interleaved,int32 Count)
{
    for(int I=0;I<Count;I+=512){
        const int N=FMath::Min(512,Count-I);
        auto* Data=Interleaved+I*2;
        if(SoundMix)SoundMix->Render(Data,N);else FMemory::Memzero(Data,N*2*sizeof(int16));
        if(Noel)Noel->Mix(Data,N);
        if(Tide)Tide->Mix(Data,N);
    }
}
void APromenadePawn::PumpAudio()
{
    if(!SoundMix||!Wave||!Voice)return;
    UpdateListener();
    constexpr int Frames=512;
    int16 Interleaved[Frames*2];
    const int32 Pending=FMath::Max(0,Wave->GetAvailableAudioByteCount())/4;
    for(int32 Skip=Pending;Skip<(Tide?1792:3840);Skip+=Frames){
        GameSamples(Interleaved,Frames);
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Interleaved),sizeof(Interleaved));
    }
}
void APromenadePawn::EndPlay(const EEndPlayReason::Type Why)
{
    SetCaptureCadence(false);
    if(Tide){Tide->Close();Tide.Reset();}
    EndFilm();
    if(Voice)Voice->Stop();
    Super::EndPlay(Why);
}


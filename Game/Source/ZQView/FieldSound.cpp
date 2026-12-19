#include "FieldGame.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"

struct FFieldSound {
    struct Clip { TArray<int16> Data; };
    struct Channel {
        const Clip* Sample=nullptr;
        float Position=0,Rate=1,L=0,R=0,Level=0,Response=1,Signal=0,Distance=0;
        int Skip=0;
    };
    TMap<FName,Clip> Bank;
    TSet<FString> Missing;
    Channel Mix[48];
    struct Pass {
        float Left=0,Length=1,Level=0,From=0,To=0,Phase=0,Low=0,High=0;
        bool Heavy=false;
    };
    Pass Whip[5];
    uint32 Heard[32]={};
    int Ear=0;
    float NextWhip=0,NextCrash=0;
    void Flyby(uint32 Seed,bool Shell,float Near,float Start,float End){
        for(uint32 V:Heard)if(V==Seed)return;
        Pass* Free=&Whip[0];
        for(auto& Voice:Whip)if(Voice.Left<Free->Left)Free=&Voice;
        if(!Shell&&Free->Left>0)return;
        Heard[Ear++%32]=Seed;
        *Free={};Free->Heavy=Shell;
        Free->Left=Free->Length=Shell?.42f:.127f;
        Free->Level=Near*(Shell?12300.f:8800.f);
        Free->From=Start;Free->To=End;
    }
    tf::Rng Random;
    float Drop=0,NextImpact=0,Phase=0,Wind=0,MotorLow=0,Low=0,Traffic=0,Squash=1,Tone=0,Music=0;
    struct Turbine {
        float Level=0,Rate=85,Pan=0,Phase=0,Hiss=0,Rumble=0,Upper=0;
    };
    Turbine Fly,Jet,DropTone;
    float Radio=0;
    struct Bed {
        TArray<uint8> Stereo;
        int Start=-1,Cursor=0,Epoch=-1;
        void Add(float* Out,int Count,int EpochNo,int Frame,int Origin,float Level,float Pan){
            const int Length=Stereo.Num()/4,Target=int(int64(Frame-Origin)*32000/60);
            if(Origin<0||Frame<Origin||Target>=Length)return;
            if(Start!=Origin||EpochNo!=Epoch||FMath::Abs(Cursor-Target)>3200){
                Cursor=FMath::Max(0,Target);Start=Origin;Epoch=EpochNo;
            }
            const auto* PCM=reinterpret_cast<const int16*>(Stereo.GetData());
            for(int I=0;I<Count&&Cursor<Length;++I,++Cursor){
                Out[I*2]+=float(PCM[2*Cursor])*Level*(1.f-Pan*.43f);
                Out[I*2+1]+=float(PCM[2*Cursor+1])*Level*(1.f+Pan*.43f);
            }
        }
    } White,Stone;
    void Read(){
        if(!FFileHelper::LoadFileToArray(White.Stereo,*shore::Data(TEXT("white.stereo")))||White.Stereo.Num()!=4*32000*27)Missing.Add(TEXT("white"));
        if(!FFileHelper::LoadFileToArray(Stone.Stereo,*shore::Data(TEXT("rift.stereo")))||Stone.Stereo.Num()!=4*32000*11)Missing.Add(TEXT("rift"));
        TArray<uint8> File;
        if(!FFileHelper::LoadFileToArray(File,*shore::Data(TEXT("sound.pcm"))))return;
        FMemoryReader Reader(File);uint32 Magic,N;
        Reader<<Magic<<N;
        if(Magic!=0x53465154||N>150)return;
        for(uint32 I=0;I<N;++I){
            ANSICHAR Key[41]={};
            uint32 Count=0;
            Reader.Serialize(Key,40);Reader<<Count;
            if(Reader.IsError()||Count==0||Count>1600000)break;
            auto& C=Bank.FindOrAdd(FName(UTF8_TO_TCHAR(Key)));
            C.Data.SetNumUninitialized(Count);
            Reader.Serialize(C.Data.GetData(),2*Count);
        }
        UE_LOG(LogTemp,Display,TEXT("Field sound loaded %d clips"),Bank.Num());
    }
    void Play(const FString& Key,float Level,float Pan=0,float Gap=0,float Pitch=1){
        if(Level<.006f)return;
        auto* Sound=Bank.Find(FName(*Key));
        if(!Sound||Sound->Data.Num()<2){
            if(!Missing.Contains(Key))UE_LOG(LogTemp,Error,TEXT("Missing sound cue %s"),*Key);
            Missing.Add(Key);return;
        }
        auto* Free=&Mix[0];
        for(auto& Item:Mix){
            if(!Item.Sample){Free=&Item;break;}
            if(Item.Level<Free->Level)Free=&Item;
        }
        if(Free->Sample&&Free->Level>Level)return;
        *Free={};Free->Sample=Sound;Free->Level=Level;
        Free->Rate=Pitch*Random.range(.963f,1.041f);
        Free->L=Level*FMath::Sqrt(1.f-Pan*.78f);Free->R=Level*FMath::Sqrt(1.f+Pan*.78f);
        Free->Skip=int(Gap*(32000.f/340.f));Free->Distance=Gap;
        Free->Response=1.f/(1.f+Gap*.048f);
    }
};
bool FFieldGame::SoundHealthy()const{
    return Audio&&Audio->Bank.Num()>20&&Audio->Missing.IsEmpty();
}
void FFieldGame::InitSound(){
    Audio=MakeShared<FFieldSound>();Audio->Read();
}
void FFieldGame::Chime(int Sfx,float Level){
    if(!Audio)return;
    bool Pistol=InGame&&Me().slot>0;
    bool Shotgun=InGame&&(Me().gun()==3||Me().gun()==7);
    bool AK=InGame&&(Me().gun()==2||Me().gun()==8||Me().gun()==10);
    bool Bolt=InGame&&(Me().gun()==13||Me().gun()==14);
    const TCHAR* Key=TEXT("switch");
    float Pitch=1;
    switch(Sfx){
        case 0:Pitch=1.17f;break;
        case 1:Key=Shotgun?TEXT("shotgun_shell"):Pistol?TEXT("pistol_magout"):AK?TEXT("ak_magout"):TEXT("rifle_magout");break;
        case 2:Key=Bolt?TEXT("bolt_fwd"):TEXT("rifle_boltdrop");break;
        case 3:Key=TEXT("impact_plate_light_000");Pitch=1.98f;break;
        case 4:Key=TEXT("impact_metal_light_001");Pitch=1.57f;break;
        case 5:Key=Shotgun?TEXT("shotgun_shell"):Pistol?TEXT("pistol_magin"):AK?TEXT("ak_magin"):TEXT("rifle_magin");break;
        case 6:Key=Shotgun?TEXT("shotgun_pump"):Pistol?TEXT("pistol_slide"):AK?TEXT("ak_rack"):Bolt?TEXT("bolt_back"):TEXT("rifle_rack");break;
        case 7:Key=Pistol?TEXT("pistol_dry"):TEXT("rifle_dry");break;
        case 8:Key=TEXT("bolt_back");break;
        case 9:Key=TEXT("bolt_fwd");break;
        default:break;
    }
    Audio->Play(Key,.315f*Level,0,0,Pitch);
}
void FFieldGame::Cue(const tf::Effect& E){
    if(!Audio||P.Volume==0)return;
    if(E.a==S->localId){
        if(E.type==tf::Supply&&E.b==10){Audio->Radio=.44f;return;}
        if(E.type==tf::PickUp){
            if(E.b==10){Chime(7,.65f);return;}
            if(E.b==11){Audio->Play(TEXT("switch"),.72f,0,0,.73f);return;}
            if(E.b==12){Audio->Radio=.12f;return;}
        }
    }
    if(E.type==tf::Tracer){
        if(E.a==S->localId||E.b==18||E.b==19||!Me().alive())return;
        bool Shell=E.b==20||E.b==21;
        if(!Shell&&Clock<Audio->NextWhip)return;
        auto Eye=shore::From(Camera);
        auto Rel=E.p-Eye;
        float Limit=Shell?28.f:10.f;
        if(Rel.len2()>Limit*Limit)return;
        auto D=(E.v-E.p).unit();float T=-tf::dot(Rel,D);
        if(T<0.f||T>Limit)return;
        auto Closest=Rel+D*T;
        float Near=1.f-tf::sat(Closest.len()/(Shell?14.f:3.9f));
        if(Near<=0.f||!S->world.visible(Eye,E.p,false))return;
        auto Axis=Facing.Quaternion().GetRightVector();
        auto Side=[&](tf::V V){return FMath::Clamp(float(shore::Dir(V.unit())|Axis),-1.f,1.f);};
        Audio->Flyby(E.seed,Shell,Near,Side(Rel),Side(Closest+D*(Shell?13.f:4.f)));
        if(!Shell)Audio->NextWhip=Clock+.071f;
        return;
    }
    if(E.type!=tf::DoorFX&&E.type!=tf::FixtureFX&&E.type!=tf::Shot&&E.type!=tf::Impact&&E.type!=tf::Blast&&E.type!=tf::Shatter&&E.type!=tf::Fall&&
       E.type!=tf::Revive&&E.type!=tf::PickUp&&E.type!=tf::Quake)return;
    const auto Rel=E.p-shore::From(Camera);
    float Distance=Rel.len();
    if(Distance>245)return;
    auto Right=Facing.Quaternion().GetRightVector();
    float Pan=FMath::Clamp(float(shore::Dir(Rel.unit())|Right),-1.f,1.f);
    float Attenuation=1.f/(1.f+Distance*.145f);
    const bool Own=E.a==S->localId;
    auto Play=[&](const FString& Name,float Amp,float Rate=1){Audio->Play(Name,Amp,Pan,Distance,Rate);};
    if(E.type==tf::DoorFX){
        if(Distance>16.f)return;
        bool Open=E.a>=S->world.masonry&&E.a<S->world.cellCount&&S->world.parts[E.a].state.open;
        Play(TEXT("switch"),.49f*Attenuation,Open?1.37f:.73f);
        Audio->Play(TEXT("impact_wood_light_001"),.44f*Attenuation,Pan,Distance+(Open?23.f:91.f),Open?1.04f:.78f);
        return;
    }
    if(E.type==tf::Shot){
        if(Own){Attenuation=1;Pan=0;Distance=0;}
        if(E.b==21||E.b==20){
            Play(TEXT("lowFrequency_explosion_001"),.93f*Attenuation,.92f);
            Play(TEXT("awm_world"),.86f*Attenuation,.75f);return;
        }
        int Id=E.b==tf::VEHICLE_MG?2:FMath::Clamp(E.b,0,tf::GUNS-1);
        FString Gun=shore::Guns[Id];
        if(Gun==TEXT("ak47"))Gun=TEXT("ak74");
        FString Kind=Own?TEXT("_player_near"):Distance>42&&Gun!=TEXT("shotgun")?TEXT("_enemy_distant"):TEXT("_world");
        float Level=Own?.87f:.66f*Attenuation;
        if(!Own&&Distance>=6&&Distance<45&&!S->world.visible(shore::From(Camera),E.p,true))Level*=.42f;
        Play(Gun+Kind,Level*E.strength,E.b==tf::VEHICLE_MG?.8f:1.f);
        if(Own&&E.b!=tf::VEHICLE_MG&&E.strength>.79f){
            // First reflections from the two sides of the street or room.
            for(int Side:{-1,1}){
                const tf::V D=(tf::right(Me().yaw)*float(Side)+tf::UP*.087f+tf::forward(Me().yaw)*.18f).unit();
                auto Hit=S->world.cast(shore::From(Camera),D,36,-1,false,true);
                if(!Hit.hit()||Hit.t<.65f)continue;
                Audio->Play(Gun+TEXT("_world"),.155f/(1+Hit.t*.052f),Side*.82f,Hit.t*2.f+1.8f,.85f);
            }
        }
    }else if(E.type==tf::Blast){
        float Size=FMath::Clamp(E.strength/7.5f,.21f,1.3f);
        float Gain=(.76f+.57f*Size)/(1.f+Distance*.045f);
        if(E.b==tf::SUPPORT_WEAPON)Gain*=.59f;
        if(Distance>9&&Distance<76&&!S->world.visible(shore::From(Camera),E.p,true))Gain*=.69f;
        Play(FString::Printf(TEXT("explosionCrunch_%03d"),int(E.seed%5)),Gain,1.26f-.32f*Size);
        Audio->Play(TEXT("lowFrequency_explosion_000"),Gain*(.54f+.38f*Size),Pan*.55f,Distance+5,.98f-.23f*Size);
        if(Size>.51f&&Distance<116.f){
            Audio->Play(TEXT("explosionCrunch_003"),Gain*.31f,-Pan*.78f,Distance+33.f,.72f);
            Audio->Play(TEXT("impact_mining_001"),Gain*.36f,Pan*.72f,Distance+78.f,.65f);
            Audio->Play(TEXT("lowFrequency_explosion_001"),Gain*.17f,-Pan*.41f,Distance+128.f,.56f);
        }
    }else if(E.type==tf::FixtureFX){
        if(Distance>47.f||Clock<Audio->NextCrash)return;
        Audio->NextCrash=Clock+.072f;
        if(E.b==1){Play(TEXT("impact_soft_medium_000"),.46f*Attenuation,1.32f);return;}
        Play(E.b==0?TEXT("impact_wood_light_001"):TEXT("impact_metal_heavy_000"),.87f*Attenuation,E.b==0?.61f:.81f);
        Audio->Play(E.b==0?TEXT("impact_wood_light_002"):TEXT("impact_metal_light_002"),
            .52f*Attenuation,Pan,Distance+24.f,.74f);
    }else if(E.type==tf::Fall||E.type==tf::Quake){
        if(Distance>50||Clock<Audio->Drop)return;
        Audio->Drop=Clock+.096f;
        Play(TEXT("impact_mining_002"),.58f*Attenuation,.58f);
        if(E.type==tf::Quake)Play(TEXT("impact_metal_heavy_002"),.74f*Attenuation,.72f);
    }else if(E.type==tf::Impact||E.type==tf::Shatter){
        if(Distance>43||Clock<Audio->NextImpact)return;
        Audio->NextImpact=Clock+.029f;
        const TCHAR* Kind=E.type==tf::Shatter?TEXT("glass_light"):E.b==int(tf::Mat::Wood)?TEXT("wood_light"):
            E.b==int(tf::Mat::Steel)?TEXT("metal_heavy"):E.b==int(tf::Mat::Dirt)?TEXT("soft_medium"):TEXT("mining");
        Play(FString::Printf(TEXT("impact_%s_%03d"),Kind,int(E.seed%3)),.49f*Attenuation);
    }else if(Own)Chime(0,.55f);
}
void FFieldGame::Mix(int16* Buffer,int Count){
    if(!Audio||Count>1024)return;
    auto& A=*Audio;
    float Stereo[2048]={};
    for(auto& Item:A.Mix)if(Item.Sample){
        int Offset=FMath::Min(Count,Item.Skip);
        Item.Skip-=Offset;
        const auto& Data=Item.Sample->Data;
        for(int I=Offset;I<Count;++I){
            int Index=int(Item.Position);
            if(Index+1>=Data.Num()){Item.Sample=nullptr;break;}
            float Signal=FMath::Lerp(float(Data[Index]),float(Data[Index+1]),Item.Position-Index);
            Item.Signal+=Item.Response*(Signal-Item.Signal);
            Stereo[I*2]+=Item.L*Item.Signal;
            Stereo[I*2+1]+=Item.R*Item.Signal;
            Item.Position+=Item.Rate;
        }
        Item.Level*=FMath::Pow(.93f,Count/1024.f);
    }
    for(auto& V:A.Whip)if(V.Left>0){
        for(int I=0;I<Count&&V.Left>0;I++){
            float T=1-V.Left/V.Length;V.Left-=1.f/32000.f;
            float Envelope=tf::smooth(0,.32f,T)*(1.f-tf::smooth(.34f,1,T));
            float Pan=tf::mix(V.From,V.To,tf::smooth(.12f,.87f,T));
            float Rate=V.Heavy?tf::mix(428.f,115.f,tf::smooth(.22f,.87f,T)):tf::mix(2260.f,607.f,T);
            V.Phase+=Rate/32000.f;
            float Noise=A.Random.range(-1,1);
            V.Low+=(Noise-V.Low)*(V.Heavy?.028f:.14f);
            V.High+=(Noise-V.High)*(V.Heavy?.19f:.87f);
            float Swoop=(V.High-V.Low)*1.14f+(V.Heavy?.16f:.054f)*FMath::Sin(tf::TAU*V.Phase);
            float Sample=Swoop*V.Level*Envelope;
            Stereo[2*I]+=Sample*(1.f-Pan*.79f);Stereo[2*I+1]+=Sample*(1.f+Pan*.79f);
        }
    }
    float Target=0,Speed=0,Pan=0,Frequency=0;
    bool Heli=false;
    struct Source {float Level=0,Rate=85,Pan=0;};
    Source Plane,Fighter,Pod;
    const auto Ear=shore::From(Camera);
    const auto Right=Facing.Quaternion().GetRightVector();
    auto Track=[&](Source& Input,tf::V At,tf::V Motion,float Strength,float Falloff,float Base){
        tf::V Rel=At-Ear;
        float Amp=Strength/(1.f+Rel.len2()/(Falloff*Falloff));
        if(Amp<=Input.Level)return;
        auto Unit=Rel.unit();
        Input.Level=Amp;
        Input.Pan=tf::clamp(float(shore::Dir(Unit)|Right),-1.f,1.f);
        Input.Rate=Base*(1.f-.22f*tf::clamp(tf::dot(Motion,Unit)/65.f,-1.f,1.f));
    };
    if(InGame&&!Paused)for(auto& Pass:S->flights)if(Pass.active()){
        float Age=float(S->tick-Pass.start);
        Track(Plane,Pass.ship(Age),tf::forward(Pass.yaw)*Pass.SPEED,1.35f,145.f,64.f);
        for(int J=0;J<tf::Sortie::COUNT;++J)if(Pass.falling(J)){
            auto At=Pass.bomb(J,Age);
            Track(Pod,At,(Pass.bomb(J,Age+1)-At)/tf::STEP,tf::smooth(10.f,59.f,Age-Pass.dropAt(J)),65.f,366.f);
        }
    }
    if(InGame&&!Paused)for(auto& V:S->vehicles)if(V.live()&&!V.empty()){
        if(V.jet()){
            bool Inside=Me().vehicle==V.id;
            Track(Fighter,V.center(),Inside?tf::V{}:V.vel,Inside?.66f:.94f,Inside?240.f:63.f,93.f+42.f*tf::sat(V.vel.flat()/72.f));
            continue;
        }
        auto Rel=V.center()-shore::From(Camera);
        bool Own=Me().vehicle==V.id;
        float Amp=Own?1.f:.86f/(1+Rel.len()*.145f);
        if(Amp>Target&&Amp>.088f){
            Heli=V.rotor();
            Speed=FMath::Clamp(V.vel.len()*.052f,0.f,1.f);
            Pan=Own?0.f:float(shore::Dir(Rel.unit())|Facing.Quaternion().GetRightVector());
            Target=Amp;
            Frequency=Heli?(V.kind==tf::Drive::Scout?22.6f:V.kind==tf::Drive::Gunship?14.5f:17.2f)+Speed*1.4f:31.f+Speed*39.f;
        }
    }
    // A low rumble, a narrow turbine and filtered air noise move independently
    // of the nearest ground engine. Smooth level, pan and pitch between mixes.
    auto EngineLayer=[&](const Source& Input,FFieldSound::Turbine& Voice,int Kind){
        if(Input.Level<.003f&&Voice.Level<.003f)return;
        for(int I=0;I<Count;I++){
            Voice.Level+=(Input.Level-Voice.Level)*.00087f;
            Voice.Pan+=(Input.Pan-Voice.Pan)*.0013f;
            Voice.Rate+=(Input.Rate-Voice.Rate)*.00095f;
            Voice.Phase+=Voice.Rate/32000.f;if(Voice.Phase>=1)Voice.Phase-=1;
            const float T=Voice.Phase*tf::TAU;
            Voice.Hiss+=(A.Random.range(-1.f,1.f)-Voice.Hiss)*(Kind==0?.143f:.282f);
            Voice.Upper+=(Voice.Hiss-Voice.Upper)*.092f;
            Voice.Rumble+=(Voice.Upper-Voice.Rumble)*.039f;
            float Signal=Kind==2?(.34f*FMath::Sin(T*2)+.12f*FMath::Sin(T*3)+.9f*(Voice.Hiss-Voice.Upper)):
                (Voice.Rumble*6.6f+Voice.Upper*2.3f+Voice.Hiss*.57f+.18f*FMath::Sin(T)+
                 .052f*FMath::Sin(T*(Kind==0?6.f:8.f))+.046f*FMath::Sin(3*T));
            Signal*=Voice.Level*(Kind==2?2900.f:Kind==0?6500.f:5400.f);
            Stereo[2*I]+=Signal*(1-Voice.Pan*.61f);Stereo[2*I+1]+=Signal*(1+Voice.Pan*.61f);
        }
    };
    EngineLayer(Plane,A.Fly,0);EngineLayer(Fighter,A.Jet,1);EngineLayer(Pod,A.DropTone,2);
    for(int I=0;I<Count&&A.Radio>0;++I){
        A.Radio-=1.f/32000.f;
        float T=A.Radio;
        float Envelope=tf::smooth(0,.012f,T)*(1-tf::smooth(.093f,.12f,T))+
            tf::smooth(.19f,.21f,T)*(1-tf::smooth(.30f,.33f,T));
        float Tone=Envelope*FMath::Sin(tf::TAU*T*(T>.16f?660.f:984.f));
        Stereo[2*I]+=Tone*1860.f;Stereo[2*I+1]+=Tone*1860.f;
    }
    if(InGame&&!Paused&&S->phase==tf::Phase::Playing){
        const auto& W=S->world;
        if(W.white.used()&&S->tick-W.white.start<27*60){
            A.White.Add(Stereo,Count,S->roundId,S->tick,W.white.start,1.09f,0);
        }
        float Best=0,Side=0;int Begin=-1;
        for(int I=1;I<int(W.ruins.size());++I){
            const auto& R=W.ruins[I];
            if(R.start<0||S->tick<R.start||S->tick-R.start>11*60)continue;
            if(W.white.used()&&R.start>=W.white.start+tf::Whiteout::IMPACT)continue;
            auto Diff=W.buildings[I].center-Ear;
            float Level=1.17f/(1+Diff.len2()/tf::sq(189.f));
            if(Level<=Best)continue;
            Best=Level;Side=float(shore::Dir(Diff.unit())|Right);Begin=R.start;
            // Both architectural halves share one fracture recording. Keep
            // the cursor continuous during a pan across the two shadows.
            if((I==10||I==11)&&W.ruins[21-I].start>=0&&FMath::Abs(W.ruins[21-I].start-R.start)<60)
                Begin=FMath::Min(Begin,W.ruins[21-I].start);
        }
        if(Begin>=0)A.Stone.Add(Stereo,Count,S->roundId,S->tick,Begin,Best,Side);
    }
    const float Gain=P.Volume*.092f;
    for(int I=0;I<Count;++I){
        A.Traffic+=(Target-A.Traffic)*.0008f;
        float Sound=0;
        if(A.Traffic>.002f){
            A.Tone+=(Frequency-A.Tone)*.00052f;
            A.Phase+=A.Tone/32000.f;if(A.Phase>=1)A.Phase-=1.f;
            const float T=A.Phase*tf::TAU;
            A.Wind+=(A.Random.range(-1,1)-A.Wind)*.25f;
            A.Low+=(A.Wind-A.Low)*.042f;
            float Pulse=FMath::Sin(T)+.47f*FMath::Sin(2*T)+.26f*FMath::Sin(4*T+.73f);
            float Rattle=FMath::Sin(T*5)*(Heli?.21f:.16f)+.083f*FMath::Sin(T*(Heli?39:11));
            float Engine=Heli?(.22f*Pulse+(1.f+Pulse*.58f)*(A.Wind*.74f+A.Low*1.84f)+Rattle):.48f*Pulse+Rattle+A.Low;
            Sound=A.Traffic*Engine*(3600+Speed*2100);
        }
        float L=Buffer[2*I]+Gain*(Stereo[2*I]+Sound*(1-Pan*.48f));
        float R=Buffer[2*I+1]+Gain*(Stereo[2*I+1]+Sound*(1+Pan*.48f));
        float Max=FMath::Max(FMath::Abs(L),FMath::Abs(R));
        float Limiter=FMath::Min(1.f,28900.f/FMath::Max(Max,1.f));
        A.Squash=Limiter<A.Squash?Limiter:FMath::Lerp(A.Squash,Limiter,.00048f);
        Buffer[2*I]=int16(L*A.Squash);Buffer[2*I+1]=int16(R*A.Squash);
    }
}

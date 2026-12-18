#include "FieldScene.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

// Capture right after the current simulation step. Use the same stereo mix as
// play, independent of device latency. Integer sample counts avoid drift.
void FFieldGame::CaptureMix(){
    TakeSample=false;
    P.UpdateListener();
    constexpr int Rate=32000;
    int Hz=FeedbackRoll?60:30;
    int N=(CaptureFrames+1)*Rate/Hz-CaptureFrames*Rate/Hz;
    int16 Data[2200];
    P.GameSamples(Data,N);
    Soundtrack.Append(reinterpret_cast<const uint8*>(Data),N*4);
    ++CaptureFrames;
}
void FFieldGame::Showcase(){
    if(Proof==TEXT("spot")){CutTrailer();return;}
    const int F=QATime<90?QATime-90:CaptureFrames;
    const bool Weather=Proof==TEXT("season");
    const int Length=Weather?1500:2160;
    if(Weather&&F==-60){
        Select(shore::Local);Select(shore::Sky+int(tf::Weather::Mixed));Select(shore::PreviewWeather);
    }
    if(F<0)return;
    if(F==Length){
        Expect(CaptureFrames==F,TEXT("frame count"));
        Expect(Soundtrack.Num()==4*(F*32000/30),TEXT("sample count"));
        Expect(FFileHelper::SaveArrayToFile(Soundtrack,*(QAPath/TEXT("sound.s16"))),TEXT("stereo output"));
        QAStage=99;return;
    }
    if(Weather){
        SamplePhase=F/150;SampleStart=Clock-float(F%150)/30.f;
        if(F%150==145)Expect(P.Light==int(tf::skyAt(tf::Weather::Mixed,184,[&](){
            int T=0;for(int I=0;I<SamplePhase;++I)T=tf::skyAt(tf::Weather::Mixed,184,T).end;return T;
        }()).current),TEXT("sky sample"));
    }else{
        // Keep the original gameplay inputs relative to deployment.
        const int Play=F<214?F:F-120;
        const bool Cut=Play==600||Play==840||Play==1140||Play==1560;
        if(F>=214&&F<334){
            if(F==214){
                Select(shore::ShowInspect);Select(shore::KitGrip+1);Select(shore::KitMuzzle+2);
            }
            const double T=shore::Ease(float(F-214)/119.f);
            KitTurn={-121.+63.*T,24.-29.*T};KitZoom=1.+.16*FMath::Sin(PI*T);
        }else if(Cut&&MovieCut!=Play){
            SampleMatch(Play);MovieCut=Play;Preroll=Play==1560?129:32;
        }else if(!Cut){
            if(F==334){Select(shore::ShowChart);Kit={};}
            SampleMatch(Play);
        }
        if(Preroll>0){
            --Preroll;
            P.UpdateListener();int16 Data[2200];P.GameSamples(Data,1067);
            return;
        }
    }
    if(F%30==0)Record(FString::Printf(TEXT("second-%02d"),F/30));
    if(!SheetOnly||F%30==0){
        const auto Path=QAPath/FString::Printf(TEXT("f%05d.png"),SheetOnly?F/30:F);
        FScreenshotRequest::RequestScreenshot(Path,false,false);
    }
    TakeSample=true;
}

// A deterministic tour through the normal commands and renderer. Cuts set
// positions on the test players only. Projectile and vehicle dynamics run live.
void FFieldGame::SampleMatch(int Frame){
    Cmd.buttons=Cmd.pressed=0;Cmd.drive=Cmd.strafe=0;
    auto StartShot=[&](int Sky,int Role){
        Leave();Select(shore::Local);
        Setup.bots=false;Select(shore::Sky+Sky);
        Kit=Presets[Role];Start();Respawn();
        Me().mods=tf::Shield;
    };
    auto Look=[&](float Y,float Pi){
        Cmd.yaw=Me().yaw=Y;Cmd.pitch=Me().pitch=Pi;
    };
    auto Place=[&](tf::V V,float Y,float Pi){
        Me().p=S->world.stand(V);Me().vel={};Look(Y,Pi);
    };
    if(Frame==72)Select(shore::Local);
    if(Frame==142){Setup.bots=true;Kit={};Select(shore::Begin);}
    if(Frame==214)Select(shore::Deploy);
    if(Frame<215)return;
    if(Frame<600){
        const int T=Frame-215;
        Me().mods=tf::Shield;
        if(T>28&&T<225){Cmd.drive=1;Cmd.strafe=T<86?.78f:0.f;Cmd.buttons=tf::Run;}
        Cmd.yaw=.24f*shore::Ease((T-8)/45.f)-.36f*shore::Ease((T-66)/62.f)+.088f*shore::Ease((T-152)/78.f);
        Cmd.pitch=.074f-.082f*shore::Ease((T-16)/62.f);
        if(T>=228&&T<294)Cmd.buttons|=tf::Zoom;
        if((T>=246&&T<255)||(T>=267&&T<276))Cmd.buttons|=tf::Fire;
        if(T==300)Cmd.pressed|=tf::Reload;
        if(T>=312)Cmd.drive=.4f;
        if(T==384)Expect(S->metrics.spawned>=64&&Me().alive(),TEXT("full game"));
        return;
    }
    if(Frame<840){
        const int T=Frame-600;
        if(!T){
            StartShot(2,0);Hide=true;
            Place({-32,0,-180},-.142f,-.155f);
            for(int I=1;I<=4;++I){
                auto& A=S->players[I];
                A.active=A.ready=A.human=true;A.kit.role=I-1;A.kit.main=(I-1)*4;
                A.kit.scope=I==4?2:0;A.kit.grip=I%3;A.hp=100;A.height=1.78f;
                A.p=S->world.stand(Me().p+tf::V{1.49f*(I-2.5f),0,3.53f});
                A.yaw=S->input[I].yaw=0;A.pitch=S->input[I].pitch=-.02f;
            }
        }
        Cmd.yaw=-.142f+.278f*shore::Ease(T/124.f)-.136f*shore::Ease((T-134)/75.f);
        Cmd.pitch=-.155f+.11f*shore::Ease((T-173)/64.f);
        for(int I=1;I<=4;++I){
            auto& In=S->input[I];In.buttons=0;
            float A=shore::Ease((T-43-I*5)/35.f)-shore::Ease((T-137-I*4)/31.f);
            In.yaw=A*(3.14f+.21f*(I-2.5f));
            if(T>=105&&T<144)In.buttons|=tf::Zoom;
            if(T>=112&&T<157&&(I==1||I==4))In.buttons|=tf::Duck;
            if(T>=174+I*4){In.drive=.8f;In.yaw=I*-.12f;In.buttons|=tf::Run;}
        }
        return;
    }
    if(Frame<1140){
        const int T=Frame-840;
        if(!T){StartShot(0,1);Place({-3,0,-187},90*tf::DEG,9*tf::DEG);}
        if(T==36)Cmd.pressed|=tf::Gadget;
        if(T>65&&T<108)Cmd.buttons|=tf::Zoom;
        if(T==97){Cmd.pressed|=tf::Trigger;Cmd.buttons|=tf::Fire;}
        if(T>=168&&T<235)Cmd.drive=.55f;
        Cmd.pitch=tf::DEG*(9-5*shore::Ease((T-159)/83.f));
        Cmd.yaw=tf::DEG*(90+11*shore::Ease((T-176)/72.f)-18*shore::Ease((T-237)/62.f));
        if(T==253)Expect(Scene->Holes>0&&S->world.nBreak>0,TEXT("projectile opening"));
        return;
    }
    const bool Flight=Frame>=1560;
    const int ID=Flight?3:0;
    const int T=Frame-(Flight?1560:1140);
    if(!T){
        StartShot(Flight?4:9,0);
        auto& V=S->vehicles[ID];
        V.p=S->world.stand({-32+float(ID)*.34f,0,-198},2.3f,2.45f);
        V.yaw=V.turret=0;V.vel={};V.speed=V.tilt=0;V.resetMount();
        Me().p=S->world.stand(V.p+tf::right(0)*6.81f+tf::forward(0)*7.14f);
        Me().vel={};Look((V.p-Me().p).yaw(),Flight?.027f:-.041f);Hide=true;
    }
    auto& V=S->vehicles[ID];
    if(T<75){
        if(T>=10)Cmd.drive=.52f;
        Cmd.yaw=(V.p-Me().p).yaw();
        return;
    }
    if(T==75){
        Hide=false;
        Me().p=S->world.stand(V.p+tf::right(V.yaw)*(V.dims().x+1.2f));
        Me().vel={};Look(V.turret,0);Cmd.pressed|=tf::UseKey;
    }
    if(T==88)Expect(Me().vehicle==ID,TEXT("board"));
    if(!Flight){
        if(T>=103&&T<231)Cmd.drive=.77f;
        if(T>=230&&T<284)Cmd.buttons|=tf::Brake;
        Cmd.yaw=-.25f*shore::Ease((T-133)/65.f)+.62f*shore::Ease((T-207)/66.f);
        Cmd.pitch=.028f+shore::Ease((T-218)/60.f)*.048f;
        if(T==235)Chase=false;
        if(T>=282&&T<342)Cmd.buttons|=tf::Zoom;
        if(T==310){Cmd.buttons|=tf::Fire;Cmd.pressed|=tf::Trigger;}
        if(T==351){Chase=true;Cmd.pressed|=tf::Sidearm;}
        if(T>=385&&T<400)Cmd.buttons|=tf::Fire;
        if(T==410)Expect(V.shells<V.shellCapacity(),TEXT("cannon"));
    }else{
        if(T>=87&&T<259)Cmd.buttons|=tf::Jump;
        if(T>133&&T<418)Cmd.drive=.57f;
        if(T>260&&T<363)Cmd.strafe=.25f;
        Cmd.yaw=.31f*shore::Ease((T-139)/111.f)+.54f*shore::Ease((T-280)/161.f);
        Cmd.pitch=-.158f*shore::Ease((T-119)/108.f)-.24f*shore::Ease((T-256)/109.f)+.244f*shore::Ease((T-395)/72.f);
        if(T==222)Chase=false;
        if(T==348)Chase=true;
        if(T==399){Hide=true;Expect(V.p.y>40,TEXT("flight"));}
    }
}


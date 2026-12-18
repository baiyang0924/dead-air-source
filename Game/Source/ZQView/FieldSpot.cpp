#include "FieldScene.h"
#include "Engine/GameViewportClient.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

// Unattended production take. Actors, lights and transforms exist only in the
// take's own world. Local players and network clients cannot enter this path.
struct FSpot {
    UPointLightComponent* Lamps[3]={};
    int Shot=-1,At=0,T=0,Written=0,First=0,Last=1920,Width=0,Height=0;
    bool Cut=false;
    FDelegateHandle Grab;
    TUniquePtr<FArchive> Out;
    void Close(){
        if(Grab.IsValid()){UGameViewportClient::OnScreenshotCaptured().Remove(Grab);Grab.Reset();}
        if(Out){Out->Close();Out.Reset();}
    }
    ~FSpot(){Close();}
    void Save(int32 W,int32 H,const TArray<FColor>& Pixels){
        if(!Out||Pixels.Num()!=W*H)return;
        Width=W;Height=H;
        Out->Serialize((void*)Pixels.GetData(),int64(Pixels.Num())*sizeof(FColor));
        if(!Out->IsError())++Written;
    }
};

// Synchronous, unmodified HUD and player camera. This hook only records an
// unattended feedback test. Both audio and video start at simulation frame 0.
void FFieldGame::RecordFeedback(){
    if(!Spot){
        Spot=MakeShared<FSpot>();
        Spot->Out.Reset(IFileManager::Get().CreateFileWriter(*(QAPath/TEXT("image.bgra"))));
        if(!Spot->Out){Expect(false,TEXT("create gameplay recording"));QAStage=99;return;}
        Spot->Grab=UGameViewportClient::OnScreenshotCaptured().AddRaw(Spot.Get(),&FSpot::Save);
    }
    auto& D=*Spot;
    if(QAStage==99){
        Expect(CaptureFrames==QATime-1&&D.Written==CaptureFrames&&D.Out&&!D.Out->IsError(),TEXT("all gameplay frames"));
        Expect(Soundtrack.Num()==4*(CaptureFrames*32000/60)&&SoundHealthy(),TEXT("all stereo samples and sounds"));
        Expect(FFileHelper::SaveArrayToFile(Soundtrack,*(QAPath/TEXT("sound.s16"))),TEXT("game audio"));
        Record(FString::Printf(TEXT("recording %d %dx%d 60fps"),D.Written,D.Width,D.Height));
        D.Close();
        return;
    }
    FScreenshotRequest::RequestScreenshot(QAPath/TEXT("gameplay.png"),false,false);
    TakeSample=true;
}
void FFieldGame::CutTrailer(){
    if(QATime<45)return;
    if(!Spot){
        Spot=MakeShared<FSpot>();
        FParse::Value(FCommandLine::Get(),TEXT("SpotFrom="),Spot->First);
        FParse::Value(FCommandLine::Get(),TEXT("SpotTo="),Spot->Last);
        Spot->First=FMath::Clamp(Spot->First,0,1919);
        Spot->Last=FMath::Clamp(Spot->Last,Spot->First+1,1920);
        if(!SheetOnly){
            Spot->Out.Reset(IFileManager::Get().CreateFileWriter(*(QAPath/TEXT("image.bgra"))));
            if(!Spot->Out){Expect(false,TEXT("open frames"));QAStage=99;return;}
            Spot->Grab=UGameViewportClient::OnScreenshotCaptured().AddRaw(Spot.Get(),&FSpot::Save);
        }
    }
    auto& D=*Spot;
    const int F=CaptureFrames;
    if(F>=D.Last){
        Expect(Soundtrack.Num()==4*(F*32000/30),TEXT("sample count"));
        Expect(FFileHelper::SaveArrayToFile(Soundtrack,*(QAPath/TEXT("sound.s16"))),TEXT("sound output"));
        if(!SheetOnly){
            Expect(D.Written==D.Last-D.First&&D.Out&&!D.Out->IsError(),TEXT("all BGRA frames"));
            Record(FString::Printf(TEXT("take %d %d %d"),D.Written,D.Width,D.Height));
        }
        D.Close();QAStage=99;return;
    }
    // EDL at 30 frames per second. Cut points also reset temporal history.
    static constexpr int In[]={0,90,174,270,390,480,552,600,660,735,780,840,960,1080,1200,1320,1440,1500,1560,1680,1764,1800};
    int K=0;while(K+1<int(UE_ARRAY_COUNT(In))&&In[K+1]<=F)++K;
    D.Cut=K!=D.Shot;D.At=F;D.Shot=K;
    const int T=D.T=F-In[K];
    FilmEye=F<840||F>=1800;
    auto StartScene=[&](int Preset,int Role,bool Bots=false){
        if(InGame)Leave();
        Select(shore::Local);Setup.bots=Bots;
        Select(shore::Sky+Preset);Kit=Presets[Role];
        Kit.role=Role;Kit.main=Role*4;Kit.grip=Role%3;Kit.scope=0;
        Start();Respawn();Me().mods=tf::Shield;
        Hide=FilmEye;
    };
    auto Place=[&](float E,float N,float Y,float R){
        auto& A=Me();A.p=S->world.stand({E-32,0,N-256});A.vel={};Cmd.yaw=A.yaw=Y;Cmd.pitch=A.pitch=R;
    };
    auto Board=[&](int Id){
        auto& V=S->vehicles[Id];
        V.p=S->world.stand({-32,0,-194},2.3f,2.45f);
        V.yaw=V.turret=0;V.vel={};V.speed=V.tilt=0;V.resetMount();
        Me().p=S->world.stand(V.p+tf::right(0)*(V.dims().x+1.2f));Me().vel={};
        Expect(S->enter(S->localId,Id),TEXT("boarding"));Cmd.yaw=Cmd.pitch=0;
    };
    Cmd.drive=Cmd.strafe=0;Cmd.buttons=Cmd.pressed=0;
    if(D.Cut){
        Preroll=12;
        if(K==0||K==21){
            StartScene(K?9:8,0);Place(6,70,0,0);Preroll=116;
            for(int I=0;I<tf::MAX_VEH;++I)S->vehicles[I].valid=false;
        }
        if(K==11){StartScene(0,0,true);Preroll=62;}
        if(K==12){
            StartScene(2,0);Place(0,106,0,.013f);Preroll=65;
            for(int I=1;I<=4;++I){
                auto& A=S->players[I];
                A.active=A.ready=A.human=true;A.team=1;A.kit.role=I-1;A.kit.main=(I-1)*4;A.hp=100;A.height=1.78f;
                A.p=S->world.stand({-32+(I==1?-.4f:I==2?2.08f:I==3?-4.64f:5.1f),0,-128+I*3.f});
                A.yaw=S->input[I].yaw=3.14159f;A.pitch=S->input[I].pitch=.01f;
            }
        }
        if(K==13){StartScene(0,1);Place(29,73,90*tf::DEG,9*tf::DEG);Preroll=97;}
        if(K==14){
            StartScene(8,1);Place(29,73,90*tf::DEG,.05f);Preroll=90;
            auto Ray=S->world.cast(Me().eyes(),Me().dir(),60.f);
            S->world.explode(Ray.p,6.8f,810,528);
        }
        if(K==15){
            StartScene(9,0);Board(0);Preroll=109;
            auto& Opp=S->vehicles[1];
            Opp.valid=true;Opp.p=S->world.stand({-22,0,-108},1.6f,2.5f);
            Opp.hp=109;Opp.team=1;Opp.yaw=1.14f;Opp.turret=3.14f;
            Opp.speed=0;Opp.vel={};
        }
        if(K==17){StartScene(5,2);Place(21.7f,67,0,.02f);Preroll=79;}
        if(K==18){StartScene(4,0);Board(3);Preroll=111;}
        if(K==16||K==19||K==20)Preroll=0;
    }
    if(Preroll>0){
        if(K==13&&Preroll==62)Cmd.pressed|=tf::Gadget;
        if(K==18&&Preroll<105)Cmd.buttons=tf::Jump;
        if(K==17&&Preroll==32)Cmd.buttons|=tf::Fire;
        --Preroll;P.UpdateListener();int16 B[2200];P.GameSamples(B,1067);return;
    }
    if(K==11){
        Cmd.drive=1;Cmd.strafe=T<44?.76f:0;Cmd.buttons=tf::Run;
        Cmd.yaw=.26f-.35f*shore::Ease(T/65.f);Cmd.pitch=.083f-.085f*shore::Ease(T/78.f);
        if(T==112)Expect(S->metrics.spawned>=64,TEXT("full match"));
    }else if(K==12){
        for(int I=1;I<=4;++I){
            auto& A=S->input[I];A.drive=.58f;A.strafe=(I==3?.81f:I==4?-.5f:0);
            A.buttons=(I==4&&T<92||I==2&&T>37)?tf::Fire|tf::Zoom:0;
        }
        Cmd.yaw=-.019f+.134f*shore::Ease((T-42)/23.f)+.134f*shore::Ease((T-88)/27.f);
        Cmd.pitch=-.019f;
        if(T<98)Cmd.buttons|=tf::Zoom;
        if((T>=16&&T<34)||(T>=63&&T<88))Cmd.buttons|=tf::Fire;
        if(T==102)Cmd.pressed=tf::Reload;
    }else if(K==13){
        if(T<49)Cmd.buttons|=tf::Zoom;
        if(T==26){Cmd.pressed|=tf::Trigger;Cmd.buttons|=tf::Fire;}
        if(T>78)Cmd.drive=.32f;
        if(T==110)Expect(S->world.nBreak>0,TEXT("impact"));
    }else if(K==14){
        Cmd.drive=T<58?.97f:T<80?0.f:-.17f;Cmd.strafe=T<35?-.14f:0.f;
        Cmd.yaw=(90.f-184.f*shore::Ease((T-50)/29.f)+7.f*shore::Ease((T-79)/41.f))*tf::DEG;
        Cmd.pitch=.09f-.132f*shore::Ease(T/68.f)-.052f*shore::Ease((T-70)/30.f);
        if(T==65){
            for(int I=1;I<4;++I){
                auto& A=S->players[I];
                A.active=A.ready=A.human=true;A.team=1;A.kit.role=I;A.kit.main=I*4;A.hp=100;A.height=1.78f;
                A.p=S->world.stand({-5.f-I,0,-183.f+(I-2)*1.6f});
                A.yaw=S->input[I].yaw=90*tf::DEG;A.pitch=S->input[I].pitch=.034f;
            }
        }
        if(T>=65)for(int I=1;I<4;++I){
            S->input[I].drive=.67f;
            S->input[I].buttons=T>86&&I!=1?tf::Fire:0;
        }
        if(T>83&&T<114)Cmd.buttons|=tf::Fire;
        if(T==105)Expect(Scene->Holes>0,TEXT("persistent breach"));
    }else if(K==15||K==16){
        int J=F-1320;Cmd.drive=J<112?1:0;
        auto V=S->vehicles[1].p-S->vehicles[0].p;
        Cmd.yaw=FMath::Lerp(-.24f,V.yaw(),shore::Ease((J-14)/99.f));
        Cmd.pitch=FMath::Lerp(.034f,(V.y-.62f)/FMath::Max(12.f,V.flat()),shore::Ease((J-36)/80.f));
        if(J>=120){Chase=false;Cmd.buttons=tf::Zoom;}
        if(J==143){Cmd.pressed=tf::Trigger;Cmd.buttons|=tf::Fire;}
        if(J==174)Expect(S->vehicles[0].shells<S->vehicles[0].shellCapacity(),TEXT("gun fired"));
    }else if(K==17){
        Cmd.yaw=.23f-.28f*shore::Ease(T/59.f);Cmd.drive=.52f;if(T==3)Cmd.pressed=tf::Reload;
    }else if(K==18||K==19||K==20){
        int J=F-1560;Chase=K!=19;
        Cmd.buttons=J<84?tf::Jump:0;Cmd.drive=.67f;Cmd.strafe=J>104?.21f:0;
        Cmd.yaw=.28f+.64f*shore::Ease((J-37)/150.f);
        Cmd.pitch=-.12f-.26f*shore::Ease((J-25)/100.f)+.26f*shore::Ease((J-181)/59.f);
        if(J==225)Expect(Me().vehicle==3&&S->vehicles[3].p.y>25,TEXT("flight"));
    }
    if(F%30==0)Record(FString::Printf(TEXT("second-%02d"),F/30));
    if(F>=D.First&&(!SheetOnly||T==6||F%15==0)){
        auto Path=QAPath/FString::Printf(TEXT("f%05d.png"),F);
        FScreenshotRequest::RequestScreenshot(Path,false,false);
    }
    TakeSample=true;
}


void FFieldGame::FilmCamera(APlayerController& PC){
    FSpot& D=*Spot;
    const int K=D.Shot,T=D.T;
    const float Seconds=T/30.f;
    if(D.Cut&&PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
    auto& PP=P.Lens->PostProcessSettings;
    if(!FilmEye){
        if(D.Cut){PP=FPostProcessSettings();for(auto* C:D.Lamps)if(C)C->SetVisibility(false);}
        return;
    }
    FilmRadio=FilmHead=0;
    auto U=[&](float A,float B){return shore::Ease((T-A)/(B-A));};
    float N=76,E=21.70f;
    if(K==2)N=65.f+1.97f*Seconds;
    if(K==3)N=70.77f+1.97f*Seconds-1.66f*U(58,116);
    if(K==4||K==5||K==6)N=76.9f;
    if(K==7)N=69.12f+2.03f*Seconds;
    if(K==8)N=73.18f+1.5f*Seconds-1.4f*U(8,55);
    if(K==10)N=76.f+5.2f*Seconds;
    if(K==21)N=77.f+1.93f*Seconds;
    auto Site=[](FVector X){return APromenadePawn::Site(X.X,X.Y,X.Z);};
    FVector O(E,N,S->world.ground({E-32,0,N-256}));
    const bool Group=K==7||K==8||K==10||K==21;
    if(K==4){FilmRadio=U(1,26);FilmHead=-13*U(0,48)+4*U(46,88);}
    if(K==5||K==6){FilmRadio=1-U(37,70);FilmHead=-9+28*U(9,63);}
    if(K==0)FilmHead=16-32*U(10,88);
    if(K==8)FilmHead=24-30*U(1,47);
    // Animate the four performers on their own paths. Their locomotion,
    // breathing, arm IK and gear use the gameplay rig and actual materials.
    for(int I=1;I<=4;++I){
        auto& A=S->players[I];
        A.active=(I==1||Group)&&K!=1&&K!=9;
        if(!A.active)continue;
        static constexpr float DX[]={0,0,-1.38f,1.41f,-2.67f};
        static constexpr float DZ[]={0,0,-1.56f,-2.12f,-3.17f};
        float Advance=(K==8||K==7||K==21)?1.f+.1f*FMath::Sin(Seconds*2+I):1.f;
        float X=E+DX[I]*Advance;
        float Z=N+DZ[I]+(K==7&&I>1?.44f:0.f);
        A.ready=A.human=A.grounded=true;A.team=0;A.hp=100;A.height=1.78f;
        A.kit.role=I-1;A.kit.main=(I-1)*4;A.kit.scope=I==4?2:0;A.kit.grip=I%3;
        A.p={X-32,0,Z-256};A.p.y=S->world.ground(A.p)-(K==2||K==7?.048f:.013f);
        A.yaw=I==1?-.04f:.06f*FMath::Sin(I*5+Seconds*2);
        A.pitch=-.06f+.044f*FMath::Sin(Seconds*2.24f+I);
        if(I==1){
            if(K==0)A.pitch=-.23f+.32f*U(3,61);
            if(K==4)A.pitch=-.05f-.18f*U(6,56);
            if(K==5)A.pitch=-.23f+.34f*U(4,54);
            if(K==8)A.pitch=-.13f+.22f*U(2,61);
        }
        A.aim=K==8&&T>46+I*2||K==10&&T<I*6;
        float Speed=K==10?5.2f:K==2||K==7||K==21?2.f:K==3?2.f*(1-U(61,108)):K==8?1.46f*(1-U(16,54)):0.f;
        A.vel={0,0,Speed};S->input[I].yaw=A.yaw;S->input[I].pitch=A.pitch;
        S->input[I].buttons=0;
    }
    FVector Eye,Look;
    float Angle=45,Aperture=2.8f,Roll=0,Wobble=.08f;
    bool Warm=K==21;
    FVector Subject=O;
    auto& Air=S->vehicles[3];
    Air.valid=K==9;
    switch(K){
    case 0:
        Eye=O+FVector(1.2-.83*T/90.,1.10-.069*T/90.,1.41+.16*U(0,90));
        Look=O+FVector(.002,.217,1.491+.079*U(0,60));Angle=34;Roll=-4+3*U(0,90);Aperture=4.2f;break;
    case 1:
        Eye={19.45+T*.035,56+T*.096,1.05+T*.024};
        Look={22,140,15-T*.067};Angle=69;Roll=1.5f-U(0,84);Subject=Eye;break;
    case 2:
        Eye=O+FVector(-1.43+.53*T/96.,.54-.98*T/96.,.155);
        Look=O+FVector(0,.10,.25);Angle=49;Roll=2.7f;Wobble=.33f;break;
    case 3:
        Eye=O+FVector(-1.62+.016*T,-1.98-.012*T,4.12+T*.023);
        Look=O+FVector(.05,.59,.85);Angle=62;Roll=-6+T*.08f;break;
    case 4:
        Eye=O+FVector(-1.46+T*.004,.84+T*.005,1.34+.285*U(0,90));
        Look=O+FVector(-.065,.235,1.474+.038*U(0,74));Angle=34;Roll=1;Aperture=3.5f;break;
    case 5:case 6:
        Eye=O+FVector(-.64+T*.007,1.03+T*.001,1.475);
        Look=O+FVector(-.046,.215,1.48+.082*U(2,48));Angle=30;Aperture=5.6f;Roll=-2;break;
    case 7:
        Eye=O+FVector(-2.01+T*.043,1.4-.18*U(0,55),.145);
        Look=O+FVector(-.74,-.41,.23);Angle=58;Roll=2.7f;Wobble=.22f;break;
    case 8:
        Eye=O+FVector(.19+T*.007,1.16+4.26*U(-8,84),1.60-.9*U(-4,76));
        Look=O+FVector(-.68*U(0,40),.156,1.54-.46*U(2,64));Angle=39+22*U(0,74);Roll=-2.f;Aperture=4.f;break;
    case 9:{
        Subject={-1+T*.08,45+T*1.15,12+T*.12};
        Air.hp=320;Air.wreck=0;Air.p=shore::From(Site(Subject));Air.yaw=.07f;Air.roll=-.135f;Air.pitch=-.10f;
        Scene->Rides[3].Spool=1;
        Eye={6+T*.023,60+T*.1,3.8};
        Look=Subject+FVector(0,1,.45);Angle=84;Roll=-6+T*.25f;Wobble=.42f;break;
    }
    case 10:
        Eye=O+FVector(1.6-1.99*U(0,90),-5.7+.035*T,1.16-.61*U(0,64));
        Look=O+FVector(-.48,1.8,1.54);Angle=76;Roll=1.4f;Wobble=.37f;break;
    default:
        Eye=O+FVector(-1.83+1.6*U(-12,142),-7.25-T*.016,1.23+T*.024);
        Look=O+FVector(-.6,-.2+T*.045,1.34);Angle=69;Roll=-1+U(0,115);Aperture=5;break;
    }
    Camera=Site(Eye);Facing=(Site(Look)-Camera).Rotation();
    Facing.Pitch+=Wobble*(FMath::Sin(Seconds*5.)+.28*FMath::Sin(Seconds*12.1));
    Facing.Yaw+=Wobble*FMath::Sin(Seconds*4.7+2);Facing.Roll=Roll+Wobble*FMath::Sin(Seconds*7.3);
    P.SetActorLocationAndRotation(Camera,Facing,false,nullptr,ETeleportType::TeleportPhysics);
    P.Aim=Facing;PC.SetControlRotation(Facing);P.Zoom=Angle;P.Lens->SetFieldOfView(Angle);P.Aerial=true;
    const float Flash=(K==0?.75f*U(2,5)*(1-U(6,17)):K==1?.8f*U(38,42)*(1-U(43,56)):K==8?.65f*U(31,34)*(1-U(35,51)):0.f);
    PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=Warm?-.1f:-.86f+Flash;
    PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.41f;
    PP.bOverride_WhiteTemp=true;PP.WhiteTemp=Warm?6910:7700;
    PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.47f;
    PP.bOverride_DepthOfFieldFocalDistance=true;PP.DepthOfFieldFocalDistance=float((Look-Eye).Size()*100.);
    PP.bOverride_DepthOfFieldFstop=true;PP.DepthOfFieldFstop=Aperture;
    PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=.26f;
    PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=2.4f;
    PP.bOverride_MotionBlurTargetFPS=true;PP.MotionBlurTargetFPS=30;
    auto Lamp=[&](int J,FVector V,float Power,FLinearColor Tone){
        auto*& L=D.Lamps[J];if(!L){
            L=Scene->Make<UPointLightComponent>();L->SetCastShadows(false);
            L->SetIntensityUnits(ELightUnits::Candelas);L->SetSourceRadius(23);L->SetAttenuationRadius(840);
        }
        L->SetWorldLocation(Site(Subject+V));L->SetLightColor(Tone);L->SetIntensity(Power);
        L->SetVisibility(K!=1&&K!=9&&!Warm);
    };
    Lamp(0,{-1.54,-1.78,2.24},107000,{1,.216f,.05f});
    Lamp(1,{2.60,.35,2.62},98000+Flash*105000,{.33f,.64f,1});
    Lamp(2,{-.71,1.62,2.12},31000,{.81f,.91f,1});
}



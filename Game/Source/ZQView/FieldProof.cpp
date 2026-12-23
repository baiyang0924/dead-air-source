#include "FieldGame.h"
#include "FieldScene.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

void FFieldGame::Record(const FString& Mark,bool Screenshot){
    int Actors=0;
    for(auto& Body:Scene->Soldiers)if(Body.Visible)++Actors;
    const tf::V View=shore::From(Camera);
    FString Line=FString::Printf(TEXT("%9.3f %-22s f=%d game=%.2f FPS=%.1f page=%d id=%d eye=%.2f,%.2f,%.2f actors=%d meshes=%d clips=%d missing=%d campus=%d/%d applied=%d holes=%d dirty=%d errors=%d\n"),
        FPlatformTime::Seconds()-QAStart,*Mark,QATime,S->time,Frames,int(Page),S->localId,View.x+32.f,View.z+256.f,View.y,Actors,Scene->Library.Num(),Scene->Clips.Num(),Scene->Missing.Num(),Scene->Campus.Num(),Scene->Covered,Scene->ActiveFacades,Scene->Holes,Scene->ChangedCells,S->metrics.badPosition);
    int Present=0;
    for(auto& It:P.WelcomePieces)if(It.IsValid()&&!It->IsHidden()&&It->GetRootComponent()&&It->GetRootComponent()->IsVisible())++Present;
    Line.RemoveFromEnd(TEXT("\n"));
    Line+=FString::Printf(TEXT(" sky=%d rain=%d snow=%d finish=%d former=%d front=%d flags=%d/%d tick=%d seed=%u changes=%d\n"),
        P.Light,P.Rainfall&&P.Rainfall->IsVisible()?1:0,P.Snowfall&&P.Snowfall->IsVisible()?1:0,P.DressedSurfaces.Num(),
        P.FrontSource,P.Front?1:0,Present,P.WelcomePieces.Num(),S->tick,S->rules.seed,int(S->world.changes.size()));
    if(P.WelcomePieces.Num()<22||Present!=(P.Christmas?0:P.WelcomePieces.Num()))++Failures;
    Line.RemoveFromEnd(TEXT("\n"));
    Line+=FString::Printf(TEXT(" water=%.3f pool=%.3f ice=%.3f fragments=%d\n"),Scene->WaterWeight,Scene->PoolsWeight,Scene->SnowWeight,Scene->SmallFragments);
    Line.RemoveFromEnd(TEXT("\n"));
    Line+=FString::Printf(TEXT(" shelter=%d modeSky=%d pace=%d epoch=%d\n"),Scene->RoofEdits,int(S->rules.weather),S->rules.pace,S->rules.forecastStart);
    Line.RemoveFromEnd(TEXT("\n"));
    Line+=FString::Printf(TEXT(" sets=%d swept=%d white=%d volume=%d stagePieces=%d\n"),S->world.razed,S->world.swept,
        S->world.white.start,Scene->VolumeVisible()?1:0,Scene->StagePieces());
    if(Host||Remote||Proof==TEXT("roof")){
        Line.RemoveFromEnd(TEXT("\n"));
        Line+=FString::Printf(TEXT(" roofsum=%08x\n"),FCrc::MemCrc32(Scene->Roof.GetData(),Scene->Roof.Num()));
    }
    if(Host||Remote||Rooms){
        Line.RemoveFromEnd(TEXT("\n"));
        Line+=FString::Printf(TEXT(" peer_count=%d synced=%d digest=%llx list=%d round=%d live=%d removed=%d\n"),
            Host?Host->count():S->humanCount(),Remote?int(Remote->applied):int(S->world.changes.size()),
            static_cast<unsigned long long>(S->world.digest()),Rooms?int(Rooms->rows.size()):-1,S->roundId,Me().alive()?1:0,Scene->Removed.Num());
    }
    QAReport+=Line;
    UE_LOG(LogTemp,Display,TEXT("Proof %s"),*Line);
    FFileHelper::SaveStringToFile(QAReport,*(QAPath/TEXT("test.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    if(Screenshot&&!FeedbackRoll)FScreenshotRequest::RequestScreenshot(QAPath/(Mark+TEXT(".png")),false,false);
}
void FFieldGame::Check(float DT){
    if(QAStage<0||FScreenshotRequest::IsScreenshotRequested())return;
    ++QATime;
    auto Finish=[&](){
        Record(TEXT("finished"));QAStage=-1;
        FFileHelper::SaveStringToFile(TEXT("complete"),*(QAPath/TEXT("finished.txt")));
        FPlatformMisc::RequestExit(false);
    };
    if(QATime==2){P.SetQuality(2);Fov=90;}
    auto Place=[&](float E,float N,float Yaw,float Pitch){
        auto& Q=Me();
        Q.p=S->world.stand({E-32,0,N-256});Q.vel={};
        Cmd.yaw=Q.yaw=Yaw*tf::DEG;Cmd.pitch=Q.pitch=Pitch*tf::DEG;
        Q.mods=tf::Shield|tf::Endless|tf::Infinite;
    };
    if(Proof==TEXT("christmas")){
        if(QAStage==99){Record(FString::Printf(TEXT("passed=%d failed=%d"),Passed,Failures));Finish();}
        else ChristmasCheck(DT);
        return;
    }
    if(MakingMovie){
        if(QAStage==99){
            Record(FString::Printf(TEXT("passed=%d failed=%d"),Passed,Failures));Finish();
        }else Showcase();
        return;
    }
    if(Proof==TEXT("feedback")||Proof==TEXT("duskfx")||Proof==TEXT("wetfx")||AirTest()){
        if(QAStage==99){
            Record(FString::Printf(TEXT("passed=%d failed=%d"),Passed,Failures));Finish();
        }else {
            if(AirTest())AirCheck();
            else FeedbackCheck();
            if(FeedbackRoll)RecordFeedback();
        }
        return;
    }
    if(Proof==TEXT("inspect")||Proof==TEXT("skyhost")||Proof==TEXT("roof")||Proof==TEXT("menus")||Proof==TEXT("match")||Proof==TEXT("structures")||Proof==TEXT("skylab")||Proof==TEXT("rides")||Proof==TEXT("patrol")){
        if(QAStage==99){
            Record(FString::Printf(TEXT("passed=%d failed=%d"),Passed,Failures));
            Finish();
        }else if(Proof==TEXT("menus"))InteractionCheck(DT);
        else if(Proof==TEXT("roof"))ShelterCheck();
        else if(Proof==TEXT("structures"))StructuresCheck();
        else if(Proof==TEXT("skylab"))WeatherMenuCheck();
        else if(Proof==TEXT("skyhost"))ForecastCheck();
        else if(Proof==TEXT("inspect"))InspectCheck();
        else if(Proof==TEXT("rides"))VehiclesCheck();
        else if(Proof==TEXT("patrol"))TrooperCheck();
        else MatchCheck(DT);
        return;
    }
    if(Proof==TEXT("host")||Proof==TEXT("peer")){
        if(QAStage==99)Finish();else LinkCheck();
        return;
    }
    if(Proof==TEXT("loadouts")){
        if(QATime==21){Select(shore::Local);Setup.bots=false;Start();Respawn();}
        if(QATime==51)Place(21.704f,66.25f,3.22f,2.2f);
        if(QATime<98)return;
        int Slot=(QATime-98)/116,Phase=(QATime-98)%116;
        if(Slot>=22){Record(FString::Printf(TEXT("passed=%d failed=%d"),Passed,Failures));Finish();return;}
        auto& Q=Me();
        const FString Key=FString::Printf(TEXT("%02d"),Slot);
        if(Phase==0){
            Cmd.buttons=0;Q.stow();Q.load=0;Q.slot=Slot==16||Slot==17;
            Q.kit.main=Slot<16?Slot:Slot==21?14:0;
            Q.kit.role=Slot==18?1:Q.kit.main/4;
            Q.kit.pistol=Slot%2;Q.kit.scope=Slot>=20?2:(Slot==11||Slot==12||Slot==13||Slot==14)?1:0;
            Q.kit.grip=Slot<16?1+Slot%2:0;Q.kit.mag=(Slot/2)%3;
            Q.kit.muzzle=Slot%3;Q.ammo[0]=Q.kit.capacity(0);Q.ammo[1]=Q.kit.capacity(1);
            if(Slot==18)Q.equipped=tf::Equipment::Launcher;
            if(Slot==19)Q.equipped=tf::Equipment::Grenade;
        }
        if(Phase==54){
            bool Active=Scene->Hands[7]&&Scene->Hands[7]->IsVisible();
            Expect(Active==(Slot<16),TEXT("fore-end visibility"));
            if(Slot<16)Expect(Scene->Hands[1]&&Scene->Hands[1]->GetStaticMesh()==Scene->Model(FString(TEXT("W_"))+shore::Guns[Slot]+(Slot%2?TEXT("_Handle"):TEXT("_Rest"))),TEXT("fore-end hand fit"));
            Record(Key+TEXT("-held"),true);
        }
        if(Phase==58)Cmd.buttons=tf::Zoom;
        if(Phase==98)Record(Key+TEXT("-sight"),true);
        if(Phase==101)Cmd.buttons=0;
        return;
    }
    if(Proof==TEXT("weather")){
        if(QATime==12){
            Select(shore::Create);Select(shore::Sky+int(tf::Weather::Mixed));Select(shore::Time+4);
        }
        if(QATime==64)Record(TEXT("00-select"),true);
        if(QATime==72){CreateLan=false;Setup.bots=false;Start();Respawn();}
        if(QATime==91){
            Place(29,69,90,9);
            auto Hit=S->world.cast(Me().eyes(),Me().dir(),60.f);
            S->world.explode(Hit.p,6.8f,810,528);
        }
        if(QATime==124)Place(21.704f,66.25f,3.22f,5.9f);
        if(QATime<185)return;
        int Index=(QATime-185)/154,Phase=(QATime-185)%154;
        if(Index>=10){
            if(Phase==0){Leave();Select(shore::Local);Select(shore::Sky+int(tf::Weather::Showers));}
            if(Phase==30)Record(TEXT("11-cycle"),true);
            if(Phase==40)Finish();return;
        }
        tf::SkyState Sky=S->rules.weatherAt(0);
        for(int I=0;I<Index;I++)Sky=S->rules.weatherAt(Sky.end);
        auto Jump=[&](int T){S->tick=T;S->time=T*tf::STEP;};
        const FString Key=FString::Printf(TEXT("%02d-sky%02d"),Index+1,int(Sky.current));
        if(!Phase)Jump(Sky.begin);
        if(Phase==21&&Index>0)Jump(Sky.begin+Sky.blendTicks()/2);
        if(Phase==47&&Index>0)Record(Key+TEXT("-front"),true);
        if(Phase==49)Jump(Sky.begin+Sky.blendTicks()+8);
        if(Phase==100)Record(Key,true);
        if(Phase==107)Place(29,69,90,9);
        if(Phase==137&&(Index<=2||Index==7))Record(Key+TEXT("-opening"),true);
        if(Phase==141)Place(21.704f,66.25f,3.22f,5.9f);
        return;
    }
    if(QATime==50)Record(TEXT("01-title"),true);
    if(QATime==53&&Chapter)Leave();
    if(QATime==60){Select(shore::Local);Setup.bots=false;NumSlot=1;}
    if(QATime==84)Record(TEXT("02-options"),true);
    if(QATime==92){Kit={};Start();}
    if(QATime==112)Record(TEXT("03-outfit"),true);
    if(QATime==120)Respawn();
    if(QATime<121)return;
    if(QATime==170)Record(TEXT("04-field"),true);
    if(QATime==177)Cmd.buttons=tf::Zoom;
    if(QATime==205)Record(TEXT("05-ads"),true);
    if(QATime==213)Cmd.buttons=0;
    if(QATime==226){
        Place(0,82,0,-4);
        for(int I=1;I<=3;++I){
            auto& R=S->players[I];R.active=true;R.human=true;R.ready=true;
            R.kit.role=I-1;R.kit.main=(I-1)*4;R.hp=100;R.height=1.78f;
            R.p=S->world.stand(Me().p+tf::V{2.15f*(I-2),0,I==2?3.2f:4.2f});
            R.yaw=S->input[I].yaw=I==2?2.98f:I==1?1.12f:-.44f;
            S->input[I].buttons=I==3?0:tf::Zoom;
        }
    }
    if(QATime==269)Record(TEXT("06-actors"),true);
    if(QATime==279){
        for(int I=1;I<=3;++I)S->players[I].active=false;
        Place(29,69,90,9);
    }
    if(QATime==318)Record(TEXT("07-facade"),true);
    if(QATime==325){
        auto Ray=S->world.cast(Me().eyes(),Me().dir(),60.f);
        Record(FString::Printf(TEXT("contact %d %.2fm"),Ray.id,Ray.t));
        S->world.explode(Ray.p,6.8f,810,528);
    }
    if(QATime==331)Record(TEXT("08-fire"),true);
    if(QATime==499)Record(TEXT("09-opening"),true);
    if(QATime==507)Place(0,4,-32,2);
    if(QATime==550)Record(TEXT("10-vehicles"),true);
    if(QATime==557){
        auto& V=S->vehicles[0];
        Me().p=S->world.stand(V.p+tf::right(V.yaw)*2.6f);
        S->enter(S->localId,0);Cmd.yaw=V.turret;Cmd.pitch=0;
    }
    if(QATime==609)Record(TEXT("11-drive"),true);
    if(QATime==616){Leave();S->world.reset();}
    if(QATime==632)Finish();
}

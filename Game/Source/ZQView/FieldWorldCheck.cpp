#include "FieldScene.h"
#include "Places.h"
#include "CampusLights.h"
#include "Engine/StaticMesh.h"

void FFieldGame::WeatherMenuCheck(){
    int N=QATime;
    if(N==20){Select(shore::Local);Expect(Setup.weather==tf::Weather::Mixed,TEXT("default dynamic skies"));}
    if(N==52){Record(TEXT("00-setup"),true);}
    if(N==65)Select(shore::PreviewWeather);
    if(N==120){Expect(Page==shore::Page::Preview&&P.Light==0,TEXT("avenue"));Record(TEXT("01-avenue"),true);}
    if(N<140)return;
    int Block=(N-140)/92,F=(N-140)%92;
    if(Block<10){
        if(F==0){Select(shore::Viewpoint+Block%6);Select(shore::NextWeather);SampleStart=Clock-3.6f;}
        if(F==67){
            auto Step=tf::skyAt(tf::Weather::Mixed,184,0);
            for(int I=0;I<=Block;++I)Step=tf::skyAt(tf::Weather::Mixed,184,Step.end);
            Expect(int(Step.current)==P.Light&&ActivePoint==Block%6,TEXT("correct sample"));
            Record(FString::Printf(TEXT("%02d-sample"),2+Block),true);
        }
        return;
    }
    if(Block==10){
        if(F==0){Select(shore::Sky+5);Select(shore::Viewpoint);}
        if(F==68){Expect(P.Light==ZQ::Snow&&Scene->SnowWeight>.999f,TEXT("snow preset"));Record(TEXT("12-snow"),true);}
        if(F==78)Select(shore::Confirm);
        if(F==81){Expect(Page==shore::Page::Prepare&&Setup.weather==tf::Weather::Snow&&P.Light==ZQ::Snow,TEXT("retain choice"));Select(shore::PreviewWeather);Select(shore::Sky+11);}
        return;
    }
    if(Block<=13){
        if(F==0&&Block>11)Select(shore::NextWeather);
        if(F==25&&Block==12)SampleStart=Clock-1.5f;
        if(F==40&&Block==12){
            Expect(Scene->WaterWeight>0&&Scene->WaterWeight<1,TEXT("partial wet road"));Record(TEXT("13-forming"),true);
        }
        if(F==49)SampleStart=Clock-4.f;
        if(F==79){
            Expect(P.Light==(Block==11?0:Block==12?8:9),TEXT("shower loop"));
            if(Block==13){Expect(Scene->WaterWeight==1&&Scene->RainWeight<.001f&&Scene->PoolsWeight>.9f,TEXT("damp road"));Record(TEXT("14-wet"),true);}
        }
        return;
    }
    if(F==0){Back();Setup.bots=false;Select(shore::Begin);}
    if(F==25){Expect(S->rules.weather==tf::Weather::Showers&&P.Light==0&&Scene->Cover==0,TEXT("preview has no effect on actual timeline"));Record(TEXT("15-ready"),true);}
    if(F==32){Leave();QAStage=99;}
}
void FFieldGame::ShelterCheck(){
    const int T=QATime;
    const FVector Site(74.375,65.875,21.3);
    auto Cover=[&](float Height){return Scene->ShelterAt({Site.X,Site.Y,Height});};
    if(T==24){Select(shore::Local);Setup.bots=false;Select(shore::Sky+8);Start();Respawn();}
    if(T<26)return;
    Me().mods=tf::Shield;Hide=true;
    if(T==86){
        Expect(Cover(21.3f)>.9f&&Cover(17)>.99f&&Cover(25)==0,TEXT("initial cover"));
        Expect(!Scene->RoofEdits,TEXT("unchanged chart"));
        Record(TEXT("01-sheltered"),true);
    }
    if(T==91){
        for(int I=0;I<S->world.cellCount;++I){
            const auto& A=S->world.parts[I];
            const tf::V Center{float(Site.X)-32,22.3f,float(Site.Y)-256};
            if(A.hi().y>20.f&&(A.c-Center).flat2()<18)S->world.impact(I,A.c,1100,34);
        }
    }
    if(T==175){
        Expect(Cover(21.3f)<.01f&&Cover(17.f)>.91f,TEXT("rain reaches surviving slab"));
        Expect(Scene->RoofEdits>=120&&Scene->RainWeight>.99f&&P.Light==8,TEXT("rain and changed roof"));
        Expect(Scene->ShelterAt({91.2,65.5,18.})>.95f,TEXT("adjacent cover retained"));
        Record(TEXT("02-open"),true);
    }
    if(T==182)S->rules.weather=tf::Weather::Snow;
    if(T==261){
        Expect(Scene->RoofEdits>=120&&Scene->SnowWeight>.99f&&P.Light==5,TEXT("snow in same opening"));
        Record(TEXT("03-flakes"),true);
    }
    if(T==271){S->end(0);Select(shore::Again);}
    if(T==280){
        Expect(Scene->RoofEdits==0&&Scene->Roof==Scene->BaselineRoof&&Cover(21.3f)>.9f,TEXT("roof completely restored"));
        Respawn();
    }
    if(T==343)Record(TEXT("04-restored"),true);
    if(T==357){Leave();QAStage=99;}
}
void FFieldGame::StructuresCheck(){
    auto& W=S->world;
    if(QATime==21){Select(shore::Local);Setup.bots=false;Duration=4;Start();Respawn();}
    if(QATime<34)return;
    Me().mods=tf::Shield|tf::Endless;
    if(QATime==34){
        Me().p=W.stand({-3,0,-187});Cmd.yaw=Me().yaw=90*tf::DEG;Cmd.pitch=Me().pitch=9*tf::DEG;
    }
    if(QATime==75)Record(TEXT("01-pristine"),true);
    if(QATime==81)W.explode(W.cast(Me().eyes(),Me().dir(),60.f).p,6.7f,810,311);
    if(QATime==194)Record(TEXT("02-wall"),true);
    if(QATime==204){
        int Tested=0;
        for(const auto& Group:W.lattice){
            if(Group.ids.empty())continue;
            int K=Group.ids.front();float Best=-100;
            for(int I:Group.ids){
                const auto& Pt=W.parts[I];
                float Score=-FMath::Abs(Pt.c.y-2.f)+Pt.h.y+FMath::Min(Pt.h.x,Pt.h.z);
                if(Pt.live()&&Score>Best){Best=Score;K=I;}
            }
            auto Pt=W.parts[K];
            const int Count=W.nBreak;
            W.explode(Pt.c,5,475,76293);
            Expect(!W.parts[K].live()&&W.nBreak>Count&&!W.blocked(tf::Box{Pt.c,{.04f,.04f,.04f}}),TEXT("open collision in group"));
            ++Tested;
        }
        Expect(Tested==54,TEXT("54 groups"));
        Record(FString::Printf(TEXT("openings in %d groups"),Tested));
    }
    if(QATime==215){
        for(auto& Facade:Scene->Campus)Scene->ApplyMask(Facade);
        Expect(Scene->ActiveFacades==Scene->Campus.Num()&&Scene->Covered==244&&Scene->Fixtures.Num()==6984&&Scene->FixtureMembers==9994,TEXT("all covered meshes"));
        Expect(Scene->Missing.IsEmpty(),TEXT("dry materials"));
    }
    if(QATime<235)return;
    const int Segment=(QATime-235)/84,Elapsed=(QATime-235)%84;
    if(Segment<10){
        tf::SkyState Sky=S->rules.weatherAt(0);
        for(int I=0;I<Segment;++I)Sky=S->rules.weatherAt(Sky.end);
        if(Elapsed==0){S->tick=Sky.begin+Sky.blendTicks()+2;S->time=S->tick*tf::STEP;}
        if(Elapsed==60){
            Expect(Scene->Holes>400&&Scene->Missing.IsEmpty()&&P.Light==int(Sky.current),TEXT("all cuts in each finish"));
            Expect(Scene->ActiveFacades==Scene->Campus.Num(),TEXT("mask retained"));
            int WithMask=0,LostMask=0;
            for(const auto& Row:Scene->Campus)for(int I=0;I<Row.Saved.Num();++I){
                auto* Source=Row.Saved[I]?Row.Saved[I]:Row.Component->GetStaticMesh()->GetMaterial(I);
                if(!Source)continue;
                auto* Live=Scene->Masked.FindRef(Source);
                ++WithMask;
                if(!Live||Row.Component->GetMaterial(I)!=Live)++LostMask;
            }
            Expect(WithMask>600&&LostMask==0,*FString::Printf(TEXT("check %d/%d damaged slots"),LostMask,WithMask));
            Expect(Scene->CampusNight&&Scene->CampusNight->IsHidden()==(P.Light!=ZQ::Moonlight),TEXT("night rig follows sky"));
            if(Segment==0||Segment==1||Segment==2||Segment==4||Segment==5||Segment==7||Segment==9)Record(FString::Printf(TEXT("03-check%02d"),Segment),true);
        }
        return;
    }
    if(Segment==10){
        if(Elapsed==0)for(int I:W.lattice[10].ids)if(W.parts[I].level==10)W.impact(I,W.parts[I].c,500,3);
        if(Elapsed==70)Record(TEXT("04-release"),true);
        return;
    }
    if(Segment<13)return;
    if(Elapsed==2){
        Record(FString::Printf(TEXT("fallen=%d settled=%d broken=%d"),W.nCollapse,W.nResting,W.nBreak));
        Expect(W.nCollapse>80,TEXT("unsupported pieces fall"));
        S->end(0);
    }
    if(Elapsed==7)Select(shore::Again);
    if(Elapsed==19){
        Expect(!W.nBreak&&!W.nResting&&!Scene->Holes&&!Scene->ActiveFacades&&!Scene->Cover,TEXT("fresh campus"));
        for(const auto& F:Scene->Campus)Expect(!F.Applied&&F.Saved.IsEmpty(),TEXT("original slots restored"));
        Record(TEXT("05-reset"),true);
        Respawn();
    }
    if(Elapsed==43){Me().p=W.stand({-3,0,-187});Cmd.yaw=Me().yaw=90*tf::DEG;Cmd.pitch=Me().pitch=9*tf::DEG;}
    if(Elapsed==68)Record(TEXT("06-pristine"),true);
    if(Elapsed==77){Leave();QAStage=99;}
}


// Time jumps use normal match ticks. Each assertion runs on the following
// frame, after the real renderer has applied its materials and overlays.
void FFieldGame::ForecastCheck(){
    int N=QATime;
    if(N==15){Select(shore::Local);Setup.bots=false;Start();Respawn();}
    if(N<25)return;
    using W=tf::Weather;
    auto Set=[&](int Tick){S->tick=Tick;S->time=S->tick*tf::STEP;};
    auto Choose=[&](W Sky){
        Select(shore::Mods);Select(shore::LiveSky+int(Sky));Select(shore::Back);
    };
    if(N==37){
        auto& Q=Me();Q.p=S->world.stand({-10.3f,0,-189.75f});Q.mods=tf::Shield;
        Q.yaw=Cmd.yaw=.056f;Q.pitch=Cmd.pitch=.10f;
    }
    if(N==80){Choose(W::Rain);Set(S->tick+124);}
    if(N==87){
        Expect(P.Light==8&&Scene->WaterWeight>.38f&&Scene->WaterWeight<.79f,TEXT("in flight"));
        Select(shore::Mods);Select(shore::LiveSky+5);
    }
    if(N==100){
        Expect(PendingSky==5&&P.Light==8&&Paused,TEXT("queued front"));
        Record(TEXT("01-queue"),true);
    }
    if(N==102){
        Select(shore::Back);Set(S->rules.forecastStart+244);
    }
    if(N==105){
        Expect(PendingSky<0&&P.Light==5&&S->rules.departure==W::Rain,TEXT("queued switch starts"));
        Set(S->rules.forecastStart+118);
    }
    if(N==112){
        Expect(Scene->SnowWeight==0&&Scene->WaterWeight>.15f&&Scene->WaterWeight<.81f,TEXT("dry before accumulating snow"));
        Set(S->rules.forecastStart+361);
    }
    if(N==120){
        Expect(Scene->SnowWeight>.25f&&Scene->WaterWeight==0,TEXT("snow only"));
        Set(S->rules.forecastStart+495);
    }
    if(N==165)Record(TEXT("02-snow"),true);
    if(N==168){Choose(W::Rain);Set(S->rules.forecastStart+60);}
    if(N==173){
        Expect(Scene->WaterWeight==0&&Scene->SnowWeight>.16f&&Scene->SnowWeight<.8f,TEXT("melt before rain"));
        Set(S->rules.forecastStart+180);
    }
    if(N==180){
        Expect(Scene->WaterWeight>.2f&&Scene->SnowWeight==0,TEXT("wet only"));
        Set(S->rules.forecastStart+275);
    }
    if(N==230){
        Expect(Scene->RainWeight>.999f&&Scene->Cover==1,TEXT("manual rain"));
        Record(TEXT("03-rain"),true);
    }
    if(N==232){
        Select(shore::Mods);Select(shore::LiveSky+10);Select(shore::SkyPace+2);
    }
    if(N==240){
        auto H=S->rules.weatherAt(S->tick);
        Expect(S->rules.pace==2&&H.current==W::Rain&&H.end>S->tick&&H.end-S->tick<=31*60,TEXT("fast timeline resumes from rain"));
        Record(TEXT("04-resume"),true);
    }
    if(N==242){
        Set(S->rules.weatherAt(S->tick).end+9*60);Select(shore::Back);
    }
    if(N==306){
        Expect(Scene->RainWeight==0&&Scene->PoolsWeight>.90f&&P.Light==9,TEXT("damp after resume"));
        Record(TEXT("05-clear"),true);
    }
    if(N==309){
        Select(shore::Mods);Select(shore::LiveSky+6);Select(shore::LiveSky+3);Select(shore::LiveSky+6);
        Expect(S->rules.departure==W::AfterRain&&S->rules.weather==W::Moon,TEXT("paused edits preserve first source"));
        Select(shore::Back);Set(S->tick+13*60);
    }
    if(N==454){
        Expect(P.Light==6&&Scene->Cover==0&&P.FrontSource<0,TEXT("dry night"));
        Record(TEXT("06-lights"),true);
    }
    if(N==456){
        Choose(W::Showers);Set(S->tick+13*60);
    }
    if(N==544){
        auto M=S->rules.weatherAt(S->tick);
        Expect(P.Light==0&&M.current==W::Clear&&S->rules.weather==W::Showers,TEXT("cycle from moon"));
        S->end(0);
    }
    if(N==564)Select(shore::Again);
    if(N==585){
        Expect(P.Light==0&&S->rules.weather==W::Mixed&&S->rules.pace==1&&S->rules.forecastStart==-1,TEXT("match weather restored"));
        Record(TEXT("07-reset"),true);QAStage=99;
    }
}

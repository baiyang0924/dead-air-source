#include "FieldGame.h"
#include "FieldScene.h"

// Only enabled with the unattended off-screen proof flags. Both executables
// use the normal game menus, room discovery, packets and game clocks.
void FFieldGame::LinkCheck(){
    using Pg=shore::Page;
    double Now=FPlatformTime::Seconds()-QAStart;
    if(Now>138.){
        Record(TEXT("timed-out"),true);QAStage=99;return;
    }
    if(QATime<25)return;
    auto Step=[&](const TCHAR* Mark,bool Shot=true){Record(Mark,Shot);QAWhen=Now;++QAStage;};
    auto To=[&](int Sec){S->tick=Sec*60;S->time=float(Sec);};
    double Time=Now-QAWhen;
    if(Proof==TEXT("host")){
        // Exercise both the late-join baseline and live reliable deltas. The
        // client must hide the grouped meshes even if their FX packets expire.
        auto ClearProp=[&](int Style){
            auto& W=S->world;
            for(int Id=W.cellCount;Id<W.fixedCount;++Id){
                const auto& Part=W.parts[Id];
                if(Part.style!=Style||!Part.live())continue;
                const tf::Footprint Body{Part.c,{.08f,.12f,.08f},.46f};
                if(W.mow(Body,tf::X*.81f,tf::scramble(Id))>0)return;
            }
            Expect(false,TEXT("networked fixture"));
        };
        switch(QAStage){
        case 0:
            Nickname=TEXT("ZQ_TEST_HOST");
            Select(shore::Create);Select(shore::Sky+int(tf::Weather::Mixed));Select(shore::Time+4);
            Setup.bots=false;Select(shore::Begin);
            if(!Host){Record(TEXT("host-error"));QAStage=99;break;}
            Select(shore::Deploy);Step(TEXT("opened"),false);break;
        case 1:
            if(!Me().alive()||Time<.55)break;
            Me().p=S->world.stand({-3,0,-187});
            Cmd.yaw=Me().yaw=90*tf::DEG;Cmd.pitch=Me().pitch=9*tf::DEG;
            Me().mods=tf::Shield|tf::Infinite;
            S->world.explode(S->world.cast(Me().eyes(),Me().dir(),60.f).p,6.8f,810,528);
            // The joining player also receives the opening in the roof and
            // derives precipitation coverage from the replicated cells.
            for(int I=0;I<S->world.cellCount;++I){
                const auto& A=S->world.parts[I];
                if(A.hi().y>20.f&&(A.c-tf::V{42.375f,22.3f,-190.125f}).flat2()<18)S->world.impact(I,A.c,1100,34);
            }
            ClearProp(0);ClearProp(2);
            To(62);Step(TEXT("impact"),false);break;
        case 2:
            if(Scene->Holes>0&&P.Light==8&&Time>1.)Step(TEXT("rain-before-join"));
            break;
        case 3:
            if(S->time>80)To(80);
            if(Host->count()==2&&S->players[1].alive())Step(TEXT("rain-joined"));
            break;
        case 4:
            if(Time>2.75){
                ClearProp(1);ClearProp(3);
                To(111);Step(TEXT("received-control"),false);
            }
            break;
        case 5:
            if(P.Light==9&&Time>2.75){Step(TEXT("after-rain"));To(430);}
            break;
        case 6:
            if(P.Light==5&&Time>3.2){
                Step(TEXT("snow"));
                Select(shore::Mods);Select(shore::LiveSky+8);Select(shore::Back);
                To(442);
            }
            break;
        case 7:
            if(P.Light==8&&Time>2.95){
                Step(TEXT("host-rain"));
                Select(shore::Mods);Select(shore::LiveSky+10);Select(shore::SkyPace+2);Select(shore::Back);
                auto H=S->rules.weatherAt(S->tick);
                if(H.end>0)To(H.end/60+11);
            }
            break;
        case 8:
            if(P.Light==9&&S->rules.pace==2&&Time>3){Step(TEXT("resumed-weather"));Cmd.pressed=tf::CallFinale;}
            break;
        case 9:
            if(Me().finale()&&!Me().raiseTime&&Time>.91&&!S->world.white.used()){
                if(!(Cmd.buttons&tf::Fire))Cmd.pressed=tf::Trigger;
                Cmd.buttons=tf::Fire;
            }
            if(S->world.white.used()){Cmd.buttons=0;ObservePass=true;}
            if(S->world.razed==47&&S->tick-S->world.white.start>=1100&&Scene->VolumeVisible()){
                Step(TEXT("whiteout"));
            }
            break;
        case 10:
            if(Time>3.2){ObservePass=false;S->end(0);QAWhen=Now;++QAStage;}
            break;
        case 11:
            if(Page==Pg::Results&&Time>2.3){Step(TEXT("host-results"));Select(shore::Again);}
            break;
        case 12:
            if(Time>2.5&&Page==Pg::Outfit&&Host->count()==2){Step(TEXT("new-deployment"));Respawn();}
            break;
        case 13:
            if(Time>1.&&Me().alive()&&S->players[1].alive())Step(TEXT("restarted"));
            break;
        case 14:
            if(Time>3.){Leave();QAStage=99;}break;
        }
        return;
    }
    if(QAStage>=3&&QAStage<14&&!Remote){
        Record(TEXT("lost-connection"),true);QAStage=99;return;
    }
    switch(QAStage){
    case 0:
        Nickname=TEXT("ZQ_TEST_PEER");Select(shore::Find);Step(TEXT("search"),false);break;
    case 1:
        if(Rooms&&Time>.85){
            bool Found=false;
            for(auto& R:Rooms->rows)if(R.title=="ZQ_TEST_HOST"&&R.compatible)Found=true;
            if(Found)Step(TEXT("discovered"));
            else if(!Rooms->running){SetPage(Pg::Rooms);QAWhen=Now;}
        }
        break;
    case 2:
        if(!Rooms||Time<.37)break;
        for(int I=0;I<int(Rooms->rows.size());I++)if(Rooms->rows[I].title=="ZQ_TEST_HOST"){
            Select(shore::Room+I);Step(TEXT("connecting"),false);break;
        }
        break;
    case 3:
        if(Page==Pg::Outfit&&P.Light==8&&Scene->Holes>0&&Time>.55){Step(TEXT("rain-deployment"));Respawn();}
        break;
    case 4:
        if(Me().alive()&&Time>.6){Step(TEXT("rain-joined"));Cmd.drive=.93f;Cmd.buttons=tf::Run;}
        break;
    case 5:
        if(Time>.67){Cmd.drive=0;Cmd.buttons=0;}
        if(P.Light==9&&Time>2.6)Step(TEXT("after-rain"));
        break;
    case 6:
        if(P.Light==5&&Time>3.1)Step(TEXT("snow"));
        break;
    case 7:
        if(P.Light==8&&S->rules.weather==tf::Weather::Rain&&Scene->RainWeight>.99f&&Time>2.45)Step(TEXT("host-rain"));
        break;
    case 8:
        if(P.Light==9&&S->rules.pace==2&&S->rules.weather==tf::Weather::Mixed&&Time>2.50)Step(TEXT("resumed-weather"));
        break;
    case 9:
        if(S->world.white.used())ObservePass=true;
        if(S->world.razed==47&&S->tick-S->world.white.start>=1100&&Scene->VolumeVisible()){
            Step(TEXT("whiteout"));
        }
        break;
    case 10:
        if(Page==Pg::Results){ObservePass=false;Step(TEXT("peer-results"));++QAStage;}
        break;
    case 12:
        if(Page==Pg::Outfit&&P.Light==0&&Scene->Holes==0){Step(TEXT("new-deployment"));Respawn();}
        break;
    case 13:
        if(Time>1.&&Me().alive()&&S->players[0].alive())Step(TEXT("restarted"));
        break;
    case 14:
        if(!Remote&&Page==Pg::Rooms){Step(TEXT("closed"));QAStage=99;}
        break;
    }
}

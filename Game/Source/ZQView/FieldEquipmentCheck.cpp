#include "FieldScene.h"
#include "Components/PoseableMeshComponent.h"

void FFieldGame::VehiclesCheck(){
    if(QATime==24){Select(shore::Local);Setup.bots=false;Select(shore::Sky);Start();Respawn();}
    if(QATime<65)return;
    int ID=(QATime-65)/430,N=(QATime-65)%430;
    if(ID>3){Leave();QAStage=99;return;}
    auto& V=S->vehicles[ID];auto& Q=Me();
    Q.mods=tf::Shield|tf::Endless;
    auto Test=[&](bool Ok,const TCHAR* Desc){Expect(Ok,*FString::Printf(TEXT("%s %s"),shore::Vehicle[ID],Desc));};
    auto Shot=[&](const TCHAR* Mark){Record(FString::Printf(TEXT("%d-%s"),ID,Mark),true);};
    Cmd.drive=Cmd.strafe=0;Cmd.buttons=0;
    if(N==0){
        if(Q.vehicle>=0)S->exit(Q.id,true);
        Test(V.valid&&V.live()&&int(V.kind)==ID,TEXT("spawn"));
        V.p=S->world.stand({-32+float(ID)*.34f,0,-198},2.3f,2.45f);V.yaw=V.turret=0;
        V.vel={};V.speed=V.tilt=0;V.resetMount();
        Q.p=S->world.stand(V.p+tf::right(0)*6.81f+tf::forward(0)*7.14f);
        Q.vel={};
        Cmd.yaw=Q.yaw=(V.p-Q.p).yaw();
        Cmd.pitch=Q.pitch=ID==3?.027f:-.041f;
    }
    if(N==43){Hide=true;Shot(TEXT("01-exterior"));}
    if(N==51){
        Hide=false;Q.p=S->world.stand(V.p+tf::right(V.yaw)*(V.dims().x+1.2f));Q.vel={};
        Test(S->nearestRide(Q)==ID,TEXT("boarding distance"));
        Cmd.pressed|=tf::UseKey;
    }
    if(N==59)Test(Q.vehicle==ID&&Q.seat==0,TEXT("enter"));
    if(N>=76&&N<194){Cmd.drive=.86f;if(V.rotor())Cmd.buttons|=tf::Jump;}
    if(N>=150&&N<187)Cmd.strafe=.4f;
    if(N>=194&&N<225)Cmd.buttons|=tf::Brake;
    if(N==120){Test(V.vel.len()>1,TEXT("driving"));Shot(TEXT("02-drive"));}
    if(N==144)Chase=false;
    if(N==180){
        Test(Scene->Cockpit&&Scene->Cockpit->IsVisible()&&!Scene->Rides[ID].Pieces[0]->IsVisible(),TEXT("interior"));
        Test(!V.rotor()||V.p.y>6,TEXT("take-off"));Shot(TEXT("03-cabin"));
    }
    if(N==209){Cmd.pitch=V.rotor()?-.145f:.05f;Cmd.yaw=.075f;}
    if(N>=217&&N<257)Cmd.buttons|=tf::Zoom;
    if(N==240)Shot(TEXT("04-optics"));
    if(N==241){Cmd.buttons|=tf::Fire;Cmd.pressed|=tf::Trigger;}
    if(N==246){Test(V.shells<V.shellCapacity(),TEXT("main round"));Shot(TEXT("05-fire"));}
    if(N==275)Cmd.pressed|=tf::Sidearm;
    if(N>=309&&N<324)Cmd.buttons|=tf::Fire;
    if(N==329){Test(V.weapon==1&&V.belt<V.beltCapacity(),TEXT("secondary"));Shot(TEXT("06-secondary"));}
    if(N==332){Chase=true;Cmd.pressed|=tf::Seat;}
    if(N==342)Test(Q.seat==1&&V.controller()==Q.id,TEXT("gunner"));
    if(N==344)Cmd.pressed|=tf::Seat;
    if(N==354){Test(Q.seat==2&&V.controller()!=Q.id,TEXT("passenger"));Shot(TEXT("07-passenger"));}
    if(N==355)Cmd.pressed|=tf::Seat;
    if(N==366)Test(Q.seat==0&&V.controller()==Q.id,TEXT("driver"));
    if(N==381)Cmd.pressed|=tf::UseKey;
    if(N==410){
        Test(Q.vehicle<0&&Scene->Cockpit&&!Scene->Cockpit->IsVisible()&&Scene->Hands[0]&&Scene->Hands[0]->IsVisible(),TEXT("leave"));
        Shot(TEXT("08-leave"));
    }
    if(N==421){
        V.p=V.spawn;V.vel={};V.speed=V.tilt=0;V.turret=V.yaw=0;
    }
}
void FFieldGame::TrooperCheck(){
    if(QATime==24){Select(shore::Local);Setup.bots=false;Select(shore::Sky);Start();Respawn();}
    if(QATime<66)return;
    int N=QATime-66;
    auto& Me0=Me();Me0.mods=tf::Shield|tf::Endless;Hide=true;
    if(!N){
        Me0.p=S->world.stand({-32,0,-180});Cmd.yaw=Me0.yaw=0;Cmd.pitch=Me0.pitch=-.14f;
        for(int I=1;I<=4;++I){
            auto& A=S->players[I];A.active=A.ready=A.human=true;A.kit.role=I-1;A.kit.main=(I-1)*4;
            A.kit.scope=I==4?2:0;A.kit.grip=I%3;A.hp=100;A.height=1.78f;
            A.p=S->world.stand(Me0.p+tf::V{1.51f*(I-2.5f),0,3.04f});
            A.yaw=S->input[I].yaw=0;A.pitch=S->input[I].pitch=-.02f;
        }
    }
    for(int I=1;I<=4;++I){
        auto& A=S->players[I];
        auto& In=S->input[I];
        In.buttons=0;In.drive=0;In.strafe=0;
        if(N==58){
            auto& Man=Scene->Soldiers[I];
            Expect(Man.Visible&&Man.Pack&&Man.Pack->IsVisible()&&Man.PackKey==I-1+4*A.team,TEXT("class gear attached"));
        }
        if(N>64)In.yaw=UE_PI+.15f*(I-2.5f);
        if(N>=142&&N<257)In.buttons|=tf::Zoom;
        if(N>178&&N<254)In.buttons|=tf::Duck;
        if(N>=261&&N<394)In.buttons|=tf::Prone;
        if(N>=405&&N<483){In.drive=.82f;In.yaw=I*-.16f;In.buttons|=tf::Run;}
    }
    if(N==57)Record(TEXT("01-kit"),true);
    if(N==136)Record(TEXT("02-faces"),true);
    if(N==175)Record(TEXT("03-aim"),true);
    if(N==231)Record(TEXT("04-crouch"),true);
    if(N==267)Cmd.pitch=-.315f;
    if(N==374)Record(TEXT("05-prone"),true);
    if(N==404)Cmd.pitch=-.05f;
    if(N==430)Record(TEXT("06-sprint"),true);
    if(N==474)Record(TEXT("07-run"),true);
    if(N==500){Leave();QAStage=99;}
}


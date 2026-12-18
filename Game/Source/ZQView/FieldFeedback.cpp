#include "FieldGame.h"
#include "FieldScene.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "ProceduralMeshComponent.h"

// Deterministic unattended checks exercise the same vehicles, bullets, rigid
// footprints, pose clips and draw buffers used in local and LAN games.
void FFieldGame::FeedbackCheck(){
    using namespace shore;
    const int N=QATime;
    const bool Night=Proof==TEXT("duskfx"),Wet=Proof==TEXT("wetfx");
    auto& W=S->world;
    if(N==15){
        Select(shore::Local);NumSlot=4;Setup.bots=false;
        Setup.weather=Night?tf::Weather(6):Wet?tf::Weather::Rain:tf::Weather::Clear;
        Setup.mode=tf::Mode::Conquest;Setup.map=0;
        Kit={};Start();Respawn();
    }
    if(N<=17)return;
    auto& Q=Me();
    auto At=[&](float E,float North){return W.stand({E-32,0,North-256});};
    auto Place=[&](float E,float North,float Yaw,float Pitch){
        Q.p=At(E,North);Q.vel={};Q.grounded=true;
        Cmd.yaw=Q.yaw=Yaw*tf::DEG;Cmd.pitch=Q.pitch=Pitch*tf::DEG;
    };
    auto Rider=[&](int Id,int Slot,float E,float North,float Yaw,float Pitch){
        auto& V=S->vehicles[Slot];auto& A=S->players[Id];
        A.active=A.ready=A.human=true;A.hp=100;A.dead=0;A.shield=0;
        V.p=At(E,North);V.speed=V.roll=V.pitch=0;V.vel={};V.yaw=V.turret=Yaw*tf::DEG;V.tilt=Pitch*tf::DEG;
        A.p=V.p+tf::right(V.yaw)*2.7f;
        Expect(S->enter(Id,Slot,0),TEXT("driver entry"));
        S->input[Id].yaw=V.yaw;S->input[Id].pitch=V.tilt;
        if(Id==S->localId){Cmd.yaw=V.yaw;Cmd.pitch=V.tilt;}
    };
    if(N==20){
        Expect(Scene->FixtureMembers==9994&&Scene->Missing.IsEmpty(),TEXT("bindings and materials"));
        Place(0,78,0,-2);
    }
    if(N==54)Record(TEXT("01-view"),true);
    if(N==60)Cmd.buttons=tf::Fire;
    if(N==62)Record(TEXT("02-burst"),true);
    if(N==66)Record(TEXT("03-follow"),true);
    if(N==76){
        Cmd.buttons=0;
        Expect(Scene->SeenShots>1&&Scene->LightLines.Mesh&&Scene->LightLines.Mesh->IsVisible(),TEXT("local tracer stream"));
    }
    if(N==92){
        Place(0,82,0,-6);
        for(int I=1;I<=3;I++){
            auto& A=S->players[I];A.active=A.ready=A.human=true;A.hp=100;A.shield=0;
            A.p=W.stand(Q.p+tf::V{2.2f*(I-2),0,6.f});A.yaw=S->input[I].yaw=UE_PI;
            A.kit.main=I*4;A.height=1.78f;A.tag=5;
        }
    }
    if(N==119)Record(TEXT("04-standing"),true);
    if(N==128){
        S->damage(1,120,0,0,Q.p);
        S->damage(2,120,3,0,Q.p);
    }
    if(N==156)Record(TEXT("05-fall"),true);
    if(N==207){
        Expect(S->players[1].down()&&S->players[2].down(),TEXT("both teams down"));
        for(int I:{1,2}){
            const auto& Body=Scene->Soldiers[I];
            Expect(Body.Pose==14&&Body.Position>.94f,TEXT("grounded pose held"));
            for(auto* Part:Body.Firearm)Expect(!Part||!Part->IsVisible(),TEXT("no weapons when down"));
        }
        Record(TEXT("06-downed"),true);
    }
    if(N==219){
        for(int I=1;I<=3;I++)S->players[I].active=false;
        Rider(0,0,-3,60,0,0.22f);
        Rider(1,6,1,145,-177.3f,1.12f);
    }
    if(N==247)Record(TEXT("07-tank"),true);
    if(N==252)Cmd.buttons=tf::Fire;
    if(N==253)Cmd.buttons=0;
    if(N==265)Record(TEXT("08-cannon"),true);
    if(N==277)Record(TEXT("09-flight"),true);
    if(N==288)S->input[1].buttons=tf::Fire;
    if(N==289)S->input[1].buttons=0;
    if(N==301)Record(TEXT("10-inbound"),true);
    if(N==314){
        Expect(Scene->SeenShells>=2,TEXT("visible shells from both teams"));
        Expect(Clock-IncomingAt<.22f,TEXT("inbound warning"));
        Record(TEXT("11-near"),true);
    }
    if(N==328)Record(TEXT("12-close"),true);
    if(N==339)Record(TEXT("13-hit"),true);
    if(N==355){
        const auto& Armor=S->vehicles[0];
        Expect(Q.vehicle==0&&Armor.live()&&!Q.effect(tf::Shield)&&Armor.hp<Armor.maxHp(),TEXT("incoming shell damaged armor"));
        Record(FString::Printf(TEXT("armor after shell %d / %d"),FMath::CeilToInt(Armor.hp),int(Armor.maxHp())));
        Record(TEXT("13b-smoke"),true);
    }
    if(N==398){
        Chase=false;Cmd.yaw=90.f*tf::DEG;Cmd.pitch=4.f*tf::DEG;
    }
    if(N==452)Cmd.buttons=tf::Fire;
    if(N==453)Cmd.buttons=0;
    if(N==461)Record(TEXT("14-optics"),true);
    if(N==476)Record(TEXT("15-impact"),true);
    if(N==484)Record(TEXT("16-expansion"),true);
    if(N==500)Record(TEXT("17-plume"),true);
    if(N==526)Record(TEXT("18-embers"),true);
    if(N==580)Record(TEXT("19-aftermath"),true);
    if(N==608){
        S->exit(0,true);Place(17,66,90,6);
    }
    if(N==654){
        tf::Ray R=W.cast(Q.eyes(),Q.dir(),60.f);
        Expect(R.hit(),TEXT("surface for layered blast"));
        S->boom(R.p-Q.dir()*.11f,7.5f,760,0,21,Q.dir());
    }
    if(N==660)Record(TEXT("20-flash"),true);
    if(N==673)Record(TEXT("21-fire"),true);
    if(N==691)Record(TEXT("22-debris"),true);
    if(N==748)Record(TEXT("23-dust"),true);
    if(N==796){
        // Use the other tank to isolate collision wear from the shell hit.
        Rider(0,5,-16.5f,51.f,0,0);
    }
    if(N==818){
        Expect(Chase&&ChaseRange>0&&ChaseRange<8.36f,TEXT("camera clears canopy"));
        Record(TEXT("24-grove"),true);Cmd.drive=1;
    }
    if(N==832)Record(TEXT("24b-clearance"),true);
    if(N==838)Record(TEXT("24c-release"),true);
    if(N==881)Record(TEXT("25-crush"),true);
    if(N==918)Record(TEXT("26-topple"),true);
    if(N==970){
        Cmd.drive=0;Cmd.buttons=tf::Brake;
        Record(TEXT("27-cleared"),true);
    }
    if(N==986){
        int Trees=0,Bush=0;
        for(auto Id:Scene->Removed){
            const auto& F=Scene->Fixtures[Id];
            auto& Part=W.parts[W.cellCount+Id];
            if(Part.kind==tf::Kind::Tree)++Trees;
            if(Part.kind==tf::Kind::Shrub)++Bush;
            for(auto& M:F.Members){
                if(auto* Batch=Cast<UInstancedStaticMeshComponent>(M.Mesh)){
                    FTransform T;
                    Expect(Batch->GetInstanceTransform(M.Index,T,true)&&T.GetScale3D().IsNearlyZero(),TEXT("instance removed"));
                }else Expect(M.Mesh->bHiddenInGame,TEXT("actor removed"));
            }
        }
        Record(FString::Printf(TEXT("crushed=%d trees=%d shrubs=%d traces=%d shells=%d hp=%.0f"),
            S->metrics.crushed,Trees,Bush,Scene->SeenShots,Scene->SeenShells,S->vehicles[5].hp));
        Expect(Q.vehicle==5&&!Q.effect(tf::Shield)&&S->vehicles[5].hp==S->vehicles[5].maxHp()&&S->vehicles[5].wheels==100,TEXT("no durability loss on props"));
        Expect(S->metrics.crushed>0&&Trees>0&&Bush>0,TEXT("live prop collision"));
        Expect(Scene->Missing.IsEmpty()&&Scene->Holes>0,TEXT("damage surfaces"));
        Leave();
    }
    if(N==995){
        int Bad=0;
        for(const auto& F:Scene->Fixtures)for(auto& M:F.Members){
            if(auto* Batch=Cast<UInstancedStaticMeshComponent>(M.Mesh)){
                FTransform T;
                if(!Batch->GetInstanceTransform(M.Index,T,true)||!T.Equals(M.Source,.001))++Bad;
            }else if(M.Mesh->bHiddenInGame)++Bad;
        }
        Expect(Bad==0&&Scene->Removed.IsEmpty(),TEXT("all original instance transforms restored"));
        Record(FString::Printf(TEXT("restored %d bad %d"),Scene->FixtureMembers,Bad));
    }
    // A near pass beside the player and a side-on view. No cinematics or
    // additional effects are used in this capture.
    if(N==999){
        Select(shore::Local);Setup.bots=false;
        Setup.weather=Night?tf::Weather(6):Wet?tf::Weather::Rain:tf::Weather::Clear;
        Start();Respawn();
        Place(-3,68,0,0);
        Rider(1,6,-10,154,172.95f,.84f);
    }
    if(N==1030)S->input[1].buttons=tf::Fire;
    if(N==1031)S->input[1].buttons=0;
    if(N==1055)Record(TEXT("28-approach"),true);
    if(N==1074)Record(TEXT("29-flyby"),true);
    if(N==1105){
        Expect(Q.alive()&&!Q.effect(tf::Shield),TEXT("near miss"));
        Place(11,97,-60,1.f);
        auto& V=S->vehicles[6];V.p=At(-5.f,149);V.turret=V.yaw=177.2f*tf::DEG;V.tilt=.6f*tf::DEG;
        S->input[1].yaw=V.yaw;S->input[1].pitch=V.tilt;
    }
    if(N==1163)S->input[1].buttons=tf::Fire;
    if(N==1164)S->input[1].buttons=0;
    if(N==1187)Record(TEXT("30-traverse"),true);
    if(N==1193)Record(TEXT("31-wake"),true);
    if(N==1207)S->input[1].pressed=tf::Sidearm;
    if(N==1239)S->input[1].buttons=tf::Fire;
    if(N==1257)Record(TEXT("32-coaxial"),true);
    if(N==1290){
        S->input[1].buttons=0;
        Expect(Scene->SeenShots>3&&Scene->SeenShells==2,TEXT("crossing trajectories"));
        Leave();
    }
    if(N==1301){
        Select(shore::Local);Setup.bots=true;Setup.mode=tf::Mode::Conquest;Setup.map=0;
        Setup.weather=Night?tf::Weather(6):Wet?tf::Weather::Rain:tf::Weather::Clear;
        Start();Respawn();
        auto& H=S->vehicles[3];auto& Pilot=S->players[2];Pilot.p=Q.p=H.p;
        Expect(S->enter(2,3,0)&&S->enter(0,3,1),TEXT("bot pilot and human passenger"));
        auto& B=S->brains[2];B.goal=4;B.orderUntil=30;B.orbit=1;
    }
    if(N>=1302&&N<=1779){
        Cmd.yaw=-.081f;Cmd.pitch=-.04f-.18f*shore::Ease((N-1395)/171.f);
    }
    if(N==1390)Record(TEXT("33-lift"),true);
    if(N==1518){
        Expect(Q.vehicle==3&&S->vehicles[3].p.y>21&&S->vehicles[3].occup[0]==2,TEXT("pilot clears roofs"));
        Record(TEXT("34-pilot"),true);
    }
    if(N==1721)Record(TEXT("35-flight"),true);
    if(N==1780)BigMap=true;
    if(N==1822)Record(TEXT("36-spread"),true);
    if(N==1921){
        BigMap=false;Leave();QAStage=99;
    }
}

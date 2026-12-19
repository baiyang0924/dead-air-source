#include "ResidenceScene.h"
#include "FieldScene.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "FieldResidenceFilm.inl"

namespace {
struct FSuiteView {
    const TCHAR* Name;
    float X,Y,Z,A,B,C,Angle;
};
constexpr FSuiteView Views[]={
    {TEXT("01_outside"),-23,45,15, -5,4,4,68},
    {TEXT("02_hall"),7,-1.08f,1.57f, -2.75f,-.92f,1.28f,82},
    {TEXT("03_lock"),-.91f,-1.64f,1.49f,-.26f,0,1.24f,78},
    {TEXT("04_entry"),-.49f,-.63f,1.58f,-.49f,3.52f,1.39f,91},
    {TEXT("05_bath"),-.39f,.957f,1.54f,1.46f,1.27f,1.19f,107},
    {TEXT("06_shower"),.59f,.76f,1.55f,1.05f,2.21f,1.43f,94},
    {TEXT("07_study"),-.23f,2.366f,1.52f,.059f,6.03f,1.28f,99},
    {TEXT("08_lofts"),.15f,5.97f,1.43f,-.31f,1.73f,1.41f,98},
    {TEXT("09_desk"),-.441f,6.391f,1.244f,-1.46f,5.555f,.97f,79},
    {TEXT("10_wash"),.57f,7.357f,1.375f,-1.36f,7.51f,1.045f,84},
    {TEXT("11_sink"),-.38f,7.48f,1.52f,1.417f,7.41f,1.26f,80},
    {TEXT("12_window"),0,5.782f,1.55f,0,8.97f,1.68f,89},
    {TEXT("13_view"),.13f,7.625f,1.54f,-9,36,3.87f,84},
    {TEXT("14_ground"),-5.55f,9.11f,-8.35f,-5.39f,1,-8.62f,80},
    {TEXT("15_stair"),-25.5f,-1.61f,1.53f,-25.5f,4.01f,1.71f,89},
    {TEXT("16_vanity"),.59f,1.365f,1.54f,.887f,.185f,1.246f,96}
};
constexpr int Boundary=21,SuiteHold=18;
}
void FFieldGame::HomeCheck(){
    using namespace tf::home;
    const int N=QATime;
    if(N==15){
        Select(shore::Local);NumSlot=4;Setup.bots=false;Setup.map=0;
        Setup.mode=tf::Mode::Conquest;Setup.weather=tf::Weather::Clear;
        if(Proof==TEXT("entry"))Setup.weather=tf::Weather::Morning;
        else if(Proof==TEXT("study"))Setup.weather=tf::Weather::Afternoon;
        else if(Proof==TEXT("evening"))Setup.weather=tf::Weather::Sunset;
        else if(Proof==TEXT("dispatch")||Proof==TEXT("portrait"))Setup.weather=tf::Weather::Rain;
        else if(Proof==TEXT("stilllife"))Setup.weather=tf::Weather::Afternoon;
        Kit={};Start();Respawn();Hide=FilmEye=true;
        Expect(Scene->Missing.IsEmpty()&&P.Residence&&P.Residence->Ready,TEXT("residence assets"));
    }
    if(N<18)return;
    auto& Q=Me();
    const auto R=FResidenceScene::ModelRoom();
    Q.mods=tf::Shield;Q.p=R.point(doorX,-hall);Q.vel={};Q.grounded=true;
    Q.yaw=Cmd.yaw=0;Q.pitch=Cmd.pitch=0;
    if(Proof!=TEXT("residence")){SuiteCheck(*this);return;}
    int K=(N-Boundary)/SuiteHold;
    if(N==Boundary){
        Expect(P.Residence->RoomCount==rooms&&P.Residence->WallCount==15,TEXT("five families"));
        int Id=S->world.doorNear(Q.eyes(),Q.dir());
        Expect(Id>=0&&S->world.parts[Id].solid(),TEXT("door shut"));
    }
    if(N==Boundary+3*SuiteHold){
        S->interact(Q);
        int Id=S->world.doorNear(Q.eyes(),Q.dir());
        Expect(Id>=0&&S->world.parts[Id].state.open,TEXT("unlock"));
    }
    if(K<UE_ARRAY_COUNT(Views)&&N==Boundary+(K+1)*SuiteHold-2)Record(Views[K].Name,true);
    if(K>=UE_ARRAY_COUNT(Views)){
        FilmEye=false;Hide=false;Leave();QAStage=99;
    }
}
void FFieldGame::HomeCamera(APlayerController& PC){
    if(!InGame||!Me().alive()||QATime<Boundary)return;
    if(Proof!=TEXT("residence")){SuiteCamera(*this,PC);return;}
    const int K=(QATime-Boundary)/SuiteHold;
    if(K>=UE_ARRAY_COUNT(Views))return;
    if(QATime==Boundary+K*SuiteHold&&PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
    const auto R=FResidenceScene::ModelRoom();
    auto& View=Views[K];
    Camera=shore::Pos(R.point(View.X,View.Y,View.Z));
    Facing=(shore::Pos(R.point(View.A,View.B,View.C))-Camera).Rotation();
    P.SetActorLocationAndRotation(Camera,Facing);PC.SetControlRotation(Facing);P.Aim=Facing;
    P.Zoom=View.Angle;P.Lens->SetFieldOfView(View.Angle);
}

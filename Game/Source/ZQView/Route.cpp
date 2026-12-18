#include "Route.h"
#include "Promenade.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

namespace ZQ
{
    static const RouteStop Path[]={
        {TEXT("校园全景"),TEXT("从南门沿草坪望向钟楼"),{-43,-37.13,123.2},{16,-27.13,87.28},{36,222,1.7},{7,182,9.73},87,81,8.3f,0},
        {TEXT("南门"),TEXT("石材立面与中央拱廊"),{-9.24,-36.37,2.06},{-.7,-25.61,1.95},{-.35,.54,5.434},{.67,.41,5.68},88,92,6.4f,0},
        {TEXT("大草坪"),TEXT("做人　做事　做学"),{2.3604,.6182,1.1115},{-.78,6.879,1.45},{-22.4615,199.0719,35.5046},{-17.49,198.4,27.79},59.0635f,56.02f,7.8f,0},
        {TEXT("教学区"),TEXT("香樟树下的林荫大道"),{21.11,53.9,1.86},{21.51,77.8,1.732},{19.44,119.6,7.867},{24.16,128.41,6.731},63,58,7.f,0},
        {TEXT("拱窗教室"),TEXT("10 号楼 · 课堂一隅  ·  示意"),{131.989,92.116,5.851},{131.714,95.794,6.242},{124.817,96.038,5.745},{121.907,96.356,6.068},91,85,6.4f,0},
        {TEXT("图文楼"),TEXT("四柱门廊与钟楼"),{31.36,104.65,38.56},{-9.44,116.41,32.1},{-11.4,202.38,25.71},{-7.2,207,30.8},81,80,8.1f,0},
        {TEXT("钟楼"),TEXT("钟盘与八角塔顶"),{-73.4,153.8,41.66},{-47.9,162.39,51.5},{-32.41,202.7,49.21},{-32.4,202.7,50.68},55.8f,71,7.5f,1},
        {TEXT("石桥与柳岸"),TEXT("向西，沿河漫步"),{-113.71,44.39,2.51},{-113.38,50.2,3.07},{-119.77,71.14,4.76},{-112.26,76.14,3.87},69,58,7.8f,0},
        {TEXT("学生公寓"),TEXT("砖墙与玉兰"),{-184.09,144.77,1.916},{-173.17,145.28,2.153},{-174.73,153.6,5.624},{-169.86,153.73,6.162},83,79,6.7f,1},
        {TEXT("西门小吃街"),TEXT("经过沿街商铺  ·  示意"),{-292.15,150.095,1.946},{-298.325,160.743,1.716},{-307.57,158.294,3.211},{-310.41,165.581,2.993},81,77,6.5f,0},
        {TEXT("国际交流中心"),TEXT("26 号楼 · 两翼与八角顶"),{-277.735,219.384,14.87},{-293.93,234.96,11.273},{-350.14,239.35,15.91},{-347.22,239.77,14.741},62.3f,72.219f,6.8f,1},
        {TEXT("河畔远眺"),TEXT("从西岸看柳树与白桥"),{-330.54,230.54,16.43},{-310.27,232.42,18.34},{-32.41,214.93,21.91},{-32.41,213.73,21.04},38.05f,37.4f,6.9f,2},
        {TEXT("第一食堂"),TEXT("13 号楼 · 五柱门廊"),{-133.41,262.191,2.657},{-140.736,270.01,1.766},{-174.16,269.81,9.53},{-173.197,269.04,8.483},56.1f,62.7f,6.6f,1},
        {TEXT("食堂内景"),TEXT("环形灯下的用餐区  ·  示意"),{-174.43,269.917,2.188},{-181.329,268.796,2.021},{-184.644,254.972,2.51},{-196.26,266.977,2.344},82,79,6.4f,0},
        {TEXT("西看台"),TEXT("彩色座椅与一旁的 25 号楼"),{-60.12,338.62,1.932},{-51.941,359.81,2.827},{-156.43,326.82,14.411},{-151.821,335.28,14.665},82.4f,78.1f,6.7f,0},
        {TEXT("运动场"),TEXT("红色跑道与体育馆"),{-81.07,331.5,3.29},{-70.2,366.06,5.09},{104.2,354.4,11.26},{106.14,355.6,10.89},52,46,7.6f,0},
        {TEXT("体育馆"),TEXT("弧形屋盖与球场"),{-47.92,220.4,69.7},{18.18,226.64,82.41},{72.83,344.28,6.7},{84.6,357.22,7.97},76,72,7.6f,2},
        {TEXT("室内球场"),TEXT("体育馆二层  ·  示意"),{94.51,330.35,6.849},{101.62,331.069,6.31},{108.31,354.616,9.751},{101.23,355.442,9.344},90,83,6.3f,0},
        {TEXT("泳池一角"),TEXT("游泳馆 · 八条泳道  ·  示意"),{131.463,386.92,2.771},{131.534,394.733,1.663},{82.36,391.1,5.766},{82.46,391.42,5.326},87,79,7.1f,0},
        {TEXT("图书馆"),TEXT("35 号楼西立面"),{85.6,247.46,9.3},{98.41,232.88,6.984},{159.7,231.42,12.71},{155.3,231.51,10.473},78,87,7.1f,2},
        {TEXT("绣球花开"),TEXT("从西广场望向图书馆"),{108.637,227.563,1.061},{108.628,228.318,1.039},{151.71,231.632,10.064},{149.09,228.736,9.212},83,87,5.9f,2},
        {TEXT("图书馆大厅"),TEXT("二楼  ·  校园读书节布置"),{159.728,231.51,6.774},{171.916,231.51,6.769},{185.931,233.663,9.475},{185.391,230.391,9.125},97,86,7.1f,2},
        {TEXT("共享阅读角"),TEXT("图书馆 · 共享空间示意"),{214.967,231.252,6.827},{221.637,231.486,6.369},{222.34,226.496,6.711},{222.753,224.927,6.84},86,84,6.5f,0},
        {TEXT("东区花园"),TEXT("环形花坛与步道"),{174.81,133.1,11.63},{191.11,126.72,3.51},{193.3,149.33,1.21},{194.3,148.73,2.91},67,66,6.6f,2},
        {TEXT("实训楼连廊"),TEXT("东侧教学区  ·  外观示意"),{369.742,103.611,2.225},{371.626,113.092,1.744},{372.119,139.67,6.486},{371.245,139.666,5.171},77,87,6.1f,0},
        {TEXT("悦活生活广场"),TEXT("40 号楼与下沉庭院  ·  示意"),{254.137,201.038,16.131},{248.273,228.641,8.491},{298.193,222.73,4.181},{294.417,230.391,4.367},83,79,7.1f,0},
        {TEXT("悦活餐厅"),TEXT("40 号楼 · 环形卡座  ·  示意"),{316.434,215.837,2.142},{318.116,216.691,2.396},{323.125,219.616,2.974},{321.637,220.826,2.651},79,81,6.2f,0},
        {TEXT("景观湖"),TEXT("沿着驳岸望向 55 号楼  ·  示意"),{175.583,289.735,2.51},{192.522,290.571,1.966},{216.844,357.953,7.732},{221.317,357.376,8.317},69,73,7.8f,2},
        {TEXT("荷塘花影"),TEXT("水面上的一朵夏荷"),{225.69,290.768,.212},{225.291,291.082,.084},{224.241,291.63,-.322},{224.442,291.704,-.307},36.61f,34.16f,6.2f,0},
        {TEXT("草坪留影"),TEXT("回望南门"),{2.07,186.68,1.48},{-.51,184.209,1.15},{-12,0,53.98},{-4,0,54.693},76,76,6.7f,3},
        {TEXT("湖边晚霞"),TEXT("红色屋盖和水中的倒影"),{225.203,287.714,2.22},{219.104,287.715,1.954},{133.75,350.666,7.571},{131.738,354.359,5.647},73,78,6.8f,4},
        {TEXT("游泳馆"),TEXT("从红色弧顶望向钟楼"),{223.73,385.71,38.37},{231.42,392.94,40.17},{123.6,356.33,32.04},{124.53,360.14,33.47},79.1f,75.8f,8.2f,4},
        {TEXT("钟楼日落"),TEXT("从运动场望向夕阳"),{70.265,261.445,41.57},{54.22,294.796,46.714},{-43.171,228.313,27.151},{-38.165,252.628,24.978},81,77,7.9f,4},
        {TEXT("金山暮色"),TEXT("从上空回望校园"),{147,480,76.34},{223,570,148.63},{33,190,7.4},{4,212,9.4},77,77,8.5f,4},
    };
    int32 Legs(){return UE_ARRAY_COUNT(Path);}
    const RouteStop& Leg(int32 Index){return Path[FMath::Clamp(Index,0,Legs()-1)];}
    void Pose(const RouteStop& R,float T,FVector& Eye,FVector& Look,float& Field)
    {
        const double U=FMath::Clamp(double(T),0.,1.);
        const double Alpha=.64*U+.36*U*U*(3.-2.*U);
        Eye=FMath::Lerp(R.A,R.B,Alpha);
        Look=FMath::Lerp(R.LookA,R.LookB,Alpha);
        Field=FMath::Lerp(R.FovA,R.FovB,float(Alpha));
    }
}
void APromenadePawn::FrameCamera(FVector Eye,FVector Look,float Angle,bool Cut)
{
    const FVector A=Site(Eye.X,Eye.Y,Eye.Z),B=Site(Look.X,Look.Y,Look.Z);
    if(Cut){GoTo(A,B,Angle,true);return;}
    Aim=(B-A).Rotation();
    Aim.Roll=0;
    SetActorLocationAndRotation(A,Aim);
    Lens->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    Lens->SetFieldOfView(Angle);
    Zoom=TargetZoom=Angle;
    if(auto* PC=Cast<APlayerController>(GetController()))PC->SetControlRotation(Aim);
}
void APromenadePawn::CoverCamera(float DT)
{
    const bool Cut=TitleAge<=0;
    TitleAge+=DT;
    const double U=.5-.5*FMath::Cos(TitleAge*.127);
    switch(HeroIndex)
    {
        case 1:FrameCamera(FVector(-28.-12.*U,-38.8,107.+7.*U),FVector(-42.,177.,8.),89,Cut);break;
        case 2:FrameCamera(FVector(-114.82,48.93+3.1*U,2.71),FVector(-125.+1.7*U,80.,5.4),68,Cut);break;
        default:FrameCamera(FVector(-9.14+3.44*U,38.82+3.11*U,4.78+.596*U),FVector(-48.03+1.63*U,200.6,26.6),64,Cut);break;
    }
}
void APromenadePawn::StartGuide()
{
    if(Guiding)return;
    if(OriginPage==3||Page==3)Travel(0);
    ReturnPose=GetActorTransform();ReturnFov=TargetZoom;ReturnAir=Aerial;
    RestoreSky=Light;
    Guiding=true;Hide=false;GuidePaused=false;
    GuideIndex=0;LegTime=0;
    ChangeScreen(0);NextLeg(0);HintUntil=Age+7.f;
}
void APromenadePawn::NextLeg(int32 StepBy)
{
    if(!Guiding)return;
    GuideIndex=(GuideIndex+StepBy+ZQ::Legs())%ZQ::Legs();
    const auto& R=ZQ::Leg(GuideIndex);
    LegTime=0;
    if(!KeepWeather&&R.Daylight!=Light)Environment(R.Daylight);
    FrameCamera(R.A,R.LookA,R.FovA,true);
}
void APromenadePawn::EndGuide(bool Restore)
{
    if(!Guiding)return;
    Guiding=GuidePaused=false;LegTime=0;
    HintUntil=Age+5.f;
    if(!Restore)return;
    const FVector Origin=ReturnPose.GetLocation();
    GoTo(Origin,Origin+ReturnPose.GetRotation().GetForwardVector()*10000,ReturnFov,ReturnAir);
    if(Light!=RestoreSky)Environment(RestoreSky);
}
void APromenadePawn::MoveGuide(float DT)
{
    if(!Guiding||GuidePaused)return;
    LegTime+=DT;
    const auto& R=ZQ::Leg(GuideIndex);
    if(LegTime>R.Duration){
        if(GuideIndex+1>=ZQ::Legs()){EndGuide();return;}
        NextLeg(1);return;
    }
    FVector Eye,Look;
    float Fov;
    ZQ::Pose(R,LegTime/R.Duration,Eye,Look,Fov);
    FrameCamera(Eye,Look,Fov);
}


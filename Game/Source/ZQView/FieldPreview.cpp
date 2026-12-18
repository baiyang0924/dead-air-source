#include "FieldCanvas.h"
#include "Camera/CameraComponent.h"

namespace {
    constexpr float Section=7.f;
    constexpr int Places[]={7,2,5,4,8,9};
    constexpr const TCHAR* Label[]={TEXT("迎新大道"),TEXT("图文楼"),TEXT("柳岸"),TEXT("运动场"),TEXT("教学广场"),TEXT("校园全景")};
}
void FFieldGame::SkyDemo(){
    if(ActivePoint!=PreviewPoint){
        ActivePoint=PreviewPoint;
        if(PreviewPoint==0){
            auto A=APromenadePawn::Site(21.704,66.25,1.74);
            P.GoTo(A,A+FRotator(5.9,-86.78,0).Vector()*2200,83,true);
        }else P.Travel(Places[PreviewPoint]);
        Camera=P.GetActorLocation();Facing=P.Aim;
    }
    const float T=Clock-SampleStart;
    if(T>=Section){SampleStart=Clock;++SamplePhase;}
    if(SamplePhase>=48)SamplePhase=0;
    SamplePercent=tf::sat((Clock-SampleStart)/Section);
    // The same transition graph as the match, compressed in the preview only.
    // Seed 184 shows all ten states during the first ten preview intervals.
    auto State=tf::skyAt(Setup.weather,184,0);
    const bool Random=Setup.weather>=tf::Weather::Mixed;
    if(Random){
        for(int I=0;I<SamplePhase;++I)State=tf::skyAt(Setup.weather,184,State.end);
    }
    const int Blend=FMath::Min(182,State.blendTicks());
    Scene->Weather(int(State.current),int(State.previous),int(SamplePercent*60*Section),Blend);
}
void tideui::View::Preview(){
    if(G.MakingMovie){
        Bar(X0,Y0,X1-X0,150-Y0,With(Deep,.68f),With(Deep,0),false);
        Brand(62,59,.87,Signal);
        Text(113,68,TEXT("失频地带    /    中侨校区"),20,White,Strong,false,true);
        Bar(X0,632,X1-X0,Y1-632,With(Deep,0),With(Deep,.84f),false);
        Text(62,755,ZQ::LightName(P.Light),48,White,Strong,false,true);
        Text(67,813,TEXT("迎新大道      /      随机天气  ·  加速演示"),18,Ice,Strong,false,true);
        for(int I=0;I<10;++I){
            const double X=1050+I*50;
            Rect(X,809,42,4,Rule);
            if(I<G.SamplePhase)Rect(X,809,42,4,Ice);
            if(I==G.SamplePhase)Rect(X,809,42*tf::sat(FMath::Fmod(float(G.CaptureFrames),150.f)/150.f),4,Sky);
        }
        return;
    }
    const auto Chosen=G.Setup.weather;
    const bool Auto=Chosen>=tf::Weather::Mixed;
    Bar(X0,Y0,X1-X0,157-Y0,With(Deep,.85f),With(Deep,0),false);
    Brand(65,55,1,Signal);
    Text(120,63,TEXT("天气预览"),28,White,Strong,false,true);
    Text(120,103,Auto?TEXT("加速演示  ·  对局中的天气时长和变化以实际为准"):TEXT("固定天气  ·  整局保持当前状态"),16,Paper,Regular,false,true);
    Rect(1312,43,220,48,With(Deep,.64f));
    bool Over=Hit(shore::Back,1312,43,220,48);
    Keycap(1330,67,46,TEXT("ESC"),Over?Sky:Paper);
    Text(1394,67,TEXT("返回规则"),19,Over?Sky:White,Strong);
    Bar(X0,508,X1-X0,210,With(Deep,0),With(Deep,.85f),false);
    Text(64,595,ZQ::LightName(P.Light),46,White,Strong,false,true);
    if(Auto){
        Text(70,651,FString(SkyLabel(int(Chosen)))+TEXT("    /    加速演示"),17,Ice,Strong,false,true);
        Rect(69,677,270,3,Rule);Rect(69,677,270*G.SamplePercent,3,Sky);
        Rect(372,626,161,50,With(Deep,.72f));
        Btn(shore::NextWeather,372,626,161,50,TEXT("下一段    空格"),false,false,17);
    }else Text(70,651,TEXT("整局固定"),17,Ice,Strong,false,true);
    Text(765,607,TEXT("预览位置        A   /   D"),16,Paper,Strong,false,true);
    for(int I=0;I<6;++I){
        double X=765+I*130;
        Rect(X,626,120,50,With(Deep,.74f));
        Btn(shore::Viewpoint+I,X,626,120,50,Label[I],I==G.PreviewPoint,false,17);
    }
    Rect(X0,716,X1-X0,Y1-716,With(Deep,.96f));
    Rect(X0,716,X1-X0,1,Rule);
    for(int I=0;I<12;++I){
        int K=I<10?I%5:5;
        int Row=I<10?I/5:I-10;
        Btn(shore::Sky+I,65+K*183,744+Row*66,173,56,SkyLabel(I),I==int(Chosen),false,19);
    }
    Text(1216,767,TEXT("当前选择     ")+FString(SkyLabel(int(Chosen))),18,Ice,Strong);
    Btn(shore::Confirm,1214,808,318,58,TEXT("选用并返回    ENTER"),false,true,20);
}


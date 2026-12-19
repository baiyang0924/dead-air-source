#include "FieldCanvas.h"

namespace tideui {
void View::Support(){
    using tf::Sortie;
    const bool Paint=Me.designating()&&Me.raiseTime<=0&&Me.recovery<=0;
    // Draw the same stroke and timings used by the authoritative pass.
    // Sample along the projected surface so the overlay doesn't float on a
    // level plane in the middle of a building.
    if(Paint){
        auto Plan=S.preview(Me);
        const auto Direction=tf::forward(Plan.yaw);
        const auto Side=tf::right(Plan.yaw);
        const Tint Col=S.supportWait(Me)?Ash:Me.commitTime>0?Green:Ice;
        auto Surface=[&](tf::V Site){
            auto Hit=S.world.cast(Site.xz()+tf::UP*94.f,-tf::UP,104.f);
            return (Hit.hit()?Hit.p:Site.xz()+tf::UP*S.world.ground(Site))+tf::UP*.47f;
        };
        for(int D:{-1,1}){
            Vec Old=Vec::ZeroVector;bool Last=false;
            for(int I=0;I<=28;I++){
                tf::V Sample=Plan.center+Direction*(Plan.laneLength()*(I/28.f-.5f))+Side*(D*Plan.halfWidth());
                Vec B=Vec::ZeroVector;bool Can=Project(Surface(Sample),B);
                if(Can&&Last&&I%2&&(B-Old).SizeSquared()<200.*200.){
                    Line(Old,B,4.7,With(Ink,.65f));Line(Old,B,2.1,Col);
                }
                if(I==28&&Can){
                    Vec End;
                    if(Project(Surface(Plan.center+Direction*(Plan.laneLength()*.5f+Plan.halfWidth())),End)&&(End-B).SizeSquared()<225.*225.){
                        Line(B,End,4,With(Ink,.74f));Line(B,End,2.2,Col);
                    }
                }
                Old=B;Last=Can;
            }
        }
        Vec At;
        if(Project(Surface(Plan.center),At)){
            Ring(At,13,3.8,With(Ink,.8f));Ring(At,13,2,Col);
            Diamond(At.X,At.Y,3.7,Col);
        }
        if(Plan.pattern){
            for(int I=0;I<Sortie::COUNT;++I){
                Vec Point;
                if(Project(Surface(Plan.bomb(I,Plan.dropAt(I)+Plan.fallTime())),Point)){
                    Rect(Point.X-1.6,Point.Y-1.6,3.2,3.2,Col);
                }
            }
        }
        const int Heading=FMath::RoundToInt(Plan.yaw/tf::DEG+360.f)%360;
        FString Bearings=FString::Printf(TEXT("航向  %03d°      /      距离  %d m"),Heading,FMath::RoundToInt((Plan.center-Me.p).flat()));
        Bearings=(Plan.pattern?FString(TEXT("建筑集中    /    ")):FString(TEXT("地面长线    /    ")))+Bearings;
        Rect(612,510,376,34,With(Deep,.76f));
        Text(800,527,Bearings,16,Col,Strong,true);
    }
    // The incoming warning uses lane position, not distance to its centre.
    // Someone near either end still gets the useful time for their segment.
    int Row=0;
    for(int Side=0;Side<2;++Side){
        const auto& F=S.flights[Side];
        if(!F.active())continue;
        float Age=float(S.tick-F.start);
        if(Age>F.dropAt(Sortie::COUNT-1)+Sortie::FALL+21)continue;
        tf::V Local=Me.p-F.center;
        float Along=tf::dot(Local,tf::forward(F.yaw));
        bool Own=Me.id==F.owner,Friendly=Side==Me.team;
        bool Close=Me.p.y<tf::max(42.f,F.center.y+9.f)&&FMath::Abs(Along)<F.laneLength()*.5f+16&&FMath::Abs(tf::dot(Local,tf::right(F.yaw)))<F.halfWidth()+13.5f;
        if(!Own&&!Close)continue;
        if(Own&&Me.vehicle<0&&!Close){
            auto Watch=G.ObservePass?TEXT("松开返回瞄准"):TEXT("按住观察空中支援");
            Rect(671,157,258,33,With(Deep,.66f));
            Text(800,173,G.KeyName(EKeys::V)+FString(TEXT("     "))+Watch,16,Ice,Strong,true);
        }
        float Due=Close?F.middle()+tf::clamp(Along/F.spacing(),-6.5f,6.5f)*F.gap():float(F.dropAt(0));
        float Until=(Due+F.fallTime()-Age)*tf::STEP;
        auto Tone=Close&&(!Friendly||Own)?Signal:Ice;
        FString Title=Close?(!Friendly?TEXT("敌方轰炸区"):Own?TEXT("离开轰炸区"):TEXT("友军轰炸区")):TEXT("轰炸机进场");
        if(Until>0)Title+=FString::Printf(TEXT("     /     约 %.1f s"),Until);
        else Title+=TEXT("     /     正在投弹");
        const double Y=Me.vehicle>=0&&!G.Chase?230:134;
        const double Middle=Y+Row++*39.;
        Rect(668,Middle-17,264,34,With(Deep,.85f));Rect(668,Middle-17,3,34,Tone);
        Text(800,Middle,Title,17,Tone,Strong,true);
    }
    const auto& Cue=S.world.white;
    if(Cue.visible(S.tick)&&!G.ObservePass){
        const int Frame=S.tick-Cue.start;
        const float Wait=(tf::Whiteout::IMPACT-Frame)*tf::STEP;
        const FString Label=Wait>0?FString::Printf(TEXT("白昼    /    %.1f s"),Wait):
            FString::Printf(TEXT("白昼    /    倒塌  %02d"),S.world.razed);
        double Y=(Me.vehicle>=0&&!G.Chase?230.:134.)+Row*39.;
        const bool Watch=Me.vehicle<0&&Me.alive();
        double W=Watch?423.:231.;
        Rect(800-W*.5,Y-17,W,35,With(Deep,.87f));
        Rect(800-W*.5,Y-17,4,35,Flame);
        Text(800,Y,Label+(Watch?TEXT("        按住  ")+G.KeyName(EKeys::V)+TEXT("  进入全景"):FString()),17,Paper,Strong,true);
    }
    if(!Me.carrying()||Me.vehicle>=0||G.ObserveWeight>.3f)return;
    if(Me.finale()){
        if(Me.recovery>0)return;
        const bool Lift=Me.raiseTime>0,Hold=Me.commitTime>0;
        const auto C=Hold?Flame:Ice;
        const float Progress=Lift?1.f-Me.raiseTime/Me.raiseDuration():Hold?1.f-Me.commitTime/Me.commitDuration():0.f;
        FString Hint=Lift?TEXT("正在连接终端"):Me.releaseFirst?TEXT("请先松开按键"):Hold?TEXT("松开即可取消"):
            TEXT("按住  ")+G.KeyName(EKeys::LeftMouseButton)+TEXT("  确认      /      ")+G.KeyName(EKeys::One)+TEXT("  收起");
        Rect(545,555,510,92,With(Deep,.9f));Rect(545,555,4,92,C);
        Text(800,580,TEXT("白昼    /    全场建筑坍塌    ·    本局仅一次"),19,Paper,Strong,true);
        Text(800,619,Hint,17,C,Strong,true);
        Rect(545,644,510*tf::sat(Progress),3,C);
        return;
    }
    const FString Fire=G.KeyName(EKeys::LeftMouseButton);
    Tint Col=Paper;
    FString Hint;
    float Progress=-1;
    if(Me.raiseTime>0){
        Hint=TEXT("正在取出   ")+AimName(Me);
        Progress=1.f-Me.raiseTime/Me.raiseDuration();
    }else if(Me.commitTime>0){
        Progress=1.f-Me.commitTime/Me.commitDuration();
        Hint=Me.designating()?TEXT("确认航线"):Me.detonator()?TEXT("发送信号"):Me.launcher()?TEXT("发射"):TEXT("投掷");
    }else if(Me.launcher()&&!Me.special&&!Me.effect(tf::Endless)){
        Hint=TEXT("火箭弹耗尽");Col=Flame;
    }else if(Me.launcher()&&(Me.recovery>0||Me.gadgetCD>0)){
        const float Remain=tf::max(Me.recovery,Me.gadgetCD);
        Hint=FString::Printf(TEXT("装填火箭弹    %.1f s"),Remain);
        Progress=1.f-Remain/2.35f;
    }else if(Me.recovery>0)return;
    else if(Me.designating()){
        int Wait=S.supportWait(Me);
        if(Wait>0){Hint=FString::Printf(TEXT("空中支援准备中     %d s"),(Wait+59)/60);Col=Flame;}
        else Hint=FString::Printf(TEXT("%s / %s 旋转轰炸线       %s 确认航线"),*G.KeyName(EKeys::Q),*G.KeyName(EKeys::E),*Fire);
    }else if(Me.detonator()){
        Hint=Me.remoteReady?Fire+TEXT("   按下起爆器"):FString(TEXT("炸药飞行中"));
        Col=Me.remoteReady?Flame:Ice;
    }else if(Me.satchel())Hint=Fire+TEXT("   投掷炸药");
    else if(Me.launcher())Hint=G.KeyName(EKeys::RightMouseButton)+TEXT("   瞄准        ")+Fire+TEXT("   发射火箭弹");
    else Hint=Fire+TEXT("   投掷手雷");
    if(Me.releaseFirst&&Progress<0&&(!Me.detonator()||Me.remoteReady))Hint=TEXT("松开 ")+Fire+TEXT(" 后再点击");
    if(G.Zoom>.83f&&Me.launcher()&&!Me.releaseFirst&&Me.gadgetCD==0&&Me.recovery==0&&Me.raiseTime<=0&&Me.special>0)return;
    const bool Cancel=Progress<0;
    if(Cancel)Hint+=FString::Printf(TEXT("       %s / %s 收起"),*G.KeyName(EKeys::One),*G.KeyName(EKeys::Two));
    double W=Cancel?(Me.designating()?516.:408.):288.;
    double X=Me.launcher()?764.:Me.designating()?658.:674.,Y=Me.designating()?598.:637.;
    if(Me.detonator()&&Me.commitTime>0){X=511.;Y=560.;}
    Rect(X-W*.5,Y-21,W,42,With(Deep,.76f));Text(X,Y,Hint,17,Col,Strong,true,true);
    if(Progress>=0)Rect(X-W*.5,Y+18,W*tf::sat(Progress),3,Ice);
}
}

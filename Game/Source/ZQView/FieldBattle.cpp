#include "FieldCanvas.h"
namespace tideui {
bool View::Project(tf::V Point,Vec& At){
    FVector Local=G.Facing.UnrotateVector(shore::Pos(Point)-G.Camera);
    if(Local.X<16.)return false;
    auto Focus=X1-800.;
    double Scale=Focus/(FMath::Tan(FMath::DegreesToRadians(P.Zoom*.5))*Local.X);
    At={800.+Local.Y*Scale,450.-Local.Z*Scale};
    return At.X>33&&At.X<1567&&At.Y>108&&At.Y<799;
}
void View::Header(){
    const bool TDM=S.rules.mode==tf::Mode::TeamMatch,Push=S.rules.mode==tf::Mode::Breakthrough;
    Bar(445,Y0,710,108-Y0,With(Deep,.68f),With(Deep,0),false);
    Rect(525,22,550,38,With(Deep,.7f));
    double Max=S.rules.target();
    for(int Side=0;Side<2;++Side){
        int I=Me.team^Side;
        Tint Col=Team(I);
        double Count=S.score[I];
        if(Push&&I==1){Count=tf::SECTORS-S.stage;}
        double Ratio=FMath::Clamp(Count/(Push&&I==1?tf::SECTORS:Max),0.,1.);
        double Run=Ratio*143;
        int X=Side?862:595;
        Rect(X,37,143,6,With(White,.18f));
        Rect(Side?X+143-Run:X,37,Run,6,Col);
        Text(Side?1040:559,40,Push&&I==1?Number(int(Count))+TEXT(" 区"):Number(int(Count)),Push&&I==1?19:24,Col,Strong,true,true);
    }
    Text(800,40,Minutes(S.rules.duration()-S.time),20,White,Strong,true,true);
    if(TDM){
        Rect(741,63,118,25,With(Deep,.78f));Text(800,75,TEXT("目标   ")+Number(int(Max)),14,White,Strong,true);
    }else for(int K=0;K<S.rules.pointCount();++K){
        const auto& F=S.points[K];
        int X=800+(K-S.rules.pointCount()/2)*38;
        Tint Col=Team(F.owner);
        if(!F.enabled)Col=With(Col,.59f);
        Rect(X-16,66,32,26,With(Ink,.78f));
        Text(X,78,Letter(K),16,Col,Strong,true);
        Rect(X-16,91,32,2,F.contested()?Flame:Col);
        if(F.enabled&&FMath::Abs(F.progress)<.99f)Rect(X-16,91,32*FMath::Abs(F.progress),3,Team(F.progress>=0?0:1));
    }
    if(S.rules.weather>=tf::Weather::Mixed){
        const int Y=G.Local()?32:69;
        Rect(42,Y,156,31,With(Deep,.63f));
        Text(120,Y+15,FString(S.rules.weather==tf::Weather::Mixed?TEXT("随机"):TEXT("循环"))+TEXT("   /   ")+ZQ::LightName(P.Light),16,Ice,Strong,true);
    }
    if(!G.Local()){
        FString Net=G.Host?FString::Printf(TEXT("房主    /    %d 人"),G.Host->count()):G.Remote->rejoining?TEXT("正在重新连接"):FString::Printf(TEXT("LAN    %d ms"),FMath::Max(0,FMath::RoundToInt32(G.Remote->latencyLine.rtt)));
        Rect(42,32,156,31,With(Deep,.68f));Text(120,48,Net,16,Ice,Strong,true);
    }
}
void View::Marks(){
    // Keep the fixed reticle and flight instruments legible even when many
    // friendly marks occupy the same line of sight.
    auto Obscured=[&](Vec Point,float Edge=0.f){
        double X=FMath::Abs(Point.X-800.),Y=FMath::Abs(Point.Y-450.);
        if(X<26+Edge&&Y<24+Edge)return true;
        if(Me.vehicle<0)return false;
        if(X*X+Y*Y<tf::sq(122+Edge)&&Edge>19)return true;
        if(G.Chase)return false;
        if(X<210+Edge&&FMath::Abs(Point.Y-175)<27+Edge)return true;
        return FMath::Abs(X-342)<84+Edge&&Y<115+Edge;
    };
    tf::array<int,tf::FLAGS> Order{};
    for(int I=0;I<S.rules.pointCount();++I)Order[I]=I;
    std::sort(Order.begin(),Order.begin()+S.rules.pointCount(),[&](int L,int R){
        return (S.points[L].p-Me.p).flat2()<(S.points[R].p-Me.p).flat2();
    });
    Vec Marked[tf::FLAGS];int Visible=0;
    for(int Index=0;Index<S.rules.pointCount();++Index){
        int K=Order[Index];auto& F=S.points[K];if(!F.enabled)continue;
        float Dist=(Me.p-F.p).flat();
        if(Dist<tf::OBJECTIVE_RADIUS&&FMath::Abs(Me.p.y-F.p.y)<6){
            Rect(680,113,240,40,With(Deep,.82f));
            const TCHAR* State=F.contested()?TEXT("争夺中"):F.owner==Me.team?TEXT("守住据点"):TEXT("占领中");
            Text(800,132,Letter(K)+TEXT("   /   ")+State,17,White,Strong,true);
            Rect(680,153,240,3,With(White,.18f));
            Rect(680,153,240*FMath::Abs(F.progress),3,Team(F.progress>=0?0:1));
            continue;
        }
        Vec A;
        if(!Project(F.p+tf::UP*4.4f,A))continue;
        A.Y=FMath::Clamp(A.Y-49,143.,735.);
        if(Dist>145&&F.owner==Me.team)continue;
        if(FMath::Abs(A.X-800)<52&&FMath::Abs(A.Y-450)<52)A.Y=377;
        if(Obscured(A,28))A.Y=A.Y<260?252.:274.;
        double R=Dist<87?16.:12.;
        Tint Col=Team(F.owner);
        if(G.Zoom>.5&&Dist>20)continue;
        bool Overlap=false;
        for(int J=0;J<Visible;J++)if(FMath::Abs(A.X-Marked[J].X)<42&&FMath::Abs(A.Y-Marked[J].Y)<51)Overlap=true;
        if(Overlap)continue;
        Marked[Visible++]=A;
        Disc(A,R+2,With(Deep,.66f));Ring(A,R,1.6,F.contested()?Flame:Col);
        Text(A.X,A.Y,Letter(K),R+1,Col,Strong,true,true);
        if(Dist<125)Text(A.X,A.Y+R+14,Number(FMath::RoundToInt(Dist))+TEXT(" m"),13,White,Strong,true,true);
    }
    for(const auto& Q:S.players){
        if(!Q.active||Q.id==Me.id||Q.vehicle>=0||(!Q.down()&&!Q.alive()))continue;
        bool Ally=Q.team==Me.team;
        if(!Ally&&Q.alive()&&Q.tag<=0)continue;
        float Distance=(Q.p-Me.p).len();
        bool Mate=Ally&&Q.squad==Me.squad;
        if(Distance>(Q.down()?(Ally?43:35):Mate?82:Ally?34:105))continue;
        if(!Ally&&Q.down()&&!S.world.visible(shore::From(G.Camera),Q.p+tf::UP*.29f,false))continue;
        Vec A;
        if(!Project(Q.p+tf::UP*(Q.down()?.68f:Q.height+.27f),A))continue;
        if(Q.down()&&FMath::Abs(A.X-800)<48&&FMath::Abs(A.Y-450)<46)A.Y=A.Y<450?393:508;
        if(Obscured(A,Q.down()?9:4))continue;
        if(!Mate&&!Q.down()&&!S.world.visible(shore::From(G.Camera),Q.chest(),true))continue;
        bool Focus=FMath::Abs(A.X-800)<110&&FMath::Abs(A.Y-450)<116;
        if(Ally&&!Focus&&!Mate&&!Q.down()&&Distance>14)continue;
        Tint Marker=Mate?Green:Team(Q.team);
        if(Q.down()){
            if(Ally){
                Disc(A,11,With(Deep,.84f));Cross(A.X,A.Y,5.5,Green,2.7);
                Arc(A,10,-1.571,-1.571+6.283*tf::sat((Q.dead-tf::RESPAWN_WAIT)/tf::RESCUE_TIME),1.6,Green);
            }else{
                const Tint Fallen=C(0xD0D2CC,.94f);
                bool Label=Focus||Distance<13;
                Rect(A.X-(Label?41:11),A.Y-10,Label?82:22,20,With(Deep,.82f));
                double DX=A.X-(Label?29:0);
                Line({DX-5,A.Y-4},{DX,A.Y+1},2,Fallen);
                Line({DX+5,A.Y-4},{DX,A.Y+1},2,Fallen);
                Line({DX-5,A.Y+5},{DX+5,A.Y+5},1.7,Fallen);
                if(Label)Text(A.X+9,A.Y,TEXT("已倒地"),13,Fallen,Strong,true,true);
            }
        }else if(Ally){
            Disc(A,4.8,With(Deep,.75f));Disc(A,3.1,Marker);
        }else{
            Diamond(A.X,A.Y,7,With(Deep,.76f));Diamond(A.X,A.Y,4.8,Red);
        }
        if(Ally&&Q.alive()&&Focus&&G.Zoom<.23&&Distance<24){
            Text(A.X,A.Y-22,G.Name(Q.id),14,Marker,Strong,true,true);
            Rect(A.X-24,A.Y-10,48,2,With(Deep,.86f));Rect(A.X-24,A.Y-10,.48*Q.hp,2,Marker);
        }
    }
    for(auto& V0:S.vehicles)if(V0.live()&&Me.vehicle!=V0.id&&V0.team==Me.team&&!V0.empty()){
        Vec A;if((V0.p-Me.p).flat2()>tf::sq(74.f)||!Project(V0.center()+tf::UP*2.2f,A))continue;
        if(Obscured(A,12))continue;
        Disc(A,11,With(Deep,.58f));Icon(V0.air()?14:13,A.X,A.Y,.67,Blue);
    }
    for(auto& Thing:S.devices)if(Thing.owner>=0&&Thing.owner<tf::PLAYERS&&S.players[Thing.owner].team==Me.team){
        Vec A;if((Thing.p-Me.p).len2()>tf::sq(24.f)||!Project(Thing.p+tf::UP*.56f,A))continue;
        const TCHAR* Types[]={TEXT("弹药"),TEXT("医疗"),TEXT("感应"),TEXT("炸药")};
        int I=int(Thing.kind);if(I<4&&!Obscured(A,19))Text(A.X,A.Y,Types[I],15,Green,Strong,true,true);
    }
}
void View::Reticle(){
    Vec A(800,450);
    if(Me.vehicle>=0){
        auto& Car=S.vehicles[Me.vehicle];
        Instruments(Car);
        if(G.Clock-G.IncomingAt<.285f){
            const double Dir=tf::angleDelta(float(G.Facing.Yaw+90.)*tf::DEG,G.IncomingYaw)-UE_DOUBLE_PI*.5;
            const double Heat=1.-tf::sat(G.IncomingRange/118.f);
            const double Strength=(1.-tf::smooth(.09f,.285f,G.Clock-G.IncomingAt))*(.79+.21*Heat);
            const auto Warn=With(Heat>.72?C(0xFF542D):C(0xFFAE55),Strength);
            const Vec N(FMath::Cos(Dir),FMath::Sin(Dir)),T(-N.Y,N.X);
            Vec Tip=A+N*112.;
            Arc(A,96.,Dir-.24,Dir+.24,6,With(Deep,.75*Strength));
            Arc(A,96.,Dir-.24,Dir+.24,3.3,Warn);
            Tri(Tip+N*2.,Tip-N*12.+T*9.,Tip-N*12.-T*9.,With(Deep,.83*Strength));
            Tri(Tip,Tip-N*11.+T*7.,Tip-N*11.-T*7.,Warn);
            const Vec Label=A+N*134.;
            Rect(Label.X-21,Label.Y-11,42,22,With(Deep,.76*Strength));
            Text(Label.X,Label.Y,TEXT("来弹"),14,Warn,Strong,true,true);
        }
        Ring(A,22,1.3,With(White,.62f));
        Cross(800,450,6,White,1.7);
        for(int Dir:{-1,1}){
            Rect(800+Dir*34-8,449,16,2,Paper);
            Rect(799,450+Dir*32-5,2,10,Paper);
        }
        if(Car.controller()==Me.id){
            auto Center=Car.port(Car.weapon!=0),Aim=Car.bore();
            auto Ray=S.world.cast(Center,Aim,200.f);
            Vec Actual;
            if(Project(Center+Aim*FMath::Max(1.f,Ray.t),Actual)){
                Ring(Actual,8,2.25,Car.cycle()>0?Flame:Sky);Disc(Actual,2,White);
            }
            if(Car.cycle()>0)Arc(A,27,-UE_DOUBLE_PI*.5,UE_DOUBLE_PI*(1.5-2*tf::sat(Car.cycle()/(Car.cadence()*(Car.mount<28?1.6f:1.f)))),2,Sky);
        }
    }else if(G.Zoom>=.83f){
        const bool Scope=Me.kit.scope>=1&&!Me.slot&&!Me.carrying();
        if(Scope){
            const bool Long=Me.kit.scope==2;
            double R=Long?341.:384.;
            for(int I=0;I<108;++I){
                double T=I*(UE_DOUBLE_PI*2./108),U=(I+1)*(UE_DOUBLE_PI*2./108);
                Vec B(FMath::Sin(T),FMath::Cos(T)),D(FMath::Sin(U),FMath::Cos(U));
                auto Off=With(Ink,Long?.991f:.935f);
                Tri(A+B*R,A+D*R,A+B*3500.,Off);Tri(A+D*R,A+D*3500.,A+B*3500.,Off);
            }
            for(int I=0;I<18;++I)Ring(A,R-I*3.15,3.4,With(Deep,.52f*tf::sq(1-I/18.f)));
            Ring(A,R,6,Ink);Ring(A,R-4,1.3,Dusk);
            Ring(A,R-7,1.25,With(Ice,.34f));Ring(A,R+9,3.,With(Dusk,.21f));
            Arc(A,R-6,-2.53,-1.27,2.4,With(Sky,.4f),40);
            if(!Long){
                Ring(A,47,1.5,With(Ink,.78f));
                for(int D:{-1,1}){
                    Line(A+Vec(57*D,0),A+Vec(R*D,0),1.6,Ink);
                    Line(A+Vec(16*D,0),A+Vec(47*D,0),1.25,Ink);
                    Line(A+Vec(0,16*D),A+Vec(0,47*D),1.25,Ink);
                }
                Line(A+Vec(0,57),A+Vec(0,R),1.6,Ink);
                for(int I=1;I<=5;++I)Line(A+Vec(-7,58+30*I),A+Vec(7,58+30*I),1.2,Ink);
            }else for(int D:{-1,1}){
                Line(A+Vec(9*D,0),A+Vec(R*D,0),1.3,Ink);
                Line(A+Vec(0,D*9),A+Vec(0,R*D),1.3,Ink);
                for(int I=1;I<=8;++I){
                    double Ht=I%4==0?8:4;
                    Line(A+Vec(24*I*D,Ht),A+Vec(24*I*D,-Ht),1.1,Ink);
                    Line(A+Vec(Ht,24*I*D),A+Vec(-Ht,24*I*D),1.1,Ink);
                }
            }
        }
        if(Me.launcher()){Ring(A,23,1.6,Ice);Cross(800,450,8,Ink,1.6);}
        Disc(A,3.65,With(Deep,.66f));Disc(A,2.45,C(0xFF482B));Disc(A,1.15,White);
    }else if(!Me.load&&Me.slide<=0&&Me.vel.flat()<6.8f){
        double Radius=Me.carrying()?11.:5.+Me.vel.flat()*1.18+Me.spec().spread*244.+G.Firing*10.;
        if(!Me.grounded)Radius*=1.5;
        for(auto Q:{Vec(0,-1),Vec(0,1),Vec(-1,0),Vec(1,0)}){
            Line(A+Q*Radius,A+Q*(Radius+7.5),3.7,With(Ink,.58f));
            Line(A+Q*Radius,A+Q*(Radius+7.5),1.65,White);
        }
        Disc(A,1.2,White);
    }
    if(Me.load>0){
        double F=tf::sat(1-Me.load/Me.kit.reloadTime(Me.slot));
        Arc(A,19,-1.57,-1.57+F*6.28,2.5,Ice,40);
        Text(800,495,TEXT("换弹"),15,White,Strong,true,true);
    }
    float Elapsed=G.Clock-G.FragAt;
    if(Me.hitFlash>.001f||G.Clock-G.HitAt<.21f||Elapsed<.38f){
        bool Kill=Elapsed<.38f;
        Tint Hit=Kill?Red:Paper;
        for(int X:{1,-1})for(int Y:{1,-1}){
            Vec Dir(X,Y);
            Line(A+Dir*7,A+Dir*14,4,With(Ink,.56f));
            Line(A+Dir*7,A+Dir*14,2,Hit);
        }
    }
}
void View::Radar(){
    const bool Zoomed=G.Zoom>.82f;
    if(Zoomed)return;
    constexpr int X=48,Y=648;
    Rect(X-4,Y-4,248,207,With(Deep,.85f));
    Chart(X,Y,240,166,2,1);
    float Angle=FMath::Fmod(G.Cmd.yaw/tf::DEG+1080.f,360.f);
    static const TCHAR* Cardinal[]={TEXT("北"),TEXT("东北"),TEXT("东"),TEXT("东南"),TEXT("南"),TEXT("西南"),TEXT("西"),TEXT("西北")};
    Text(X+10,Y+182,FString::Printf(TEXT("%s    %03d°"),Cardinal[FMath::RoundToInt(Angle/45.f)%8],FMath::RoundToInt(Angle)),15,White,Strong);
    Text(X+144,Y+182,tf::mapText(S.rules.map,S.rules.mode),15,Ash,Strong);
    Keycap(X+187,Y+182,51,G.KeyName(EKeys::M),Ash,19);
}
void View::Kit(){
    const bool InCar=Me.vehicle>=0;
    bool Scoped=G.Zoom>.82f;
    int Ammo=Me.ammo[Me.slot],Reserve=Me.reserve[Me.slot];
    float Hp=Me.hp,MaxHp=100;
    FString Caption=AimName(Me);
    const TCHAR* Styles[]={TEXT("自动"),TEXT("单发"),TEXT("点射")};
    FString Status=Styles[Me.style%3];
    const tf::Vehicle* Car=InCar?&S.vehicles[Me.vehicle]:nullptr;
    if(InCar){
        Caption=tf::driveText(Car->kind);Ammo=Car->stock();Reserve=Car->weapon?Car->beltCapacity():Car->shellCapacity();
        Hp=Car->hp;MaxHp=Car->maxHp();
        Status=Car->weapon?(Car->jet()?TEXT("机炮"):TEXT("机枪")):Car->air()?TEXT("火箭"):Car->kind==tf::Drive::Carrier?TEXT("榴弹"):TEXT("主炮");
    }else if(Me.carrying()){
        Ammo=Me.finale()?int(!S.world.white.used()):Me.designating()?int(!S.supportWait(Me)):Me.detonator()?int(Me.remoteOut):
            Me.equipped==tf::Equipment::Grenade?Me.grenades:Me.special;
        Reserve=0;
        if(Me.raiseTime>0)Status=TEXT("取出中");
        else if(Me.commitTime>0)Status=TEXT("使用中");
        else if(Me.launcher()&&Me.recovery>0)Status=Ammo>0||Me.effect(tf::Endless)?TEXT("装填中"):TEXT("空筒");
        else if(Me.finale()&&S.world.white.used())Status=TEXT("已启动");
        else if(Me.detonator())Status=Me.remoteReady?TEXT("已连接"):Me.recovery>0?TEXT("已起爆"):TEXT("飞行中");
        else if(Me.designating()&&S.supportWait(Me))Status=TEXT("冷却中");
        else Status=TEXT("就绪");
    }
    double X=1281,Y=733;
    if(!Scoped){
        Bar(X-36,Y-56,X1-X+36,245,With(Deep,.045f),With(Deep,.73f));
        Text(X,Y-20,Caption,21,White,Strong,false,true);
        Text(X,Y+24,Number(Ammo),49,Ammo==0?Red:White,Strong,false,true);
        if(!Me.carrying())Text(X+94,Y+33,FString(TEXT("/  "))+Number(Reserve),23,Paper,Regular,false,true);
        Text(X+210,Y+32,Status,16,Ice,Strong,false,true);
        if(InCar){
            static const TCHAR* Place[]={TEXT("驾驶席"),TEXT("炮塔席"),TEXT("乘员席")};
            Text(X,Y+76,Car->rotor()&&Me.seat==1?TEXT("武器席"):Place[Me.seat],16,White,Strong,false,true);
            Text(X+114,Y+76,Number(FMath::RoundToInt(Car->vel.len()*3.6f))+TEXT(" km/h"),16,Paper,Strong,false,true);
            FString DriveKeys=Car->jet()?FString::Printf(TEXT("%s 提速   %s 悬停   %s 视角   %s 离机"),
                *G.KeyName(EKeys::W),*G.KeyName(EKeys::S),*G.KeyName(EKeys::V),*G.KeyName(EKeys::F)):
                FString::Printf(TEXT("%s 下车    %s 换座    %s 视角"),*G.KeyName(EKeys::F),*G.KeyName(EKeys::X),*G.KeyName(EKeys::V));
            Text(X,Y+108,DriveKeys,15,Paper,Regular,false,true);
        }else{
            FString A=FString::Printf(TEXT("%s   手雷  %d     %s   %s  %d"),*G.KeyName(EKeys::G),Me.grenades,*G.KeyName(EKeys::Three),Me.remoteOut?TEXT("起爆器"):shore::Gear[Me.kit.role],Me.remoteOut?1:Me.special);
            Text(X,Y+72,A,15,Paper,Strong,false,true);
            if(!G.Remote&&!S.world.white.used()){
                FString FinaleKey=G.KeyName(EKeys::Six)+TEXT("   白昼");
                Text(X+207,Y+72,FinaleKey,15,Flame,Strong,false,true);
            }
            FString Tool=G.KeyName(EKeys::Four)+TEXT("    ")+shore::Tool[Me.kit.role];
            if(Me.toolCD>0)Tool+=FString::Printf(TEXT("  %.1f s"),Me.toolCD);
            Text(X,Y+106,Tool,15,Me.toolCD>0?Ash:Ice,Strong,false,true);
            const int Wait=(S.supportWait(Me)+59)/60;
            FString Call=G.KeyName(EKeys::Five)+FString(TEXT("   空中支援"));
            if(Wait)Call+=FString::Printf(TEXT(" %ds"),Wait);
            Text(X+143,Y+106,Call,15,Wait?Ash:Ice,Strong,false,true);
        }
    }
    double L=Scoped?51:321;
    Rect(L,787,208,60,With(Deep,.66f));
    Icon(InCar?13:8,L+24,808,.76,Hp<=MaxHp*.3f?Red:Paper);
    Text(L+45,808,Number(FMath::CeilToInt(Hp)),23,White,Strong);
    if(Me.shield>0)Text(L+129,808,TEXT("保护中"),15,Ice,Strong);
    else if(Me.healGlow>0)Text(L+129,808,TEXT("恢复中"),15,Green,Strong);
    Rect(L+16,829,177,5,With(Ash,.34f));Rect(L+16,829,177*tf::sat(Hp/MaxHp),5,Hp<=MaxHp*.3f?Red:White);
    if(Scoped)Text(1514,819,Number(Ammo),26,White,Strong,true,true);
    if(Car&&Car->canRestock(S.world.bases[Me.team])){
        Text(800,635,Car->service>0?TEXT("正在补给"):FString::Printf(TEXT("按住 %s 补给载具"),*G.KeyName(EKeys::R)),18,White,Strong,true,true);
        Rect(721,657,158,4,With(Deep,.66f));Rect(721,657,158*tf::sat(Car->service/5.f),4,Sky);
    }
    if(!Car&&!Scoped){
        int Rescue=S.closestDown(Me),Ride=S.nearestRide(Me);
        const int Door=S.world.doorNear(Me.eyes(),Me.dir());
        FString Hint;
        if(!Me.carrying()&&Rescue>=0)Hint=TEXT("救援   ")+G.Name(Rescue);
        else if(!Me.carrying()&&Door>=0)Hint=S.world.parts[Door].state.open?TEXT("关门"):TEXT("开门");
        else if(!Me.carrying()&&Ride>=0)Hint=FString(TEXT("进入   "))+tf::driveText(S.vehicles[Ride].kind);
        if(!Hint.IsEmpty()){
            Rect(613,618,374,48,With(Deep,.77f));Keycap(631,642,66,G.KeyName(EKeys::F),Sky);
            Text(718,642,Hint,18,White,Strong);
        }else if(!Me.carrying()&&!Me.load&&Ammo<=FMath::Max(1,Me.kit.capacity(Me.slot)/5)){
            Text(800,584,Reserve>0?G.KeyName(EKeys::R)+TEXT("   换弹"):TEXT("弹药耗尽"),17,Flame,Strong,true,true);
        }
    }
}
void View::Battle(){
    if(G.Table){Score(false);return;}
    if(G.BigMap){
        Fill(With(Deep,.86f));
        Chart(275,73,1050,750,1,0);
        Text(800,862,FString::Printf(TEXT("松开 %s 返回    /    蓝色为我方，绿色为小队，红色为对方"),*G.KeyName(EKeys::M)),17,Paper,Strong,true);return;
    }
    if(G.Hide&&Me.alive()){
        if(G.Zoom>=.83f&&Me.vehicle<0&&Me.kit.scope>=1&&!Me.slot&&!Me.carrying())Reticle();
        return;
    }
    if(Me.hp<35||G.Clock-G.HurtAt<.72f){
        float Mask=Me.alive()?FMath::Clamp((35-Me.hp)*.013f,.07f,.44f):.5f;
        Bar(X0,Y0,X1-X0,155,C(0x710D08,Mask),With(Red,0),false);
        Bar(X0,Y1-183,X1-X0,183,With(Red,0),C(0x710D08,Mask),false);
        if(G.Clock-G.HurtAt<1.26f&&Me.alive()){
            float D=tf::angleDelta(G.Cmd.yaw,Me.tookAngle)-1.571f;
            Arc({800,450},111,D-.31,D+.31,5,Red);
        }
    }
    Header();
    if(!Me.alive()){
        Rect(494,665,612,134,With(Deep,.86f));
        Text(800,710,FString::Printf(TEXT("等待救援    %.1f s"),FMath::Max(0.f,Me.dead-tf::RESPAWN_WAIT)),30,White,Strong,true);
        Text(800,761,FString::Printf(TEXT("按 %s 放弃救援，进入部署倒计时"),*G.KeyName(EKeys::SpaceBar)),18,Ash,Regular,true);
        return;
    }
    if(G.ObserveWeight>.3f){Support();return;}
    Marks();Reticle();Radar();Kit();Support();
    int Count=0;
    for(const auto& E:S.kills){
        if(Count>=4||S.time-E.time>4.8f||G.Zoom>.52f)break;
        int Y=58+Count++*26;
        Rect(1237,Y-12,317,24,With(Deep,.52f));
        const TCHAR* What=E.weapon>=0&&E.weapon<tf::GUNS?tf::arsenal[E.weapon].name:E.weapon==18?TEXT("手雷"):E.weapon==19?TEXT("炸药"):E.weapon==20?TEXT("火箭筒"):E.weapon==tf::SUPPORT_WEAPON?TEXT("空中支援"):TEXT("载具");
        Text(1295,Y,G.Name(E.from).Left(6),14,E.from>=0?Team(S.players[E.from].team):Ash,Strong,true,true);
        Text(1397,Y,What,14,Paper,Regular,true,true);
        Text(1490,Y,G.Name(E.to).Left(6),14,Team(S.players[E.to].team),Strong,true,true);
    }
    int J=0;
    for(const auto& E:G.Alerts){
        Text(800,722+J*26,E.Text+(E.Points>0?TEXT("     +")+Number(E.Points):FString()),17,Ice,Strong,true,true);++J;
    }
    if(G.Clock-G.LastSpawn<4.2f&&Me.stats.deaths==0&&G.Zoom<.4f){
        Rect(48,590,283,37,With(Deep,.73f));
        Text(190,608,FString::Printf(TEXT("ESC 菜单    %s 地图    %s 交互"),*G.KeyName(EKeys::M),*G.KeyName(EKeys::F)),15,White,Strong,true);
    }
}
void View::Score(bool Result){
    Fill(With(Deep,.92f));
    bool Drawn=S.winner==2;
    auto Title=Result?(Drawn?TEXT("平局"):Me.team==S.winner?TEXT("胜利"):TEXT("惜败")):TEXT("计分板");
    Text(77,64,Title,36,White,Strong);Brand(1431,49,1.25,Signal);
    Text(800,65,FString::Printf(TEXT("%s    /    %s    /    %s"),tf::modeText(S.rules.mode),tf::mapText(S.rules.map,S.rules.mode),*Minutes(Result?S.time:S.rules.duration()-S.time)),20,Paper,Strong,true);
    for(int Side=0;Side<2;++Side){
        int Id=Me.team^Side;
        int X=Side?822:75;
        auto Col=Team(Id);
        Rect(X,117,696,39,With(Col,.135f));Rect(X,117,4,39,Col);
        Text(X+18,137,shore::TeamNames[Id],21,Col,Strong);
        Text(X+603,137,Number(S.score[Id]),24,Col,Strong);
        int Offs[]={20,287,361,427,499,582,658};
        const TCHAR* Heads[]={TEXT("队员"),TEXT("分数"),TEXT("击败"),TEXT("阵亡"),TEXT("协助"),TEXT("救援"),TEXT("占领")};
        for(int I=0;I<7;++I)Text(X+Offs[I],180,Heads[I],14,Ash,Strong,I!=0);
        TArray<int> Members;
        for(auto& Q:S.players)if(Q.active&&Q.team==Id)Members.Add(Q.id);
        Members.Sort([&](int A,int B){return S.players[A].stats.points>S.players[B].stats.points;});
        double Ht=FMath::Min(31.,585./FMath::Max(1,Members.Num()));
        for(int I=0;I<Members.Num();++I){
            auto& Q=S.players[Members[I]];auto& K=Q.stats;
            double Y=210+I*Ht;
            if(Q.id==Me.id)Rect(X,Y-Ht*.5,696,Ht,With(Sky,.23f));
            else if(I%2==0)Rect(X,Y-Ht*.5,696,Ht,With(Paper,.045f));
            auto Colour=Q.id==Me.id?Sky:Q.human?White:Ash;
            Text(X+18,Y,G.Name(Q.id).Left(12),FMath::Min(17.,Ht*.76),Colour,Strong);
            int Values[]={K.points,K.kills,K.deaths,K.assists,K.revives,K.caps};
            for(int J=1;J<7;++J)Text(X+Offs[J],Y,Number(Values[J-1]),FMath::Min(17.,Ht*.76),Colour,Regular,true);
        }
    }
    if(Result){
        Btn(shore::GoHome,761,810,337,58,TEXT("返回主菜单"));
        Btn(shore::Again,1117,810,399,58,G.Remote?TEXT("等待房主开始"):TEXT("再来一局"),false,true,22,!G.Remote);
        Text(80,840,FString::Printf(TEXT("%d 分    /    %d 次击败    /    %d 次占领"),Me.stats.points,Me.stats.kills,Me.stats.caps),18,Paper);
    }else Text(800,846,TEXT("松开 TAB 返回"),17,Ash,Strong,true);
}
}



void tideui::View::Instruments(const tf::Vehicle& Ride){
    bool Crew=Ride.controller()!=Me.id;
    const bool Flight=Ride.air();
    float Alt=FMath::Max(0.f,Ride.p.y-S.world.ground(Ride.p));
    const float Axis=FMath::Fmod((Ride.jet()?Ride.turret:G.Cmd.yaw)/tf::DEG+3600.f,360.f);
    const float Fwd=tf::angleDelta(Ride.jet()?Ride.turret:G.Cmd.yaw,Ride.yaw)/tf::DEG;
    auto Phosphor=Flight?C(0xC4FFD5):C(0xBBF5F8);
    auto PaperDark=With(Deep,.58f);
    if(!G.Chase){
        const int Y=175;
        Rect(599,Y-25,402,48,With(Deep,.36f));
        for(int Step=-7;Step<=7;++Step){
            int Ang=FMath::RoundToInt(Axis/5.f)*5+Step*5;
            double X=800+(Ang-Axis)*5.88;
            if(X<605||X>995)continue;
            bool Major=(Ang%15==0);
            Rect(X-1,Y+(Major?-1:4),1.5,Major?13:7,Phosphor);
            if(Major&&FMath::Abs(X-800.)>45)Text(X,Y-12,Number((Ang+360)%360),13,Phosphor,Strong,true,true);
        }
        if(FMath::Abs(Fwd)<32){
            double X=800+5.88*Fwd;
            Tri({X-5.,Y+20.},{X,Y+12.},{X+5.,Y+20.},Flame);
        }
        Rect(763,Y-26,74,33,With(Deep,.87f));Box(763,Y-26,74,33,Phosphor);
        Text(800,Y-9,FString::Printf(TEXT("%03d°"),FMath::RoundToInt(Axis)%360),18,Phosphor,Strong,true);
        Line({800,Y+8.},{800,Y+19.},2.,Phosphor);
        auto Meter=[&](int Sign,const FString& Name,float Value,float Max,const TCHAR* Unit){
            const double X=800+Sign*358;
            Rect(X-54,427,108,46,PaperDark);
            Box(X-54,427,108,46,With(Phosphor,.8f),1.4);
            Text(X,405,Name,15,Phosphor,Strong,true,true);
            Text(X,450,Number(FMath::RoundToInt(Value))+Unit,18,Phosphor,Strong,true,true);
            double L=X-63*Sign;
            for(int J=-8;J<=8;++J){
                double Ht=450-14*J;
                Rect(L-(Sign<0?(J%4?7:15):0),Ht-.8,J%4?7:15,1.6,With(Phosphor,.77f));
            }
            double Ht=562-224*tf::sat(Value/Max);
            Tri({L+Sign*2.,Ht},{L+Sign*12.,Ht+6},{L+Sign*12.,Ht-6},Phosphor);
        };
        Meter(-1,TEXT("速度"),Ride.vel.len()*3.6f,Ride.jet()?270.f:Flight?140.f:Ride.kind==tf::Drive::Crawler?55.f:88.f,TEXT(" km/h"));
        if(Flight)Meter(1,TEXT("离地高度"),Alt,Ride.jet()?81.f:54.f,TEXT(" m"));
        else Meter(1,TEXT("车体耐久"),100.f*Ride.hp/Ride.maxHp(),100,TEXT(" %"));
        if(Flight){
            double HorizonY=FMath::Clamp(450.+G.Facing.Pitch*8,315.,570.);
            for(int D:{-1,1}){
                double Slope=FMath::Tan(Ride.roll)*D;
                Line({800+D*105.,HorizonY+Slope*105},{800+D*200.,HorizonY+Slope*200},1.65,With(Phosphor,.7f));
                Line({800+D*199.,HorizonY+Slope*199},{800+D*199.,HorizonY+Slope*199+9},1.65,Phosphor);
            }
        }
    }
    if(Flight&&!Crew&&Alt<8.f&&Ride.vel.flat()<14.f){
        FString Hint=Ride.jet()?FString::Printf(TEXT("按住 %s 垂直起飞      %s / %s 转向      %s 下降"),
            *G.KeyName(EKeys::W),*G.KeyName(EKeys::A),*G.KeyName(EKeys::D),*G.KeyName(EKeys::LeftControl)):
            FString::Printf(TEXT("按住 %s 上升      %s 下降      %s / %s 侧移"),
            *G.KeyName(EKeys::SpaceBar),*G.KeyName(EKeys::LeftControl),*G.KeyName(EKeys::A),*G.KeyName(EKeys::D));
        Rect(552,559,496,38,With(Deep,.74f));Text(800,578,Hint,16,Phosphor,Strong,true);
    }
    FString Tag;
    if(Crew)Tag=Me.seat==2?FString::Printf(TEXT("乘员席    /    %s 换座"),*G.KeyName(EKeys::X)):TEXT("武器席控制中");
    else if(Ride.mount<1)Tag=TEXT("武器受损");
    else if(Ride.stock()<=0)Tag=TEXT("弹药耗尽    /    返回基地补给");
    else if(Ride.cycle()>.13f&&!Ride.weapon)Tag=FString::Printf(TEXT("装填    %.1f s"),Ride.cycle());
    else if(!G.Chase)Tag=Ride.weapon?(Ride.jet()?TEXT("02    /    机炮"):TEXT("02    /    机枪")):Flight?TEXT("01    /    火箭"):Ride.kind==tf::Drive::Carrier?TEXT("01    /    榴弹"):TEXT("01    /    主炮");
    if(!Tag.IsEmpty()){
        // Keep the sight and the hull clear. Reading the countdown should
        // require looking in the same place as checking the weapon and ammo.
        const double X=1408.,Y=G.Zoom>.82?772.:651.;
        bool Reloading=!Crew&&!Ride.weapon&&Ride.mount>=1&&Ride.stock()>0&&Ride.cycle()>.13f;
        double W=Reloading?142.:266.;
        Rect(X-W*.5,Y-16,W,32,With(Deep,.68f));
        Text(X,Y,Tag,16,Crew?Paper:Ride.stock()?Phosphor:Flame,Strong,true,true);
        if(Reloading){
            double Interval=Ride.cadence()*(Ride.mount<28?1.6:1.);
            Rect(X-W*.5,Y+15,W,2,With(White,.25f));
            Rect(X-W*.5,Y+15,W*(1.-tf::sat(Ride.cycle()/Interval)),2,Phosphor);
        }
    }
    if(Flight&&G.Chase){
        Rect(683,778,234,41,PaperDark);
        Text(800,798,FString::Printf(TEXT("离地    %d m    /    %+.1f m/s"),FMath::RoundToInt(Alt),Ride.vel.y),16,Phosphor,Strong,true);
    }

}

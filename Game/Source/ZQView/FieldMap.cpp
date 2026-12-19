#include "FieldCanvas.h"
namespace tideui {
void View::Chart(double X,double Y,double W,double D,int Mode,int Zoom){
    bool Small=Mode==2,Pick=Mode==0;
    tf::V Origin=(S.world.bases[0]+S.world.bases[1])*.5f;
    double Span=Zoom==0?896.:Zoom==1?575.:339.;
    if(Small){Span=Me.vehicle<0?155:295;Origin=Me.p;}
    if(!Small&&Zoom==2){
        if(G.SpawnAt>=tf::VEHICLE_PICK&&G.SpawnAt<tf::VEHICLE_PICK+tf::BASE_VEH)
            Origin=S.vehicles[G.SpawnAt-tf::VEHICLE_PICK].p;
        else if(G.SpawnAt>=tf::FLAGS&&G.SpawnAt<tf::VEHICLE_PICK)Origin=S.players[G.SpawnAt-tf::FLAGS].p;
        else if(G.SpawnAt>=0)Origin=S.points[G.SpawnAt].p;
        else Origin=S.world.bases[Me.team];
    }
    if(!Small&&Zoom==0)Origin={};
    double Size=FMath::Min(W/Span,D/(Span/1.4));
    double SpanX=FMath::Min(W/Size,896.),SpanZ=FMath::Min(D/Size,640.);
    double L=FMath::Clamp(Origin.x-SpanX*.5,-448.,448.-SpanX),T=FMath::Clamp(Origin.z+SpanZ*.5,SpanZ-320.,320.);
    if(!Small&&Zoom==0){L=-448.;T=320.;}
    Vec Start((L+448)/896.,(320-T)/640.),End=Start+Vec(SpanX/896.,SpanZ/640.);
    double PX=X+(W-SpanX*Size)*.5,PY=Y+(D-SpanZ*Size)*.5;
    Rect(X,Y,W,D,With(Deep,.84f));
    Image(G.Scene->Plan,PX,PY,SpanX*Size,SpanZ*Size,With(Paper,Small?.83f:.97f),Start,End);
    auto At=[&](tf::V Q){return Vec(PX+(Q.x-L)*Size,PY+(T-Q.z)*Size);};
    auto Inside=[&](Vec A,double Pad=4.){return A.X>=X+Pad&&A.Y>=Y+Pad&&A.X<X+W-Pad&&A.Y<Y+D-Pad;};
    auto Clamp=[&](Vec A,double Pad=17.){return Vec(FMath::Clamp(A.X,X+Pad,X+W-Pad),FMath::Clamp(A.Y,Y+Pad,Y+D-Pad));};
    auto Beacon=[&](Vec A,double Yaw,Tint Colour,double Scale){
        Vec F(FMath::Sin(Yaw)*Scale,-FMath::Cos(Yaw)*Scale),R(-F.Y,F.X);
        auto Paint=[&](double M,Tint Col){
            Tri(A+F*(M*1.33),A-(F*.72+R*.76)*M,A-F*(M*.32),Col);
            Tri(A+F*(M*1.33),A-F*(M*.32),A-(F*.72-R*.76)*M,Col);
        };
        Paint(1.36,With(Ink,.88f));Paint(1.,Colour);
    };
    const double StepSize=Small?50.:100.;
    for(double AX=0;AX<SpanX;AX+=StepSize)Rect(PX+AX*Size,PY,1,SpanZ*Size,With(White,.076f));
    for(double AY=0;AY<SpanZ;AY+=StepSize)Rect(PX,PY+AY*Size,SpanX*Size,1,With(White,.076f));
    auto Lane=[&](const tf::Sortie& Pass,Tint Col,bool Preview){
        auto Forward=tf::forward(Pass.yaw);
        Vec Prev=Vec::ZeroVector;bool On=false;
        for(int N=0;N<=28;N++){
            auto B=At(Pass.center+Forward*(Pass.laneLength()*(N/28.f-.5f)));
            bool Show=Inside(B,6.);
            if(On&&Show){
                Line(Prev,B,FMath::Max(5.,Size*(2*Pass.halfWidth()+1)),With(Col,.19f));
                if(N%2)Line(Prev,B,2.,With(Col,.9f));
            }
            Prev=B;On=Show;
        }
        if(On)Beacon(Prev,Pass.yaw,Col,6.);
        if(!Preview){
            auto Blip=At(Pass.ship(float(S.tick-Pass.start)));
            if(Inside(Blip,13))Beacon(Blip,Pass.yaw,Col,9.);
        }
    };
    if(!Pick&&Me.designating()&&!Me.recovery)Lane(S.preview(Me),Ice,true);
    for(int K=0;K<2;++K)if(S.flights[K].active()){
        const auto& F=S.flights[K];
        if(S.tick-F.start<F.dropAt(tf::Sortie::COUNT-1)+tf::Sortie::FALL)
            Lane(F,K==Me.team?Blue:Signal,false);
    }
    for(auto& Motor:S.vehicles)if(Motor.live()&&(Motor.team==Me.team||Motor.empty())){
        Vec A=At(Motor.p);
        if(!Inside(A,9))continue;
        Tint Col=Motor.empty()?White:Blue;
        Rect(A.X-5,A.Y-5,10,10,With(Ink,.93f));
        const int ID=tf::VEHICLE_PICK+Motor.id;
        if(Pick&&S.availableSpawn(Me,ID)==ID){
            const bool Hover=Hit(shore::Spawn+ID+1,A.X-7,A.Y-7,14,14);
            if(G.SpawnAt==ID||Hover)Ring(A,11.,2,Hover?White:Signal);
        }
        if(Motor.jet())Beacon(A,Motor.yaw,Col,5.9);else if(Motor.rotor())Cross(A.X,A.Y,5.2,Col,2.2);else Box(A.X-4,A.Y-3,8,6,Col,1.55);
    }
    for(auto& Q:S.players)if(Q.id!=Me.id&&Q.active&&(Q.alive()||Q.down())){
        auto A=At(Q.p);
        if(Q.vehicle>=0||!Inside(A,9))continue;
        if(Me.team!=Q.team){
            if(Q.tag>0&&Q.alive()){Diamond(A.X,A.Y,5,Deep);Diamond(A.X,A.Y,3.5,Red);}continue;
        }
        bool Squad=Q.squad==Me.squad;Tint Col=Squad?Green:Blue;
        bool Can=Pick&&Squad&&S.availableSpawn(Me,Q.id+tf::FLAGS)>=0;
        if(Q.down()){Cross(A.X,A.Y,4,Green,2);continue;}
        if(Can){
            bool Hover=Hit(shore::Spawn+1+tf::FLAGS+Q.id,A.X-12,A.Y-12,24,24);
            Ring(A,Hover||Q.id+tf::FLAGS==G.SpawnAt?12.:9.,1.7,Hover?White:Green);
        }
        Beacon(A,Q.yaw,Col,Squad?5.1:3.5);
    }
    for(int K=0;K<2;++K){
        auto A=At(S.world.bases[K]);
        if(!Inside(A,Small?12:20))continue;
        bool Own=Me.team==K,Selected=Pick&&Own&&G.SpawnAt<0;
        bool Hover=Pick&&Own&&Hit(shore::Spawn,A.X-26,A.Y-22,52,44);
        double B=Small?10:16;
        if(Selected||Hover){Ring(A,25,2,White);Ring(A,30,1,With(White,.62f));}
        Rect(A.X-B,A.Y-B,B*2,B*2,Ink);
        Box(A.X-B,A.Y-B,B*2,B*2,Team(K),2.2);
        Icon(12,A.X,A.Y,Small?.56:.9,Team(K));
    }
    if(S.rules.mode!=tf::Mode::TeamMatch)for(int K=0;K<S.rules.pointCount();++K){
        auto& F=S.points[K];auto A=At(F.p);
        if(Small&&!Inside(A,12))continue;
        if(!Small&&!Inside(A,17)){
            if(Zoom==2||!F.enabled)continue;
            A=Clamp(A,20);
        }
        bool Can=S.availableSpawn(Me,K)==K;
        bool Selected=Pick&&Can&&K==G.SpawnAt;
        bool Hover=Can&&Pick&&Hit(shore::Spawn+1+K,A.X-22,A.Y-22,44,44);
        bool Disabled=S.rules.mode==tf::Mode::Breakthrough&&!F.enabled&&!Can;
        double R=Small?10.:15.;
        Tint Col=Team(F.owner);
        if(Disabled)Col=With(Col,.47f);
        if((Selected||Hover)&&!Small)Ring(A,26,2.2,White);
        if(!Small&&Inside(A,24)&&F.enabled)Ring(A,FMath::Clamp(Size*tf::OBJECTIVE_RADIUS,18.,25.),1.5,With(Col,.6f));
        Disc(A,R+2,Ink);Disc(A,R,Can&&!Small?Col:Ink);Ring(A,R,1.8,Col);
        if(F.contested())Arc(A,R+4,G.Clock*3,G.Clock*3+3.8,2,Flame);
        Text(A.X,A.Y,Letter(K),Small?13:18,Can&&!Small?Ink:Col,Strong,true);
    }
    if(Me.alive()){
        Vec A=At(Me.p);
        if(Inside(A,2)){
            if(Inside(A,33)){
                auto D0=A+Vec(FMath::Sin(G.Cmd.yaw-.58f),-FMath::Cos(G.Cmd.yaw-.58f))*35.;
                auto D1=A+Vec(FMath::Sin(G.Cmd.yaw+.58f),-FMath::Cos(G.Cmd.yaw+.58f))*35.;
                Tri(A,D0,D1,With(White,.5f),With(White,0),With(White,0));
            }
            Beacon(A,G.Cmd.yaw,White,Small?9.3:11.);
        }
    }
    if(!Small){
        Rect(X+18,Y+18,32,52,With(Deep,.59f));
        Text(X+34,Y+31,TEXT("N"),14,Paper,Strong,true);Beacon({X+34,Y+54},0,Paper,7.7);
        const int Meters=Zoom==2?25:50;
        const double Len=Size*Meters;
        if(X+Len+54<X+W){Rect(X+21,Y+D-23,Len,2,Paper);Rect(X+21,Y+D-29,1.6,8,Paper);Rect(X+20+Len,Y+D-29,1.6,8,Paper);
            Text(X+Len+32,Y+D-23,Number(Meters)+TEXT(" m"),14,White,Strong,false,true);}
    }else Text(X+W*.5,Y+11,TEXT("N"),13,White,Strong,true,true);
    Box(X,Y,W,D,With(White,.25f));
}
void View::Outfit(){
    Top(TEXT("部署"),FString::Printf(TEXT("%s    /    %s    /    %s    /    %s"),tf::modeText(S.rules.mode),tf::mapText(S.rules.map,S.rules.mode),*ForecastTitle(S.rules.weather,P.Light),shore::TeamNames[Me.team]));
    if(!G.Local()){
        Text(740,72,(G.Host?TEXT("房主   "):TEXT("已加入   "))+G.RoomAddr,20,Ice,Strong);
        Text(740,109,FString::Printf(TEXT("%d 人已连接    /    %d 个席位"),S.humanCount(),S.rules.maxHumans),16,Ash);
        Btn(shore::UseName,1153,44,165,42,TEXT("复制地址"),false,false,17);
        if(G.Host&&G.Addresses.Num()>1)Btn(shore::NextAddress,1153,92,165,37,
            FString::Printf(TEXT("切换地址  %d / %d"),G.AddressIndex+1,G.Addresses.Num()),false,false,15);
    }else{
        Text(1005,75,S.rules.bots?TEXT("单人对局    /    AI 自动补位"):TEXT("单人对局    /    自由探索"),18,Paper,Strong);
    }
    Btn(shore::ShowChart,66,165,149,41,TEXT("出场位置"),!G.ShowKit,false,18);
    Btn(shore::ShowInspect,224,165,187,41,TEXT("装备检视    I"),G.ShowKit,false,18);
    if(G.ShowKit)Exhibit();
    else{
    const TCHAR* Lenses[]={TEXT("全图"),TEXT("战区"),TEXT("近景")};
    for(int I=0;I<3;++I)Btn(shore::MapSize+I,609+85*I,166,77,36,Lenses[I],G.MapZoom==I,false,16);
    Chart(66,220,790,402,0,G.MapZoom);
    const bool Home=G.SpawnAt<0;
    Btn(shore::Spawn,66,632,117,41,TEXT("本队基地"),Home,false,17);
    if(S.rules.mode!=tf::Mode::TeamMatch)for(int K=0;K<S.rules.pointCount();++K){
        const bool Can=S.availableSpawn(Me,K)==K;
        Btn(shore::Spawn+1+K,192+K*43,632,38,41,Letter(K),G.SpawnAt==K,false,18,Can);
    }
    if(S.rules.mode==tf::Mode::TeamMatch)Text(209,652,TEXT("团队死斗   /   从基地或小队队员处部署"),15,Ash);
    int J=0;
    for(auto& Q:S.players)if(Q.active&&Q.id!=Me.id&&Q.squad==Me.squad&&Q.team==Me.team&&J<3){
        int At=tf::FLAGS+Q.id;
        bool Can=S.availableSpawn(Me,At)==At;
        Btn(shore::Spawn+1+At,586+92*J,632,86,41,G.Name(Q.id).Left(5),G.SpawnAt==At,false,14,Can);++J;
    }
    Text(67,700,TEXT("驾驶席直达"),17,White,Strong);
    Text(210,700,TEXT("数字为当前空闲载具数量"),15,Ash);
    static constexpr const TCHAR* Names[]={TEXT("坦克"),TEXT("步战车"),TEXT("运输车"),TEXT("通用直升机"),TEXT("武装直升机"),TEXT("侦察直升机"),TEXT("歼击机")};
    static_assert(UE_ARRAY_COUNT(Names)==tf::DRIVE_KINDS);
    for(int K=0;K<tf::DRIVE_KINDS;K++){
        int Best=-1,Count=0;bool Selected=false;
        for(int I=0;I<tf::BASE_VEH;I++){
            const auto& Candidate=S.vehicles[I];int Choice=tf::VEHICLE_PICK+I;
            if(int(Candidate.kind)!=K||S.availableSpawn(Me,Choice)!=Choice)continue;
            ++Count;
            if(Choice==G.SpawnAt)Selected=true;
            if(Best<0||Choice==G.SpawnAt)Best=Choice;
        }
        FString Label=FString::Printf(TEXT("%s  %d"),Names[K],Count);
        Btn(shore::Spawn+1+Best,66+114*K,719,106,43,Label,Selected,false,15,Count>0);
    }
    Disc({74,789},4.5,Blue);Text(92,789,TEXT("我方"),15,Ash);
    Disc({163,789},4.5,Green);Text(181,789,TEXT("小队"),15,Ash);
    Disc({253,789},4.5,Red);Text(271,789,TEXT("对方"),15,Ash);
    Text(419,789,TEXT("选择载具后按回车，直接进入驾驶席"),16,Paper);
    }
    Rect(890,169,1,630,Rule);
    auto& K=G.Kit;
    const int Role=K.role;
    Text(924,184,TEXT("兵种与配装"),22,White,Strong);
    Text(1172,184,FString::Printf(TEXT("%s   %s        %s   %s"),*G.KeyName(EKeys::Three),shore::Gear[Role],*G.KeyName(EKeys::Four),shore::Tool[Role]),17,Ice);
    for(int I=0;I<4;++I){
        double X=923+I*155;
        bool Chosen=I==Role,Hover=Hit(shore::RoleFirst+I,X,220,146,64);
        Rect(X,220,146,64,Chosen?Sky:With(Paper,Hover?.16f:.055f));
        Icon(I+6,X+31,252,1.,Chosen?Ink:Sky);
        Text(X+61,252,tf::roleText(I),21,Chosen?Ink:White,Strong);
    }
    int Group=Me.effect(tf::AllKits)?K.main/4:Role;
    if(Me.effect(tf::AllKits))Btn(shore::Second,923,302,185,40,FString(tf::roleText(Group))+TEXT("武器    >"),false,false,16);
    else Text(923,323,TEXT("主武器"),17,Ash,Strong);
    const auto& Weapon=tf::arsenal[K.main];
    Text(1130,323,FString::Printf(TEXT("%s     /     %d 发     /     %.1f 秒换弹"),Weapon.family,K.capacity(),K.reloadTime(0)),16,Ash);
    for(int I=0;I<4;++I){
        int Index=Group*4+I;
        Btn(shore::KitMain+I,923+(I%2)*309,355+(I/2)*55,298,47,tf::arsenal[Index].name,K.main==Index,false,18);
    }
    auto Lineup=[&](int N,int First,const FString& Label,int Current,const TCHAR* A,const TCHAR* B,const TCHAR* D=nullptr){
        double Y=479+N*47.;
        Text(924,Y+19,Label,16,Ash,Strong);
        double W=D?164.:246.;
        Btn(First,1042,Y,W-7,38,A,Current==0,false,16);
        Btn(First+1,1042+W,Y,W-7,38,B,Current==1,false,16);
        if(D)Btn(First+2,1042+W*2.,Y,W-7,38,D,Current==2,false,16);
    };
    Lineup(0,shore::KitSecond,TEXT("副武器"),K.pistol,tf::arsenal[16].name,tf::arsenal[17].name);
    Lineup(1,shore::KitScope,TEXT("瞄具"),K.scope,TEXT("反射 1.45x"),TEXT("中距 2.45x"),TEXT("远距 4.65x"));
    Lineup(2,shore::KitMuzzle,TEXT("枪口"),K.muzzle,TEXT("标准"),TEXT("制退器"),TEXT("消音器"));
    Lineup(3,shore::KitGrip,TEXT("握把"),K.grip,TEXT("标准"),TEXT("精度"),TEXT("控枪"));
    Lineup(4,shore::KitMag,TEXT("弹匣"),K.mag,TEXT("标准"),TEXT("扩容"),TEXT("快换"));
    bool Ready=Me.dead<=0&&(!G.Remote||G.Remote->ready);
    FString Send=Ready?TEXT("部署    /    ")+G.SpawnName(G.SpawnAt):FString::Printf(TEXT("等待部署     %.1f s"),Me.dead);
    Btn(shore::Deploy,923,734,604,65,Send,false,true,23,Ready);
    Bottom(G.ShowKit?TEXT("W A S D    旋转       /       R    复位       /       I    返回地图       /       ENTER    确认部署"):G.Host?TEXT("房间已开放，好友可以搜索加入。按 ENTER 出场。"):TEXT("1 至 4    选择兵种       /       I    检视装备       /       ENTER    确认部署       /       ESC    菜单"));
}
}

#include "FieldCanvas.h"
#include "FieldWordmark.inl"

void FFieldGame::Draw(APromenadeHUD& H,UCanvas* C){
    if(!S||!Scene)return;
    tideui::View Form(H,*this,C);Form.Draw();Form.Flush();
}
namespace tideui {
using Pg=shore::Page;
void View::Icon(int K,double X,double Y,double Scale,Tint Colour){
    auto Point=[&](double A,double B){return Vec(X+A*Scale,Y+B*Scale);};
    auto L=[&](double A,double B,double D,double E,double N=1.8){Line(Point(A,B),Point(D,E),N*Scale,Colour);};
    auto O=[&](double A,double B,double R){Ring(Point(A,B),R*Scale,1.7*Scale,Colour);};
    auto F=[&](double A,double B,double W,double D){Rect(X+A*Scale,Y+B*Scale,W*Scale,D*Scale,Colour);};
    switch(K){
        case 0:O(0,-5,4.3);L(-9,10,-8,5);L(-8,5,-4,2);L(-4,2,4,2);L(4,2,8,5);L(8,5,9,10);L(-9,10,9,10);break;
        case 1:L(-10,8,0,-9);L(0,-9,10,8);L(-10,8,10,8);for(auto Pnt:{Point(-9,7),Point(9,7),Point(0,-8)})Disc(Pnt,3.3*Scale,Colour,12);break;
        case 2:O(-1,-1,7);L(4,4,10,10,2.7);Cross(X-Scale,Y-Scale,3.6*Scale,Colour,1.55*Scale);break;
        case 3:for(int I=0;I<3;++I){double Yv=(I-1)*7;L(-10,Yv,10,Yv);F(I==1?2:-5,Yv-2.5,3.8,5);}break;
        case 4:O(0,0,10);L(-3,-3,-2,-5);L(-2,-5,2,-5);L(2,-5,3,-2);L(3,-2,0,1);L(0,1,0,3);F(-.9,5,1.8,1.8);break;
        case 5:Arc(Point(0,0),9*Scale,-1.05,4.18,1.8*Scale,Colour);L(0,-11,0,0,2.3);break;
        case 6:L(-10,-4,0,-10,3.3);L(0,-10,10,-4,3.3);L(-10,3,0,-3,3.3);L(0,-3,10,3,3.3);L(-4,7,0,10,3);L(0,10,4,7,3);break;
        case 7:O(0,0,6);O(0,0,1.6);for(int I=0;I<8;++I){double A=I*UE_DOUBLE_PI*.25;L(5*FMath::Cos(A),5*FMath::Sin(A),10*FMath::Cos(A),10*FMath::Sin(A),3.75);}break;
        case 8:F(-3.2,-10,6.4,20);F(-10,-3.2,20,6.4);break;
        case 9:O(0,0,8);Cross(X,Y,11.6*Scale,Colour,1.55*Scale);Disc(Point(0,0),2*Scale,Colour);break;
        case 10:
            for(int Side:{-1,1}){L(-2,-8,Side*10,0);L(Side*10,0,-2,8);}
            break;
        case 11:O(0,0,10);L(0,6,0,0,2.2);F(-1,-5.5,2,2.7);break;
        case 12:L(-9,10,-9,-10);L(-9,-9,8,-9);L(8,-9,5,-4);L(5,-4,8,2);L(8,2,-9,2);break;
        case 13:
            L(-9,-5,9,-5);L(-9,-5,-10,6);L(-10,6,10,6);L(10,6,9,-5);
            F(-9,6,4,4);F(5,6,4,4);L(-7,2,-4,2);L(4,2,7,2);L(-8,-5,-5,-9);L(-5,-9,5,-9);L(5,-9,8,-5);break;
        case 14:L(-10,-8,10,-8);L(0,-7,0,8);L(-9,-2,9,-2);L(-6,5,6,5);break;
        default:L(-8,-8,8,8);L(-8,8,8,-8);break;
    }
}
namespace title {
    // Coat each outline with a one-pixel feather, independent of viewport
    // resolution. Both title sizes share the exact trailer art.
    template<int N,int M,int L>
    void Draw(View& UI,Vec Anchor,double Width,Tint Color,
              const Point (&Points)[N],const uint16 (&Faces)[M],const uint16 (&Paths)[L]){
        Vec Inside[N],Outside[N];
        for(int I=0;I<N;++I){
            const auto& Pt=Points[I];
            const Vec Base=Anchor+Vec(Pt.X,Pt.Y)*(Width/10000.);
            const Vec Normal=Vec(Pt.NX,Pt.NY)/(40.*FMath::Max(UI.H.Unit,.6f));
            Inside[I]=Base-Normal*.095;
            Outside[I]=Base+Normal*.72;
        }
        for(int I=0;I<M;I+=3)UI.Tri(Inside[Faces[I]],Inside[Faces[I+1]],Inside[Faces[I+2]],Color);
        const Tint Clear=With(Color,0);
        int Start=0;
        for(int Count:Paths){
            int End=Start+Count;
            for(int I=Start,J=End-1;I<End;J=I++){
                UI.Tri(Inside[J],Inside[I],Outside[I],Color,Color,Clear);
                UI.Tri(Outside[I],Outside[J],Inside[J],Clear,Clear,Color);
            }
            Start=End;
        }
    }
}
void View::Brand(double X,double Y,double Scale,Tint Colour){
    title::Draw(*this,Vec(X,Y),36*Scale,Colour,title::Symbol,title::SymbolFaces,title::SymbolPaths);
}

void View::Btn(int Id,double X,double Y,double W,double D,const FString& Caption,bool Selected,bool Primary,double Pixels,bool Active){
    bool Hover=Active&&Hit(Id,X,Y,W,D);
    Tint Background=Primary?(Hover?Ivory:Signal):Selected?With(Ivory,.143f):Hover?With(Ivory,.105f):With(White,.058f);
    if(!Active)Background=With(Ash,.12f);
    Rect(X,Y,W,D,Background);
    if(!Primary&&Active){
        if(Selected||Hover)Box(X,Y,W,D,With(Ivory,Selected?.62f:.38f),1);
        if(Selected)Rect(X,Y+D-3,W,3,Signal);
    }
    Tint Type=!Active?Dusk:Primary?Night:Selected||Hover?Ivory:Paper;
    Text(X+W*.5,Y+D*.50,Caption,Pixels,Type,Primary||Selected?Strong:Regular,true);
}
void View::Top(const FString& Head,const FString& Sub,bool Full){
    if(Full){
        Fill(With(Deep,.90f));
        Bar(X0,Y0,X1-X0,Y1-Y0,With(Panel,.73f),With(Deep,.12f),true);
    }
    Brand(65,59,.95,Signal);
    Text(120,68,Head,36,White,Strong);
    Text(120,112,Sub,16,Ash);
    Rect(65,143,1470,1,Rule);Rect(65,142,102,3,Signal);
    bool Hover=Hit(shore::Back,1386,45,144,60);
    Keycap(1394,74,48,TEXT("ESC"),Hover?Sky:Paper,27);
    Text(1457,74,TEXT("返回"),20,Hover?Sky:Paper);
}
void View::Bottom(const FString& Message){
    Rect(65,820,1470,1,Rule);
    Text(65,856,Message,16,Ash);
    Text(1330,856,TEXT("D E A D    A I R    /    Z Q"),14,With(Paper,.68f),Strong);
}
void View::Home(){
    const bool Festive=P.Christmas;
    const auto Accent=Festive?C(0xFFC767):Signal;
    const auto InkLeft=Festive?C(0x071823):Night;
    const float Time=G.Clock;
    const float Blend=H.HomeLastFrame<0?1.f:1.f-FMath::Exp(-17.f*(Time-H.HomeLastFrame));
    const bool Moved=H.HomeLastFrame<0||!Cursor.Equals(H.HomePointer,.4);
    H.HomePointer=Cursor;H.HomeLastFrame=Time;

    constexpr double Left=98,Width=440,Step=79,First=432,Height=69;
    constexpr double Slots[]={Left,202,305,454,544};
    for(int I=0;I<3;++I)
        if(Hit(TitleKeys[I],Left,First+Step*I-Height*.5,Width,Height)&&Moved)H.HomeFocus=I;
    for(int I=0;I<4;++I)
        if(Hit(TitleKeys[I+3],Slots[I],655,Slots[I+1]-Slots[I],55)&&Moved)H.HomeFocus=I+3;

    if(Hit(shore::VisitSuite,Left,723,214,52)&&Moved)H.HomeFocus=7;
    if(Hit(shore::Theatre,Left+225,723,215,52)&&Moved)H.HomeFocus=8;
    // Contrast is concentrated under the wordmark so the live set stays visible.
    Bar(X0,Y0,344-X0,Y1-Y0,With(InkLeft,.976f),With(InkLeft,.871f));
    Bar(344,Y0,271,Y1-Y0,With(InkLeft,.871f),With(InkLeft,.605f));
    Bar(615,Y0,328,Y1-Y0,With(InkLeft,.605f),With(InkLeft,0));
    Bar(X0,Y0,X1-X0,207-Y0,With(InkLeft,.33f),With(InkLeft,0),false);
    Bar(X0,585,X1-X0,228,With(InkLeft,0),With(InkLeft,.55f),false);
    Bar(X0,813,X1-X0,Y1-813,With(InkLeft,.55f),With(InkLeft,.91f),false);

    Brand(101,61,1.22,Accent);
    // Mouse targets stay fixed even as the live camera drifts past the tower.
    const double SX=1160, SY=49;
    Rect(SX,SY,342,56,With(InkLeft,.91f));
    Box(SX,SY,342,56,With(Ivory,.34f));
    Keycap(SX+13,SY+28,40,TEXT("F5"),Ivory,25);
    for(int I=0;I<2;++I){
        const double L=SX+65+I*137;
        const bool Current=Festive==(I==1);
        const bool Over=Hit(I?shore::FestiveSeason:shore::NormalSeason,L,SY+3,136,50);
        const Tint Fore=Current?(I?InkLeft:Night):Ivory;
        Rect(L,SY+4,135,48,Current?(I?Accent:Ivory):With(Ivory,Over?.19f:.01f));
        Vec Center(L+28,SY+28);
        if(I==1){
            for(int J=0;J<6;J++){
                double A=UE_DOUBLE_PI*J/3.;
                Vec Ray(FMath::Cos(A),FMath::Sin(A)),N(-Ray.Y,Ray.X);
                Line(Center,Center+Ray*11.,1.68,Fore);
                for(double Tip:{-1.,1.})Line(Center+Ray*5.,Center+Ray*8.+N*(3.*Tip),1.46,Fore);
            }
        }else{
            Ring(Center,5.,1.66,Fore);
            for(int J=0;J<8;J++){
                double A=UE_DOUBLE_PI*J*.25;
                Vec Ray(FMath::Cos(A),FMath::Sin(A));
                Line(Center+Ray*7.,Center+Ray*11.,1.56,Fore);
            }
        }
        Text(L+52,SY+28,I?TEXT("圣诞版"):TEXT("普通版"),20,Fore,Strong);
    }
    if(Festive){
        const bool Hot=Hit(shore::WalkNoel,1003,722,242,54);
        Rect(1003,722,242,54,Hot?Ivory:Accent);
        Keycap(1020,749,42,TEXT("K"),InkLeft,25);
        Text(1079,749,TEXT("圣诞夜游"),21,InkLeft,Strong);
        Chevron(Hot?1223:1217,749,1.12,InkLeft);
    }
    const bool WalkOver=Hit(shore::WalkCampus,1260,722,242,54);
    Rect(1260,722,242,54,With(InkLeft,WalkOver?.96f:.75f));
    Box(1260,722,242,54,With(Accent,WalkOver?1.f:.72f));
    Keycap(1277,749,42,TEXT("F8"),Accent,25);
    Text(1336,749,TEXT("校园漫游"),21,Ivory,Strong);
    Chevron(WalkOver?1480:1474,749,1.12,Accent);
    Text(162,76,TEXT("中侨校区"),20,Ivory,Strong);
    Rect(263,68,1.2,17,With(Ivory,.45f));
    Text(286,76,Festive?TEXT("圣 诞 夜    /    N O E L"):TEXT("Z H O N G Q I A O"),Festive?17:14,Festive?Accent:With(Ivory,.78f),Strong);

    V.Reserve(2080);
    const Vec Origin(89,154);
    title::Draw(*this,Origin,536,Ivory,title::Han,title::HanFaces,title::HanPaths);
    title::Draw(*this,Origin,536,Accent,title::HanSpark,title::HanSparkFaces,title::HanSparkPaths);
    title::Draw(*this,Vec(101,306),218,Ivory,title::Latin,title::LatinFaces,title::LatinPaths);
    if(Festive){
        Rect(353,318,34,1.7,With(Accent,.8f));
        Text(401,319,TEXT("12 / 25    极 光 雪 夜"),18,Accent,Strong);
    }else for(int I=0;I<53;++I){
        const float Phase=I*.79f+Time*2.1f;
        const float A=FMath::Sin(Phase)*FMath::Cos(Phase*.41f+Time*.96f);
        const float U=I-24-10*FMath::Sin(Time*.62f);
        const float D=1.5f+(5.f+13.f*FMath::Abs(A))*FMath::Exp(-U*U*.014f);
        Rect(354+I*4.72,319-D*.5,2.2,D,With(Accent,.43f+.029f*D));
    }

    const TCHAR* Names[]={TEXT("单人对局"),TEXT("创建局域网房间"),TEXT("加入局域网房间")};
    const TCHAR* Modes[]={TEXT("S O L O"),TEXT("H O S T"),TEXT("J O I N")};
    for(int I=0;I<3;++I){
        const bool Active=H.HomeFocus==I;
        float& Heat=H.HomeHighlight[I];
        Heat=FMath::Lerp(Heat,Active?1.f:0.f,Blend);
        const double Y=First+Step*I,TopEdge=Y-Height*.5;
        const double Offset=9.*Heat;
        if(Active){
            const auto Card=With(Ivory,.94f+.06f*Heat);
            const double Right=Left+Width-21*(1-Heat);
            Rect(Left,TopEdge,6,Height,Accent);
            Rect(Left+10,TopEdge,Right-Left-22,Height,Card);
            Rect(Right-12,TopEdge,12,Height-12,Card);
            Tri({Right-12,TopEdge+Height-12},{Right,TopEdge+Height-12},{Right-12,TopEdge+Height},Card);
        }else{
            Bar(Left,TopEdge,Width,Height,With(Ivory,.067f+.12f*Heat),With(Ivory,0));
            Bar(Left,TopEdge+Height-1,Width,1,With(Ivory,.27f),With(Ivory,.045f));
        }
        Text(Left+21+Offset,Y,Names[I],Active?28:26,Active?Night:Ivory,Strong);
        Text(Left+334+Offset,Y+1,Modes[I],14,Active?With(InkLeft,.83f):With(Ivory,.71f),Strong,true);
        Chevron(Left+397+Offset,Y,1.12,Active?Night:With(Ivory,.72f));
    }

    const TCHAR* Labels[]={TEXT("设置"),TEXT("操作"),TEXT("制作名单"),TEXT("退出")};
    const int Icons[]={3,4,11,5};
    for(int I=0;I<4;++I){
        const bool Lit=H.HomeFocus==I+3;
        const Tint Colour=Lit?Accent:With(Ivory,.88f);
        Icon(Icons[I],Slots[I]+13,683,.91,Colour);
        Text(Slots[I]+36,683,Labels[I],18,Colour,Strong);
        if(Lit)Rect(Slots[I]+1,706,Slots[I+1]-Slots[I]-23,2.5,Accent);
    }

    for(int I=0;I<2;I++){
        const bool Active=H.HomeFocus==7+I;
        double L=Left+I*225;
        Bar(L,724,214,49,With(Accent,Active?.34f:.13f),With(InkLeft,.16f));
        Rect(L,724,3,49,Active?Ivory:Accent);
        Keycap(L+14,748,41,I?TEXT("F7"):TEXT("F6"),Active?Ivory:Accent,26);
        Text(L+70,748,I?TEXT("破坏演示"):TEXT("智慧宿舍"),20,Active?Accent:Ivory,Strong);
        Chevron(L+185+(Active?6:0),748,.92,Active?Accent:With(Ivory,.64f));
    }
    Rect(Left,796,1600-2*Left,1,With(Ivory,.28f));
    const bool Edit=Hit(shore::Options,Left,808,345,56);
    Icon(0,Left+12,836,.88,Accent);
    Text(Left+39,836,G.Nickname,18,Edit?Accent:Ivory,Strong);
    if(Edit)Text(Left+281,836,TEXT("编辑代号"),15,Accent);
    Text(800,836,TEXT("↑  ↓    选择           ENTER    确认"),15,With(Ivory,.76f),Strong,true);
    Text(1078,836,TEXT("baiyang0924  制作"),18,Ivory,Strong);
    Rect(1237,829,1,14,With(Ivory,.4f));
    Text(1258,836,TEXT("免费游玩"),18,Accent,Strong);
    Text(1382,836,TEXT("V E R   2.6.1"),16,With(Ivory,.8f),Strong);
    Rect(1497,829,5,14,Accent);
}

void View::Setup(){
    Top(G.CreateLan?TEXT("创建局域网房间"):TEXT("单人对局"),G.CreateLan?TEXT("你将成为房主。其他玩家可以在同一网络内搜索此房间。"):TEXT("按喜好选择规则、区域和天气。所有战区共用同一张校园地图。"));
    auto Label=[&](int Y,const FString& Title){Text(69,Y,Title,20,Ash,Strong);};
    Label(206,TEXT("模式"));
    Label(286,TEXT("战区"));
    Label(366,TEXT("名额"));
    Label(446,TEXT("时限"));
    Label(526,TEXT("天气"));
    for(int I=0;I<3;++I){
        Btn(shore::Mode+I,188+I*225,178,214,56,tf::modeText(tf::Mode(I)),I==int(G.Setup.mode));
        Btn(shore::Zone+I,188+I*225,258,214,56,tf::mapText(I,G.Setup.mode),I==G.Setup.map);
    }
    for(int I=0;I<5;++I){
        int Count=shore::Sizes[I]/2;
        Btn(shore::Size+I,188+I*135,338,124,56,Number(Count)+TEXT(" v ")+Number(Count),G.NumSlot==I);
    }
    for(int I=0;I<6;++I){
        Btn(shore::Time+I,188+I*112.5,418,102,56,I==0?TEXT("默认"):Number(shore::RoundSeconds[I]/60)+TEXT(" 分"),G.Duration==I,false,18);
    }
    static_assert(int(ZQ::WeatherCount)==tf::SKY_COUNT);
    for(int I=0;I<int(tf::Weather::Count);++I){
        int K=I<10?I%5:5;
        int Row=I<10?I/5:I-10;
        Btn(shore::Sky+I,188+K*112.5,498+Row*61,102,51,SkyLabel(I),I==int(G.Setup.weather),false,18);
    }
    auto RuleName=G.Setup.weather;
    const TCHAR* WeatherHint=RuleName==tf::Weather::Mixed?TEXT("晴天开局，可转阴、起雾、飘雪、日落或入夜。阵雨后保留湿路面。"):
        RuleName==tf::Weather::Showers?TEXT("晴天、阵雨和雨后依次循环，每段持续时间随机。"):TEXT("默认保持所选天气。单人或房主在对局中按 F1 也能更换。");
    Text(188,632,WeatherHint,15,RuleName>=tf::Weather::Mixed?Ice:Ash);
    Rect(68,654,784,1,Rule);
    Icon(0,82,703,.96,Ash);
    Text(108,702,TEXT("AI 自动补位"),22,Paper,Strong);
    Text(68,752,G.Setup.bots?TEXT("电脑队员填满空位，真人加入时自动让位。"):G.CreateLan?TEXT("只允许真人加入两队。"):TEXT("独自进入地图，自由驾驶或测试场景破坏。"),17,Ash);
    Btn(shore::Bots,259,677,122,52,G.Setup.bots?TEXT("已开启"):TEXT("已关闭"),G.Setup.bots);
    Rect(415,682,1,41,Rule);
    Text(447,703,TEXT("变化节奏"),19,Ash,Strong);
    for(int I=0;I<3;++I)Btn(shore::SkyPace+I,556+I*102,677,92,52,PaceName[I],RuleName>=tf::Weather::Mixed&&G.Setup.pace==I,false,18,RuleName>=tf::Weather::Mixed);
    const double X=932;
    Rect(X,178,603,368,With(Ink,.94f));
    Image(G.Scene->Plan,X,178,603,368,Paper,{.025,.07},{.975,.97});
    tf::array<tf::V,2> Bases;tf::array<tf::V,tf::FLAGS> Sites;
    S.layout(G.Setup,Bases,Sites);
    auto At=[&](tf::V Q){return Vec(X+603*((Q.x+448)/896.-.025)/.95,178+368*((320.-Q.z)/640.-.07)/.90);};
    if(G.Setup.mode==tf::Mode::TeamMatch){
        auto A=At(Sites[2]);
        Disc(A,49,With(Sky,.14f),64);Ring(A,49,1.6,Sky);Cross(A.X,A.Y,12,Ice);
    }else{
        if(G.Setup.mode==tf::Mode::Breakthrough)
            for(int I=1;I<tf::SECTORS;I++)Line(At(Sites[I-1]),At(Sites[I]),2,With(Ice,.65f));
        for(int I=0;I<G.Setup.pointCount();I++){
            Vec A=At(Sites[I]);Tint Col=I==0?Blue:I==G.Setup.pointCount()-1?Red:Paper;
            Disc(A,12.,With(Deep,.92f));Ring(A,11.5,1.6,Col);
            Text(A.X,A.Y,Letter(I),14,Col,Strong,true,true);
        }
    }
    for(int I=0;I<2;I++){
        auto A=At(Bases[I]);Rect(A.X-8,A.Y-8,16,16,Ink);
        Box(A.X-8,A.Y-8,16,16,I?Red:Blue,2.);
    }
    Rect(X,178,603,36,With(Deep,.8f));Text(X+18,196,TEXT("中侨   /   ")+FString(tf::mapText(G.Setup.map,G.Setup.mode)),16,White,Strong);
    Text(X+502,196,SkyLabel(int(G.Setup.weather)),16,Ice);
    Btn(shore::PreviewWeather,X+416,572,187,46,TEXT("天气实景预览   V"),false,false,17);
    Text(X,595,tf::modeText(G.Setup.mode),31,White,Strong);
    const TCHAR* Explanation[]={TEXT("全校九个据点。控制多数据点，持续消耗对方兵力。"),TEXT("进攻方逐个夺取据点，防守方坚守阵地。"),TEXT("在小范围交战，率先达到目标分数的一队获胜。")};
    Text(X,642,Explanation[int(G.Setup.mode)],19,Paper);
    Text(X,687,FString::Printf(TEXT("%d 人上限     /     %d 分钟     /     %s"),shore::Sizes[G.NumSlot],(G.Duration?shore::RoundSeconds[G.Duration]:G.Setup.mode==tf::Mode::TeamMatch?600:900)/60,G.CreateLan?TEXT("局域网"):TEXT("本机")),17,Ash);
    Btn(shore::Begin,X,730,603,70,G.CreateLan?TEXT("创建房间"):TEXT("进入部署"),false,true,25);
    Bottom(TEXT("ENTER    确认       /       ESC    返回"));
}
void View::Rooms(){
    Top(TEXT("加入局域网房间"),TEXT("连接同一路由器或热点。点击房间直接加入，也可以填写房主显示的地址。"));
    Text(68,192,TEXT("附近房间"),24,White,Strong);
    Btn(shore::Refresh,778,168,151,47,TEXT("刷新    F5"),false,false,17);
    Rect(68,236,860,39,With(Paper,.08f));
    const TCHAR* Labels[]={TEXT("房主"),TEXT("战区"),TEXT("模式"),TEXT("玩家"),TEXT("延迟")};
    int Xs[]={94,358,524,680,794};
    for(int I=0;I<5;++I)Text(Xs[I],255,Labels[I],15,Ash);
    if(G.Rooms){
        auto& List=G.Rooms->rows;
        if(List.size()>7){
            Btn(shore::PrevRooms,402,170,109,43,TEXT("上一页"),false,false,16,G.RoomOffset>0);
            Text(581,192,FString::Printf(TEXT("%d / %d"),G.RoomOffset/7+1,(int(List.size())+6)/7),16,Ash,Strong,true);
            Btn(shore::NextRooms,652,170,109,43,TEXT("下一页"),false,false,16,G.RoomOffset+7<int(List.size()));
        }
        for(int I=G.RoomOffset;I<FMath::Min(G.RoomOffset+7,int(List.size()));++I){
            auto& RowData=List[I];int Y=285+(I-G.RoomOffset)*70;
            bool Hover=Hit(shore::Room+I,68,Y,860,63);
            Rect(68,Y,860,63,Hover?With(Sky,.17f):With(Paper,.035f));
            Text(Xs[0],Y+21,shore::U(RowData.title).Left(12),18,White,Strong);
            Text(Xs[0],Y+45,shore::U(RowData.dest.str()),14,Ash);
            Text(Xs[1],Y+21,tf::mapText(RowData.rules.map,RowData.rules.mode),17,Paper);
            Text(Xs[1],Y+45,SkyLabel(int(RowData.rules.weather)),14,Ice);
            Text(Xs[2],Y+32,tf::modeText(RowData.rules.mode),17,Paper);
            Text(Xs[3],Y+32,Number(RowData.users)+TEXT(" / ")+Number(RowData.rules.maxHumans),17,Paper);
            Text(Xs[4],Y+32,RowData.compatible?Number(FMath::RoundToInt(RowData.line.rtt))+TEXT(" ms"):TEXT("版本不同"),16,RowData.compatible?Sky:Flame);
            Chevron(901,Y+32,1,Sky);
        }
        if(List.empty()){
            auto V0=Vec(496,411);Icon(1,V0.X,V0.Y,2,Sky);
            Ring(V0,52,1,Rule);Ring(V0,76,1,With(Rule,.52f));
            if(G.Rooms->running)Arc(V0,52,G.Clock*3,G.Clock*3+2.3,2,Sky);
            Text(496,545,G.Rooms->running?TEXT("正在搜索局域网"):TEXT("暂未找到房间"),24,Paper,Strong,true);
            Text(496,590,TEXT("可让房主保持在部署页，再刷新列表或使用地址加入。"),17,Ash,Regular,true);
        }
    }
    Rect(973,171,1,608,Rule);
    Text(1022,195,TEXT("通过地址加入"),25,White,Strong);
    Text(1022,261,TEXT("房主 IPv4 地址"),16,Ash);
    const bool Edit=G.Editing==2;
    Hit(shore::Ip,1022,292,374,61);
    Rect(1022,292,374,61,With(Deep,.9f));Box(1022,292,374,61,Edit?Sky:Rule,1.5);
    FString Data=G.Address.IsEmpty()&&!Edit?TEXT("例如 192.168.1.10"):G.Address;
    if(Edit&&FMath::Fmod(G.Clock,1.f)<.6f)Data+=TEXT("|");
    Text(1039,322,Data,20,Edit?Sky:Paper);
    Btn(shore::UsePaste,1412,292,118,61,TEXT("粘贴"),false,false,18);
    Text(1022,395,TEXT("可省略默认端口 28460。"),16,Ash);
    Btn(shore::Side,1022,452,508,52,G.LiveEdit?TEXT("优先与房主同队"):TEXT("自动平衡分队"),G.LiveEdit,false,19);
    Text(1022,533,TEXT("房主开启 AI 补位时，可优先选择同队。"),16,Ash);
    Btn(shore::Join,1022,594,508,70,TEXT("加入房间"),false,true,23);
    Bottom(TEXT("F5    重新搜索       /       CTRL + V    粘贴地址       /       ESC    返回"));
}
void View::Draw(){
    if(G.Chapter){
        if(G.Hide||(!G.Frozen&&G.Clock>G.TheatreHelp))return;
        const double T=tf::sat(G.S->tick/(G.Chapter==1?1335.f:1575.f));
        Bar(X0,751,X1-X0,Y1-751,With(Night,0),With(Night,.81f),false);
        Rect(70,799,1460,2,With(Ivory,.33f));Rect(70,799,1460*T,2,Signal);
        Text(70,839,G.Chapter==1?TEXT("01    钟楼"):TEXT("02    白昼"),24,Ivory,Strong);
        Text(229,839,G.Frozen?TEXT("已暂停"):G.TakeAngle<0?TEXT("实机演示"):FString::Printf(TEXT("机位   0%d"),G.TakeAngle+1),17,Signal,Strong);
        Text(854,839,TEXT("1   钟楼      2   白昼       TAB   机位       空格   暂停       H   界面       ESC   退出"),18,Ivory,Strong,true);
        Text(1301,839,TEXT("baiyang0924  /  免费游玩"),16,With(Ivory,.92f),Strong);
        return;
    }
    switch(G.Page){
        case Pg::Home:Home();break;
        case Pg::Prepare:Setup();break;
        case Pg::Preview:Preview();break;
        case Pg::Rooms:Rooms();break;
        case Pg::Connecting:case Pg::Quit:case Pg::Leave:Prompt();break;
        case Pg::Live:Battle();break;
        case Pg::Outfit:Outfit();break;
        case Pg::Pause:Menu();break;
        case Pg::Settings:Settings();break;
        case Pg::Help:Help();break;
        case Pg::Tools:Tools();break;
        case Pg::About:About();break;
        case Pg::Results:Score(true);break;
    }
    if(G.Clock<G.NoticeTime&&!G.Notice.IsEmpty()){
        double W=FMath::Clamp(G.Notice.Len()*20.+68.,300.,1000.);
        Rect(800-W*.5,111,W,48,With(Ink,.95f));Rect(800-W*.5,111,3,48,Sky);
        Text(800,135,G.Notice,18,Paper,Strong,true);
    }
}
}

#include "PromenadeHUD.h"
#include "Promenade.h"
#include "NoelCampus.h"
#include "FieldGame.h"
#include "Route.h"
#include "Places.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

APromenadeHUD::APromenadeHUD()
{
    bShowHUD=true;
}
FVector2D APromenadeHUD::Pointer() const
{
    FVector2D P(-900.,-900.);
    if(PlayerOwner&&PlayerOwner->GetMousePosition(P.X,P.Y))return (P-Origin)/Unit;
    return FVector2D(-900.,-900.);
}
int32 APromenadeHUD::ActionAt(FVector2D* OutLocation)const
{
    const FVector2D P=Pointer();
    if(OutLocation)*OutLocation=P;
    for(int32 I=Choices.Num()-1;I>=0;I--)if(Choices[I].Has(P))return Choices[I].Code;
    return 0;
}
FVector2D APromenadeHUD::DesignToMap(FVector2D P)const
{
    return (P-MapCenter)*FVector2D(1.,-1.)/MapUnit+FVector2D(82.,277.5);
}
FVector2D APromenadeHUD::MapToDesign(FVector2D P)const
{
    return MapCenter+(P-FVector2D(82.,277.5))*FVector2D(1.,-1.)*MapUnit;
}

namespace PromenadeArt
{
    using Vec=FVector2D;
    using Tint=FLinearColor;
    enum Face:int32 {Serif=0, Regular=1, Strong=2};
    static Tint C(uint32 RGB,float A=1.f)
    {
        auto T=Tint::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),255));
        T.A=A;return T;
    }
    static Tint With(Tint T,float A){T.A*=FMath::Clamp(A,0.f,1.f);return T;}
    static const Tint Paper=C(0xF7F6EF), White=C(0xFFFEF9), Pine=C(0x0D292B), Ink=C(0x142F30), Ocean=C(0x12635C), Gold=C(0xF2CF88);
    struct Form
    {
        APromenadeHUD& H;
        APromenadePawn& P;
        UCanvas* Target;
        TArray<FCanvasUVTri> V;
        Vec Cursor;
        double X0=0,X1=1600,Y0=0,Y1=900;
        Form(APromenadeHUD& HUD,APromenadePawn& Pawn,UCanvas* Canvas):H(HUD),P(Pawn),Target(Canvas)
        {
            V.Reserve(400);
            X0=-H.Origin.X/H.Unit;Y0=-H.Origin.Y/H.Unit;X1=1600-X0;Y1=900-Y0;
            Cursor=P.IsSurveying()?Vec(-1e5,-1e5):H.Pointer();
        }
        void Flush()
        {
            if(V.IsEmpty())return;
            FCanvasTriangleItem Batch(V,GWhiteTexture);
            Batch.BlendMode=SE_BLEND_Translucent;
            Target->DrawItem(Batch);
            V.Reset();
        }
        void Tri(Vec A,Vec B,Vec D,Tint U,Tint W,Tint Y)
        {
            FCanvasUVTri& T=V.AddDefaulted_GetRef();
            T.V0_Pos=A*H.Unit+H.Origin;T.V1_Pos=B*H.Unit+H.Origin;T.V2_Pos=D*H.Unit+H.Origin;
            T.V0_UV=T.V1_UV=T.V2_UV=Vec::ZeroVector;
            T.V0_Color=U;T.V1_Color=W;T.V2_Color=Y;
        }
        void Tri(Vec A,Vec B,Vec D,Tint U){Tri(A,B,D,U,U,U);}
        void Line(Vec A,Vec B,double Weight,Tint U)
        {
            const Vec D=(B-A).GetSafeNormal()*(Weight*.5),N(-D.Y,D.X);
            Tri(A+N,B+N,A-N,U);Tri(A-N,B+N,B-N,U);
        }
        void Bar(double X,double Y,double W,double D,Tint L,Tint R,bool Horizontal=true)
        {
            const Vec A(X,Y),B(X+W,Y),E(X+W,Y+D),F(X,Y+D);
            Tri(A,B,F,L,Horizontal?R:L,Horizontal?L:R);
            Tri(F,B,E,Horizontal?L:R,Horizontal?R:L,R);
        }
        void Rect(double X,double Y,double W,double D,Tint T){Bar(X,Y,W,D,T,T);}
        void Disc(Vec A,double R,Tint T,int N=28)
        {
            Vec B=A+Vec(R,0);
            for(int K=1;K<=N;K++){
                double Ang=2.*UE_DOUBLE_PI*K/N;
                Vec D=A+Vec(FMath::Cos(Ang),FMath::Sin(Ang))*R;Tri(A,B,D,T);B=D;
            }
        }
        void Arc(Vec A,double R,double Begin,double End,double Stroke,Tint T,int N=26)
        {
            Vec B=A+Vec(FMath::Cos(Begin),FMath::Sin(Begin))*R;
            for(int K=1;K<=N;K++){
                double Ang=Begin+(End-Begin)*K/N;
                Vec D=A+Vec(FMath::Cos(Ang),FMath::Sin(Ang))*R;Line(B,D,Stroke,T);B=D;
            }
        }
        void Ring(Vec A,double R,double Stroke,Tint T){Arc(A,R,0,2.*UE_DOUBLE_PI,Stroke,T,36);}
        void Round(double X,double Y,double W,double D,double R,Tint T)
        {
            const double Xs[]={X+R,X+W-R,X+W-R,X+R},Ys[]={Y+R,Y+R,Y+D-R,Y+D-R};
            Rect(X+R,Y,W-2*R,D,T);
            Rect(X,Y+R,R,D-2*R,T);Rect(X+W-R,Y+R,R,D-2*R,T);
            for(int Corner=0;Corner<4;Corner++){
                const auto O=Vec(Xs[Corner],Ys[Corner]);
                double S=(Corner+2)*.5*UE_DOUBLE_PI;
                Vec L=O+Vec(FMath::Cos(S),FMath::Sin(S))*R;
                for(int I=1;I<=6;I++){
                    double A=S+I*UE_DOUBLE_PI/12.;
                    Vec B=O+Vec(FMath::Cos(A),FMath::Sin(A))*R;
                    Tri(O,L,B,T);L=B;
                }
            }
        }
        void Text(double X,double Y,const FString& S,double Pixels,Tint T,int32 Typeface=Regular,bool Center=false,bool Shadow=false)
        {
            if(T.A<=.001f||S.IsEmpty())return;
            Flush();
            const Vec Pxl=Vec(X,Y)*H.Unit+H.Origin;
            FSlateFontInfo Font(H.Faces[Typeface].Get(),float(FMath::Max(7.,Pixels*H.Unit*.75)),FName(TEXT("Regular")));
            FCanvasTextItem Item(Vec(FMath::RoundToDouble(Pxl.X),FMath::RoundToDouble(Pxl.Y)),FText::FromString(S),Font,T);
            Item.bCentreX=Center;Item.bCentreY=true;
            Item.bDontCorrectStereoscopic=true;
            if(Shadow)Item.EnableShadow(C(0x081814,.43f*T.A),Vec(1,2)*H.Unit);
            Target->DrawItem(Item);
        }
        bool Hit(int Code,double X,double Y,double W,double D)
        {
            ZQ::Button B{Vec(X,Y),Vec(X+W,Y+D),Code};
            H.Choices.Add(B);return B.Has(Cursor);
        }
        void Chevron(double X,double Y,double S,Tint T,int Sign=1)
        {
            Line(Vec(X-3*S*Sign,Y-6*S),Vec(X+3*S*Sign,Y),2*S,T);
            Line(Vec(X+3*S*Sign,Y),Vec(X-3*S*Sign,Y+6*S),2*S,T);
        }
        void Arrow(double X,double Y,double S,Tint T,int Sign=1)
        {
            Chevron(X+7*S*Sign,Y,S,T,Sign);
            Line(Vec(X-11*S*Sign,Y),Vec(X+9*S*Sign,Y),1.6*S,T);
        }
        void Tower(double X,double Y,double S,Tint T)
        {
            auto Point=[&](double A,double B){return Vec(X+A*S,Y+B*S);};
            auto Stroke=[&](double A,double B,double D,double E,double R=1.7){Line(Point(A,B),Point(D,E),R*S,T);};
            for(double Side:{-1.,1.}){
                Stroke(0,-26,Side*8,-11);
                Stroke(7*Side,-11,7*Side,19);
                Stroke(10*Side,2,20*Side,6);
                Stroke(20*Side,5,20*Side,19);
                for(double T0:{11.,15.5})Stroke(T0*Side,8,T0*Side,19,1.2);
                for(double T0:{1.8,4.5})Stroke(T0*Side,4,T0*Side,19,1.2);
            }
            Stroke(-9,-11,9,-11);Stroke(-9,1,9,1);Stroke(-23,19,23,19);
            Stroke(-15,23,15,23,.9);Ring(Point(0,-5),3.25*S,1.2*S,T);
        }
        void Locations(int Code,double X,double Y,double S,Tint T)
        {
            auto A=[&](double U,double W){return Vec(X+U*S,Y+W*S);};
            if(Code==ZQ::Guide){
                Ring(A(0,0),10*S,1.55*S,T);Tri(A(-2.5,-5),A(-2.5,5),A(5,0),T);
            }else if(Code==ZQ::ShowAtlas){
                for(int K=0;K<4;K++){
                    double U=-10.5+K*7,V0=K%2?1.6:-1.6;
                    Line(A(U,V0-9),A(U,V0+9),1.55*S,T);
                    if(K<3)for(double W:{-9.,9.})Line(A(U,V0+W),A(U+7,-V0+W),1.55*S,T);
                }
            }else if(Code==ZQ::ShowSettings){
                for(int K=0;K<3;K++){
                    double W=K*7-7,U=(K==1?4.:-3.);
                    Line(A(-10,W),A(U-2.5,W),1.65*S,T);Line(A(U+2.5,W),A(10,W),1.65*S,T);
                    Ring(A(U,W),2.6*S,1.55*S,T);
                }
            }else if(Code==ZQ::Album){
                for(double U:{-10.,10.})Line(A(U,-7),A(U,8),1.6*S,T);
                for(double W:{-7.,8.})Line(A(-10,W),A(10,W),1.6*S,T);
                Line(A(-10,6),A(-3,0),1.4*S,T);Line(A(-3,0),A(4,8),1.4*S,T);
                Disc(A(4,-2),2*S,T);
            }else if(Code==ZQ::ShowHelp){
                Ring(A(0,0),10*S,1.6*S,T);
                Text(X,Y-1,TEXT("?"),15*S,T,Strong,true);
            }else if(Code==ZQ::Main){
                Line(A(-11,0),A(0,-10),1.7*S,T);Line(A(0,-10),A(11,0),1.7*S,T);
                for(double U:{-8.,8.})Line(A(U,-2),A(U,9),1.6*S,T);
                Line(A(-8,9),A(8,9),1.6*S,T);
            }else if(Code==ZQ::Exit){
                Arc(A(0,0),9.45*S,-UE_DOUBLE_PI*.36,UE_DOUBLE_PI*1.36,1.7*S,T);
                Line(A(0,-11.),A(0,-1.),1.85*S,T);
            }
        }
        void Call(int Code,double X,double Y,double W,const FString& Label,const FString& Key=TEXT(""),bool Primary=false)
        {
            const bool On=Hit(Code,X,Y-30,W,60);
            if(Primary){
                Round(X,Y-31,W,62,5,On?Gold:Paper);
                Arrow(X+W-32,Y,1.23,Ink);
                Text(X+28,Y-1,Label,24,Ink,Strong);
            }else{
                if(On)Round(X,Y-27,W,54,4,With(White,.14f));
                const Tint T=On?Gold:White;
                Locations(Code,X+32,Y,.953,T);
                Text(X+65,Y,Label,21,T,Regular,false,true);
                if(!Key.IsEmpty())Text(X+W-33,Y,Key,15,With(T,.86f),Strong,true);
            }
        }
        void LeftFade()
        {
            Bar(X0,Y0,380-X0,Y1-Y0,With(Pine,.90f),With(Pine,.71f));
            Bar(380,Y0,480,Y1-Y0,With(Pine,.71f),With(Pine,.0f));
            Bar(X0,645,X1-X0,Y1-645,With(Pine,0),With(C(0x091D1A),.48f),false);
        }
        void TopLeft()
        {
            Tower(111,90,1.,Gold);
            Rect(154,70,1.1,40,With(White,.39f));
            Text(178,79,TEXT("上海中侨职业技术大学"),19,White,Strong);
            Text(179,104,TEXT("S H A N G H A I     /     Z H O N G Q I A O"),10.8,With(White,.86f),Strong);
        }
        void Cover()
        {
            LeftFade();
            TopLeft();
            Text(82,278,TEXT("中侨漫游"),83,White,Serif,false,true);
            Rect(89,351,36,2,Gold);
            Text(144,350,TEXT("C A M P U S     W A L K"),15,Gold,Strong);
            Text(89,402,TEXT("baiyang0924    /    天气预览版 13"),20,White,Strong,false,true);
            Call(ZQ::Start,89,473,326,TEXT("开始漫游"),TEXT(""),true);
            Call(ZQ::Guide,89,552,326,TEXT("自动导览"),TEXT("G"));
            Call(ZQ::ShowAtlas,89,615,326,TEXT("校园地图"),TEXT("M"));
            Call(ZQ::ShowSettings,89,678,326,TEXT("漫游设置"),TEXT("F2"));
            const bool Off=Hit(ZQ::Exit,80,788,108,58);
            Locations(ZQ::Exit,101,817,.83,Off?Gold:White);
            Text(128,816,TEXT("退出"),18,Off?Gold:White);
            const bool Help=Hit(ZQ::ShowHelp,200,788,179,58);
            Locations(ZQ::ShowHelp,225,817,.83,Help?Gold:White);
            Text(249,816,TEXT("操作说明"),18,Help?Gold:White);
            const TCHAR* Captions[]={TEXT("大草坪与钟楼"),TEXT("校园全景"),TEXT("河畔垂柳")};
            Round(1226,786,303,58,29,C(0x0B2224,.69f));
            Text(1256,814,Captions[P.HeroIndex],17,White);
            for(int K=0;K<3;K++){
                const double X=1403+K*40;
                const bool On=Hit(ZQ::HeroChoice+K,X-19,789,39,51);
                const bool Selected=P.HeroIndex==K;
                Round(X-(Selected?15:6),813,Selected?30:12,4,2,Selected||On?Gold:With(White,.67f));
            }
        }
        void PauseMenu()
        {
            LeftFade();TopLeft();
            Text(88,207,TEXT("暂停漫游"),52,White,Serif);
            Text(91,267,P.LocationName()+TEXT("   /   ")+ZQ::LightName(P.Light),19,Gold);
            Call(ZQ::Start,90,358,333,TEXT("继续漫游"),TEXT(""),true);
            Call(ZQ::ShowAtlas,90,434,333,TEXT("校园地图"),TEXT("M"));
            Call(ZQ::Guide,90,493,333,TEXT("自动导览"),TEXT("G"));
            Call(ZQ::ShowSettings,90,552,333,TEXT("漫游设置"),TEXT("F2"));
            Call(ZQ::ShowHelp,90,611,333,TEXT("操作说明"),TEXT("F1"));
            Call(ZQ::Album,90,670,333,TEXT("打开相册"));
            Rect(91,715,331,1,With(White,.28f));
            Call(ZQ::Main,90,759,333,(P.EnteredResidence||P.EnteredCampus)?TEXT("回到游戏首页   F10"):TEXT("回到首页"));
            Call(ZQ::Exit,90,819,333,TEXT("退出漫游"));
        }


        void BackKey(double X,double Y)
        {
            const bool On=Hit(ZQ::Back,X,Y-23,129,46);
            Round(X,Y-21,129,42,4,On?Ocean:With(Ink,.081f));
            Arrow(X+25,Y,.88,On?White:Ink,-1);
            Text(X+47,Y,TEXT("返回"),17,On?White:Ink,Strong);
            Text(X+101,Y,TEXT("Esc"),14,On?White:With(Ink,.68f),Regular,true);
        }
        void Heading(double X,double Y,const FString& Main,const FString& Sub)
        {
            Text(X,Y,Main,33,Ink,Serif);
            Text(X+161,Y+4,Sub,13,Ocean,Strong);
        }
        void Segment(int Id,double X,double Y,double W,const FString& S,bool On)
        {
            const bool Over=Hit(Id,X,Y-22,W,44);
            Round(X,Y-20,W,40,4,On?Ocean:With(Ink,Over?.14f:.054f));
            Text(X+.5*W,Y-1,S,W<80?15.5:17.,On?White:Ink,On?Strong:Regular,true);
        }
        void PointArrow(Vec A,double Angle,double R,Tint T)
        {
            Vec F(FMath::Cos(Angle),FMath::Sin(Angle)),L(-F.Y,F.X);
            Tri(A+F*R,A-F*R*.75-L*R*.63,A-F*R*.45,T);
            Tri(A+F*R,A-F*R*.45,A-F*R*.75+L*R*.63,T);
        }
        void AtlasPage()
        {
            Rect(X0,Y0,X1-X0,Y1-Y0,With(Pine,.61f));
            Round(37,29,1526,842,11,Paper);
            Heading(78,81,TEXT("校园地图"),TEXT("C A M P U S     M A P"));
            Text(483,83,TEXT("点击编号直达景点，点击空白处从上空查看"),16,With(Ink,.74f));
            BackKey(1398,82);
            constexpr double PanelX=1113;
            Rect(37,131,1526,1,With(Pine,.12f));Rect(PanelX,132,1,738,With(Pine,.12f));
            Round(59,150,1031,696,7,C(0xE9E9DF));
            H.MapCenter=Vec(575,494);H.MapUnit=.953f;
            Hit(ZQ::MapFly,59,150,1031,696);
            const Tint Shade[]={
                C(0xBACAC0),C(0xD4E2C4),C(0xFFFEF6),C(0xE8E5D9),C(0xFFFEF6),C(0x91C9D1),
                C(0xD18C76),C(0xA2C492),C(0xA5B19E),C(0x8B7768),C(0xC9AA91),C(0x896B55)};
            struct Patch{ int16 A,B,C0,D,E,F;uint8 TintID; };
            static constexpr Patch Patches[]={
#include "CampusPlan.inl"
            };
            auto Site=[&](int16 A,int16 B){return H.MapToDesign(Vec(A*.25,B*.25));};
            V.Reserve(UE_ARRAY_COUNT(Patches)+400);
            for(const auto& S:Patches)
                Tri(Site(S.A,S.B),Site(S.C0,S.D),Site(S.E,S.F),Shade[S.TintID]);
            Text(105,182,TEXT("N"),16,Ink,Strong,true);
            PointArrow(Vec(105,216),-UE_DOUBLE_PI*.5,18,Ocean);
            Text(143,791,TEXT("100 m"),14,Ink,Strong,true);
            Rect(96,813,95.3,2,Ink);Rect(96,807,2,8,Ink);Rect(189,807,2,8,Ink);
            Rect(93,262,17,11,Shade[10]);Text(123,266,TEXT("建筑"),15,Ink);
            Rect(93,295,17,11,Shade[5]);Text(123,299,TEXT("河道"),15,Ink);
            Rect(93,328,17,11,Shade[7]);Text(123,332,TEXT("绿地"),15,Ink);
            if(P.OriginPage!=ZQ::Title){
                auto L=P.Local(P.GetActorLocation());
                const Vec Pin=H.MapToDesign(Vec(L.X,L.Y));
                const double Yaw=FMath::DegreesToRadians(P.Aim.Yaw);
                Disc(Pin,20,With(C(0xF27140),.35f));
                PointArrow(Pin,Yaw,17,White);PointArrow(Pin,Yaw,13,C(0xE65E29));
                PointArrow(Vec(101,365),-.84,10,C(0xE65E29));Text(123,365,TEXT("当前位置"),15,Ink);
            }
            Segment(ZQ::MapFirst,1137,173,128,TEXT("经典视角"),P.AtlasTab==0);
            Segment(ZQ::MapNext,1271,173,128,TEXT("更多地点"),P.AtlasTab==1);
            Segment(ZQ::MapScenic,1405,173,128,TEXT("取景点"),P.AtlasTab==2);
            Segment(ZQ::MapLife,1137,218,128,TEXT("校园生活"),P.AtlasTab==3);
            Segment(ZQ::MapFocus,1271,218,128,TEXT("校园特写"),P.AtlasTab==4);
            Segment(ZQ::MapAlbum,1405,218,128,TEXT("影集机位"),P.AtlasTab==5);
            Vec Marks[10];
            int Focus=-1;
            for(int K=0;K<10;K++){
                const int Id=P.AtlasTab*10+K;
                const auto& Place=ZQ::Place(Id);
                Vec Dot=Place.Focus;
                if(Id==0)Dot.Y=-13.;
                if(Id==1)Dot.Y=31.;
                if(Id==7)Dot=Vec(27.6,74);
                if(Id==10)Dot=Vec(6,164.);
                Marks[K]=H.MapToDesign(Dot);
                const double Row=270+K*54.;
                const int Code=ZQ::SelectPlace+Id;
                const bool Marker=Hit(Code,Marks[K].X-18,Marks[K].Y-18,36,36);
                const bool Label=Hit(Code,1134,Row-27,401,54);
                if(Marker||Label)Focus=K;
            }
            for(int K=0;K<10;K++){
                const int Id=P.AtlasTab*10+K;
                const auto& Place=ZQ::Place(Id);
                const Vec A=Marks[K];
                const bool Hovered=Focus==K;
                const double Row=270+K*54.;
                const Tint Fill=Hovered?C(0xA54D30):Ocean;
                if(Hovered)Round(1136,Row-27,394,54,4,C(0xEFE5D4));
                else Rect(1145,Row+28,380,.82,With(Pine,.106f));
                Disc(Vec(1162,Row),14,Fill);
                Text(1162,Row,FString::FromInt(K),16,White,Strong,true);
                Text(1192,Row-1,Place.Title,18,Ink,Strong);
                Chevron(1509,Row,.81,Hovered?Ocean:With(Ink,.55f));
                if(K==Focus){
                    Disc(A,28,With(C(0xC36128),.16f));
                    Ring(A,22,1.6,C(0xA54D30));
                }
                Disc(A+Vec(1.5,2.3),18,With(Ink,.19f));
                Disc(A,18,White);Disc(A,15.65,Fill);
                Text(A.X,A.Y-.7,FString::FromInt(K),16,White,Strong,true);
            }
            if(Focus>=0){
                const int Id=P.AtlasTab*10+Focus;
                const auto& Place=ZQ::Place(Id);
                Text(1149,829,FString(Place.bFlying?TEXT("空中   /   "):TEXT("步行   /   "))+Place.Subtitle,15,Ocean,Strong);
            }else Text(1149,829,P.KeepWeather?TEXT("已保留当前天气     F2 可切换"):P.AtlasTab>=2?TEXT("取景点带有推荐光影     T 可自由切换"):TEXT("Tab 切换分组     0 – 9 前往所选地点"),15,With(Ink,.68f));
            Text(885,817,TEXT("示意图   /   非测绘用途"),13,With(Ink,.72f));
        }
        void Toggle(int Id,double X,double Y,bool State)
        {
            const bool On=Hit(Id,X-50,Y-20,106,40);
            Text(X-43,Y-1,State?TEXT("开"):TEXT("关"),17,On?Ocean:Ink);
            Round(X,Y-14,52,28,14,State?Ocean:With(Ink,On?.49f:.30f));
            Disc(Vec(X+(State?38:14),Y),10,White);
        }
        void Stepper(int Lo,int Hi,double X,double Y,int Level,int N)
        {
            for(int K=0;K<=1;K++){
                const double Center=X+K*425;
                const bool Over=Hit(K?Hi:Lo,Center-29,Y-23,58,46);
                Round(Center-21,Y-20,42,40,4,With(Pine,Over?.18f:.067f));
                Line(Vec(Center-7,Y),Vec(Center+7,Y),1.8,Ink);
                if(K)Line(Vec(Center,Y-7),Vec(Center,Y+7),1.8,Ink);
            }
            for(int K=0;K<N;K++){
                const double Span=286./N;
                Round(X+46+K*Span,Y-4,Span-4,8,3,K<Level?Ocean:With(Pine,.14f));
            }
            Text(X+364,Y,FString::FromInt(Level),20,Ink,Strong,true);
        }
        void Card(const TCHAR* Title,const TCHAR* Subtitle)
        {
            Rect(X0,Y0,X1-X0,Y1-Y0,With(Pine,.58f));
            Round(355,78,890,744,12,Paper);
            Heading(408,138,Title,Subtitle);
            BackKey(1062,138);
            Rect(406,185,788,1,With(Ink,.15f));
        }
        void OptionsPage()
        {
            Card(TEXT("漫游设置"),TEXT("S E T T I N G S"));
            auto Row=[&](double Y,const FString& Label){Text(411,Y,Label,20,Ink,Strong);};
            Row(216,TEXT("天气与光影"));
            Segment(ZQ::FollowPlace,411,262,201,TEXT("跟随取景点光影"),!P.KeepWeather);
            for(int K=0;K<ZQ::WeatherCount;K++)
                Segment(ZQ::SkyChoice+K,669+(K%5)*105,216+(K/5)*46,98,ZQ::LightName(K),P.Light==K);
            Row(310,TEXT("渲染分辨率"));
            const TCHAR* Rates[]={TEXT("流畅   65%"),TEXT("均衡   82%"),TEXT("原生   100%")};
            for(int K=0;K<3;K++)Segment(ZQ::QualityChoice+K,669+K*175,310,168,Rates[K],P.Quality==K);
            Row(378,TEXT("全屏显示"));
            const auto* Settings=UGameUserSettings::GetGameUserSettings();
            Toggle(ZQ::Fullscreen,1134,378,Settings&&Settings->GetFullscreenMode()!=EWindowMode::Windowed);
            Rect(406,420,788,1,With(Ink,.15f));
            Row(468,TEXT("鼠标灵敏度"));Stepper(ZQ::PrevLook,ZQ::NextLook,741,468,P.LookSetting,9);
            Row(534,TEXT("反转纵向视角"));Toggle(ZQ::Invert,1134,534,P.InvertLook);
            Row(593,TEXT("步行时镜头起伏"));Toggle(ZQ::Sway,1134,593,P.AllowSway);
            const bool Reset=Hit(ZQ::LookReset,681,508,207,52);
            Text(728,534,TEXT("恢复视角默认值"),15,Reset?Ocean:With(Ink,.64f));
            Rect(406,635,788,1,With(Ink,.15f));
            Row(681,TEXT("环境声与脚步声"));Toggle(ZQ::Audio,1134,681,P.Ambience);
            Row(751,TEXT("音量"));Stepper(ZQ::VolumeDown,ZQ::VolumeUp,741,751,P.Volume,10);
        }
        void HelpPage()
        {
            Card(TEXT("操作说明"),TEXT("C O N T R O L S"));
            auto Entry=[&](double X,double Y,const FString& Key,const FString& What){
                Round(X,Y-20,142,40,5,With(Ocean,.084f));
                Text(X+71,Y-1,Key,16,Ocean,Strong,true);
                Text(X+164,Y-1,What,18,Ink);
            };
            Text(407,229,TEXT("自由探索"),19,Ocean,Strong);
            Text(819,229,TEXT("地点与光影"),19,Ocean,Strong);
            Entry(407,282,TEXT("W  A  S  D"),TEXT("移动"));
            Entry(407,340,TEXT("Shift / Alt"),TEXT("加速 / 慢行"));
            Entry(407,398,TEXT("鼠标 / 方向键"),TEXT("环顾四周"));
            Entry(407,456,TEXT("滚轮 / 右键"),TEXT("缩放 / 按住看细节"));
            Entry(407,514,TEXT("F"),TEXT("飞行与步行切换"));
            Entry(407,572,TEXT("E / Q"),TEXT("飞行升降　步行 E 开关门"));
            Entry(819,282,TEXT("M"),TEXT("打开校园地图"));
            Entry(819,340,TEXT("0 – 9"),TEXT("直达经典视角      V   切换取景点"));
            Entry(819,398,TEXT("Home"),TEXT("回到南门"));
            Entry(819,456,TEXT("T / Shift + T"),TEXT("切换天气"));
            Entry(819,514,TEXT("H"),TEXT("显示或隐藏界面"));
            Entry(819,572,TEXT("P"),TEXT("拍摄无界面照片"));
            Rect(406,617,788,1,With(Ink,.15f));
            if(P.Christmas){
                Text(407,660,TEXT("圣诞中侨     K  开始夜游      左右方向键  上一站 / 下一站"),19,Ocean,Strong);
                Text(407,708,TEXT("J  乘上雪橇      左右方向键  换机位      空格  暂停或继续      J / Esc  回到原处"),17,Ink);
                Text(407,763,TEXT("F5  点亮圣诞树     F6  宿舍     F9  雪景球     G  校园导览     F10  游戏首页"),17,Ink);
                return;
            }
            Text(407,660,TEXT("自动导览"),19,Ocean,Strong);
            Text(407,708,TEXT("G  开始或结束      空格  暂停      左右方向键  切换镜头      F  从当前位置自由飞行"),17,Ink);
            Text(407,763,TEXT("F6 前往智慧宿舍门口      E 开门或关门      Esc 暂停并查看相册与设置"),16,With(Ink,.72f));
        }
        void QuitPage()
        {
            Rect(X0,Y0,X1-X0,Y1-Y0,With(Pine,.61f));
            Round(514,309,572,282,10,Paper);
            Text(800,381,TEXT("结束这次漫游？"),34,Ink,Serif,true);
            Text(800,436,TEXT("已拍摄的照片会保留在本地相册。"),17,With(Ink,.73f),Regular,true);
            for(int K=0;K<=1;K++){
                const double X=568+K*241;
                bool On=Hit(K?ZQ::ExitNow:ZQ::Back,X,494,222,53);
                Round(X,494,222,53,4,K?(On?C(0x883A21):Ink):With(Ink,On?.16f:.07f));
                Text(X+111,519,K?TEXT("退出漫游"):TEXT("返回"),19,K?Paper:Ink,Strong,true);
            }
        }


        void GuideBar()
        {
            const auto& Scene=ZQ::Leg(P.GuideIndex);
            Bar(X0,644,X1-X0,Y1-644,With(Pine,0),C(0x061D1C,.74f),false);
            Text(71,761,Scene.Name,41,White,Serif,false,true);
            Text(73,817,Scene.Caption,19,White,Regular,false,true);
            Text(1424,813,FString::Printf(TEXT("%02d   /   %02d"),P.GuideIndex+1,ZQ::Legs()),21,White,Strong,false,true);
            if(P.GuidePaused||P.HintUntil>P.Age){
                Round(875,45,658,50,25,C(0x102826,.69f));
                Text(1204,69,P.GuidePaused?TEXT("空格  继续      左右方向键  换景      F  自由飞行      Esc  结束"):TEXT("空格  暂停      左右方向键  换景      F  自由飞行      Esc  结束"),17,White,Regular,true);
            }
            const double Gap=5.,Stride=1460./ZQ::Legs();
            for(int K=0;K<ZQ::Legs();K++){
                double X=70+K*Stride,W=Stride-Gap;
                Rect(X,856,W,3,With(White,.26f));
                if(K<=P.GuideIndex)Rect(X,856,W*(K==P.GuideIndex?FMath::Clamp(P.LegTime/Scene.Duration,0.f,1.f):1.f),3,Gold);
            }
        }
        void ExplorePage()
        {
            if(P.Noel&&P.Noel->Riding){
                const auto& R=*P.Noel;
                const TCHAR* View[]={TEXT("跟随"),TEXT("并肩"),TEXT("驾乘"),TEXT("迎面")};
                float Fade=R.RidePaused?1.f:FMath::Clamp(P.HintUntil-P.Age,0.f,1.f);
                if(Fade>.001f){
                    Round(327,786,946,62,31,C(0x0A192C,.79f*Fade));
                    Text(370,816,FString::Printf(TEXT("平安夜航班   /   %s"),View[R.RideView]),19,With(Gold,Fade),Strong);
                    Rect(568,805,1,22,With(White,.384f*Fade));
                    Text(598,816,R.RidePaused?TEXT("左右方向键  换机位      空格  继续      H  隐藏      P  拍照      J / Esc  返回"):TEXT("左右方向键  换机位      空格  暂停      H  隐藏      P  拍照      J / Esc  返回"),17,With(White,Fade));
                }
                return;
            }
            if(P.Guiding){GuideBar();return;}
            const auto Place=P.LocationName();
            const double KeyWidth=116+Place.Len()*19;
            Round(39,38,KeyWidth,57,28,C(0x0B2526,.73f));
            const Vec O(73,66.5);
            const double N=-UE_DOUBLE_PI-FMath::DegreesToRadians(P.Aim.Yaw);
            const Vec Dir(FMath::Cos(N),FMath::Sin(N));
            Ring(O,18.5,1.1,With(White,.68f));
            PointArrow(O,N,13,Gold);
            Text(O.X+22*Dir.X,O.Y+22*Dir.Y,TEXT("N"),10,White,Strong,true,true);
            Rect(108,55,1,23,With(White,.36f));
            Text(125,65,Place,18,White,Strong);
            const double Box=P.Aerial?244.:183.;
            const double X=1561.-Box;
            Round(X,38,Box,56,28,C(0x0B2526,.73f));
            Text(X+25,65,ZQ::LightName(P.Light),17,White);
            Rect(X+81,55,1,23,With(White,.36f));
            Text(X+103,65,P.Aerial?FString::Printf(TEXT("飞行   %.1f m"),P.GetActorLocation().Z*.01):FString(TEXT("步行")),17,White);
            if(P.Christmas){
                Round(39,108,316,41,20,C(0x101C29,.79f));
                Text(59,128,TEXT("圣诞夜游    K  下一站     ←  →  切换"),16,Gold,Strong);
            }
            const float K=FMath::Clamp((P.HintUntil-P.Age)*1.6f,0.f,1.f);
            if(K>0.f){
                const double W=P.Aerial?1054:949;
                Round(800-W*.5,797,W,56,28,C(0x0B2526,.76f*K));
                Text(800,824,P.Aerial?TEXT("WASD  移动       E / Q  升降       F  步行       F6  智慧宿舍       M  地图       G  导览       T  天气      P  拍照       Esc  菜单"):TEXT("WASD  移动       Shift  加速       F  飞行       F6  智慧宿舍       E  开关门       M  地图       G  导览       T  天气      P  拍照       Esc  菜单"),17.5,With(White,K),Regular,true);
            }
        }
        void Draw()
        {
            switch(P.Page){
                case ZQ::Title:Cover();break;
                case ZQ::Atlas:AtlasPage();break;
                case ZQ::Options:OptionsPage();break;
                case ZQ::Help:HelpPage();break;
                case ZQ::Quit:QuitPage();break;
                case ZQ::Pause:PauseMenu();break;
                default:ExplorePage();break;
            }
            if(!P.Page&&P.NoticeUntil>P.Age){
                const float A=FMath::Min(1.f,(P.NoticeUntil-P.Age)*3.f);
                const double W=FMath::Max(156.,P.Notice.Len()*18.5+56.);
                Round(800-W*.5,75,W,47,23,With(Pine,.81f*A));
                Text(800,97,P.Notice,18,With(White,A),Regular,true);
            }
            Flush();
        }
    };
}
void APromenadeHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* P=PlayerOwner?Cast<APromenadePawn>(PlayerOwner->GetPawn()):nullptr;
    if(!P||!Canvas||Canvas->SizeX<=0||Canvas->SizeY<=0)return;
    Unit=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    Origin=FVector2D(Canvas->SizeX-1600*Unit,Canvas->SizeY-900*Unit)*.5;
    DrawnPage=P->Page;
    Choices.Reset();
    if(!P->Tide)if((P->Hide&&!P->Page)||((!P->IsSurveying()||P->InputTest)&&(P->PhotoUntil>P->Age||(!P->HolidayTravel&&FScreenshotRequest::IsScreenshotRequested()))))return;
    if(!Faces[0]){
        // The small legacy walk fonts lack characters for the dorm and the
        // season controls. Retain the original serif for the walk headings.
        const TCHAR* Files[]={P->Tide?TEXT("Heading.ttf"):TEXT("Title.ttf"),TEXT("Interface.ttf"),TEXT("Heading.ttf")};
        for(int K=0;K<3;K++){
            const FString Path=FPaths::ProjectContentDir()/TEXT("Type")/Files[K];
            Faces[K]=NewObject<UFont>(this);
            Faces[K]->FontCacheType=EFontCacheType::Runtime;
            Faces[K]->GetMutableInternalCompositeFont()=FCompositeFont(FName(TEXT("Regular")),Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        }
    }
    if(P->Tide){
        P->Tide->Draw(*this,Canvas);
        Hover=ActionAt();
        if(P->Menu)PlayerOwner->CurrentMouseCursor=Hover?EMouseCursor::Hand:EMouseCursor::Default;
        return;
    }
    PromenadeArt::Form Form(*this,*P,Canvas);
    Form.Draw();
    Hover=P->IsSurveying()?0:ActionAt();
    if(P->Page)PlayerOwner->CurrentMouseCursor=Hover?EMouseCursor::Hand:EMouseCursor::Default;
}

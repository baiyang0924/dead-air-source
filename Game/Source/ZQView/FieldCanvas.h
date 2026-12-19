#pragma once
#include "FieldGame.h"
#include "FieldScene.h"
#include "Places.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Fonts/SlateFontInfo.h"
namespace tideui {
    using Vec=FVector2D;
    using Tint=FLinearColor;
    enum Face:int32 {Serif=0, Regular=1, Strong=2};
    static Tint C(uint32 RGB,float A=1.f)
    {
        auto T=Tint::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),255));
        T.A=A;return T;
    }
    static Tint With(Tint T,float A){T.A*=FMath::Clamp(A,0.f,1.f);return T;}

    inline const Tint Signal=C(0xFF6329),Ivory=C(0xF9F4E9),Night=C(0x0B121A);
    inline constexpr int TitleKeys[]={shore::Local,shore::Create,shore::Find,shore::Options,shore::Guide,shore::About,shore::Exit,shore::VisitSuite,shore::Theatre};
    inline const Tint Paper=C(0xEAF1F1),White=C(0xF7FCFC),Ink=C(0x081419),Sea=C(0x0D212D),Deep=C(0x061218),Panel=C(0x112733),
        Sky=C(0x63E4E2),Ice=C(0xB7F5F4),Ash=C(0xA4B9C1),Dusk=C(0x69808A),Rule=C(0xC7E7EF,.22f),
        Flame=C(0xFF8F57),Red=C(0xFF745C),Green=C(0xAFF28E),Blue=C(0x53DCFE);
    inline const FString Number(int N){return FString::FromInt(N);}
    inline FString Minutes(float Seconds){
        int N=FMath::Max(0,FMath::CeilToInt(Seconds));return FString::Printf(TEXT("%02d:%02d"),N/60,N%60);
    }
    inline constexpr const TCHAR* PaceName[]={TEXT("慢速"),TEXT("标准"),TEXT("快速")};
    inline const TCHAR* SkyLabel(int I){
        if(I==int(tf::Weather::Mixed))return TEXT("随机天气");
        if(I==int(tf::Weather::Showers))return TEXT("晴雨循环");
        return ZQ::LightName(I);
    }
    inline FString ForecastTitle(tf::Weather Choice,int Current){
        if(Choice>=tf::Weather::Mixed)return FString(SkyLabel(int(Choice)))+TEXT(" · ")+ZQ::LightName(Current);
        return ZQ::LightName(Current);
    }
    inline FString Letter(int I){return FString::Chr(TCHAR(65+I));}
    inline FString Points(int Score){return FString::Printf(TEXT("%03d"),Score);}
    inline FString AimName(const tf::Player& Q){
        if(Q.launcher())return TEXT("肩扛火箭筒");
        if(Q.satchel())return TEXT("遥控炸药");
        if(Q.detonator())return TEXT("遥控起爆器");
        if(Q.finale())return TEXT("白昼   /   终幕装置");
        if(Q.designating())return TEXT("空中支援标记器");
        if(Q.carrying())return TEXT("破片手雷");
        return Q.spec().name;
    }
    struct View {
        APromenadeHUD& H;
        FFieldGame& G;
        APromenadePawn& P;
        tf::Sim& S;
        tf::Player& Me;
        UCanvas* Target;
        TArray<FCanvasUVTri> V;
        Vec Cursor;
        double X0=0,X1=1600,Y0=0,Y1=900;
        View(APromenadeHUD& HUD,FFieldGame& Game,UCanvas* Canvas):
            H(HUD),G(Game),P(Game.P),S(*Game.S),Me(Game.Me()),Target(Canvas){
            V.Reserve(700);
            X0=-H.Origin.X/H.Unit;Y0=-H.Origin.Y/H.Unit;X1=1600-X0;Y1=900-Y0;
            Cursor=!G.QA&&P.Menu?H.Pointer():Vec(-1000,-1000);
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
                double Span=(Corner+2)*.5*UE_DOUBLE_PI;
                Vec L=O+Vec(FMath::Cos(Span),FMath::Sin(Span))*R;
                for(int I=1;I<=6;I++){
                    double A=Span+I*UE_DOUBLE_PI/12.;
                    Vec B=O+Vec(FMath::Cos(A),FMath::Sin(A))*R;
                    Tri(O,L,B,T);L=B;
                }
            }
        }
        void Text(double X,double Y,const FString& Span,double Pixels,Tint T,int32 Typeface=Regular,bool Center=false,bool Shadow=false)
        {
            if(T.A<=.001f||Span.IsEmpty())return;
            Flush();
            const Vec Pxl=Vec(X,Y)*H.Unit+H.Origin;
            FSlateFontInfo Font(H.Faces[Typeface].Get(),float(FMath::Max(7.,Pixels*H.Unit*.75)),FName(TEXT("Regular")));
            FCanvasTextItem Item(Vec(FMath::RoundToDouble(Pxl.X),FMath::RoundToDouble(Pxl.Y)),FText::FromString(Span),Font,T);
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
        void Chevron(double X,double Y,double Span,Tint T,int Sign=1)
        {
            Line(Vec(X-3*Span*Sign,Y-6*Span),Vec(X+3*Span*Sign,Y),2*Span,T);
            Line(Vec(X+3*Span*Sign,Y),Vec(X-3*Span*Sign,Y+6*Span),2*Span,T);
        }
        void Arrow(double X,double Y,double Span,Tint T,int Sign=1)
        {
            Chevron(X+7*Span*Sign,Y,Span,T,Sign);
            Line(Vec(X-11*Span*Sign,Y),Vec(X+9*Span*Sign,Y),1.6*Span,T);
        }

        void Image(UTexture2D* T,double X,double Y,double W,double D,Tint Col=White,Vec Start=Vec(0,0),Vec End=Vec(1,1)){
            if(!T||!T->GetResource()||W<=0||D<=0)return;
            Flush();
            FCanvasTileItem Part(H.Origin+Vec(X,Y)*H.Unit,T->GetResource(),Vec(W,D)*H.Unit,Start,End,Col);
            Part.BlendMode=SE_BLEND_Translucent;Target->DrawItem(Part);
        }
        void Fill(Tint Col){Rect(X0,Y0,X1-X0,Y1-Y0,Col);}
        void Box(double X,double Y,double W,double D,Tint T,double N=1){
            Rect(X,Y,W,N,T);Rect(X,Y+D-N,W,N,T);Rect(X,Y,N,D,T);Rect(X+W-N,Y,N,D,T);
        }
        void Cross(double X,double Y,double Span,Tint T,double K=1.5){
            Line(Vec(X-Span,Y),Vec(X+Span,Y),K,T);Line(Vec(X,Y-Span),Vec(X,Y+Span),K,T);
        }
        void Diamond(double X,double Y,double Span,Tint T){
            Tri({X,Y-Span},{X+Span,Y},{X,Y+Span},T);Tri({X,Y-Span},{X-Span,Y},{X,Y+Span},T);
        }
        void Keycap(double X,double Y,double W,const FString& Label,Tint T=Paper,double Ht=24){
            Rect(X,Y-Ht*.5,W,Ht,With(Deep,.65f));
            Box(X,Y-Ht*.5,W,Ht,With(T,.65f));
            Text(X+W*.5,Y,Label,14,T,Strong,true);
        }
        void Icon(int K,double X,double Y,double Scale,Tint Colour);
        void Brand(double X,double Y,double Scale,Tint Colour);
        void Top(const FString& Head,const FString& Sub,bool Full=true);
        void Btn(int Id,double X,double Y,double W,double D,const FString& Caption,bool Selected=false,bool Primary=false,double Pixels=20,bool Active=true);
        void Bottom(const FString& Message=TEXT(""));
        void Home();
        void Setup();
        void Preview();
        void Rooms();
        void Menu();
        void Settings();
        void Help();
        void Tools();
        void About();
        void Prompt();
        void Exhibit();
        void Outfit();
        void Battle();
        void Score(bool Result);
        void Chart(double X,double Y,double W,double D,int Mode,int Zoom);
        void Reticle();
        void Support();
        void Instruments(const tf::Vehicle& Ride);
        void Radar();
        void Marks();
        void Kit();
        void Header();
        void Draw();
        Tint Team(int Id){return Id<0?Paper:Id==Me.team?Blue:Red;}
        bool Project(tf::V Point,Vec& At);
    };
}

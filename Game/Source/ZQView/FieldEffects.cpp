#include "FieldScene.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Components/PointLightComponent.h"
#include "Math/RotationMatrix.h"
#include "Components/DecalComponent.h"

float FFieldScene::Exposure()const{
    const float Light[]={1.f,.39f,.64f,.186f,.104f,.375f,.016f,.30f,.146f,.36f};
    return Light[FMath::Clamp(P.Light,0,9)];
}
void FFieldScene::Glow(FVector At,float Distance,float Peak,float Life){
    // Reserve four lights for explosions even during sustained automatic fire.
    auto& Record=Life>=.23f?Sparks[6+FlashCursor++%4]:Sparks[FlashCursor++%6];
    if(!Record.Light){
        auto* L=Record.Light=Make<UPointLightComponent>();
        L->SetCastShadows(false);L->SetLightColor(FLinearColor(1,.49f,.19f));
        L->SetSourceRadius(12);L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetIndirectLightingIntensity(0.f);
    }
    Record.Light->SetSourceRadius(Life>.23f?Distance*8.2f:12.f);
    Record.Light->SetLightColor(Life>.23f?FLinearColor(1,.35f,.073f):FLinearColor(1,.53f,.21f));
    Record.Light->SetVisibility(true);Record.Light->SetWorldLocation(At);
    Record.Light->SetAttenuationRadius(Distance*100.f);
    Record.Light->SetIntensity(Peak);
    Record.Life=Record.Length=Life;Record.Peak=Peak;
}
namespace {
enum Plume { General, Ignition, Jet, DustFront, Soot, Column, Vapour };
}
void FFieldScene::Sprite(tf::V At,tf::V Velocity,int Type,float Radius,float Life,float Power,float Density,int Style,float Delay){
    using namespace shore;
    if(!Quad||Type<0||Type>2)return;
    // Each flipbook has a separate quota. Busy dust from a collapse must
    // never prevent an incoming shell from creating an ignition flash.
    int Slot=INDEX_NONE,Count=0,Weak=-1;
    float Lowest=1.e6f;
    static constexpr int Limit[]={56,144,38};
    for(int I=0;I<FX.Num();++I){
        const auto& Old=FX[I];
        if(Old.Kind!=Type)continue;
        if(Old.Life<=0){Slot=I;break;}
        ++Count;
        float Importance=(Old.Style==General?.36f:1.f)*(1.-tf::sat((Time-Old.Start)/Old.Life));
        if(Old.Style==Ignition)Importance*=2.6f;
        if(Importance<Lowest){Lowest=Importance;Weak=I;}
    }
    if(Slot==INDEX_NONE){
        if(Count>=Limit[Type]){
            if(Weak<0||(Style==General&&Lowest>.18f))return;
            Slot=Weak;
        }else{
            Slot=FX.AddDefaulted();
            auto& Entry=FX[Slot];Entry.Kind=Type;
            Entry.Plane=NewMesh(false,false);Entry.Plane->SetStaticMesh(Quad);
            Entry.Mat=Keep(UMaterialInstanceDynamic::Create(Type==1?Dust:Additive,&P));
            Entry.Mat->SetTextureParameterValue(TEXT("Sprite"),Sprites[Type]);
            const int X[]={5,8,16},Y[]={5,8,4};
            Entry.Mat->SetVectorParameterValue(TEXT("Tile"),FLinearColor(1.f/X[Type],1.f/Y[Type],0,0));
            Entry.Plane->SetMaterial(0,Entry.Mat);
        }
    }
    auto& B=FX[Slot];
    B.Loc=At;B.Vel=Velocity;B.Width=Radius;B.Life=Life;B.Start=Time+Delay;
    B.Gain=Power;B.Opacity=Density;B.Style=Style;
    B.Mat->SetScalarParameterValue(TEXT("Softness"),FMath::Clamp(
        Radius*(Style==DustFront?17.f:Type==1?14.f:7.7f),3.5f,145.f));
    float Roll=tf::noise(uint32(Frame+Slot*557));
    B.Angle=Style==DustFront?(Roll-.5f)*.29f:Type==1?Roll*6.28f:Style==Jet?(Roll-.5f)*1.8f:0;
    B.Spin=(Roll-.5f)*(Style==Soot?.71f:Style==Column?.43f:Style==DustFront?.16f:0.f);
    B.Stretch=Style==DustFront?.41f:Style==Jet?1.21f:Type==2?1.26f:1.f;
    float Light=Exposure();
    B.Mat->SetScalarParameterValue(TEXT("Intensity"),(Type==0?97000.f:Type==1?7310.f:53000.f)*Light*Power);
    FLinearColor Hue=Type==1?FLinearColor(.84f,.80f,.73f):FLinearColor(1,.74f,.42f);
    if(Style==Ignition)Hue=FLinearColor(1,.68f,.26f);
    if(Style==Jet)Hue=FLinearColor(1,.46f,.13f);
    if(Style==DustFront)Hue=FLinearColor(.86f,.735f,.597f);
    if(Style==Soot)Hue=FLinearColor(.355f,.325f,.30f);
    if(Style==Column)Hue=FLinearColor(.45f,.43f,.4f);
    if(Style==Vapour)Hue=FLinearColor(.8f,.86f,.94f);
    B.Mat->SetVectorParameterValue(TEXT("Tint"),Hue);
    B.Plane->SetVisibility(Delay<=0);
}
// A shallow, pooled projection only on the ground at real hit positions.
// Keep it off roofs, suspended impacts, characters and moving vehicles.
void FFieldScene::MarkGround(tf::V At,float Size,uint32 Seed){
    if(!Scorch)return;
    auto& B=Marks[NextMark++%UE_ARRAY_COUNT(Marks)];
    if(!B.Shape){
        B.Mat=Keep(UMaterialInstanceDynamic::Create(Scorch,&P));
        B.Shape=Make<UDecalComponent>();
        B.Shape->SetVisibility(false);
        B.Shape->DecalSize=FVector::OneVector;
        B.Shape->SetFadeScreenSize(.0015f);
        B.Shape->SetDecalMaterial(B.Mat);
    }
    tf::Rng R(Seed|1);B.Age=0;B.Life=R.range(37.f,58.f);
    float Span=Size*R.range(.68f,.94f);
    B.Mat->SetScalarParameterValue(TEXT("ScorchAmount"),.93f);
    B.Mat->SetScalarParameterValue(TEXT("Variation"),R.range(-29.f,32.f));
    FRotator Rot(-90.,R.range(0,360),0.);
    B.Shape->SetWorldTransform(FTransform(Rot,shore::Pos(At),FVector(34.,Span*100.,Span*R.range(81.f,117.f))));
    B.Shape->SetVisibility(true);
}
void FFieldScene::ClearScorch(){
    NextMark=0;
    for(auto& B:Marks){B.Life=0;if(B.Shape)B.Shape->SetVisibility(false);}
}
void FFieldScene::UpdateScorch(float DT){
    float Weather=1.f+RainWeight*.83f+SnowWeight*1.5f;
    for(auto& B:Marks)if(B.Life>0){
        B.Age+=DT*Weather;
        if(B.Age>=B.Life){B.Shape->SetVisibility(false);B.Life=0;}
        else if(B.Age>B.Life*.69f)
            B.Mat->SetScalarParameterValue(TEXT("ScorchAmount"),.93f*(1.f-tf::smooth(.69f,1.f,B.Age/B.Life)));
    }
}
void FFieldScene::Explosion(const tf::Effect& E,float Dist){
    using namespace tf;
    Rng R(E.seed|1);
    const bool Structural=E.b==SUPPORT_WEAPON&&E.p.y>S.world.ground(E.p)+2.8f;
    const float Size=clamp(E.strength*(Structural?R.range(1.27f,1.69f):1.f),1.5f,Structural?14.6f:10.f);
    const bool Near=Dist<95.f,Large=Size>3.7f,Close=Near&&Large;
    float Ground=S.world.ground(E.p);
    bool Low=E.p.y-Ground<Size*.63f;
    bool Wet=RainWeight>.36f||SnowWeight>.46f;
    tf::V Back=E.v.len2()>.01f?-E.v.unit():V{};
    tf::V C=E.p+tf::UP*(Size*.087f)+Back*(Size*.063f);
    if(E.type==tf::Destroyed){
        // The vehicle also generates a physical Blast. Its secondary ignition
        // follows it, instead of stacking two identical white flashes.
        Sprite(C+tf::UP*.64f,tf::UP*1.91f,2,Size*1.25f,1.54f,1.34f,1,Jet,.13f);
        Sprite(C,tf::UP*2.86f,1,Size*1.97f,4.9f,.7f,1.25f,Soot,.24f);
        return;
    }
    if(Large&&FMath::Abs(E.p.y-Ground)<.72f)
        MarkGround(E.p.xz()+tf::UP*Ground,Size,E.seed);
    if(Dist<146)Glow(shore::Pos(C+tf::UP*.74f+Back*.63f),Size*2.65f,
        (165000+Size*110000)*Exposure(),Large?.53f:.27f);
    // Stagger the shock flash and off-centre fuel pockets. Each has independent
    // parallax, drag and lift, with secondary sparks following curved paths.
    Sprite(C+tf::UP*.22f,tf::UP*(Size*.38f)+Back*.55f,0,Size*1.62f,Large?.93f:.51f,1.09f,1,Ignition);
    const bool Pass=E.b==SUPPORT_WEAPON;
    // A rolling wall of separate columns retains silhouettes down the pass.
    // Avoid exhausting all smoke slots on the first few closely spaced hits.
    if(Pass){
        V Drift=R.dir()*R.range(1.3f,2.7f);
        if(Structural){
            // Blow concrete dust out to the sides first. Let several slower
            // pockets linger over the broken edge after the fireball lifts.
            const V Side=R.dir();
            Sprite(C+Side*1.44f,Side*R.range(15,23)-tf::UP*R.range(.6f,6.3f),1,
                Size*R.range(1.86f,2.91f),R.range(2.2f,3.9f),1.25f,.79f,DustFront,.063f);
            if(E.seed%3!=0){
                Sprite(C+Side*1.8f,Side*R.range(4.5f,10.7f)+tf::UP*R.range(.1f,3.2f),1,
                    Size*R.range(2.56f,3.95f),R.range(8.7f,11.5f),.98f,1.02f,Soot,.43f);
                Sprite(C-Side*1.8f,tf::UP*2.29f-Side*2.f,2,Size*.91f,2.62f,.93f,.91f,Jet,.47f);
            }
        }
        for(int I=0;I<3;I++){
            float H=float(I)+R.range(0.f,.37f);
            V Lift=Drift+tf::UP*(5.8f+4.2f*H);
            if(Structural)Lift+=Drift*(1.71f+.84f*H);
            Sprite(C+Drift*.3f+tf::UP*H*1.78f,Lift,1,Size*(1.25f+.22f*H),
                (Structural?7.75f:5.4f)+H*.58f,.75f+.1f*H,.83f,Column,.26f+.137f*H);
            Sprite(C+Drift*.44f+tf::UP*.79f*H,Lift*.96f,0,Size*(1.21f+.28f*H),
                1.44f+.16f*H,Structural?.66f:1.19f,Structural?.73f:1.03f,Jet,.21f*H);
        }
    }
    int Lobes=Pass?2:Close?6:Large?3:2;
    for(int I=0;I<Lobes;I++){
        V Out=forward((I+R.range(-.19f,.19f))*TAU/Lobes);
        V Velocity=(Out*R.range(.21f,.70f)+Back*.31f+tf::UP*R.range(.23f,.87f))*Size;
        V Loc=C+Velocity*.103f;
        float Delay=R.range(.021f,.165f);
        Sprite(Loc,Velocity,0,Size*R.range(.63f,1.12f),R.range(.54f,1.06f),R.range(.57f,1.15f),.93f,Jet,Delay);
        if(I<3&&Large)Sprite(Loc,Velocity*.64f+tf::UP*.55f,2,Size*R.range(.54f,.82f),
            R.range(.71f,1.27f),R.range(.63f,1.08f),.94f,Jet,Delay+.12f);
    }
    int Clouds=Pass?1:Close?12:Large?7:4;
    for(int I=0;I<Clouds;I++){
        V Out=R.dir();
        V Velocity=(Out*R.range(.17f,.78f)+tf::UP*R.range(.39f,1.46f)+Back*.16f)*Size;
        float Span=Size*R.range(1.12f,2.f);
        float Delay=R.range(.028f,.32f);
        int Layer=I%3==0?Column:Soot;
        Sprite(C+Out*R.range(.12f,.37f)*Size,Velocity,1,Span,
            R.range(2.92f,5.62f)*(Large?1.f:.58f),R.range(.48f,.97f),Pass?.81f:R.range(1.1f,1.65f),Layer,Delay+(Pass?.16f:0.f));
    }
    if(Low){
        int N=Pass?4:Close?15:7;
        for(int I=0;I<N;I++){
            V Dir=forward(TAU*(I+R.range(-.15f,.15f))/N);
            V Foot=E.p+Dir*(Size*.24f);
            Foot.y=S.world.ground(Foot)+R.range(.18f,.53f);
            V Wave=Dir*Size*R.range(1.67f,3.38f)+tf::UP*R.range(.35f,1.36f);
            Sprite(Foot,Wave,1,Size*R.range(.95f,1.65f),R.range(.84f,1.83f),
                Wet?1.48f:1.25f,Wet?.67f:.89f,DustFront,R.range(0,.08f));
        }
    }
    if(Near&&Wet){
        for(int I=0;I<4;I++)Sprite(C,R.dir()*2.8f+tf::UP*5.f,1,Size*1.47f,1.96f,1.5f,.69f,Vapour,.08f*I);
    }
    if(Dist>158)return;
    const int SparksCount=Pass?17:Close?72:Near?29:14;
    for(int I=0;I<SparksCount;I++){
        V Fan=R.dir()*R.range(.79f,1.57f)+Back*R.range(.22f,1.17f)+tf::UP*R.range(.18f,1.84f);
        V Launch=Fan.unit()*(R.range(9.f,26.f)+Size*1.28f);
        float Delay=R.range(.015f,.082f);
        Burst(C+Launch*Delay,Launch,R.range(.22f,1.46f),R.range(.023f,.071f),I%3==0);
        if(Structural&&I<5)Eject(C+Launch*.058f,Launch*.78f,10+I%3,R.range(.20f,.59f),R.range(1.44f,3.15f));
        if(I<14&&Near)Eject(C+Launch*.042f,Launch*.58f,10+I%3,R.range(.056f,.19f),R.range(1.04f,2.54f));
    }
}
void FFieldScene::Eject(tf::V At,tf::V Velocity,int Type,float Size,float Duration){
    using namespace shore;
    if(Fragments.Num()<168&&FragmentCursor==Fragments.Num())Fragments.AddDefaulted();
    const int Index=FragmentCursor++;
    if(FragmentCursor>=168)FragmentCursor=0;
    auto& B=Fragments[Index];
    if(!B.Shape)B.Shape=NewMesh(false,false);
    auto* C=B.Shape;
    C->SetVisibility(true);
    B.Loc=At;B.Vel=Velocity;B.Age=0;B.Life=Duration;
    B.Spin=FMath::Lerp(125.f,650.f,tf::noise(Frame+Index*5567));
    B.Rot=FRotator(B.Spin,B.Spin*.63f,0);
    if(Type==8){
        C->SetStaticMesh(Model(TEXT("A_Case")));B.Scale=FVector(Size);
    }else if(Type==9){
        C->SetStaticMesh(Model(TEXT("W_Grenade")));B.Scale=FVector(Size);
    }else{
        C->SetStaticMesh(Model(Type>=10?FString::Printf(TEXT("Chip_%d"),(Type-10)%3):FString::Printf(TEXT("R_%d"),Type%5)));
        B.Scale=FVector(Size,Size*.67,Size*.8);
    }
    C->SetWorldTransform(FTransform(B.Rot,Pos(B.Loc),B.Scale));
}
void FFieldScene::Event(const tf::Effect& E){
    using namespace shore;
    bool Own=E.a==S.localId;
    auto Eye=From(G.Camera);
    float Dist=(Eye-E.p).len();
    if(Dist>275.f&&E.type!=tf::Shot&&!(E.type==tf::Blast&&E.b==tf::SUPPORT_WEAPON))return;
    tf::Rng R(E.seed|1);
    if(E.type==tf::FixtureFX){
        if(!S.world.fixture(E.a)||Dist>108.f)return;
        auto& F=Fixtures[E.a-S.world.cellCount];
        F.At=Time;F.Impulse=E.v*E.strength;
        bool Green=E.b<=1;
        int Pieces=Dist<37?(Green?8:5):3;
        for(int K=0;K<Pieces;++K){
            tf::V Speed=R.dir()*R.range(1.1f,4.1f)+tf::UP*R.range(1.5f,5.6f)+F.Impulse*3.2f;
            Eject(E.p+tf::UP*R.range(.22f,.91f),Speed,Green?12:11,R.range(.045f,.135f),R.range(.4f,1.04f));
        }
        Sprite(E.p+tf::UP*.27f,F.Impulse*1.2f+tf::UP*.56f,1,Green?1.41f:1.9f,.83f,.86f,.54f);
        return;
    }
    if(E.type==tf::Shot&&E.a>=0&&E.a<tf::PLAYERS){
        auto& F=Soldiers[E.a];
        F.Volley=Time+.125f;
        if(Dist>162.f)return;
        bool VehicleGun=E.b==21||E.b==tf::VEHICLE_MG;
        bool Heavy=E.b==20||E.b==21;
        bool Suppressed=E.strength<.8f;
        auto Muzzle=E.p;
        if(!VehicleGun){
            if(Own){
                KickAt=Time;
                Muzzle=Nozzle.IsNearlyZero()?Eye+E.v*.79f:From(Nozzle);
                if(!Heavy){
                    const auto Axis=G.Facing.Quaternion();
                    auto Right=Axis.GetRightVector(),Up=Axis.GetUpVector();
                    Eject(From(G.Camera+Axis.GetForwardVector()*42+Right*15-Up*14),
                        {float(Right.X*2.05f),R.range(.56f,1.52f),-float(Right.Y*2.05f)},8,1.09f,1.32f);
                }
            }else Muzzle=F.Muzzle.IsNearlyZero()?E.p+E.v*.67f:From(F.Muzzle);
        }
        if(!Suppressed){
            if(Dist<30.f)Glow(Pos(Muzzle),Heavy?5.4f:2.4f,(Heavy?185000.f:16500.f)*Exposure(),Heavy?.177f:.083f);
            Sprite(Muzzle+E.v*.085f,E.v*.6f,0,Heavy?(Own&&!VehicleGun?.56f:1.52f):Own?.21f:.48f,Heavy?.132f:.082f,Heavy?1.28f:.88f);
        }
        if((Heavy||R.f()<.37f)&&Dist<80.f)Sprite(Muzzle+tf::UP*.085f,tf::UP*(Heavy?1.37f:.56f)+E.v*.45f,
            1,Heavy?(Own&&!VehicleGun?.79f:1.96f):.48f,Heavy?.94f:.56f,1.09f,Heavy?.67f:1.f);
        return;
    }
    if(E.type==tf::Tracer){
        if(E.b==19){if(Dist<86.f)Thrown(E);return;}
        if(E.b==18){
            if(Dist<50.f&&(E.seed+S.tick)%2==0)Eject(E.v,(E.v-E.p)*13.f,9,1.f,.049f);
            return;
        }
        Trace(E,Dist);
        return;
    }
    if(E.type==tf::Blast||E.type==tf::Destroyed){
        if(E.type==tf::Blast&&(E.b==20||E.b==21)){
            for(auto& T:Tracks)if(T.Gun==E.b&&!T.Nodes.IsEmpty()&&(T.Nodes.Last().P-E.p).len2()<tf::sq(1.7f))
                T.Stopped=true;
        }
        Explosion(E,Dist);
        return;
    }
    if(E.type==tf::Fall){
        if(E.seed%7==0&&Dist<85.f)Sprite(E.p,{.21f,.15f,.27f},1,2.1f,2.25f,1.17f);
        if(Dist<38.f&&E.seed%3==1){
            const bool Brick=E.b==int(tf::Mat::Brick);
            for(int I=0;I<2;++I)Eject(E.p,R.dir()*R.range(.9f,4.6f)+tf::UP*R.range(.28f,2.38f),
                Brick?10:11+(I%2),R.range(.061f,.19f),R.range(1.15f,2.28f));
        }
        return;
    }
    if(E.type==tf::Impact||E.type==tf::Shatter){
        if(Dist>58)return;
        bool Metal=E.b==int(tf::Mat::Steel);
        if(Dist<23||R.f()<.32f){
            Sprite(E.p-E.v*.04f,tf::UP*.35f-E.v*.22f,1,Metal?.39f:.71f,.48f,1.f);
            for(int I=0;I<3;++I){
                auto V=R.dir()*R.range(.37f,2.91f)+tf::UP*R.range(.54f,2.4f);
                if(Metal)Burst(E.p,V*2.51f,.24f,.018f,1);
                else Eject(E.p,V,E.b==int(tf::Mat::Brick)?10:11,R.range(.008f,.038f),.54f);
            }
        }
    }
}
void FFieldScene::Effects(float DT){
    UpdateScorch(DT);
    using namespace shore;
    for(auto& F:Sparks)if(F.Life>0){
        F.Life-=DT;
        if(F.Life<=0)F.Light->SetVisibility(false);
        else F.Light->SetIntensity(F.Peak*tf::sq(F.Life/F.Length));
    }
    auto X=G.Facing.Quaternion().GetRightVector();
    auto Z=-G.Facing.Vector();
    const FQuat Face=FRotationMatrix::MakeFromXZ(X,Z).ToQuat();
    for(auto& B:FX)if(B.Life>0){
        float T=(Time-B.Start)/B.Life;
        if(T>=1.f){B.Life=0;B.Plane->SetVisibility(false);continue;}
        if(T<0.f)continue;
        if(!B.Plane->IsVisible())B.Plane->SetVisibility(true);
        B.Loc+=B.Vel*DT;
        if(B.Style!=General){
            float Drag=B.Style==DustFront?4.3f:B.Kind==1?2.43f:3.9f;
            B.Vel*=FMath::Exp(-Drag*DT);
            if(B.Style==Column||B.Style==Soot||B.Style==Vapour){
                B.Vel.y+=DT*(B.Style==Column?3.4f:2.35f);
                B.Vel.x+=DT*(RainWeight*2.f+1.6f);
            }
            B.Angle+=B.Spin*DT;
        }
        int N=B.Kind==0?5:B.Kind==1?8:16,M=B.Kind==0?5:B.Kind==1?8:4;
        // Only the first hot frames belong at a barrel. The cool, opaque
        // debris in later cells is reserved for the actual impact.
        float Phase=(B.Style==General&&B.Kind==0)?.098f*T:T;
        if(B.Style==Soot||B.Style==Column)Phase=.08f+.87f*T;
        if(B.Style==DustFront)Phase=.13f+.81f*T;
        float Index=Phase*(N*M-1);
        int Tile=FMath::Clamp(int(Index),0,N*M-1);
        B.Mat->SetVectorParameterValue(TEXT("Frame"),FLinearColor(float(Tile%N)/N,float(Tile/N)/M,Index-Tile,0.f));
        float Opacity=B.Opacity*(B.Kind==1?(B.Style==General?.57f:.93f):1.f)*(1-tf::smooth(.49f,1,T));
        if(B.Style==Soot||B.Style==Column)Opacity*=tf::smooth(0,.099f,T);
        if(B.Style==DustFront)Opacity*=tf::smooth(0,.065f,T);
        if(B.Style!=General){
            float Near=(shore::From(G.Camera)-B.Loc).len();
            Opacity*=tf::smooth(.1f,FMath::Min(1.85f,B.Width*.185f),Near);
            if(B.Kind!=1)B.Mat->SetScalarParameterValue(TEXT("Intensity"),B.Gain*Exposure()*
                (B.Kind==2?43700.f:68900.f)*(1.f-.71f*tf::smooth(.09f,.76f,T)));
        }
        B.Mat->SetScalarParameterValue(TEXT("Opacity"),Opacity);
        float Span=B.Width*(B.Kind==1?.47f+T:1.f+T*.27f);
        if(B.Style==Soot||B.Style==Column)Span=B.Width*(.26f+.78f*FMath::Sqrt(T)+.32f*T);
        if(B.Style==DustFront)Span=B.Width*(.39f+1.33f*FMath::Sqrt(T));
        const auto Rot=Face*FQuat(FVector::UpVector,B.Angle);
        B.Plane->SetWorldTransform(FTransform(Rot,Pos(B.Loc),FVector(Span,Span*B.Stretch,Span)));
    }
    for(auto& F:Fragments)if(F.Life>0){
        F.Age+=DT;
        if(F.Age>F.Life&&F.Age>DT){F.Life=0;F.Shape->SetVisibility(false);continue;}
        F.Loc+=F.Vel*DT;F.Vel.y-=DT*12.5f;
        float Floor=S.world.ground(F.Loc)+.014f;
        if(F.Loc.y<Floor){
            F.Loc.y=Floor;F.Vel.y*=-.36f;F.Vel*=.76f;F.Spin*=.46f;
        }
        F.Rot.Yaw+=DT*F.Spin;F.Rot.Pitch+=DT*F.Spin*1.21f;
        F.Shape->SetWorldTransform(FTransform(F.Rot,Pos(F.Loc),F.Scale));
    }
    int Count=0;
    for(auto& Item:S.devices){
        if(Count==64)break;
        if((From(G.Camera)-Item.p).len2()>10000)continue;
        if(Items.Num()==Count)Items.Add(NewMesh());
        auto*& ModelItem=Items[Count++];
        static constexpr const TCHAR* GearMeshes[]={TEXT("D_Ammo"),TEXT("D_Aid"),TEXT("D_Scanner"),TEXT("W_Satchel")};
        SetMesh(ModelItem,GearMeshes[FMath::Clamp(int(Item.kind),0,3)]);
        ModelItem->SetWorldTransform(FTransform(FRotator(0,Item.kind==tf::Device::Charge?0:23*Item.owner+28,0),Pos(Item.p)));
    }
    for(int K=Count;K<Items.Num();++K)Items[K]->SetVisibility(false);
}

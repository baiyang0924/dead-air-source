#include "FieldScene.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Components/PointLightComponent.h"
#include "Math/RotationMatrix.h"

float FFieldScene::Exposure()const{
    const float Light[]={1.f,.39f,.64f,.186f,.104f,.375f,.016f,.30f,.146f,.36f};
    return Light[FMath::Clamp(P.Light,0,9)];
}
void FFieldScene::Glow(FVector At,float Distance,float Peak,float Life){
    auto& Record=Sparks[FlashCursor++%6];
    if(!Record.Light){
        auto* L=Record.Light=Make<UPointLightComponent>();
        L->SetCastShadows(false);L->SetLightColor(FLinearColor(1,.49f,.19f));
        L->SetSourceRadius(12);L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetIndirectLightingIntensity(0.f);
    }
    Record.Light->SetVisibility(true);Record.Light->SetWorldLocation(At);
    Record.Light->SetAttenuationRadius(Distance*100.f);
    Record.Light->SetIntensity(Peak);
    Record.Life=Record.Length=Life;Record.Peak=Peak;
}
void FFieldScene::Sprite(tf::V At,tf::V Velocity,int Type,float Radius,float Life,float Power,float Density){
    using namespace shore;
    if(!Quad||Type<0||Type>2)return;
    int Slot=INDEX_NONE;
    for(int K=0;K<FX.Num();++K)if(FX[K].Kind==Type&&FX[K].Life<=0){Slot=K;break;}
    if(Slot==INDEX_NONE){
        if(FX.Num()>=104){
            if(Type==1)return;
            Slot=FX.IndexOfByPredicate([&](const Billboard& B){return Type==B.Kind&&B.Start<Time-.33f;});
            if(Slot==INDEX_NONE)return;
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
    B.Loc=At;B.Vel=Velocity;B.Width=Radius;B.Life=Life;B.Start=Time;B.Gain=Power;B.Opacity=Density;
    B.Angle=Type==1?tf::noise(uint32(Frame+Slot*37))*6.28f:0;
    float Light=Exposure();
    B.Mat->SetScalarParameterValue(TEXT("Intensity"),(Type==0?120000.f:Type==1?5360.f:63000.f)*Light*Power);
    B.Mat->SetVectorParameterValue(TEXT("Tint"),Type==1?FLinearColor(.84f,.80f,.73f):FLinearColor(1,.84f,.61f));
    B.Plane->SetVisibility(true);
}
void FFieldScene::Eject(tf::V At,tf::V Velocity,int Type,float Size,float Duration){
    using namespace shore;
    if(Fragments.Num()<168&&FragmentCursor==Fragments.Num())Fragments.AddDefaulted();
    const int Index=FragmentCursor++;
    if(FragmentCursor>=168)FragmentCursor=0;
    auto& B=Fragments[Index];
    if(!B.Shape)B.Shape=NewMesh(false,false);
    auto* C=B.Shape;
    const bool Light=Type<0;
    C->SetVisibility(true);
    if(Light!=B.Tracer)C->EmptyOverrideMaterials();
    B.Tracer=Light;
    B.Loc=At;B.Vel=Velocity;B.Age=0;B.Life=Duration;
    B.Spin=FMath::Lerp(125.f,650.f,tf::noise(Frame+Index*5567));
    B.Rot=FRotator(B.Spin,B.Spin*.63f,0);
    if(Light){
        C->SetStaticMesh(Cube);C->SetMaterial(0,Hot);
        float Length=Velocity.len();
        B.Rot=Dir(Velocity).Rotation();B.Scale=FVector(Length,Size,Size);
        B.Loc+=Velocity*.5f;B.Vel={};
    }else if(Type==8){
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
    if(Dist>275.f&&E.type!=tf::Shot)return;
    tf::Rng R(E.seed|1);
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
            Sprite(Muzzle+E.v*.085f,E.v*.6f,0,Heavy?1.6f:Own?.21f:.48f,Heavy?.315f:.083f,Heavy?1.28f:.88f);
        }
        if((Heavy||R.f()<.37f)&&Dist<80.f)Sprite(Muzzle,tf::UP*.47f+E.v*.35f,1,Heavy?2.1f:.48f,Heavy?1.37f:.56f,.83f);
        return;
    }
    if(E.type==tf::Tracer){
        bool Shell=E.b==20||E.b==21;
        tf::V D=E.v-E.p;
        if(E.b==18||E.b==19){
            if(Dist<50.f&&(E.seed+S.tick)%2==0)Eject(E.v,D*13.f,9,1.f,.049f);
            return;
        }
        if(!Shell&&!Own&&(E.seed%5!=0||Dist>95.f))return;
        if(!Shell&&Own&&E.seed%3!=0)return;
        if((Own&&!Shell&&Dist<2.1f)||D.len2()<.005f)return;
        float Length=FMath::Min(D.len(),Shell?.73f:1.78f);
        Eject(E.v-D.unit()*Length,D.unit()*Length,-1,Shell?.056f:.011f,Shell?.046f:.034f);
        if(Shell&&Dist<120.f&&((S.tick+E.seed)%3==0))Sprite(E.p,{.02f,.23f,0},1,.96f,.85f,.58f);
        return;
    }
    if(E.type==tf::Blast||E.type==tf::Destroyed){
        float Size=FMath::Clamp(E.strength*.96f,1.6f,9.f);
        auto Center=E.p+tf::UP*Size*.16f;
        Sprite(Center,{0,1.43f,0},0,Size*1.3f,.93f,1.73f);
        if(Dist<84)Glow(Pos(Center),Size*1.55f,280000*Exposure(),.38f);
        for(int I=0;I<5;++I){
            tf::V V=R.dir()*R.range(.44f,1.62f)+tf::UP*R.range(.36f,1.55f);
            Sprite(Center+V*.34f,V,1,Size*R.range(.9f,1.7f),R.range(2.65f,5.3f),R.range(.36f,1.2f));
        }
        if(Dist<84.f)for(int I=0;I<14;++I)
            Eject(Center,R.dir()*R.range(1.7f,9.2f)+tf::UP*R.range(1.3f,9.8f),10+(I%3),R.range(.028f,.155f),R.range(.74f,2.1f));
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
                Eject(E.p,Metal?V*.06f:V,Metal?-1:E.b==int(tf::Mat::Brick)?10:11,R.range(.008f,Metal?.011f:.038f),Metal?.073f:.54f);
            }
        }
    }
}
void FFieldScene::Effects(float DT){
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
        B.Loc+=B.Vel*DT;
        int N=B.Kind==0?5:B.Kind==1?8:16,M=B.Kind==0?5:B.Kind==1?8:4;
        int Tile=FMath::Clamp(int(T*N*M),0,N*M-1);
        B.Mat->SetVectorParameterValue(TEXT("Frame"),FLinearColor(float(Tile%N)/N,float(Tile/N)/M,0.f,0.f));
        B.Mat->SetScalarParameterValue(TEXT("Opacity"),B.Opacity*(B.Kind==1?.57f:1.f)*(1-tf::smooth(.5f,1,T)));
        float Span=B.Width*(B.Kind==1?.47f+T:1.f+T*.27f);
        const auto Rot=Face*FQuat(FVector::UpVector,B.Angle);
        B.Plane->SetWorldTransform(FTransform(Rot,Pos(B.Loc),FVector(Span,B.Kind==2?Span*1.23f:Span,Span)));
    }
    for(auto& F:Fragments)if(F.Life>0){
        F.Age+=DT;
        if(F.Age>F.Life&&F.Age>DT){F.Life=0;F.Shape->SetVisibility(false);continue;}
        if(F.Tracer)continue;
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
        static constexpr const TCHAR* GearMeshes[]={TEXT("D_Ammo"),TEXT("D_Aid"),TEXT("D_Scanner"),TEXT("D_Pack")};
        SetMesh(ModelItem,GearMeshes[FMath::Clamp(int(Item.kind),0,3)]);
        ModelItem->SetWorldTransform(FTransform(FRotator(0,Item.kind==tf::Device::Charge?0:23*Item.owner+28,0),Pos(Item.p)));
    }
    for(int K=Count;K<Items.Num();++K)Items[K]->SetVisibility(false);
}


#include "FieldScene.h"
#include "Components/InstancedStaticMeshComponent.h"

// Surface-only detail follows the same texture as the actual fracture. All
// noise uses the cell address or the replicated rubble source, never FPS.
void FFieldScene::FractureEdges(){
    using namespace atlas;
    auto& World=S.world;
    if(Gaps.IsEmpty()&&SmallFragments==0)return;
    if(World.white.used()&&World.swept>12000){
        // There are no intact hole borders on a fully cleared facade.
        if(SmallFragments){for(auto* C:Chunks)if(C)C->ClearInstances();SmallFragments=0;}
        return;
    }
    const tf::V Eye=shore::From(G.Camera);
    if(Time<NextChips||(GapCount==Gaps.Num()&&RestCount==World.nResting&&(Eye-GapCenter).len2()<36))return;
    NextChips=Time+.145f;
    GapCount=Gaps.Num();GapCenter=Eye;RestCount=World.nResting;
    struct Site {int Id;float Range;};
    TArray<Site> Sites;
    for(int Id:Gaps){
        const auto& P0=World.parts[Id];
        float D2=(Eye-P0.c).len2();
        if(D2<54*54)Sites.Add({Id,D2});
    }
    Sites.Sort([](const Site& A,const Site& B){return A.Range<B.Range;});
    TArray<FTransform> Batch[4];
    auto Read=[&](int I,int J,int K){
        if(I<0||I>=W||J<0||J>=H||K<0||K>=D)return .0f;
        return float(Texels[pixel(I+J*W+K*W*H)])/255.f;
    };
    // Atlas axes are east, north, up. Interpolate the same neighbouring
    // texels as the GPU, then find the exposed contour in each surface plane.
    auto Density=[&](FVector3f A){
        const int I=FMath::FloorToInt(A.X),J=FMath::FloorToInt(A.Y),K=FMath::FloorToInt(A.Z);
        const float X=A.X-I,Y=A.Y-J,Z=A.Z-K;
        auto Plane=[&](int L){
            return FMath::Lerp(FMath::Lerp(Read(I,J,L),Read(I+1,J,L),X),
                               FMath::Lerp(Read(I,J+1,L),Read(I+1,J+1,L),X),Y);
        };
        return FMath::Lerp(Plane(K),Plane(K+1),Z);
    };
    auto Vector=[](int I){return I==0?FVector::ForwardVector:I==1?-FVector::RightVector:FVector::UpVector;};
    int Count=0;
    for(const Site& It:Sites){
        if(Count>2750)break;
        const auto& Part=World.parts[It.Id];
        if(Part.mat==tf::Mat::Glass||Part.mat==tf::Mat::Fabric||Part.mat==tf::Mat::Steel||Part.kind==tf::Kind::Pane)continue;
        const bool Brick=Part.mat==tf::Mat::Brick;
        const int Key=Part.stampKey;
        const FVector3f Half(Part.h.x,Part.h.z,Part.h.y);
        int Flat=Half.X<Half.Y?0:1;
        if(Half.Z<Half[Flat])Flat=2;
        if(Half[Flat]>.48f||Half[(Flat+1)%3]<.21f||Half[(Flat+2)%3]<.21f)continue;
        const FVector3f Center(float(Key%W),float((Key/W)%H),float(Key/(W*H)));
        FVector3f Local=Center;
        Local[Flat]=((Flat==0?Part.c.x+32-OFFX:Flat==1?Part.c.z+256-OFFN:Part.c.y-OFFH)/SIDE)-.5f;
        for(int Axis=0;Axis<3;++Axis){
            if(Axis==Flat)continue;
            const int Across=3-Flat-Axis;
            for(int Sign:{1,-1}){
                auto Test=Center;Test[Axis]+=Sign;
                if(Read(int(Test.X),int(Test.Y),int(Test.Z))<.57f)continue;
                const FQuat Orient=FRotationMatrix::MakeFromXY(Vector(Across),Vector(Flat)).ToQuat();
                tf::Rng Rand(tf::scramble(Key*29u+Axis*2+(Sign<0?1:0)));
                const int Samples=Brick&&Across==2?15:9+int(Rand.next()%3);
                for(int J=0;J<Samples;++J){
                    auto A=Local;
                    A[Across]+=(float(J)+Rand.range(.15f,.85f))/Samples-.5f;
                    auto B=A;B[Axis]+=float(Sign)*1.01f;
                    if(Density(B)<.45f||Density(A)>.55f)continue;
                    for(int Iter=0;Iter<5;++Iter){
                        FVector3f C=.5f*(A+B);
                        if(Density(C)<.54f)A=C;else B=C;
                    }
                    auto T=.5f*(A+B);
                    T[Axis]+=Sign*Rand.range(-.074f,.036f);
                    T[Flat]+=Rand.range(-.024f,.024f);
                    auto X=FVector((T.X+.5)*SIDE+OFFX,-(T.Y+.5)*SIDE-OFFN,(T.Z+.5)*SIDE+OFFH)*100;
                    const double SizeX=Rand.range(.79f,1.67f)*SIDE/Samples;
                    const double SizeY=Rand.range(.066f,.137f)+FMath::Min(.229f,Half[Flat]*1.05f);
                    const double SizeZ=Rand.range(.072f,.189f);
                    auto Q=Orient*FRotator(Rand.range(-24.f,24.f),Rand.range(-17.f,17.f),Rand.range(-25.f,25.f)).Quaternion();
                    int Material=Brick&&Rand.f()<.74f?0:Rand.f()>.73f?2:1;
                    Batch[Material].Emplace(Q,X,FVector(SizeX,SizeY,SizeZ));
                    ++Count;
                    if(Rand.f()<.029f&&Half[Flat]>.034f){
                        auto Rod=FRotationMatrix::MakeFromX(-double(Sign)*Vector(Axis)).ToQuat()*
                            FRotator(Rand.range(-15.f,15.f),Rand.range(-21.f,21.f),0).Quaternion();
                        Batch[3].Emplace(Rod,X,FVector(.56,.33,.36));
                    }
                }
            }
        }
    }
    // Small loose pieces are decorative. All large pieces use the simulation's
    // actual networked resting locations, with their own movement collision.
    for(int K=0;K<tf::World::MAX_RUBBLE;++K){
        if(!World.resting[K])continue;
        auto& Block=World.parts[World.fixedCount+K];
        if(!Block.live()||(Eye-Block.c).len2()>56*56)continue;
        tf::Rng Rand(tf::scramble(uint32(World.resting[K]>>43)+121831u));
        const bool Brick=Block.mat==tf::Mat::Brick;
        for(int J=0;J<12;++J){
            tf::V Pos=Block.c+tf::forward(Rand.range(0,6.283f))*Rand.range(.21f,1.58f);
            float Ht=World.ground(Pos);
            float Width=Rand.range(.042f,.225f);
            auto Q=FRotator(Rand.range(-18.f,18.f),Rand.range(-180.f,180.f),Rand.range(-11.f,11.f));
            int Mat=Brick&&Rand.f()<.77f?0:Rand.f()<.32f?2:1;
            if(FMath::Abs(Ht-Block.c.y)>.61f)continue;
            Pos.y=Ht+Width*.191f;
            Batch[Mat].Emplace(Q,shore::Pos(Pos),FVector(Width*1.4,Width*.77,Width*.56));
        }
    }
    SmallFragments=0;
    for(int I=0;I<4;++I){
        auto* C=Chunks[I];
        SmallFragments+=Batch[I].Num();
        if(C->GetInstanceCount()==Batch[I].Num()){
            if(Batch[I].Num())C->BatchUpdateInstancesTransforms(0,Batch[I],true,true,true);
        }else{
            C->ClearInstances();
            if(Batch[I].Num())C->AddInstances(Batch[I],false,true,false);
        }
    }
}

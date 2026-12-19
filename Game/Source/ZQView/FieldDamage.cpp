#include "FieldScene.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"

void FFieldScene::InitMask(){
    using namespace atlas;
    Texels.Init(255,TW*TH);
    Surfaces.Init(false,TW*TH);
    for(int N=0;N<S.world.masonry;++N)Surfaces[S.world.parts[N].stampKey]=true;
    Damage=Keep(UTexture2D::CreateTransient(TW,TH,PF_G8,NAME_None,Texels));
    Damage->SRGB=false;Damage->NeverStream=true;Damage->Filter=TF_Bilinear;
    Damage->AddressX=TA_Clamp;Damage->AddressY=TA_Clamp;
    Damage->UpdateResource();
    TArray<FString> Lines;
    FFileHelper::LoadFileToStringArray(Lines,*shore::Data(TEXT("mask.list")));
    TSet<FString> Lookup;
    for(FString& N:Lines)Lookup.Add(N.TrimStartAndEnd());
    TSet<FString> Found;
    for(TActorIterator<AActor> It(P.GetWorld());It;++It){
        auto* C=Cast<UStaticMeshComponent>(It->GetRootComponent());
        if(!C||!C->GetStaticMesh()||It->ActorHasTag(TEXT("ZQWelcome")))continue;
        const FString Name=C->GetStaticMesh()->GetName().RightChop(3);
        if(!Lookup.Contains(Name))continue;
        Found.Add(Name);
        auto& Row=Campus.AddDefaulted_GetRef();
        Row.Component=C;Row.Bounds=C->Bounds.GetBox().ExpandBy(130.);
        Row.DistanceField=C->bAffectDistanceFieldLighting;
    }
    Covered=Found.Num();
    for(const auto& Key:Lookup)if(!Found.Contains(Key))UE_LOG(LogTemp,Display,TEXT("Campus damage set has no active mesh for %s"),*Key);
    UE_LOG(LogTemp,Display,TEXT("Tidefront damage surfaces %d, unique assets %d / %d"),Campus.Num(),Found.Num(),Lookup.Num());
    for(int I=0;I<9;++I){
        auto* C=Make<UInstancedStaticMeshComponent>();
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetAffectDistanceFieldLighting(false);
        if(I<5){
            C->SetStaticMesh(Model(FString::Printf(TEXT("R_%d"),I)));
            Concrete[I]=C;
        }else{
            C->SetStaticMesh(Model(FString::Printf(TEXT("Chip_%d"),I-5)));
            Chunks[I-5]=C;C->SetCullDistances(4800,7000);
        }
    }
}
void FFieldScene::InteriorFaces(){
    // The source campus includes one-sided outer shells. Use the same mesh
    // with a two-sided material when a player looks up from under a roof.
    // A pristine roof still keeps its original distance field for lighting.
    if(!G.MatchAlive||FVector::DistSquared(G.Camera,LastUnderRoof)<FMath::Square(112.))return;
    const auto M=APromenadePawn::Local(G.Camera);
    if(ShelterAt(M)<.24f)return;
    LastUnderRoof=G.Camera;
    FBox Range(G.Camera-FVector(490,490,365),G.Camera+FVector(490,490,8100));
    for(auto& Row:Campus)if(!Row.Applied&&Row.Bounds.Intersect(Range))ApplyMask(Row,false);
}
void FFieldScene::ApplyMask(shore::Facade& Surface,bool Opened){
    auto* C=Surface.Component;
    if(!C)return;
    if(Opened&&!Surface.Opened){
        Surface.Opened=true;C->SetAffectDistanceFieldLighting(false);
    }
    if(Surface.Applied)return;
    Surface.Applied=true;
    ++ActiveFacades;
    const int N=C->GetNumMaterials();
    Surface.Saved.Reserve(N);
    for(int I=0;I<N;++I){
        auto* Original=C->GetMaterial(I);
        Surface.Saved.Add(Original==C->GetStaticMesh()->GetMaterial(I)?nullptr:Original);
        if(Original)C->SetMaterial(I,Cutout(Original));
    }
}
UMaterialInterface* FFieldScene::Cutout(UMaterialInterface* Original){
        if(!Original||!Original->GetMaterial())return Original;
        auto* Instance=Masked.FindRef(Original);
        if(!Instance){
            const FString Base=Original->GetMaterial()->GetName();
            UMaterial* Material=Master.FindRef(Base);
            if(!Material){
                if(Master.Contains(Base))return Original;
                Material=Asset<UMaterial>(TEXT("Damage/"),Base);
                Master.Add(Base,Material);
                if(!Material)return Original;
            }
            Instance=Keep(UMaterialInstanceDynamic::Create(Material,&P));
            Instance->CopyMaterialUniformParameters(Original);
            Instance->SetTextureParameterValue(TEXT("FieldAtlas"),Damage);
            Masked.Add(Original,Instance);
        }
        return Instance;
}
void FFieldScene::Unmask(shore::Facade& Row){
    for(int I=0;I<Row.Saved.Num();++I)Row.Component->SetMaterial(I,Row.Saved[I]);
    Row.Component->SetAffectDistanceFieldLighting(Row.DistanceField);
    Row.Saved.Reset();Row.Applied=Row.Opened=false;
    --ActiveFacades;
}
void FFieldScene::Forecast(){
    tf::SkyState State=S.rules.weatherAt(S.tick);
    Weather(int(State.current),int(State.previous),S.tick-State.begin,State.blendTicks());
}
void FFieldScene::ResetMask(){
    for(auto& Row:Campus)if(Row.Applied)Unmask(Row);
    if(ChangedCells>0){
        FMemory::Memset(Texels.GetData(),255,Texels.Num());
        Upload(0,0,atlas::TW,atlas::TH);
    }
    LastUnderRoof=FVector(0,0,-1.e7);
    ResetShelter();
    ChangedCells=Holes=ActiveFacades=0;
    for(auto* C:Concrete)if(C)C->ClearInstances();
    LastRest=-1;Gaps.Reset();GapCount=RestCount=-1;SmallFragments=0;NextChips=0;
    for(auto* C:Chunks)if(C)C->ClearInstances();
}
void FFieldScene::Upload(int32 X,int32 Y,int32 W,int32 H){
    auto* Copy=static_cast<uint8*>(FMemory::Malloc(W*H));
    for(int I=0;I<H;++I)FMemory::Memcpy(Copy+I*W,Texels.GetData()+X+(I+Y)*atlas::TW,W);
    auto* Region=new FUpdateTextureRegion2D(X,Y,0,0,W,H);
    Damage->UpdateTextureRegions(0,1,Region,W,1,Copy,[](uint8* Buf,const FUpdateTextureRegion2D* R){FMemory::Free(Buf);delete R;});
}
void FFieldScene::UpdateMask(){
    using namespace atlas;
    InteriorFaces();
    auto& World=S.world;
    bool Rubble=LastRest!=World.nResting||!World.detached.empty();
    if(!World.partDirty.empty()){
        const int Unprocessed=Gaps.Num();
        FIntRect Dirty[D];
        FBox Extent(ForceInit);
        for(int K=0;K<D;++K)Dirty[K]=FIntRect(W,H,0,0);
        auto Set=[&](int I,int J,int K,uint8 Value){
            if(I<0||I>=W||J<0||J>=H||K<0||K>=D)return;
            auto& Dest=Texels[pixel(I+J*W+K*W*H)];
            if(Value>=Dest)return;
            if(!Value&&Surfaces[I+J*W+K*W*H])++Holes;
            Dest=Value;++ChangedCells;
            auto& R=Dirty[K];
            R.Min.X=FMath::Min(R.Min.X,I);R.Min.Y=FMath::Min(R.Min.Y,J);
            R.Max.X=FMath::Max(R.Max.X,I+1);R.Max.Y=FMath::Max(R.Max.Y,J+1);
        };
        for(int Id:World.partDirty){
            if(World.fixture(Id)){
                SetFixture(Id-World.cellCount,!World.parts[Id].live());
                continue;
            }
            if(Id>=World.masonry&&Id<World.cellCount)continue;
            if(Id<0||Id>=World.cellCount){Rubble=true;RestCount=-1;continue;}
            const auto& Q=World.parts[Id];const int Key=Q.stampKey;
            if(Key<0||Key>=W*H*D)continue;
            const int I=Key%W,J=(Key/W)%H,K=Key/(W*H);
            Extent+=shore::Pos(Q.c);
            if(!Q.solid()&&Texels[pixel(Key)]>0)Gaps.Add(Id);
            Set(I,J,K,Q.solid()?uint8(186+int(Q.state.hp)*65/255):0);
            if(!Q.solid()){
                for(int A=-1;A<=1;++A)for(int B=-1;B<=1;++B)for(int C=-1;C<=1;++C){
                    int X=I+A,Y=J+B,Z=K+C;
                    if(X<0||X>=W||Y<0||Y>=H||Z<0||Z>=D)continue;
                    if(!Surfaces[X+Y*W+Z*W*H])Set(X,Y,Z,0);
                    else if(A*A+B*B+C*C==1)Set(X,Y,Z,uint8(212+tf::scramble(Key)%20));
                }
            }
        }
        UpdateShelter(Unprocessed);
        if(Extent.IsValid){
            for(auto& Item:Campus)if(!Item.Opened&&Item.Bounds.Intersect(Extent))ApplyMask(Item);
            for(int K=0;K<D;++K){
                auto& R=Dirty[K];if(R.Width()<=0||R.Height()<=0)continue;
                Upload(R.Min.X+(K%8)*W,R.Min.Y+(K/8)*H,R.Width(),R.Height());
            }
        }
    }
    Debris(Rubble);
    FractureEdges();
}
void FFieldScene::Debris(bool Refresh){
    auto& W=S.world;
    if(!Refresh&&LastRest==W.nResting)return;
    LastRest=W.detached.empty()?W.nResting:-1;
    TArray<FTransform> Xforms[5];
    for(const auto& Q:W.detached)if(Q.life>0){
        const float A=Q.life*Q.spin*57.29578f;
        Xforms[Q.seed%5].Emplace(FRotator(A*.32f,A,A*.69f),shore::Pos(Q.p),shore::Dir(Q.half).GetAbs()*2.13);
    }
    for(int K=0;K<tf::World::MAX_RUBBLE;++K){
        if(!W.resting[K])continue;
        auto& Q=W.parts[W.fixedCount+K];
        if(!Q.live())continue;
        int Seed=int(W.resting[K]>>43);
        Xforms[Seed%5].Emplace(FRotator(0,tf::noise(Seed)*40.f-20.f,0),shore::Pos(Q.c),shore::Dir(Q.h).GetAbs()*2.22);
    }
    for(int K=0;K<5;++K){
        auto* C=Concrete[K];
        if(Xforms[K].Num()==C->GetInstanceCount()){
            if(!Xforms[K].IsEmpty())C->BatchUpdateInstancesTransforms(0,Xforms[K],true,true,true);
        }else{
            C->ClearInstances();
            if(!Xforms[K].IsEmpty())C->AddInstances(Xforms[K],false,true,false);
        }
    }
}

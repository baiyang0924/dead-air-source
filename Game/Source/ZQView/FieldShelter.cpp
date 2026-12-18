#include "FieldScene.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"

namespace {
    constexpr int RoofWidth=4096,Block=128,Pitch=RoofWidth/Block;
    constexpr int Across=5;
    static_assert(atlas::SIDE*4==Across);
    constexpr int Columns=atlas::W*atlas::H;
    constexpr float VerticalUnit=.3f;

    // The campus weather material uses a 1024 m square chart at 25 cm per texel.
    int ChartX(double E){return FMath::FloorToInt((512.+E)*4.);}
    int ChartY(double N){return FMath::FloorToInt((768.-N)*4.);}
    void UploadHeights(UTexture2D* Target,const TArray<uint8>& Heights,int X,int Y,int W){
        auto* Copy=static_cast<uint8*>(FMemory::Malloc(W*W));
        for(int I=0;I<W;++I)FMemory::Memcpy(Copy+I*W,Heights.GetData()+X+(I+Y)*RoofWidth,W);
        auto* Region=new FUpdateTextureRegion2D(X,Y,0,0,W,W);
        Target->UpdateTextureRegions(0,1,Region,W,1,Copy,[](uint8* Buf,const FUpdateTextureRegion2D* R){FMemory::Free(Buf);delete R;});
    }
}
void FFieldScene::InitShelter(){
    if(!FFileHelper::LoadFileToArray(BaselineRoof,*shore::Data(TEXT("shelter.tfq")))||BaselineRoof.Num()!=RoofWidth*RoofWidth){
        Missing.Add(TEXT("shelter.tfq"));
        UE_LOG(LogTemp,Error,TEXT("Could not initialize weather shelter, keeping original weather map"));
        return;
    }
    Roof=BaselineRoof;
    Shelter=Keep(UTexture2D::CreateTransient(RoofWidth,RoofWidth,PF_G8,NAME_None,Roof));
    Shelter->SRGB=false;Shelter->NeverStream=true;Shelter->Filter=TF_Bilinear;
    Shelter->AddressX=TA_Clamp;Shelter->AddressY=TA_Clamp;
    Shelter->UpdateResource();
    for(auto* Shower:Showers)if(Shower)Shower->SetTextureParameterValue(TEXT("Weather roof"),Shelter);
    for(int I=1;I<3;++I)for(const auto& Mat:Films[I])Mat.Finish->SetTextureParameterValue(TEXT("Weather roof"),Shelter);
    // Stamps are sorted by height, north, then east. Keep an immutable
    // linked list per column, shared by all subsequent rounds.
    ColumnTop.Init(-1,Columns);ColumnNext.SetNumUninitialized(S.world.cellCount);
    for(int I=0;I<S.world.cellCount;++I){
        const int Column=S.world.parts[I].stampKey%Columns;
        ColumnNext[I]=ColumnTop[Column];ColumnTop[Column]=I;
    }
}
float FFieldScene::ShelterAt(FVector Site)const{
    if(!Shelter)return -1;
    const int X=ChartX(Site.X),Y=ChartY(Site.Y);
    if(X<4||Y<4||X>=RoofWidth-4||Y>=RoofWidth-4)return 0;
    float Coverage=0;
    for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J){
        const uint8 Sample=Roof[(Y+I*3)*RoofWidth+X+J*3];
        if(Sample&&Sample*VerticalUnit>Site.Z+.125f)Coverage+=(!I?2.f:1.f)*(!J?2.f:1.f);
    }
    return Coverage/16.f;
}
void FFieldScene::ResetShelter(){
    if(!Shelter||!RoofEdits)return;
    Roof=BaselineRoof;RoofEdits=0;
    UploadHeights(Shelter,Roof,0,0,RoofWidth);
}
void FFieldScene::UpdateShelter(int Begin){
    if(!Shelter||Begin==Gaps.Num())return;
    // Rain, particles, snow load and reflected water all query the same
    // texture. Change only pixels which lost their actual overhead surface.
    auto& W=S.world;
    TBitArray<> Dirty(false,Pitch*Pitch);
    TSet<int> ColumnsToVisit;
    for(int I=Begin;I<Gaps.Num();++I){
        const auto& Q=W.parts[Gaps[I]];
        ColumnsToVisit.Add(Q.stampKey%Columns);
    }
    for(int Column:ColumnsToVisit){
        int X=ChartX(atlas::OFFX)+(Column%atlas::W)*Across;
        int Y=ChartY(atlas::OFFN)-(Column/atlas::W+1)*Across;
        if(X<0||Y<0||X+Across>RoofWidth||Y+Across>RoofWidth)continue;
        for(int I=Y;I<Y+Across;++I)for(int J=X;J<X+Across;++J){
            const int Index=I*RoofWidth+J;
            const float Old=BaselineRoof[Index]*VerticalUnit;
            if(Old<.16f)continue;
            const float E=(J+.5f)*.25f-512.f-32.f,N=768.f-(I+.5f)*.25f-256.f;
            bool Lost=false;
            float Support=0;
            for(int Id=ColumnTop[Column];Id>=0;Id=ColumnNext[Id]){
                const auto& Part=W.parts[Id];
                // Never touch a covered pixel just because a wall beneath
                // the roof was damaged. Check the original surface first.
                if(!Lost&&Part.hi().y<Old-.64f)break;
                if(Part.solid()&&Part.hi().y<Support)break;
                auto Hit=[&](const tf::Box& B){
                    if(FMath::Abs(B.c.x-E)>B.h.x+.04f||FMath::Abs(B.c.z-N)>B.h.z+.04f)return;
                    if(!Part.solid()){
                        if(B.hi().y>=Old-.64f&&B.lo().y<=Old+.42f)Lost=true;
                    }else if(B.lo().y<=Old+.48f)Support=FMath::Max(Support,B.hi().y);
                };
                if(Part.frag<0)Hit(Part);
                else for(const auto& B:W.pieces[Part.frag])Hit(B);
                if(Support>=Old-.18f)break;
            }
            if(!Lost||Support>=Old-.18f)continue;
            uint8 Height=uint8(FMath::Clamp(FMath::RoundToInt(Support/VerticalUnit),0,255));
            if(Roof[Index]<=Height)continue;
            Roof[Index]=Height;++RoofEdits;
            Dirty[(I/Block)*Pitch+J/Block]=true;
        }
    }
    for(TConstSetBitIterator<> It(Dirty);It;++It){
        int T=It.GetIndex();
        UploadHeights(Shelter,Roof,T%Pitch*Block,T/Pitch*Block,Block);
    }
}


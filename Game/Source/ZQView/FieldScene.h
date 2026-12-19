#pragma once
#include "FieldGame.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

class UPoseableMeshComponent;
class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UDecalComponent;
class UStaticMesh;
class USkeletalMesh;
class UTexture2D;
class UMaterial;
class ACampusNightRig;
namespace shore {
    struct FixtureMember {
        UStaticMeshComponent* Mesh=nullptr;
        int32 Index=-1;
        FTransform Source;
    };
    struct Fixture {
        TArray<FixtureMember,TInlineAllocator<2>> Members;
        tf::V Impulse{};
        tf::Box Crown{};
        float At=-10;
        bool Gone=false;
    };
    struct Topple {
        UStaticMeshComponent* Piece=nullptr;
        FTransform Original;
        FVector Pivot,Axis,Motion;
        float Age=0,Duration=0,Reach=0;
        bool Canopy=false;
        int Type=-1;
    };
    struct Facade {
        UStaticMeshComponent* Component=nullptr;
        FBox Bounds;
        TArray<UMaterialInterface*> Saved;
        bool Applied=false,DistanceField=false,Opened=false;
    };
    struct Coating {
        UStaticMeshComponent* Part;
        int Index,FacadeIndex;
        UMaterialInterface* Default;
        UMaterialInstanceDynamic* Finish;
    };
    struct Film {
        UMaterialInstanceDynamic* Finish;
        float Load;
    };
    struct Clip {
        FName Name;
        uint32 Count=0;
        float Length=0;
        TArray<FTransform> Key;
    };
    struct Trooper {
        UPoseableMeshComponent* Body=nullptr;
        UStaticMeshComponent* Firearm[6]={};
        UStaticMeshComponent* Pack=nullptr;
        int PackKey=-1;
        TArray<FTransform> BasePose;
        float AimWeight=0;
        int Gun=-1,Pose=-1,Team=-1;
        bool Visible=false;
        float Position=0,NextTime=0,Updated=0,Volley=0,Pitch=0,Yaw=0;
        FVector Muzzle=FVector::ZeroVector,Previous=FVector::ZeroVector;
    };
    struct AirPass {
        int Start=-1;
        float Cursor=0,Light=-1;
        UStaticMeshComponent* Hull=nullptr;
        UStaticMeshComponent* Door[2]={};
        UStaticMeshComponent* Payload[tf::Sortie::COUNT]={};
        void Hide();
    };
    struct ThrownPack {
        UStaticMeshComponent* Shape=nullptr;
        tf::V Latest{},Velocity{},Display{};
        float At=-2,Travel=0;
        uint32 ID=0;
    };
    struct Motor {
        TArray<UStaticMeshComponent*> Pieces;
        int Model=-1;
        float Rotor=0,Angle=0,Damage=0,Smoke=0,Spool=0,Wash=0;
    };
    struct Firearm {
        FVector Port,LH,Mag,Support;
        static FString Handle(int Style){
            return Style==2?TEXT("A_Handle"):Style==1?TEXT("A_Rest"):TEXT("");
        }
        static FVector Palm(int Style){
            return Style==2?FVector(0,-1.31,-4.44):Style==1?FVector(0,-.51,-2.68):FVector::ZeroVector;
        }
    };
    inline FVector Glass(int Gun,int Scope,const Firearm& Spec){
        static const float Rails[]={7.9f,10.5f,9.65f,5.05f,11.57f,7.9f,11.57f,5.05f,9.65f,10.5f,9.65f,8.9f,8.9f,7.55f,9.6f,10.5f};
        if(Gun<0||Gun>=16)return FVector::ZeroVector;
        const bool Shells=Gun==3||Gun==7;
        const float Height=Rails[Gun]+(Scope==0?(Gun%2?4.04f:2.55f):Scope==1?4.1f:2.63f);
        const float Mount=Gun==13||Gun==14?15.8f:Shells?10.f:Gun==4||Gun==6?9.f:8.8f;
        return FVector(Mount,Shells?Spec.Port.Y:0.,Height);
    }
    struct Ribbon {
        UProceduralMeshComponent* Mesh=nullptr;
        UMaterialInstanceDynamic* Surface=nullptr;
        TArray<FVector> Points;
        TArray<FVector2D> UV;
        TArray<FColor> Colour;
        int Quads=0;
        void Clear();
        void Quad(FVector A,FVector B,FVector SideA,FVector SideB,FColor Start,FColor End,float U0,float U1);
        void Submit(float Intensity);
    };
    struct Sample {tf::V P;float At,Travel;};
    struct Track {
        uint32 Seed=0;
        int Who=-1,Gun=0;
        float Seen=0;
        bool Heavy=false,Local=false,Threat=false,Missile=false,Stopped=false;
        TArray<Sample,TInlineAllocator<32>> Nodes;
    };
    struct Firebrand {
        tf::V P,V;
        float Age,Life,Size;
        int Style;
    };
    struct Billboard {
        UStaticMeshComponent* Plane=nullptr;
        UMaterialInstanceDynamic* Mat=nullptr;
        tf::V Loc,Vel;
        float Start=0,Life=0,Width=0,Angle=0,Gain=1,Opacity=1;
        int Kind=-1,Style=0;
        float Spin=0,Stretch=1;
    };
    struct Fragment {
        UStaticMeshComponent* Shape=nullptr;
        tf::V Loc,Vel;
        FRotator Rot=FRotator::ZeroRotator;
        FVector Scale=FVector::OneVector;
        float Age=0,Life=0,Spin=0;
    };
    struct Flash {
        UPointLightComponent* Light=nullptr;
        float Life=0,Peak=0,Length=0;
    };
}
struct FFieldScene {
    FFieldGame& G;
    APromenadePawn& P;
    tf::Sim& S;
    TMap<FString,UStaticMesh*> Library;
    USkeletalMesh* Ranger=nullptr;
    USkeletalMesh* Warden=nullptr;
    TArray<shore::Clip> Clips;
    TArray<int32> Parents;
    FQuat Grips[66];
    FQuat RestingIndex[4];
    FQuat Earpiece[21];
    void BuildHands();
    UTexture2D* Plan=nullptr;
    TMap<FString,shore::Firearm> Specs;
    FString Firearms[tf::GUNS][4];
    const FString& Magazine(int ID,int Style)const{
        return Firearms[ID][ID<16&&Style==2&&!Firearms[ID][3].IsEmpty()?3:1];
    }
    class USceneCaptureComponent2D* Studio=nullptr;
    class UTextureRenderTarget2D* Showcase=nullptr;
    UPointLightComponent* Lamps[3]={};
    UStaticMeshComponent* Display[6]={};
    FTransform DisplayAt[6];
    FVector Centered{};
    double DisplayFit=0,LastZoom=0;
    FVector2D DisplayTurn{};
    int DisplayKey=-1,Refine=0;
    void Inspection();
    static FString OpticName(int Id,int Style){
        return Style==2?TEXT("O_Sniper"):Style==1?TEXT("O_Scope"):Id%2?TEXT("O_Holo"):TEXT("O_Micro");
    }
    static FString TipName(int Style){
        return Style==2?TEXT("A_Can"):Style==1?TEXT("A_Brake"):TEXT("");
    }
    TArray<FVector> Mounts[tf::DRIVE_KINDS];
    TArray<shore::Facade> Campus;
    TArray<shore::Fixture> Fixtures;
    TArray<shore::Topple> Dropped;
    TArray<int32> Removed;
    int FixtureMembers=0;
    void InitFixtures();
    float CameraClearance(tf::V Anchor,tf::V Unit,float Limit)const;
    void SetFixture(int32 Slot,bool Gone);
    void MoveFixtures(float DT);
    void ResetFixtures();
    TMap<UMaterialInterface*,UMaterialInstanceDynamic*> Masked;
    TMap<FString,UMaterial*> Master;
    TSet<FString> Missing;
    TBitArray<> Surfaces;
    TArray<uint8> Texels;
    UTexture2D* Damage=nullptr;
    UTexture2D* Shelter=nullptr;
    TArray<int32> ColumnTop,ColumnNext;
    TArray<uint8> BaselineRoof,Roof;
    int RoofEdits=0;
    void InitShelter();
    void UpdateShelter(int GapStart);
    void ResetShelter();
    float ShelterAt(FVector Site)const;
    int ActiveFacades=0,Holes=0,ChangedCells=0,Covered=0;
    shore::Trooper Soldiers[tf::PLAYERS];
    shore::Motor Rides[tf::MAX_VEH];
    shore::AirPass Flights[2];
    shore::ThrownPack Satchels[tf::PLAYERS];
    void AirSupport(float DT);
    void Thrown(const tf::Effect& E);
    void ResetAir();
    UStaticMeshComponent* Hands[8]={};
    UStaticMeshComponent* Cockpit=nullptr;
    UInstancedStaticMeshComponent* Concrete[5]={};
    UInstancedStaticMeshComponent* Chunks[4]={};
    TArray<int> Gaps;
    tf::V GapCenter{};
    float NextChips=0;
    int GapCount=-1,RestCount=-1,SmallFragments=0;
    void FractureEdges();
    shore::Ribbon LightLines,WakeLines;
    TArray<shore::Track> Tracks;
    UStaticMeshComponent* Ordnance[32]={};
    int FlyingRounds=0;
    TArray<shore::Firebrand> HotDebris;
    int SeenShots=0,SeenShells=0;
    void InitTrails();
    void ResetTrails();
    void Trace(const tf::Effect& E,float Dist);
    void RenderTrails(float DT);
    void Burst(tf::V Point,tf::V Speed,float Life,float Width,int Type);
    TArray<shore::Fragment> Fragments;
    TSharedPtr<struct FFinaleStage> Finale;
    void InitFinale();
    void ClearFinale();
    void RenderFinale(float DT);
    bool VolumeVisible()const;
    int StagePieces()const;
    struct BurnMark {
        UDecalComponent* Shape=nullptr;
        UMaterialInstanceDynamic* Mat=nullptr;
        float Age=0,Life=0;
    };
    BurnMark Marks[72];
    uint32 NextMark=0;
    UMaterialInterface* Scorch=nullptr;
    void MarkGround(tf::V At,float Size,uint32 Seed);
    void UpdateScorch(float DT);
    void ClearScorch();
    TArray<shore::Billboard> FX;
    shore::Flash Sparks[10];
    UMaterialInterface* Additive=nullptr;
    UMaterialInterface* Dust=nullptr;
    UTexture2D* Sprites[3]={};
    UStaticMesh* Quad=nullptr;
    FVector Nozzle=FVector::ZeroVector;
    FVector AimLag=FVector::ZeroVector;
    FRotator Previous=FRotator::ZeroRotator;
    float Time=0,SwitchAt=0,Recoil=0,Shake=0,KickAt=-1,Run=0,Reload=0;
    int HandKey=-1,Frame=0,LastRest=-1,FragmentCursor=0,FlashCursor=0;
    TArray<UStaticMeshComponent*> Items;
    explicit FFieldScene(FFieldGame& Game):G(Game),P(Game.P),S(*Game.S){}
    template<typename T> T* Keep(T* Object){
        if(Object)P.FieldAssets.Add(Object);
        return Object;
    }
    template<typename T> T* Asset(const FString& Dir,const FString& Name){
        FString Path=TEXT("/Game/Field/")+Dir+Name+TEXT(".")+Name;
        auto* Result=LoadObject<T>(nullptr,*Path);
        if(!Result){Missing.Add(Path);UE_LOG(LogTemp,Error,TEXT("Missing game asset %s"),*Path);}
        return Keep(Result);
    }
    template<typename T> T* Make(){
        auto* C=Keep(NewObject<T>(&P));
        C->SetMobility(EComponentMobility::Movable);
        C->SetAbsolute(true,true,true);
        C->SetCanEverAffectNavigation(false);
        C->RegisterComponent();
        return C;
    }
    void Init();
    void Reset();
    void FrameUpdate(float DT);
    void LoadClips();
    UStaticMesh* Model(const FString& Name);
    UStaticMeshComponent* NewMesh(bool FP=false,bool Shadow=true);
    void SetMesh(UStaticMeshComponent*& C,const FString& Key,bool FP=false);
    void InitMask();
    void UpdateMask();
    void ResetMask();
    // 0 dry, 1 wet road, 2 snow. Only these cached slots change finish.
    TMap<UStaticMeshComponent*,int> SurfaceIndex;
    ACampusNightRig* CampusNight=nullptr;
    UMaterialInterface* SetOverlay(UStaticMeshComponent* Component,int Slot,UMaterialInterface* Material,UMaterialInterface* Expected=nullptr);
    TArray<shore::Coating> Coats[3];
    TArray<shore::Film> Films[3];
    UMaterialInstanceDynamic* Showers[2]={};
    int Cover=0;
    float SnowWeight=0,WaterWeight=0,RainWeight=0,SnowfallWeight=0,PoolsWeight=0;
    bool Staging=false;
    void InitWeather();
    void ApplyFront(int Current,int Prev,float Ratio);
    void Weather(int Current,int Prev,int Elapsed,int Duration);
    void Forecast();
    UMaterialInterface* Cutout(UMaterialInterface* Original);
    void Unmask(shore::Facade& Row);
    void ApplyMask(shore::Facade& Surface,bool Opened=true);
    FVector LastUnderRoof=FVector(0,0,-1.e7);
    void InteriorFaces();
    void Upload(int32 X,int32 Y,int32 W,int32 H);
    void Debris(bool Refresh);
    void Animate(shore::Trooper& Man,const tf::Player& Who,float DT);
    void Drive(shore::Motor& Motor,const tf::Vehicle& V,float DT);
    void Weapon(float DT);
    void Event(const tf::Effect& E);
    void Effects(float DT);
    void Sprite(tf::V At,tf::V Velocity,int Type,float Radius,float Life,float Power=1,float Density=1,int Style=0,float Delay=0);
    void Explosion(const tf::Effect& E,float Dist);
    void Glow(FVector At,float Distance,float Peak,float Life);
    void Eject(tf::V At,tf::V Velocity,int Type,float Size,float Duration);
    float Exposure()const;
};

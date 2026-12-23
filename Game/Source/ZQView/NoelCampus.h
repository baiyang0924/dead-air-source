#pragma once
#include "CoreMinimal.h"

class APromenadePawn;
class APlayerController;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
class USceneComponent;

// Owned by the current pawn. No map globals and no writes to the original packages.
// All transforms exposed to the staging and camera code are in campus metres.
struct FNoelCampus {
    APromenadePawn& P;
    explicit FNoelCampus(APromenadePawn& Owner):P(Owner){}
    UMaterialInstanceDynamic *Sky=nullptr,*Snow=nullptr,*StandardSnow=nullptr,*Trim=nullptr,*Tree=nullptr,*Glass=nullptr;
    UMaterialInstanceDynamic *Wall=nullptr,*Crystal=nullptr;
    UMaterialInstanceDynamic *Lift=nullptr,*LiftWall=nullptr;
    struct Viewpoint { FString Name; FVector Eye,Look; float Fov; };
    TArray<Viewpoint> Stops;
    int TrailIndex=-1;
    FVector TrailOrigin=FVector::ZeroVector;
    FString TrailLabel() const;
    void TrailStep(int Step);
    UInstancedStaticMeshComponent* Drift=nullptr;
    FVector Ball=FVector::ZeroVector;
    TArray<FTransform> Swirl;
    void SnowGlobe(double Seconds);
    void InspectGift();
    float ViewAngle(float Nominal)const;
    void AtDoor();
    bool RideInput(APlayerController& PC,float DT);
    void RidePose(bool Cut);
    void Dismount();
    bool Riding=false,RidePaused=false,WasFlying=false,KeptSky=false,WasHidden=false;
    int RideView=0,PreviousSky=0;
    float PreviousFov=74.f;
    double RideTime=0.;
    FTransform BeforeRide=FTransform::Identity;
    TArray<USceneComponent*> Parts;
    struct Hanging {
        USceneComponent* Component;
        int House;
    };
    TArray<Hanging> Facade;
    int BlockAt(FVector Where)const;
    void UpdateFacade();
    TArray<TPair<UPointLightComponent*,float>> Candles;
    TMap<FString,UStaticMesh*> Library;
    UStaticMeshComponent *Sled=nullptr,*Hand=nullptr,*Parcel=nullptr;
    UPointLightComponent *Porch=nullptr,*Starboard=nullptr;
    struct Animal {
        UStaticMeshComponent* Body=nullptr;
        UStaticMeshComponent* Feet[4]={};
    };
    Animal Team[3];
    UStaticMeshComponent* Tack[2][10]={};
    UInstancedStaticMeshComponent *Trail=nullptr,*Sparks=nullptr;
    UPointLightComponent* PackageLamp=nullptr;
    TArray<FTransform> Glitter,Stardust;
    bool On=false;
    int32 LastSweep=0;
    int32 Missing=0,Placed=0,Windows=0;
    double Start=0,LastLevel=1.e5;
    double TitleStart=-1.,LightStart=-1.;
    void Mix(int16* Data,int Count);
    TArray<uint8> Music;
    float MusicLevel=0.f;
    int MusicCursor=0;
    void Build();
    void Show(bool Visible);
    void Tick();
    void Night(float Seconds,float Angle,float Elevation,float Size,float Azimuth,float Intensity);
    void Flight(double Seconds,FVector Centre,double Heading,double Slope,double Bank,double Size);
    float LastEV=-1.f;
    void SnowLight(float Level);
    void LightTree(float Height);
    void Post(FVector Point,FRotator Rotation,double Size,double Seconds);
    UStaticMesh* Mesh(const FString& Key);
    UStaticMeshComponent* Model(const TCHAR* Key);
    UPointLightComponent* Light(FVector World,float Cd,float Range,float Cull,FLinearColor Colour);
    void Install(UStaticMeshComponent& C,const FString& Key,UMaterialInstanceDynamic* Surface);
    bool Take();
    void PrepareTake();
    struct FCue {
        FString Photo;
        int Hold=0;
        bool Ordinary=false;
        static constexpr int Width=38;
        double Data[Width]={};
    };
    TArray<FCue> Cues;
    FString Out;
    int Playhead=0,Elapsed=0;
    double LastDoor=0.;
    int DoorId=INDEX_NONE;
};

#pragma once
#include "FieldGame.h"
#include "residence.hpp"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
class USceneCaptureComponent2D;

// Game and campus walk share rendering and collision. Only the latter owns
// a local, non-networked copy of the world.
struct FResidenceScene {
    APromenadePawn& P;
    tf::World* World=nullptr;
    TUniquePtr<tf::World> Walk;
    explicit FResidenceScene(APromenadePawn& Owner):P(Owner){}
    bool Init(tf::World* Shared=nullptr,UTexture2D* Atlas=nullptr);
    void Update(float DT,FVector Eye);
    void Shortcut();
    bool Step(FVector& Pos,FVector WalkBy,float DT);
    void Interact();
    bool CheckWalk();
    int Trial=-1;
    void Reset();
    UPointLightComponent* FilmKeys[2]={};
    int RoomCount=0,WallCount=0;
    bool Ready=false;
    static tf::home::Suite ModelRoom(){return {2,3,1,10};}
private:
    UMaterialInstanceDynamic* Finish=nullptr;
    UMaterialInstanceDynamic* Glass=nullptr;
    UPointLightComponent* Lamps[13]={};
    UMaterialInstanceDynamic* Silver=nullptr;
    UInstancedStaticMeshComponent* Mirrors=nullptr;
    USceneCaptureComponent2D* Reflection=nullptr;
    tf::V Reflected{0,-999,0};
    bool Reflecting=false;
    int MirrorRevision=0;
    void Reflect(tf::V Eye,int Focus);
    UInstancedStaticMeshComponent* Far=nullptr;
    UInstancedStaticMeshComponent* Full=nullptr;
    UInstancedStaticMeshComponent* Detail=nullptr;
    UInstancedStaticMeshComponent* Locks=nullptr;
    UInstancedStaticMeshComponent* Hall=nullptr;
    UInstancedStaticMeshComponent* Balconies=nullptr;
    tf::V Last{0,-999,0};
    float Exposure=-50,Velocity=0;
    int FloorKey=-1;
    TArray<int> Visible;
    TArray<float> Open;
    TArray<tf::home::Suite> All;
    TArray<FTransform> Leaves;
    void Refresh(tf::V Eye);
    void Illuminate(tf::V Eye);
    FTransform Door(int Id)const;
    UInstancedStaticMeshComponent* Layer(const TCHAR* Name,int FarMeters,bool Shadow=true);
};

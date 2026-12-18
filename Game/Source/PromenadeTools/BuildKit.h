#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
class UStaticMesh;
class UTexture;
class UMaterial;
class UMaterialInterface;
class UWorld;

namespace ZQBake
{
using FJson = TSharedPtr<FJsonObject>;
using FRow = TArray<TSharedPtr<FJsonValue>>;
inline FString Asset(const FString& Path) { return TEXT("/Game/Promenade/") + Path; }
inline FString Leaf(const FString& Path){return FPaths::GetCleanFilename(Path);}
inline FString WithSuffix(const FString& Path){return Path + TEXT(".") + Leaf(Path);}
inline FString S(const FJson& Obj,const TCHAR* Field, const FString& Def=TEXT(""))
{ FString Out;return Obj->TryGetStringField(Field,Out)?Out:Def; }
inline float N(const FJson& Obj,const TCHAR* Field,double Def=0.)
{ double Out;return Obj->TryGetNumberField(Field,Out)?float(Out):float(Def); }
inline bool B(const FJson& Obj,const TCHAR* Field,bool Def=false)
{ bool Out;return Obj->TryGetBoolField(Field,Out)?Out:Def; }
inline FLinearColor Color(const FJson& Obj,const TCHAR* Field)
{
    const FRow& Values=Obj->GetArrayField(Field);
    return FLinearColor(Values[0]->AsNumber(),Values[1]->AsNumber(),Values[2]->AsNumber());
}
struct FKit
{
    TMap<FString,UMaterialInterface*> Materials;
    TMap<FString,UMaterial*> Parents;
    TMap<FString,UTexture*> Textures;
    TMap<FString,UStaticMesh*> Meshes;
    TMap<FString,FString> Digests;
    FString Root,Input,GeometryDir;
    FJson Spec;
    bool FreshArt=false,FreshMeshes=false;
    int Rebuilt=0,Reused=0,Placed=0;
    FString PkgName(const FString& Path) const;
    bool CanLoad(const FString& Path,const FString& Hash);
    void Persist(UObject* Object, const FString& Hash);
    void Hold(UObject* Object);
    UTexture* Texture(const FString& Key);
    UMaterial* Parent(const FString& Kind);
    void ImportMaterials();
    void ImportMeshes();
    void Scene();
    int Go(const FString& Params);
};
}


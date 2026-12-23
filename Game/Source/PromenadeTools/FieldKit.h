#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "UObject/Package.h"

namespace FieldKit
{
FString Root();
UPackage* Pkg(const FString& Name);
void Save(UObject* Object);
UTexture2D* Picture(const FString& Name,const FString& Filename,const FString& Use);
void BakeActors();
void BakeHangar();
void BakeCurtain(bool Meshes);
void BakeHero();
void BakeBreakaway();
void BakeResidence();
void BakeNoel();
void BakeVillage();
void BakeTrails();
void BakeScorch();
void BakeParticles(UTexture2D* DefaultSheet=nullptr);
struct Graph
{
    UMaterial* M;
    using Expr=UMaterialExpression;
    template <class T> T* New(int32 X,int32 Y){
        T* E=NewObject<T>(M);
        E->MaterialExpressionEditorX=X;E->MaterialExpressionEditorY=Y;
        M->GetExpressionCollection().AddExpression(E);
        return E;
    }
    Expr* Value(float Number,int X,int Y){
        auto* E=New<UMaterialExpressionConstant>(X,Y);E->R=Number;return E;
    }
    Expr* Number(const TCHAR* Name,float Val,int X,int Y){
        auto* E=New<UMaterialExpressionScalarParameter>(X,Y);E->ParameterName=Name;E->DefaultValue=Val;return E;
    }
    Expr* Colour(const TCHAR* Name,FLinearColor Val,int X,int Y){
        auto* E=New<UMaterialExpressionVectorParameter>(X,Y);E->ParameterName=Name;E->DefaultValue=Val;return E;
    }
    Expr* Mul(Expr* A,Expr* B,int X,int Y,int AIndex=0,int BIndex=0){
        auto* E=New<UMaterialExpressionMultiply>(X,Y);
        E->A.Connect(AIndex,A);E->B.Connect(BIndex,B);return E;
    }
    Expr* Pic(FName Name,UTexture* Source,EMaterialSamplerType Type,int X,int Y,Expr* UV=nullptr){
        auto* T=New<UMaterialExpressionTextureSampleParameter2D>(X,Y);
        T->ParameterName=Name;T->Texture=Source;T->SamplerType=Type;
        if(UV)T->Coordinates.Connect(0,UV);
        return T;
    }
    Expr* Code(const TCHAR* Label,const TCHAR* Hlsl,ECustomMaterialOutputType Type,int X,int Y,std::initializer_list<TPair<FName,Expr*>> Inputs){
        auto* C=New<UMaterialExpressionCustom>(X,Y);
        C->Description=Label; C->Code=Hlsl;C->OutputType=Type;C->Inputs.Reset();
        for(const auto& Arg:Inputs){
            auto& Pin=C->Inputs.AddDefaulted_GetRef();
            Pin.InputName=Arg.Key;Pin.Input.Connect(0,Arg.Value);
        }
        return C;
    }
};
}

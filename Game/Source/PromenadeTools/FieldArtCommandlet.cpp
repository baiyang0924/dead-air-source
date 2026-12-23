#include "FieldArtCommandlet.h"
#include "FieldKit.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetCompilingManager.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "UObject/UObjectGlobals.h"

namespace FieldKit
{
FString Root(){return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../Art"));}
UPackage* Pkg(const FString& Name){
    auto* P=CreatePackage(*(TEXT("/Game/Field/")+Name));P->FullyLoad();return P;
}
void Save(UObject* Obj){
    auto* P=Obj->GetOutermost();
    if(!P->GetName().StartsWith(TEXT("/Game/Field/")))UE_LOG(LogTemp,Fatal,TEXT("Field writes must stay inside /Game/Field"));
    P->MarkPackageDirty();
    const FString Path=FPackageName::LongPackageNameToFilename(P->GetName(),FPackageName::GetAssetPackageExtension());
    FAssetRegistryModule::AssetCreated(Obj);
    FSavePackageArgs Info;Info.TopLevelFlags=RF_Public|RF_Standalone;Info.SaveFlags=SAVE_NoError;
    if(!UPackage::SavePackage(P,Obj,*Path,Info))UE_LOG(LogTemp,Fatal,TEXT("Save failed: %s"),*Path);
    if(!Obj->IsRooted())Obj->AddToRoot();
}
UTexture2D* Picture(const FString& Name,const FString& Source,const FString& Use){
    FImage Img;
    if(!FImageUtils::LoadImage(*Source,Img))UE_LOG(LogTemp,Fatal,TEXT("Unable to read %s"),*Source);
    auto* T=CastChecked<UTexture2D>(FImageUtils::CreateTexture(ETextureClass::TwoD,Img,Pkg(Name),FPaths::GetCleanFilename(Name),RF_Public|RF_Standalone,false));
    T->SRGB=Use==TEXT("D")||Use==TEXT("UI")||Use==TEXT("FX");
    T->CompressionSettings=T->SRGB?TC_Default:TC_Masks;
    T->LODGroup=TEXTUREGROUP_Character;
    T->NeverStream=false;
    if(Use==TEXT("BOREAL")){
        T->SRGB=true;T->CompressionSettings=TC_BC7;
        T->AddressX=TA_Wrap;T->AddressY=TA_Clamp;T->NeverStream=true;
        T->LODGroup=TEXTUREGROUP_Skybox;
    }
    if(Use==TEXT("N")){
        T->CompressionSettings=TC_Normalmap;T->LODGroup=TEXTUREGROUP_CharacterNormalMap;
    }
    if(Use==TEXT("FIELD")||Use==TEXT("UI")){
        T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;T->NeverStream=true;
        T->CompressionSettings=TC_EditorIcon;T->LODGroup=TEXTUREGROUP_UI;
        T->MipGenSettings=TMGS_NoMipmaps;
        if(Use==TEXT("FIELD"))T->Filter=TF_Bilinear;
    }
    if(Name==TEXT("Textures/T_Q_noise"))T->AddressX=T->AddressY=TA_Wrap;
    T->PostEditChange();FAssetCompilingManager::Get().FinishAllCompilation();Save(T);
    return T;
}
static void BakeFront()
{
    // Reuse the two original HDR weather functions. The second sample has its
    // own meridian so neither skyline rotates during a front.
    auto* Source=LoadObject<UMaterial>(nullptr,TEXT("/Game/Promenade/Finishes/M_Atmosphere.M_Atmosphere"));
    if(!Source)UE_LOG(LogTemp,Fatal,TEXT("Missing campus sky"));
    auto* M=DuplicateObject<UMaterial>(Source,Pkg(TEXT("M_Front")),TEXT("M_Front"));
    M->SetFlags(RF_Public|RF_Standalone);
    M->PreEditChange(nullptr);
    Graph G{M};
    auto* D=M->GetEditorOnlyData();
    auto* Air=CastChecked<UMaterialExpressionCustom>(D->EmissiveColor.Expression);
    auto Input=[](UMaterialExpressionCustom* E,FName Key)->UMaterialExpression*{
        for(const auto& Pin:E->Inputs)if(Pin.InputName==Key)return Pin.Input.Expression;
        UE_LOG(LogTemp,Fatal,TEXT("Unresolved campus sky input %s"),*Key.ToString());
        return nullptr;
    };
    auto* T=Input(Air,TEXT("Seconds"));
    auto* Main=CastChecked<UMaterialExpressionTextureSampleParameter2D>(Input(Air,TEXT("Scan")));
    auto* Wind=CastChecked<UMaterialExpressionCustom>(Main->Coordinates.Expression);
    auto* UV=G.Code(TEXT("Earlier meridian"),TEXT("return float2(frac(UV.x+Turn),UV.y);"),
        CMOT_Float2,-1580,690,{{TEXT("UV"),Input(Air,TEXT("Coord"))},{TEXT("Turn"),G.Number(TEXT("Turn"),0,-1760,805)}});
    auto* Mode=G.Number(TEXT("FormerSky"),0,-1680,995);
    auto* W=G.Code(TEXT("Earlier drift"),*Wind->Code,CMOT_Float2,-1360,690,
        {{TEXT("Coord"),UV},{TEXT("Mode"),Mode},{TEXT("Seconds"),T}});
    auto* Tex=G.Pic(TEXT("FormerEnvironment"),Main->Texture,SAMPLERTYPE_LinearColor,-1080,720,W);
    auto* A=G.Code(TEXT("Earlier sky"),*Air->Code,CMOT_Float3,-730,650,
        {{TEXT("Coord"),UV},{TEXT("Mode"),Mode},{TEXT("Seconds"),T},{TEXT("Scan"),Tex},{TEXT("Power"),G.Number(TEXT("FormerRadiance"),17400,-1050,1180)}});
    auto* Mix=G.Code(TEXT("Exposure-normalised transition"),TEXT("return A*LeftScale+B*RightScale;"),CMOT_Float3,-335,295,
        {{TEXT("A"),A},{TEXT("B"),Air},{TEXT("LeftScale"),G.Number(TEXT("FormerWeight"),0,-650,315)},
        {TEXT("RightScale"),G.Number(TEXT("CurrentWeight"),1,-650,475)}});
    D->EmissiveColor.Connect(0,Mix);
    M->PostEditChange();Save(M);
}
static void AddMoisture(Graph& G)
{
    // Only the new Field materials are edited. Scale the roof exposure as well
    // as the pooling so a dry-to-wet change starts at the original finish.
    UMaterialExpressionCustom* Film=nullptr;
    for(UMaterialExpression* E:G.M->GetExpressions()){
        auto* H=Cast<UMaterialExpressionCustom>(E);
        if(H&&H->Description==TEXT("Roof shadows and rain on slopes")){Film=H;break;}
    }
    if(!Film)UE_LOG(LogTemp,Fatal,TEXT("Missing campus film expression"));
    auto& Pin=Film->Inputs.AddDefaulted_GetRef();
    Pin.InputName=TEXT("Moisture");
    Pin.Input.Connect(0,G.Number(TEXT("Ground wetness"),1.f,-2040,-3100));
    Film->Code.ReplaceInline(TEXT("return sky*"),TEXT("return Moisture*sky*"));
}
static void WeatherFinishes()
{
    for(const FString& N:{FString(TEXT("M_Flurry")),FString(TEXT("M_Shower")),FString(TEXT("M_StormRoad"))}){
        const FString Path=TEXT("/Game/Promenade/Finishes/")+N+TEXT(".")+N;
        UMaterial* Source=LoadObject<UMaterial>(nullptr,*Path);
        if(!Source)UE_LOG(LogTemp,Fatal,TEXT("Missing campus weather material %s"),*Path);
        auto* M=DuplicateObject<UMaterial>(Source,Pkg(TEXT("Weather/")+N),FName(*N));
        M->SetFlags(RF_Public|RF_Standalone);M->PreEditChange(nullptr);
        Graph G{M};auto* D=M->GetEditorOnlyData();
        if(N==TEXT("M_StormRoad"))AddMoisture(G);
        else D->Opacity.Connect(0,G.Mul(D->Opacity.Expression,G.Number(TEXT("Intensity"),1.f,-500,-930),-270,-260,D->Opacity.OutputIndex));
        M->PostEditChange();Save(M);
    }
}
// Extract an unchanged copy for game-only runtime edits to the shelter map.
// The original texture and every original material stay untouched.
static void BakeShelter(){
    auto* T=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Promenade/Scans/T_WeatherRoof.T_WeatherRoof"));
    FImage Source;
    if(!T||!T->Source.GetMipImage(Source,0)||Source.SizeX!=Source.SizeY)UE_LOG(LogTemp,Fatal,TEXT("Weather shelter data unavailable"));
    const FString Dest=FPaths::ProjectContentDir()/TEXT("FieldData/shelter.tfq");
    UE_LOG(LogTemp,Display,TEXT("Weather shelter source width %d format %d"),Source.SizeX,int(Source.Format));
    if(Source.Format!=ERawImageFormat::G8)Source.ChangeFormat(ERawImageFormat::G8,EGammaSpace::Linear);
    if(!FFileHelper::SaveArrayToFile(Source.RawData,*Dest))UE_LOG(LogTemp,Fatal,TEXT("Writing shelter grid failed"));
}
static void Damage()
{
    WeatherFinishes();
    // Original material graphs stay byte-identical. Instances only receive the
    // field variant after damage occurs within that component's bounds.
    auto* White=Picture(TEXT("T_Intact"),Root()/TEXT("intact.png"),TEXT("FIELD"));
    TArray<FString> List;
    IFileManager::Get().FindFiles(List,*(FPaths::ProjectContentDir()/TEXT("Promenade/Finishes/M_*.uasset")),true,false);
    List.Sort();
    for(const auto& Entry:List){
        const auto Name=FPaths::GetBaseFilename(Entry);
        FString Type=Name.RightChop(2);
        Type.RemoveFromStart(TEXT("Snow_"));
        if(!(Type==TEXT("Stone")||Type==TEXT("Glazing")||Type==TEXT("Glass")||Type==TEXT("GroundStone")||
             Type==TEXT("Enamel")||Type==TEXT("Terracotta")||Type==TEXT("Window")||Type==TEXT("Macadam")||
             Type==TEXT("PoolSurface")||Type==TEXT("Fabric")||Type==TEXT("Sward")||Type==TEXT("StormRoad")||
             Type==TEXT("Canopy")||Type==TEXT("Soil")||Type==TEXT("Water")||
             Type==TEXT("Leaves")||Type==TEXT("Botanical")||Type==TEXT("Blades")||Type==TEXT("Floret")))continue;
        const FString Path=TEXT("/Game/Promenade/Finishes/")+Name+TEXT(".")+Name;
        UMaterial* Source=LoadObject<UMaterial>(nullptr,*Path);
        if(!Source)UE_LOG(LogTemp,Fatal,TEXT("Missing master %s"),*Path);
        auto* M=DuplicateObject<UMaterial>(Source,Pkg(TEXT("Damage/")+Name),FName(*Name));
        M->SetFlags(RF_Public|RF_Standalone);
        M->PreEditChange(nullptr);
        Graph G{M};
        if(Type==TEXT("StormRoad"))AddMoisture(G);
        auto* D=M->GetEditorOnlyData();
        auto* WS=G.New<UMaterialExpressionWorldPosition>(-2500,2400);
        WS->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
        // Bilinear filtering in each page plus a height blend reconstructs
        // continuous damage. The perturbation is world-locked on every client.
        auto* Domain=G.Code(TEXT("Fracture domain"),TEXT(
            "float3 p=float3(W.x,-W.y,W.z)*.01;\n"
            "float3 q=(p+float3(418,64,5.41))*.8;\n"
            "float3 a=p.xyz*float3(3.97,4.13,4.59)+p.yzx*float3(3.51,2.97,5.15);\n"
            "float3 b=p.xzy*float3(16.23,14.77,11.517)-p.yxz*10.853;\n"
            "return q+sin(a+sin(b*.19))*.097+sin(b)*.045+sin(3.6*b)*.023;"),
            CMOT_Float3,-2220,2350,{{TEXT("W"),WS}});
        auto ReadLayer=[&](int Extra){
            auto* UV=G.Code(TEXT("Page"),TEXT(
                "float k=clamp(floor(G.z-.5)+Offset,0.0,63.0);\n"
                "if(any(G<0.0)||any(G>=float3(720,512,64)))return float2(.00001,.00001);\n"
                "return (clamp(G.xy,.5,float2(719.5,511.5))+float2(fmod(k,8.0)*720.0,floor(k*.125)*512.0))/float2(5760,4096);"),
                CMOT_Float2,-1950,2110+Extra*350,{{TEXT("G"),Domain},{TEXT("Offset"),G.Value(Extra,-2100,2110+Extra*350)}});
            auto* Sample=G.Pic(TEXT("FieldAtlas"),White,SAMPLERTYPE_LinearColor,-1660,2120+Extra*350,UV);
            auto* Red=G.New<UMaterialExpressionComponentMask>(-1440,2120+Extra*350);
            Red->Input.Connect(0,Sample);Red->R=true;Red->G=false;Red->B=false;Red->A=false;
            return Red;
        };
        auto* Density=G.Code(TEXT("Density"),TEXT("return lerp(a,b,frac(G.z-.5));"),
            CMOT_Float1,-1120,2350,{{TEXT("G"),Domain},{TEXT("a"),ReadLayer(0)},{TEXT("b"),ReadLayer(1)}});
        auto* Noise=G.Code(TEXT("Aggregate"),TEXT(
            "float3 p=frac(floor(WS.xyz*.68)*float3(.1031,.103,.0973));\n"
            "p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);"),
            CMOT_Float1,-1370,2690,{{TEXT("WS"),WS}});
        auto* R=G.Code(TEXT("Opening"),TEXT("return step(.473+.086*h,v);"),
            CMOT_Float1,-920,2350,{{TEXT("h"),Noise},{TEXT("v"),Density}});
        if(M->BlendMode==BLEND_Translucent){
            auto* Prev=D->Opacity.Expression;
            D->Opacity.Connect(0,Prev?G.Mul(Prev,R,-940,2300,D->Opacity.OutputIndex):R);
        }else{
            M->BlendMode=BLEND_Masked;M->OpacityMaskClipValue=.37f;M->TwoSided=true;
            auto* Old=D->OpacityMask.Expression;
            D->OpacityMask.Connect(0,Old?G.Mul(Old,R,-980,2310,D->OpacityMask.OutputIndex):R);
        }
        if(auto* Base=D->BaseColor.Expression){
            auto* Tint=G.Code(TEXT("Worn edges"),TEXT(
                "float t=smoothstep(.56,1.0,v+(.5-h)*.13*saturate((1.0-v)*8.0));\n"
                "float3 c=lerp(float3(.091,.080,.073)*(.5+h),float3(1.,1.,1.),t);\n"
                "return lerp(c,float3(.53,.47,.4)*(.62+h),1.-smoothstep(.53,.62,v));"),
                CMOT_Float3,-830,2600,{{TEXT("v"),Density},{TEXT("h"),Noise}});
            D->BaseColor.Connect(0,G.Mul(Base,Tint,-730,2680,D->BaseColor.OutputIndex));
        }
        M->PostEditChange();Save(M);
        UE_LOG(LogTemp,Display,TEXT("Built field master %s"),*Name);
    }
}
}
UFieldArtCommandlet::UFieldArtCommandlet(){
    IsClient=false;IsServer=false;IsEditor=true;LogToConsole=true;ShowErrorCount=true;
}
int32 UFieldArtCommandlet::Main(const FString& Args){
    FString What;FParse::Value(*Args,TEXT("Make="),What);
    if(What==TEXT("Shelter")||What==TEXT("FieldArt"))FieldKit::BakeShelter();
    if(What==TEXT("Front")||What==TEXT("FieldArt"))FieldKit::BakeFront();
    if(What==TEXT("Damage")||What==TEXT("FieldArt"))FieldKit::Damage();
    if(What==TEXT("Actors")||What==TEXT("FieldArt"))FieldKit::BakeActors();
    if(What==TEXT("Scorch")||What==TEXT("FieldArt"))FieldKit::BakeScorch();
    if(What==TEXT("Curtain")||What==TEXT("Plume"))FieldKit::BakeCurtain(What==TEXT("Curtain"));
    if(What==TEXT("Hangar"))FieldKit::BakeHangar();
    if(What==TEXT("Hero"))FieldKit::BakeHero();
    if(What==TEXT("Breakaway"))FieldKit::BakeBreakaway();
    if(What==TEXT("Noel"))FieldKit::BakeNoel();
    if(What==TEXT("Village"))FieldKit::BakeVillage();
    if(What==TEXT("Residence"))FieldKit::BakeResidence();
    if(What==TEXT("Trails"))FieldKit::BakeParticles();
    if(What==TEXT("Trails")||What==TEXT("FieldArt"))FieldKit::BakeTrails();
    FAssetCompilingManager::Get().FinishAllCompilation();
    return 0;
}

#include "CampusBakeCommandlet.h"
#include "EditorViews.h"
#include "BuildKit.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/SavePackage.h"
#include "AssetCompilingManager.h"
#include "HAL/FileManager.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/GarbageCollection.h"

UCampusBakeCommandlet::UCampusBakeCommandlet()
{
    IsClient=false; IsServer=false; IsEditor=true;
    LogToConsole=true; ShowErrorCount=true;
}
int32 UCampusBakeCommandlet::Main(const FString& Params)
{
    if(FParse::Param(*Params,TEXT("CheckViews")))return ZQStudio::CheckMap(false);
    if(FParse::Param(*Params,TEXT("AddEditorViews")))return ZQStudio::CheckMap(true);
    ZQBake::FKit Kit;
    return Kit.Go(Params);
}
namespace ZQBake
{
FString FKit::PkgName(const FString& Path) const
{
    return FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
}
bool FKit::CanLoad(const FString& Path,const FString& Hash)
{
    FString Mark=Input/TEXT("Stamps")/(Leaf(Path)+TEXT(".txt")),Old;
    if(!FPaths::FileExists(PkgName(Path)) || !FFileHelper::LoadFileToString(Old,*Mark))return false;
    return Old==Hash;
}
void FKit::Hold(UObject* Object)
{
    if(!Object)UE_LOG(LogTemp,Fatal,TEXT("ZQ asset is null"));
    if(!Object->IsRooted())Object->AddToRoot();
}
void FKit::Persist(UObject* Object,const FString& Hash)
{
    UPackage* Package=Object->GetOutermost();
    Package->MarkPackageDirty();
    const FString Filename=PkgName(Package->GetName());
    FAssetRegistryModule::AssetCreated(Object);
    FSavePackageArgs Settings;
    Settings.TopLevelFlags=RF_Public|RF_Standalone;
    Settings.SaveFlags=SAVE_NoError;
    if(!UPackage::SavePackage(Package,Object,*Filename,Settings))
        UE_LOG(LogTemp,Fatal,TEXT("ZQ save failed: %s"),*Filename);
    FFileHelper::SaveStringToFile(Hash,*(Input/TEXT("Stamps")/(Object->GetName()+TEXT(".txt"))));
    Hold(Object);
    Rebuilt++;
}
int FKit::Go(const FString& Params)
{
    const double Start=FPlatformTime::Seconds();
    if(!FParse::Value(*Params,TEXT("Root="),Root))
        Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT(".."));
    FPaths::NormalizeDirectoryName(Root);
    Input=Root/TEXT("BuildData/Scene");
    GeometryDir=FParse::Param(*Params,TEXT("FromBlend"))?Root/TEXT("BuildData/FromBlend"):Input;
    FString Text;
    if(!FFileHelper::LoadFileToString(Text,*(GeometryDir/TEXT("catalog.json"))) ||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec) || !Spec.IsValid())
    { UE_LOG(LogTemp,Error,TEXT("ZQ missing build data: %s"),*Input);return 2; }
    FreshArt=FParse::Param(*Params,TEXT("Art"));
    FreshMeshes=FParse::Param(*Params,TEXT("Geometry"));
    IFileManager::Get().MakeDirectory(*(Input/TEXT("Stamps")),true);
    UE_LOG(LogTemp,Display,TEXT("ZQ BUILD: %s"),*Root);
    ImportMaterials();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UE_LOG(LogTemp,Display,TEXT("ZQ materials ready (%d materials, %d scans)"),Materials.Num(),Textures.Num());
    if(!FParse::Param(*Params,TEXT("MaterialsOnly"))){
        ImportMeshes();
        FAssetCompilingManager::Get().FinishAllCompilation();
        if(!FParse::Param(*Params,TEXT("AssetsOnly"))) Scene();
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    UE_LOG(LogTemp,Display,TEXT("ZQ BAKED: meshes=%d instances=%d rebuilt=%d reused=%d time=%.2f s"),
        Meshes.Num(),Placed,Rebuilt,Reused,FPlatformTime::Seconds()-Start);
    return 0;
}
}


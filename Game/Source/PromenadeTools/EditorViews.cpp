#include "EditorViews.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Engine/BookMark.h"
#include "GameFramework/WorldSettings.h"
#include "Editor/UnrealEdTypes.h"
#include "Misc/PackageName.h"
#include "FileHelpers.h"

namespace ZQStudio
{
    constexpr int32 StartView=9;
    void SetBookmarks(UWorld* World)
    {
        check(World);
        auto* Settings=World->GetWorldSettings();
        check(Settings);
        auto& View=World->EditorViews[LVT_Perspective];
        View.CamPosition=Location(StartView);
        View.CamRotation=Rotation(StartView);
        for(int32 I=0;I<10;++I){
            UBookMark* Slot=Cast<UBookMark>(Settings->GetOrAddBookmark(I,false));
            if(!Slot){
                UE_LOG(LogTemp,Error,TEXT("ZQ cannot create classic bookmark %d"),I);
                continue;
            }
            Slot->Location=Location(I);
            Slot->Rotation=Rotation(I);
        }
        World->MarkPackageDirty();
    }
    int32 CheckMap(bool AddToExisting)
    {
        const auto Filename=FPackageName::LongPackageNameToFilename(MainMap,FPackageName::GetMapPackageExtension());
        UWorld* World=UEditorLoadingAndSavingUtils::LoadMap(Filename);
        if(!World||!World->GetWorldSettings()||!World->EditorViews.IsValidIndex(LVT_Perspective)){
            UE_LOG(LogTemp,Error,TEXT("ZQ failed to open editor map %s"),*Filename);
            return 4;
        }
        auto* Settings=World->GetWorldSettings();
        const auto& Bookmarks=Settings->GetBookmarks();
        if(AddToExisting){
            // Do not replace bookmarks that an artist has already set up.
            for(auto* Old:Bookmarks){
                if(Old){UE_LOG(LogTemp,Error,TEXT("ZQ existing bookmark left intact"));return 5;}
            }
            SetBookmarks(World);
            if(!UEditorLoadingAndSavingUtils::SaveMap(World,MainMap))return 6;
        }
        int32 Matches=0;
        for(int32 I=0;I<10&&I<Bookmarks.Num();++I){
            const auto* Slot=Cast<UBookMark>(Bookmarks[I]);
            if(Slot&&Slot->Location.Equals(Location(I),.005)&&Slot->Rotation.Equals(Rotation(I),.0001))++Matches;
        }
        const auto& EditorPose=World->EditorViews[LVT_Perspective];
        const bool Initial=EditorPose.CamPosition.Equals(Location(StartView),.005)&&
                           EditorPose.CamRotation.Equals(Rotation(StartView),.0001);
        const int32 Actors=World->PersistentLevel->Actors.Num();
        UE_LOG(LogTemp,Display,TEXT("ZQ VIEWPORT %s  actors=%d  bookmarks=%d  initial=%d  choices=%d"),
            *World->GetPackage()->GetName(),Actors,Matches,int32(Initial),ZQ::Count());
        if(Actors<430||Matches!=10||!Initial){
            UE_LOG(LogTemp,Error,TEXT("ZQ view validation failed"));
            return 7;
        }
        return 0;
    }
}

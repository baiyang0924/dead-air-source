#include "Modules/ModuleManager.h"
#include "EditorViews.h"
#include "Editor.h"
#include "Engine/World.h"
#include "LevelEditorViewport.h"
#include "ToolMenus.h"
#include "Framework/Commands/UIAction.h"
#include "Containers/Ticker.h"
#include "Misc/CommandLine.h"

namespace ZQStudio
{
    static FLevelEditorViewportClient* Candidate()
    {
        if(!GEditor||GEditor->PlayWorld)return nullptr;
        UWorld* Level=GEditor->GetEditorWorldContext().World();
        if(!Level||Level->GetPackage()->GetName()!=MainMap)return nullptr;
        FViewport* Foreground=GEditor->GetActiveViewport();
        FLevelEditorViewportClient* Fallback=nullptr;
        for(auto* V:GEditor->GetLevelViewportClients()){
            if(!V||!V->Viewport||V->GetWorld()!=Level||!V->IsPerspective()||V->IsAnyActorLocked())continue;
            if(V->Viewport==Foreground)return V;
            if(!Fallback)Fallback=V;
        }
        return Fallback;
    }
    static void Jump(int32 I)
    {
        if(auto* V=Candidate()){
            V->SetViewLocation(Location(I));
            V->SetViewRotation(Rotation(I));
            V->SetFOVAngle(float(ZQ::Place(I).Angle));
            V->Invalidate();
        }
    }
    static const TCHAR* Sections[]={
        TEXT("经典视角"),TEXT("更多地点"),TEXT("取景点"),TEXT("校园生活"),TEXT("校园特写"),TEXT("影集机位")
    };
    static FText Label(int32 I)
    {
        return FText::FromString(FString::Printf(TEXT("%d    %s"),I%10,ZQ::Place(I).Title));
    }
    static void Entries(UToolMenu* Sub,int32 Group)
    {
        auto& Local=Sub->FindOrAddSection("ZQPoses");
        for(int32 K=0;K<10;++K){
            const int32 I=10*Group+K;
            const auto& P=ZQ::Place(I);
            const FText Tip=FText::FromString(FString::Printf(TEXT("%s    /    %.1f°    /    在校园关卡中切换透视视口"),P.Subtitle,P.Angle));
            Local.AddMenuEntry(FName(*FString::Printf(TEXT("ZQView%02d"),I)),Label(I),Tip,FSlateIcon(),
                FToolUIAction(FToolMenuExecuteAction::CreateLambda([I](const FToolMenuContext&){Jump(I);}),
                              FToolMenuCanExecuteAction::CreateLambda([](const FToolMenuContext&){return Candidate()!=nullptr;}),
                              FToolMenuGetActionCheckState()));
        }
    }
    static void Menu()
    {
        auto* Parent=UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
        auto& Options=Parent->AddSection("ZQStudio",FText::FromString(TEXT("中侨漫游  ·  取景机位")));
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Sections));++I){
            const FName Item(*FString::Printf(TEXT("ZQPhotoGroup%d"),I));
            Options.AddSubMenu(Item,FText::FromString(Sections[I]),
                FText::FromString(TEXT("切换到实机同名视角。光影与动态效果请进入运行模式查看。")),
                FNewToolMenuDelegate::CreateLambda([I](UToolMenu* Sub){Entries(Sub,I);}));
        }
    }
    // Runs only on a dedicated unattended project check. The ordinary editor
    // never touches a viewport until a named menu entry is explicitly chosen.
    static bool CheckPerspectives(float DT)
    {
        static int32 Waits=0;
        if(auto* V=Candidate()){
            const FVector Prior=V->GetViewLocation();
            const FRotator Angle=V->GetViewRotation();
            const float Fov=V->ViewFOV;
            int32 Matched=0;
            UToolMenu* Tools=UToolMenus::Get()->FindMenu("LevelEditor.MainMenu.Tools");
            const auto* Sec=Tools?Tools->FindSection("ZQStudio"):nullptr;
            if(Sec){
                // Build the registered submenus and execute their real commands, including availability checks.
                for(int32 G=0;G<Sec->Blocks.Num()&&G<int32(UE_ARRAY_COUNT(Sections));++G){
                    const auto& Group=Sec->Blocks[G];
                    if(!Group.IsSubMenu()||!Group.SubMenuData.ConstructMenu.NewToolMenu.IsBound())continue;
                    auto* Choices=NewObject<UToolMenu>(GetTransientPackage());
                    Group.SubMenuData.ConstructMenu.NewToolMenu.Execute(Choices);
                    auto* Poses=Choices->FindSection("ZQPoses");
                    if(!Poses||Poses->Blocks.Num()!=10)continue;
                    for(int32 K=0;K<10;++K){
                        int32 I=10*G+K;
                        auto& Item=Poses->Blocks[K];
                        if(Item.Label.Get().ToString()!=Label(I).ToString()||!Item.TryExecuteToolUIAction(FToolMenuContext()))continue;
                        if(V->GetViewLocation().Equals(Location(I),.02)&&V->GetViewRotation().Equals(Rotation(I),.0001)&&
                           FMath::Abs(double(V->ViewFOV)-ZQ::Place(I).Angle)<.001)++Matched;
                    }
                }
            }
            V->SetViewLocation(Prior);V->SetViewRotation(Angle);V->SetFOVAngle(Fov);
            V->Invalidate();
            UE_LOG(LogTemp,Display,TEXT("ZQ VIEW CHECK %d/%d  menus=%d  initial=%s"),Matched,ZQ::Count(),Sec?Sec->Blocks.Num():0,*Prior.ToString());
            FPlatformMisc::RequestExit(false);
            return false;
        }
        if(++Waits<100)return true;
        UE_LOG(LogTemp,Error,TEXT("ZQ no unlocked perspective viewport available"));
        FPlatformMisc::RequestExit(false);
        return false;
    }
}

class FPromenadeToolsModule final:public IModuleInterface
{
public:
    void StartupModule() override
    {
        if(!GIsEditor||IsRunningCommandlet())return;
        bInstalled=true;
        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this,&FPromenadeToolsModule::Install));
    }
    void ShutdownModule() override
    {
        if(!bInstalled)return;
        if(Check.IsValid())FTSTicker::GetCoreTicker().RemoveTicker(Check);
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
    }
private:
    bool bInstalled=false;
    FTSTicker::FDelegateHandle Check;
    void Install()
    {
        FToolMenuOwnerScoped Scope(this);
        ZQStudio::Menu();
        if(FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("ZQViewportTest")))
            Check=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&ZQStudio::CheckPerspectives),.45f);
    }
};
IMPLEMENT_MODULE(FPromenadeToolsModule, PromenadeTools);

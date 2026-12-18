#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PromenadeHUD.generated.h"

class APromenadePawn;
class UFont;
struct FTitleStage;

namespace ZQ
{
    enum Page : int32 { Explore=0, Pause=1, Atlas=2, Title=3, Options=4, Help=5, Quit=6 };
    enum Control : int32 {
        None, Start, Back, ShowAtlas, ShowSettings, ShowHelp, Guide, Exit, ExitNow, Album, Main,
        TakePhoto, PrevSky, NextSky, MapFirst, MapNext, MapScenic, MapLife, MapFocus, MapAlbum, MapFly, NextLook, PrevLook, LookReset,
        Invert, Sway, Audio, QualityDown, QualityUp, VolumeDown, VolumeUp, Fullscreen,
        FollowPlace, SelectPlace=200, SkyChoice=100, QualityChoice=110, HeroChoice=120
    };
    struct Button
    {
        FVector2D A,B;
        int32 Code=0;
        bool Has(FVector2D P)const{return P.X>=A.X&&P.X<B.X&&P.Y>=A.Y&&P.Y<B.Y;}
    };
}
UCLASS()
class ZQVIEW_API APromenadeHUD:public AHUD
{
    GENERATED_BODY()
public:
    APromenadeHUD();
    virtual void DrawHUD() override;
    int32 ActionAt(FVector2D* OutLocation=nullptr) const;
    FVector2D Pointer() const;
    TArray<ZQ::Button> Choices;
    UPROPERTY(Transient) TObjectPtr<UFont> Faces[3];
    FVector2D Origin=FVector2D::ZeroVector;
    float Unit=1.f;
    FVector2D MapCenter=FVector2D::ZeroVector;
    float MapUnit=1.f;
    int32 Hover=0;
    int32 DrawnPage=-1;
    TSharedPtr<FTitleStage> HomeStage;
    int32 HomeFocus=0;
    float HomeLastFrame=-1;
    float HomeHighlight[3]={1,0,0};
    FVector2D HomePointer=FVector2D::ZeroVector;
    FVector2D DesignToMap(FVector2D P)const;
    FVector2D MapToDesign(FVector2D P)const;
};


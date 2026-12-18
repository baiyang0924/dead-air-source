#include "FieldCanvas.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "TextureResource.h"

// Menu-only capture with an isolated show list and lighting channel. Hidden
// whenever the equipment tab is closed. No scene asset or collision is used.
void FFieldGame::ResetInspection(){
    KitTurn={-107.,18.};DragKit=false;KitZoom=1.;
}
void FFieldScene::Inspection(){
    if(!G.ShowKit||G.Page!=shore::Page::Outfit){
        if(DisplayKey>=0){
            for(auto* M:Display)if(M)M->SetVisibility(false);
            for(auto* L:Lamps)if(L)L->SetVisibility(false);
            DisplayKey=-1;
        }
        return;
    }
    const FVector Origin(0.,0.,80000.);
    if(!Studio){
        Showcase=Keep(NewObject<UTextureRenderTarget2D>(&P));
        Showcase->ClearColor=FLinearColor::Black;
        Showcase->InitCustomFormat(1580,796,PF_B8G8R8A8,false);
        Showcase->UpdateResourceImmediate(true);
        Studio=Keep(NewObject<USceneCaptureComponent2D>(&P));
        Studio->bCaptureEveryFrame=false;Studio->bCaptureOnMovement=false;
        Studio->bAlwaysPersistRenderingState=true;
        Studio->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        Studio->CaptureSource=SCS_FinalColorLDR;Studio->TextureTarget=Showcase;
        Studio->MaxViewDistanceOverride=770.f;
        Studio->FOVAngle=34.f;
        Studio->SetAbsolute(true,true,true);
        Studio->RegisterComponent();
        // OnRegister copies the archetype's show flags. Only change these
        // after registration to keep campus-scale illuminance out of the RT.
        auto& Flags=Studio->ShowFlags;
        Flags.SetAtmosphere(false);Flags.SetFog(false);Flags.SetVolumetricFog(false);
        Flags.SetSkyLighting(false);Flags.SetBloom(false);Flags.SetGlobalIllumination(false);
        Flags.SetScreenSpaceReflections(false);Flags.SetLumenReflections(false);
        Flags.SetLumenGlobalIllumination(false);Flags.SetReflectionEnvironment(false);
        Flags.SetMotionBlur(false);Flags.SetTemporalAA(false);
        auto& Post=Studio->PostProcessSettings;
        Post.bOverride_AutoExposureMethod=true;Post.AutoExposureMethod=AEM_Manual;
        Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;Post.AutoExposureApplyPhysicalCameraExposure=false;
        Post.bOverride_AutoExposureBias=true;Post.AutoExposureBias=-1.19f;
        Post.bOverride_VignetteIntensity=true;Post.VignetteIntensity=0.f;
        Studio->PostProcessBlendWeight=1.f;
        const FVector Offsets[]={{-137,-74,123},{-59,128,-62},{76,34,122}};
        const FLinearColor Tint[]={{1,.93f,.82f},{.63f,.86f,1},{.56f,.86f,1}};
        const float Power[]={6.8f,1.91f,10.5f};
        for(int I=0;I<3;++I){
            auto* L=Lamps[I]=Make<UPointLightComponent>();
            L->SetLightingChannels(false,false,true);
            L->SetCastShadows(false);L->SetUseInverseSquaredFalloff(false);
            L->SetAttenuationRadius(395.f);L->SetLightFalloffExponent(1.7f);
            L->SetLightColor(Tint[I]);L->SetIntensity(Power[I]);
            L->SetWorldLocation(Origin+Offsets[I]);
        }
        for(auto& M:Display){
            M=NewMesh(false,false);
            M->SetLightingChannels(false,false,true);
            M->SetVisibleInSceneCaptureOnly(true);M->bVisibleInReflectionCaptures=false;
            M->bVisibleInRealTimeSkyCaptures=false;
            Studio->ShowOnlyComponent(M);
        }
    }
    const auto& K=G.Kit;
    const int ID=K.gun(G.InspectPistol?1:0);
    const bool Long=ID<16;
    int Key=ID+(Long?(K.scope+4*K.mag+16*K.grip+64*K.muzzle)*32:0);
    if(DisplayKey!=Key){
        for(auto* L:Lamps)L->SetVisibility(true);
        const auto Spec=Specs.FindRef(shore::Guns[ID]);
        FBox Box(ForceInit);
        auto Mount=[&](int I,const FString& Name,const FVector& Offset=FVector::ZeroVector,double Tall=1.){
            auto& M=Display[I];SetMesh(M,Name);
            if(Name.IsEmpty()||!M||!M->GetStaticMesh())return;
            M->PrestreamTextures(12.f,true);
            DisplayAt[I]=FTransform(FQuat::Identity,Offset,FVector(1,1,Tall));
            Box+=M->GetStaticMesh()->GetBoundingBox().TransformBy(DisplayAt[I]);
        };
        Mount(0,Firearms[ID][0]);Mount(1,Magazine(ID,K.mag),FVector::ZeroVector,Long&&K.mag==1?1.24:1.);
        Mount(2,Firearms[ID][2]);
        Mount(3,Long?OpticName(ID,K.scope):FString(),shore::Glass(ID,K.scope,Spec));
        Mount(4,Long?TipName(K.muzzle):FString(),Spec.Port+FVector((K.muzzle==2?16.4:6.7)*.45,0,0));
        Mount(5,Long?shore::Firearm::Handle(K.grip):FString(),Spec.Support);
        Centered=Box.GetCenter();
        const FVector Span=Box.GetSize();
        DisplayFit=FMath::Max(Span.X,Span.Z*2.1)*.626/FMath::Tan(FMath::DegreesToRadians(17.));
        DisplayKey=Key;Refine=61;
    }
    bool Changed=!G.KitTurn.Equals(DisplayTurn,.01)||G.KitZoom!=LastZoom;
    if(!Changed&&Refine<=0)return;
    DisplayTurn=G.KitTurn;LastZoom=G.KitZoom;
    if(Changed){
        if(Refine<=0)for(auto* M:Display)if(M&&M->IsVisible())M->PrestreamTextures(12.f,true);
        Refine=FMath::Max(Refine,24);
    }else if(Refine>0){
        --Refine;
        // Wait for the high detail mips without redrawing a static menu
        // every frame. The final capture is retained in the render target.
        if(Refine<57&&Refine!=54&&Refine!=50&&Refine!=45&&Refine!=39&&Refine!=28&&Refine!=18&&Refine!=8&&Refine!=0)return;
    }
    auto R=FRotator(0,DisplayTurn.X,DisplayTurn.Y).Quaternion();
    Studio->SetWorldLocationAndRotation(Origin-FVector(DisplayFit/LastZoom,0,0),FRotator::ZeroRotator);
    FTransform Pivot(R,Origin-R.RotateVector(Centered));
    for(int I=0;I<6;++I)if(Display[I]->IsVisible())Display[I]->SetWorldTransform(DisplayAt[I]*Pivot);
    Studio->CaptureScene();
}

void tideui::View::Exhibit(){
    const auto& Kit=G.Kit;int Weapon=Kit.gun(G.InspectPistol?1:0);
    auto& Spec=tf::arsenal[Weapon];
    Btn(shore::InspectPrimary,593,165,126,41,TEXT("主武器"),!G.InspectPistol,false,17);
    Btn(shore::InspectSecondary,728,165,128,41,TEXT("副武器"),G.InspectPistol,false,17);
    Bar(66,220,790,476,With(Panel,.92f),With(Ink,.96f),false);
    const bool Hover=Hit(shore::InspectArea,66,220,790,476);
    auto* T=G.Scene->Showcase;
    if(T&&T->GetResource()&&G.Scene->DisplayKey>=0){
        Flush();
        FCanvasTileItem Tile(H.Origin+Vec(66,265)*H.Unit,T->GetResource(),Vec(790,398)*H.Unit,FLinearColor::White);
        Tile.BlendMode=SE_BLEND_Additive;Target->DrawItem(Tile);
    }
    Box(66,220,790,476,With(Hover?Ice:White,Hover?.55f:.24f));
    Text(90,255,Spec.name,26,White,Strong);
    Text(92,291,Spec.family,16,Ash);
    Text(701,255,FString::Printf(TEXT("倍率    %.2f ×"),G.KitZoom),17,Ice,Strong);
    Text(91,666,TEXT("拖动旋转    /    滚轮缩放"),16,Hover?Ice:Ash);
    Btn(shore::InspectReset,702,640,134,39,TEXT("复位   R"),false,false,17);
    Text(67,734,FString::Printf(TEXT("弹匣   %d 发      /      换弹   %.2f 秒      /      瞄准   %.2f ×"),
        Kit.capacity(G.InspectPistol),Kit.reloadTime(G.InspectPistol),Kit.magnify(G.InspectPistol)),18,Paper,Strong);
    Text(67,788,TEXT("点选右侧配装可实时查看。按 I 或 ESC 返回出场地图。"),16,Ash);
}

void FFieldGame::InspectCheck(){
    int N=QATime;
    if(N==20){Select(shore::Local);Setup.bots=false;Start();Select(shore::ShowInspect);}
    if(N<25)return;
    int Slot=(N-25)/43,F=(N-25)%43;
    if(Slot<18){
        if(!F){
            InspectPistol=Slot>=16;
            Kit.main=FMath::Min(Slot,15);Kit.role=Kit.main/4;Kit.pistol=Slot%2;
            Kit.scope=(Slot/2)%3;Kit.muzzle=Slot%3;Kit.grip=Slot%3;Kit.mag=(Slot+1)%3;
            ResetInspection();
        }
        if(F==23){
            Expect(Scene->DisplayKey>=0&&Scene->Display[0]->IsVisible()&&Scene->Showcase,TEXT("preview exists"));
            Expect(Scene->Display[0]->GetStaticMesh()==Scene->Model(Scene->Firearms[Slot][0]),TEXT("preview body"));
            Expect(Scene->Display[3]->IsVisible()==(Slot<16),TEXT("preview optic"));
            if(Slot<16&&!Scene->Firearms[Slot][1].IsEmpty()){
                Expect(!Scene->Firearms[Slot][3].IsEmpty(),TEXT("quick mag fitted"));
                if(Kit.mag==2)Expect(Scene->Display[1]->GetStaticMesh()==Scene->Model(Scene->Firearms[Slot][3]),TEXT("preview pull tab"));
            }
            auto* Target=Scene->Showcase->GameThread_GetRenderTargetResource();
            TArray<FColor> Pixels;int Bright=0,Dark=0,Mid=0;
            if(Target&&Target->ReadPixels(Pixels)){
                for(auto Color:Pixels){
                    if(Color.R>250&&Color.B>250)++Bright;
                    else if(Color.R<4&&Color.B<4)++Dark;
                    else ++Mid;
                }
                UE_LOG(LogTemp,Display,TEXT("Inspection %d visible %d black %d white %d fit %.2f"),Slot,Mid,Dark,Bright,Scene->DisplayFit);
            }
            Expect(Mid>18000&&Dark>Pixels.Num()/4&&Bright<Pixels.Num()/16,TEXT("non-blank preview"));
            Record(FString::Printf(TEXT("%02d-inspect"),Slot),true);
        }
        if(F==28){KitTurn={106.,35.};KitZoom=1.18;}
        if(F==38&&(Slot==3||Slot==9||Slot==14))Record(FString::Printf(TEXT("%02d-turned"),Slot),true);
        return;
    }
    if(Slot==18&&F==0)Back();
    if(Slot==18&&F==9){
        Expect(!ShowKit&&Page==shore::Page::Outfit&&Scene->DisplayKey<0&&!Scene->Lamps[0]->IsVisible(),TEXT("inspection closed"));
        for(auto* M:Scene->Display)Expect(!M->IsVisible(),TEXT("hidden in match"));
        Select(shore::Deploy);
    }
    if(Slot==18&&F==40){
        Expect(Me().alive()&&Page==shore::Page::Live,TEXT("deploy after close"));
        Record(TEXT("18-field"),true);QAStage=99;
    }
}

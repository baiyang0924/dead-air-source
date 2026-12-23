#include "NoelCampus.h"
#include "Promenade.h"
#include "FieldScene.h"
#include "ResidenceScene.h"
#include "Places.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"

namespace {
    using PawnZ=APromenadePawn;
    template<typename T> T* Hold(PawnZ& Owner,T* V){
        if(V)Owner.FieldAssets.Add(V);
        return V;
    }
    UMaterialInstanceDynamic* HolidayMaterial(PawnZ& Pawn,const TCHAR* Name){
        const FString Path=FString::Printf(TEXT("/Game/Field/%s.%s"),Name,Name);
        auto* Parent=LoadObject<UMaterialInterface>(nullptr,*Path);
        return Parent?Hold(Pawn,UMaterialInstanceDynamic::Create(Parent,&Pawn)):nullptr;
    }
    FVector Cm(FVector M){return FVector(M.X,-M.Y,M.Z)*100.;}
}
void APromenadePawn::OpenCampus(bool Trail){
    if(!Tide||Tide->InGame||Tide->Page!=shore::Page::Home)return;
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Zhongqiao")),true,
        Christmas?(Trail?TEXT("VisitCampus?Festive?NoelTour"):TEXT("VisitCampus?Festive")):TEXT("VisitCampus?Everyday"));
}
void APromenadePawn::SetChristmas(bool Enabled){
    if(Enabled==Christmas)return;
    // Remove coatings while their old weather definition is still in effect.
    if(Tide&&Tide->Scene)Tide->Scene->Weather(0,0,0,0);
    else if(Light!=0)Environment(0);
    if(Enabled&&!Noel){
        Noel=MakeShared<FNoelCampus>(*this);
        Noel->Build();
    }
    Christmas=Enabled;
    ShowWelcome();
    if(Noel)Noel->Show(Enabled);
    if(Enabled){
        if(Tide&&Tide->Scene)Tide->Scene->Weather(ZQ::Moonlight,ZQ::Moonlight,0,0);
        else {KeepWeather=true;Environment(ZQ::Moonlight);}
    }
}
UStaticMesh* FNoelCampus::Mesh(const FString& Key){
    if(auto** Cached=Library.Find(Key))return *Cached;
    const FString File=FString::Printf(TEXT("/Game/Field/Models/Noel_%s.Noel_%s"),*Key,*Key);
    auto* Item=Hold(P,LoadObject<UStaticMesh>(nullptr,*File));
    if(!Item){++Missing;UE_LOG(LogTemp,Error,TEXT("Christmas model missing: %s"),*File);}
    Library.Add(Key,Item);return Item;
}
void FNoelCampus::Install(UStaticMeshComponent& C,const FString& Key,UMaterialInstanceDynamic* Surface){
    C.SetMobility(EComponentMobility::Movable);
    C.SetAbsolute(true,true,true);
    C.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C.SetGenerateOverlapEvents(false);C.SetCanEverAffectNavigation(false);
    C.SetReceivesDecals(false);C.SetAffectDistanceFieldLighting(false);
    C.bAffectDynamicIndirectLighting=false;
    C.bVisibleInRealTimeSkyCaptures=false;
    C.SetCastShadow(false);
    C.SetStaticMesh(Mesh(Key));if(Surface)C.SetMaterial(0,Surface);
    Parts.Add(&C);
}
UStaticMeshComponent* FNoelCampus::Model(const TCHAR* Key){
    auto* C=Hold(P,NewObject<UStaticMeshComponent>(&P));
    Install(*C,Key,Glass);C->RegisterComponent();
    return C;
}
UPointLightComponent* FNoelCampus::Light(FVector World,float Cd,float Range,float Cull,FLinearColor Colour){
    auto* L=Hold(P,NewObject<UPointLightComponent>(&P));
    L->SetMobility(EComponentMobility::Movable);L->SetAbsolute(true,true,true);
    L->SetWorldLocation(World);L->SetLightColor(Colour);
    L->SetIntensityUnits(ELightUnits::Candelas);
    L->SetIntensity(Cd);L->SetAttenuationRadius(Range*100.f);
    L->SetSourceRadius(FMath::Min(34.f,Range*4.1f));L->SetCastShadows(false);
    L->SetIndirectLightingIntensity(.18f);L->SetVolumetricScatteringIntensity(.19f);
    L->SetMaxDrawDistance(Cull*100.f);L->SetMaxDistanceFadeRange(Cull*25.f);
    L->RegisterComponent();Parts.Add(L);return L;
}
// Keep each set of lights on its own support. A remote collapse or a new
// round must never switch off the other districts.
int FNoelCampus::BlockAt(FVector Where)const{
    if(!P.Tide||!P.Tide->S)return INDEX_NONE;
    const auto X=shore::From(Where);
    const auto& W=P.Tide->S->world;
    float Shortest=400.f;int Block=INDEX_NONE;
    for(int J=1;J<int(W.buildings.size());++J){
        if(!W.scenic(J))continue;
        const auto& B=W.buildings[J];
        const auto D=X-B.center;
        const float U=FMath::Max(0.f,FMath::Abs(D.x)-.5f*B.w);
        const float V=FMath::Max(0.f,FMath::Abs(D.z)-.5f*B.d);
        const float Cost=U*U+V*V+.005f*D.flat2();
        if(Cost<Shortest){Shortest=Cost;Block=J;}
    }
    return Block;
}
void FNoelCampus::UpdateFacade(){
    if(!P.Tide||!P.Tide->S)return;
    const auto& W=P.Tide->S->world;
    const int Fallen=P.Tide->InGame?W.razed:0;
    if(Fallen==LastSweep)return;
    LastSweep=Fallen;
    for(auto& Entry:Facade){
        const bool Remove=Fallen>0&&Entry.House>=0&&Entry.House<int(W.ruins.size())&&W.ruins[Entry.House].gone();
        if(Entry.Component->IsVisible()==Remove)Entry.Component->SetVisibility(!Remove);
    }
}
void FNoelCampus::Build(){
    Sky=HolidayMaterial(P,TEXT("M_NoelSky"));
    Crystal=HolidayMaterial(P,TEXT("M_NoelCrystal"));
    Snow=HolidayMaterial(P,TEXT("M_NoelSnow"));
    Trim=HolidayMaterial(P,TEXT("M_Noel"));
    Wall=P.Tide?HolidayMaterial(P,TEXT("M_NoelFacade")):Trim;
    if(P.Tide&&P.Tide->Scene&&P.Tide->Scene->Damage&&Wall)
        Wall->SetTextureParameterValue(TEXT("FieldAtlas"),P.Tide->Scene->Damage);
    Lift=HolidayMaterial(P,TEXT("M_NoelLift"));
    LiftWall=P.Tide?HolidayMaterial(P,TEXT("M_NoelLiftWall")):Lift;
    if(P.Tide&&P.Tide->Scene&&P.Tide->Scene->Damage&&LiftWall)
        LiftWall->SetTextureParameterValue(TEXT("FieldAtlas"),P.Tide->Scene->Damage);
    Tree=HolidayMaterial(P,TEXT("M_Noel"));
    Glass=HolidayMaterial(P,TEXT("M_Noel"));
    if(!Sky||!Snow||!Trim||!Tree||!Glass||!Crystal||!Wall||!Lift||!LiftWall){++Missing;return;}
    if(P.Tide&&P.Tide->Scene)StandardSnow=P.Tide->Scene->Showers[1];
    if(!FFileHelper::LoadFileToArray(Music,*shore::Data(TEXT("noel.stereo")))||Music.Num()!=32000*4*32){
        ++Missing;Music.Reset();UE_LOG(LogTemp,Error,TEXT("Music box loop unavailable"));
    }
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*shore::Data(TEXT("noel.tsv")))){
        ++Missing;UE_LOG(LogTemp,Error,TEXT("Christmas placement table missing"));return;
    }
    TArray<FString> Winter;
    if(!FFileHelper::LoadFileToStringArray(Winter,*shore::Data(TEXT("village.tsv")))){
        ++Missing;UE_LOG(LogTemp,Error,TEXT("Missing winter streets"));return;
    }
    Lines.Append(MoveTemp(Winter));
    using namespace tf::home;
    struct Batch {
        FString Key,Group;int Cull=0,Block=INDEX_NONE;
        TArray<FTransform> Poses;
    };
    TMap<FString,Batch> Groups;
    const auto Room=FResidenceScene::ModelRoom();
    const auto& H=Room.house();
    const bool Extended=storeys==12;
    const bool CameraRun=FParse::Param(FCommandLine::Get(),TEXT("NoelTake"))&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&FParse::Param(FCommandLine::Get(),TEXT("Unattended"));
    for(const auto& Line:Lines){
        TArray<FString> V;Line.ParseIntoArray(V,TEXT("\t"),false);
        if(V.IsEmpty())continue;
        if(V[0]==TEXT("T")){
            if(V.Num()!=9){++Missing;continue;}
            auto Position=[&](int I){return PawnZ::Site(FCString::Atod(*V[I]),FCString::Atod(*V[I+1]),FCString::Atod(*V[I+2]));};
            Stops.Add({V[1],Position(2),Position(5),FCString::Atof(*V[8])});
            continue;
        }
        const bool IsLamp=V[0]==TEXT("L");
        if((!IsLamp&&V.Num()!=11)||(IsLamp&&V.Num()!=9)){++Missing;continue;}
        const auto& Group=V[1];
        if(Group==TEXT("Delivered")&&CameraRun)continue;
        if(!Extended&&Group==TEXT("Lounge"))continue;
        auto N=[&](int J){return FCString::Atod(*V[J]);};
        FVector Location=PawnZ::Site(N(3),N(4),N(5));
        const bool CentreDoor=!Extended&&Group==TEXT("Court")&&V[2]==TEXT("Door");
        if(!Extended&&(Group==TEXT("Court")||Group==TEXT("Delivered"))){
            // The thirteen-storey shell has a central porch on the same facade.
            // Use the measured width of this house, including the narrower 41.
            for(const auto& House:houses){
                const FVector Origin=shore::Pos(House.at(0,0,0));
                if(FMath::Abs(Location.Y-Origin.Y-1420.)>280.)continue;
                Location.X+=29.08311*100.*House.width;
                if(CentreDoor)Location+=FVector(0.,-49.,18.*House.rise);
                break;
            }
        }
        if(Group==TEXT("Room"))Location=shore::Pos(Room.point(float(N(3)),float(N(4)),float(N(5))));
        if(V[2]==TEXT("Globe")){
            Ball=Location+FVector(0,0,122.*N(7));
            Location=Ball;
        }
        if(Group==TEXT("Lounge"))Location=shore::Pos(H.at(float(N(3))-23.63003f,float(N(4)),levels[0]+float(N(5))));
        const int Block=Group==TEXT("Park")||Group==TEXT("Tree")?INDEX_NONE:BlockAt(Location);
        if(IsLamp){
            auto* L=Light(Location,float(N(6)),float(N(7)),float(N(8)),FLinearColor::FromSRGBColor(FColor::FromHex(V[2])));
            if(Group==TEXT("Tree"))Candles.Emplace(L,float(N(6)));
            if(Group==TEXT("Wall")||Group==TEXT("Room")||Group==TEXT("Lounge")||Group==TEXT("Court")||Group==TEXT("Delivered"))Facade.Add({L,Block});
            continue;
        }
        auto& B=Groups.FindOrAdd(Group+TEXT("/")+V[2]+TEXT("/")+V[10]+TEXT("/")+FString::FromInt(Block));
        B.Block=Block;
        B.Group=Group;B.Key=V[2];B.Cull=int(N(10));
        B.Poses.Emplace(FRotator(0,-N(6),0),Location,FVector(N(7)*(CentreDoor?.915:1.),N(8),N(9)));
    }
    // Balcony LEDs follow the measured floor spacing of the currently installed residence.
    if(Stops.IsEmpty())++Missing;
    for(const auto& House:houses){
        auto& Rail=Groups.FindOrAdd(FString::Printf(TEXT("Balconies%d"),House.number));
        Rail.Key=TEXT("Balcony");Rail.Group=TEXT("Wall");Rail.Cull=163;
        Rail.Block=BlockAt(shore::Pos(House.at(0,0,0)));
        for(int F=2;F<storeys;++F)for(int Side:{-1,1})for(int J=1;J<17;J++){
            if((J+F*3+(Side==1?1:0))%4==2)continue;
            if(!room(Side,J))continue;
            const FVector Origin=shore::Pos(House.at(axis(J)*Side,Side*9.377f,levels[F]));
            Rail.Poses.Emplace(FRotator(0,Side<0?0:180,0),Origin,FVector(House.width,1.,House.rise));
        }
        Windows+=Rail.Poses.Num();
        const int BlockID=Rail.Block;
        TArray<FTransform> Garlands=Rail.Poses;
        auto& Trimmed=Groups.FindOrAdd(FString::Printf(TEXT("Pine%d"),House.number));
        Trimmed.Key=TEXT("Bay");Trimmed.Group=TEXT("Wall");Trimmed.Cull=112;Trimmed.Block=BlockID;
        Trimmed.Poses=MoveTemp(Garlands);
    }
    for(auto& K:Groups){
        auto& B=K.Value;
        auto* C=Hold(P,NewObject<UInstancedStaticMeshComponent>(&P));
        auto* Surface=B.Key==TEXT("Globe")?Crystal:B.Group==TEXT("Tree")?Tree:B.Group==TEXT("Park")?Trim:Wall;
        if(B.Key.StartsWith(TEXT("Float"))){
            Surface=B.Group==TEXT("Park")?Lift:LiftWall;
            C->InstancingRandomSeed=6143+B.Poses.Num();
        }
        Install(*C,B.Key,Surface);
        C->SetCullDistances(B.Cull*78,B.Cull*100);
        C->SetCastShadow(B.Key==TEXT("Fir")||B.Key==TEXT("FirStreet")||B.Key==TEXT("Post")||B.Key==TEXT("Parcel")||B.Key==TEXT("FirFrost")||B.Key==TEXT("Souvenir"));
        C->AddInstances(B.Poses,false,false,false);
        C->RegisterComponent();
        if(B.Group!=TEXT("Park")&&B.Group!=TEXT("Tree"))Facade.Add({C,B.Block});
        Placed+=B.Poses.Num();
    }
    if(!Ball.IsNearlyZero()){
        Drift=Hold(P,NewObject<UInstancedStaticMeshComponent>(&P));
        Install(*Drift,TEXT("Drift"),Trim);Drift->SetCullDistances(514,849);
        Swirl.Init(FTransform(FQuat::Identity,Ball,FVector(.0005)),259);
        Drift->AddInstances(Swirl,false,false,false);
        Drift->RegisterComponent();
        Facade.Add({Drift,BlockAt(Ball)});
    }else ++Missing;
    Sled=Model(TEXT("Sleigh"));Hand=Model(TEXT("Mitten"));Parcel=Model(TEXT("Gift"));
    for(int I=0;I<3;++I){
        Team[I].Body=Model(I==2?TEXT("Guide"):TEXT("Stag"));
        for(int K=0;K<4;++K)Team[I].Feet[K]=Model(K<2?TEXT("Fore"):TEXT("Hind"));
    }
    for(auto& Line:Tack)for(auto& Segment:Line)Segment=Model(TEXT("Cable"));
    Trail=Hold(P,NewObject<UInstancedStaticMeshComponent>(&P));
    Install(*Trail,TEXT("Dust"),Glass);
    Glitter.Init(FTransform::Identity,541);
    Trail->AddInstances(Glitter,false,false,false);Trail->RegisterComponent();
    if(CameraRun){
        Sparks=Hold(P,NewObject<UInstancedStaticMeshComponent>(&P));
        Install(*Sparks,TEXT("Dust"),Glass);
        Stardust.Init(FTransform::Identity,156);
        Sparks->AddInstances(Stardust,false,false,false);Sparks->RegisterComponent();
        PackageLamp=Light(FVector::ZeroVector,44.f,3.5f,100.f,FLinearColor(1.f,.718f,.421f));
        Parcel->SetCastShadow(true);
    }
    Porch=Light(FVector::ZeroVector,162,6,175,FLinearColor(1.f,.64f,.34f));
    Starboard=Light(FVector::ZeroVector,129,5,178,FLinearColor(.55f,.81f,1.f));
    UE_LOG(LogTemp,Display,TEXT("Christmas campus: %d meshes, %d placements, %d balcony strings, %d missing"),Library.Num(),Placed,Windows,Missing);
    PrepareTake();
}
void FNoelCampus::Show(bool Visible){
    Start=P.Age;TitleStart=-1.;On=Visible;LastSweep=0;LightStart=-1.;
    if(Visible&&MusicLevel<.003f)MusicCursor=0;
    for(auto* C:Parts)if(C)C->SetVisibility(Visible);
    if(Parcel)Parcel->SetVisibility(false);
    if(P.Snowfall&&P.Tide&&P.Tide->Scene&&Snow&&StandardSnow){
        UMaterialInstanceDynamic* Material=Visible?Snow:StandardSnow;
        P.Tide->Scene->Showers[1]=Material;
        P.Snowfall->SetMaterial(0,Material);
    }
    if(Visible)Tick();
}
void FNoelCampus::Night(float Seconds,float Angle,float Elevation,float Size,float Azimuth,float Intensity){
    if(!Sky||!Trim||!Tree||!Glass||!Snow)return;
    SnowGlobe(Seconds);
    Sky->SetScalarParameterValue(TEXT("Seconds"),Seconds);
    Sky->SetVectorParameterValue(TEXT("MoonVector"),FLinearColor(FMath::Sin(Angle)*FMath::Cos(Elevation),FMath::Cos(Angle)*FMath::Cos(Elevation),FMath::Sin(Elevation)));
    Sky->SetScalarParameterValue(TEXT("MoonRadius"),Size);
    Sky->SetScalarParameterValue(TEXT("Azimuth"),Azimuth);
    Sky->SetScalarParameterValue(TEXT("Aurora"),Intensity);
    for(auto* C:{Trim,Tree,Glass,Snow})C->SetScalarParameterValue(TEXT("Seconds"),Seconds);
    if(Wall&&Wall!=Trim)Wall->SetScalarParameterValue(TEXT("Seconds"),Seconds);
    if(Lift)Lift->SetScalarParameterValue(TEXT("Seconds"),Seconds);
    if(LiftWall&&LiftWall!=Lift)LiftWall->SetScalarParameterValue(TEXT("Seconds"),Seconds);
}
FString FNoelCampus::TrailLabel() const{
    if(!Stops.IsValidIndex(TrailIndex)||FVector::DistSquared(TrailOrigin,P.GetActorLocation())>360000.)return FString();
    return FString::Printf(TEXT("%02d / %02d   %s"),TrailIndex+1,Stops.Num(),*Stops[TrailIndex].Name);
}
void FNoelCampus::TrailStep(int Step){
    if(P.Tide||!On||Stops.IsEmpty())return;
    if(P.Guiding)P.EndGuide(false);
    if(Riding)Dismount();
    P.KeepWeather=true;
    if(P.Light!=ZQ::Moonlight)P.Environment(ZQ::Moonlight);
    if(TrailIndex<0&&Step<0)TrailIndex=0;
    TrailIndex=(TrailIndex+Stops.Num()+Step)%Stops.Num();
    const auto& Mark=Stops[TrailIndex];
    TrailOrigin=Mark.Eye;
    P.CurrentSpot=-1;
    P.GoTo(Mark.Eye,Mark.Look,ViewAngle(Mark.Fov),true);
    P.NoticeUntil=0;P.HintUntil=P.Age+4.5f;
}
void FNoelCampus::AtDoor(){
    if(!P.Residence||!P.Residence->Ready||P.Tide)return;
    const auto R=FResidenceScene::ModelRoom();
    const auto Eye=shore::Pos(R.point(-.91f,-1.611f)+tf::UP*1.67f);
    const auto Target=shore::Pos(R.point(-.124f,.036f,1.578f));
    P.GoTo(Eye,Target,96.f,false);P.LastCheckpoint=Eye;
    P.Toast(TEXT("44 号楼    E 开关门    F9 雪景球    F5 圣诞树    J 乘雪橇    F10 游戏首页"),7.5f);
}
// Preserve the vertical framing of postcards on displays wider than 16:9.
float FNoelCampus::ViewAngle(float Nominal)const{
    int32 W=0,H=0;
    if(auto* PC=Cast<APlayerController>(P.GetController()))PC->GetViewportSize(W,H);
    if(H<=0||W*9<=H*16)return Nominal;
    const double Half=FMath::DegreesToRadians(double(Nominal)*.5);
    return float(FMath::RadiansToDegrees(2.*FMath::Atan(FMath::Tan(Half)*double(W)*9./(16.*H))));
}
void FNoelCampus::InspectGift(){
    if(!Drift||P.Tide)return;
    const FVector Eye=Ball+FVector(46.5,-6.62,5.39);
    P.GoTo(Eye,Ball-FVector(0,0,1.46),ViewAngle(70),true);
    P.Toast(TEXT("44 号楼的圣诞礼物    F6 回到门口    J 乘雪橇    H 隐藏界面"),4.3f);
}
void FNoelCampus::SnowGlobe(double T){
    if(!Drift||!Drift->IsVisible()||FVector::DistSquared(P.GetActorLocation(),Ball)>9.e5)return;
    for(int I=0;I<Swirl.Num();++I){
        const double A=FMath::Frac(I*.618033988);
        const double Rad=FMath::Sqrt(FMath::Frac((I+2)*.45162351))*.916;
        const double Phase=I*28.365+T*(.39+.71*A)+.174*sin(I*.692+T*2.741);
        const double Age=FMath::Frac(.3719672*I+T*(.139+.186*A));
        const double Height=sqrt(.935-Rad*Rad);
        const double Z=FMath::Lerp(Height,-FMath::Min(.587,Height),Age);
        const FVector Shift=FVector(cos(Phase)*Rad,sin(Phase)*Rad,Z)*11.294;
        const double Size=(.00054+A*.00098)*FMath::SmoothStep(0.,.14,Age)*(1.-FMath::SmoothStep(.87,1.,Age));
        Swirl[I]=FTransform(FQuat::Identity,Ball+Shift,FVector(FMath::Max(.00002,Size)));
    }
    Drift->BatchUpdateInstancesTransforms(0,Swirl,false,true,true);
}
void FNoelCampus::SnowLight(float Level){
    if(!Snow||FMath::IsNearlyEqual(LastEV,Level))return;
    LastEV=Level;
    Snow->SetVectorParameterValue(TEXT("Reflectance"),FMath::Lerp(
        FLinearColor(198.f,243.f,298.f),FLinearColor(6720.f,7430.f,7900.f),Level));
}
void FNoelCampus::LightTree(float Height){
    if(!Tree||FMath::IsNearlyEqual(LastLevel,double(Height)))return;
    LastLevel=Height;Tree->SetScalarParameterValue(TEXT("Kindle"),Height);
    for(auto& LightPair:Candles){
        auto* L=LightPair.Key;const float Z=float(L->GetComponentLocation().Z)*.01f;
        L->SetIntensity(LightPair.Value*FMath::SmoothStep(Z-.8f,Z+.66f,Height));
    }
}
void FNoelCampus::Post(FVector Point,FRotator Rotation,double Size,double Seconds){
    if(!Parcel||!Sparks||!PackageLamp)return;
    if(Parcel->IsVisible()!=(Size>.001)||Sparks->IsVisible()!=(Size>.001)){
        Parcel->SetVisibility(Size>.001);Sparks->SetVisibility(Size>.001);PackageLamp->SetVisibility(Size>.001);
    }
    if(Size>.001){
        const FVector Pivot(0,0,52.*Size);
        const FVector Where=Cm(Point)+Pivot-Rotation.RotateVector(Pivot);
        Parcel->SetWorldTransform(FTransform(Rotation,Where,FVector(Size)));
        const double InAir=FMath::SmoothStep(.074,2.88,Point.Z);
        PackageLamp->SetWorldLocation(Cm(Point+FVector(-.423,-1.17,1.571)*Size));
        PackageLamp->SetIntensity(float((37.+67.*InAir)*Size*Size));
        for(int J=0;J<Stardust.Num();++J){
            const double R=FMath::Frac(J*.68372);
            const double Age=FMath::Frac(Seconds*(.621+.461*R)+J*.53479);
            const double A=Seconds*2.56+J*16.337+2.51*Age;
            const double Dist=.73+.139*R+Age*(.156+.744*InAir)*R;
            const double Z=.084+Age*(.73+3.336*InAir)+R*.531;
            const double SizeNow=.001+(.002+.018*R)*sin(UE_DOUBLE_PI*Age)*
                (.426+InAir*.577)*(.574+.426*sin(J*21.369+Seconds*9.339));
            const FVector X=Point+FVector(Dist*cos(A)-Age*Age*InAir,Dist*sin(A),Z)*Size;
            const double Dot=Size*SizeNow;
            Stardust[J]=FTransform(FQuat::Identity,Cm(X),FVector(Dot,Dot,Dot*(1.+InAir)));
        }
        Sparks->BatchUpdateInstancesTransforms(0,Stardust,false,true,true);
    }
}
void FNoelCampus::Flight(double Seconds,FVector Centre,double Heading,double Slope,double Bank,double Size){
    if(!Sled)return;
    const bool Fly=Size>.001;
    if(Fly!=Sled->IsVisible()){
        Sled->SetVisibility(Fly);Hand->SetVisibility(Fly);Trail->SetVisibility(Fly);
        Porch->SetVisibility(Fly);Starboard->SetVisibility(Fly);
        for(auto& AnimalRig:Team){
            AnimalRig.Body->SetVisibility(Fly);
            for(auto* Foot:AnimalRig.Feet)Foot->SetVisibility(Fly);
        }
        for(auto& Line:Tack)for(auto* Part:Line)Part->SetVisibility(Fly);
    }
    if(!Fly)return;
    const FTransform Frame(FRotator(Slope,-Heading,Bank),Cm(Centre),FVector(Size));
    auto World=[&](FVector Pos){return Frame.TransformPosition(Cm(Pos));};
    auto Set=[&](UStaticMeshComponent* C,FVector Pos,FRotator R=FRotator::ZeroRotator){
        C->SetWorldTransform(FTransform(R,Cm(Pos))*Frame);
    };
    const double T=Seconds;
    Set(Sled,FVector::ZeroVector);
    Set(Hand,FVector(.089,-.438,1.764),FRotator(22.*sin(5.73*T),-7.,4.6*cos(2.68*T)));
    Porch->SetWorldLocation(World({1.664,-1.43,2.618}));
    Porch->SetIntensity(float(162.*Size*Size));
    Starboard->SetIntensity(float(129.*Size*Size));
    Starboard->SetWorldLocation(World({4.637,1.89,2.506}));
    FVector Hitch[3];
    for(int J=0;J<3;++J){
        const double Phase=T*8.9+.91*J;
        const double Swing=sin(Phase);
        const FVector Origin((J==2?6.849:3.776)+.072*cos(Phase),J==2?0.:J==0?-.791:.791,.475+.086*Swing+.087*J);
        const FRotator Tilt(4.*cos(Phase),1.9*sin(T*1.83+J),-2.4*Swing);
        const FTransform Body(Tilt,Cm(Origin));
        Set(Team[J].Body,Origin,Tilt);
        Hitch[J]=Origin+FVector(.203,0,1.316);
        for(int K=0;K<4;++K){
            const bool Fore=K<2;
            const double Side=K%2?1.:-1.;
            const double Step=Phase+Side*.65;
            const double Angle=(Fore?23.:-25.)+(Fore?31.:-29.)*sin(Step+(Fore?0.:1.32));
            const FVector Hip(Fore?.476:-.453,Side*.166,1.176);
            Team[J].Feet[K]->SetWorldTransform(FTransform(FRotator(Angle,0,0),Cm(Hip))*Body*Frame);
        }
    }
    for(int I=0;I<2;++I){
        const double S=2.*I-1.;
        const FVector Knots[]={FVector(.98,.35,1.844),Hitch[I]+FVector(0,.337*S,0),Hitch[2]+FVector(0,.297*S,.05)};
        for(int K=0;K<10;++K){
            auto Vertex=[&](double V){
                const int Segment=K/5;
                FVector Q=FMath::Lerp(Knots[Segment],Knots[Segment+1],V);
                Q.Z-=V*(1.-V)*(.95+.083*cos(Seconds*4.62+I));
                return World(Q);
            };
            const FVector A=Vertex((K%5)*.2),B=Vertex(((K%5)+1)*.2),D=B-A;
            Tack[I][K]->SetWorldTransform(FTransform(D.Rotation(),A,FVector(D.Size()*.01,Size,Size)));
        }
    }
    for(int J=0;J<Glitter.Num();++J){
        const double R=FMath::Frac((J+1)*.618033989);
        const double Age=FMath::Frac(T*(.55+.132*R)+J*.241708);
        const double A=J*11.879+T*1.71;
        const bool Line=J%5<=1;
        const double Width=(J%2?1.:-1.)*(.676+Age*.196+.36*sin(Age*9.45-Seconds*1.7))+
            sin(A)*Age*Age*(Line?.21:1.85);
        const double Z=.142+cos(A)*Age*(Line?.11:1.045)-.746*Age*Age+.17*sin(Age*13.21+T*1.93);
        const double Radius=Size*(.012+.047*R)*sqrt(1.-Age)*(.69+.31*sin(A+T*7.2));
        Glitter[J]=FTransform(Frame.GetRotation(),World({-1.378-13.2*Age,Width,Z}),FVector(Radius*(Line?2.38:1.),Radius,Radius));
    }
    Trail->BatchUpdateInstancesTransforms(0,Glitter,false,true,true);
}
void FNoelCampus::Tick(){
    if(!On||!Sled||Cues.Num())return;
    const bool Home=P.Tide&&P.Tide->Page==shore::Page::Home&&!P.Tide->InGame;
    const double Sec=P.Age-Start;
    if(Home&&TitleStart<0.)TitleStart=Sec;
    if(!Home)TitleStart=-1.;
    Night(float(Sec),Home?.034f:.181f,Home?.488f:.401f,Home?.042f:.047f,Home?.12f:0.f,1.18f);
    UpdateFacade();
    if(LightStart>=0.){
        const double Ignition=P.Age-LightStart;
        LightTree(float(-.3+19.42*FMath::SmoothStep(0.,2.38,Ignition)));
        if(Ignition>=2.38)LightStart=-1.;
    }
    if(Riding)return;
    if(Home){
        const double A=(Sec-TitleStart)*.112-.122;
        const double C=cos(A),S=sin(A);
        Flight(Sec,{-17.+72.*S,172.8-46.*C,47.1-21.7*C+.46*sin(3.*A)},
            FMath::RadiansToDegrees(atan2(46.*S,72.*C)),1.4+11.5*S,-4.6,1.46);
    }else{
        // Sweep over the lawn and the clock before circling the lake and residences.
        const double A=Sec*.091-1.98;
        const double C=cos(A),S=sin(A);
        Flight(Sec,{94.+227.*C,224.+151.*S,62.5+16.*S+6.*sin(3.*A)},FMath::RadiansToDegrees(atan2(151.*C,-227.*S)),5.6*cos(2.*A),-4.82,2.45);
    }
}

// A stereo music box lives at the big tree and at the model on the desk.
// It is silent in matches. Keep an envelope across scene switches so an
// interrupted phrase never produces a speaker click.
void FNoelCampus::Mix(int16* Data,int Count){
    if(!Music.Num())return;
    float Level=0.f;
    if(On&&P.Ambience){
        if(!P.Tide){
            const FVector Here=P.GetActorLocation();
            const double TreeDistance=FVector::Distance(Here,Cm({0.,108.,2.}));
            const double DeskDistance=FVector::Distance(Here,Ball);
            const double Lawn=1.-FMath::SmoothStep(750.,5880.,TreeDistance);
            const double Desk=1.-FMath::SmoothStep(75.,634.,DeskDistance);
            const double NearStop=Stops.IsValidIndex(TrailIndex)?1.-FMath::SmoothStep(150.,1600.,FVector::Dist(Here,TrailOrigin)):0.;
            Level=Riding?.52f:float(FMath::Max(FMath::Max(Lawn,Desk)*.52,NearStop*.31));
        }else if(!P.Tide->InGame&&P.Tide->Page==shore::Page::Home)Level=.49f;
    }
    Level*=FMath::Clamp(P.Volume*.10f,0.f,1.f);
    if(Level<=0.f&&MusicLevel<.0001f){MusicLevel=0.f;return;}
    const int Length=Music.Num()/4;
    const auto* Signal=reinterpret_cast<const int16*>(Music.GetData());
    const float Rate=Level>MusicLevel?.00029f:.000418f;
    for(int I=0;I<Count;++I){
        MusicLevel+=Rate*(Level-MusicLevel);
        for(int K=0;K<2;++K){
            const float V=float(Data[2*I+K])+MusicLevel*float(Signal[2*MusicCursor+K]);
            Data[2*I+K]=int16(FMath::Clamp(V,-32500.f,32500.f));
        }
        if(++MusicCursor>=Length)MusicCursor=0;
    }
}

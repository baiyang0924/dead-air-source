// Preserve the campus material slots and create a separate asset for each
// transient architectural piece. Never save into the source campus package.
void BakeBreakaway(){
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/breakaway.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Run Tools/breakaway.py first"));
    for(auto& Entry:Spec->GetObjectField(TEXT("models"))->Values){
        const FString Key(*Entry.Key);auto Asset=Entry.Value->AsObject();
        if(!Key.StartsWith(TEXT("Break_")))UE_LOG(LogTemp,Fatal,TEXT("Bad moving piece name"));
        FString Source=Asset->GetStringField(TEXT("shell"));
        auto* Original=LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Promenade/Geometry/SM_")+Source+TEXT(".SM_")+Source));
        if(!Original)UE_LOG(LogTemp,Fatal,TEXT("Unknown parent for %s"),*Key);
        MatMap Mats;
        for(const auto& Slot:Asset->GetArrayField(TEXT("materials"))){
            const FString N=Slot->AsString();
            auto* Finish=Original->GetMaterial(FCString::Atoi(*N));
            if(!Finish)UE_LOG(LogTemp,Fatal,TEXT("Missing finish on %s"),*Key);
            Mats.Add(N,Finish);
        }
        BuildMesh(Key,Asset,Mats);
    }
}

// Import the additive art pack without touching any map package.
void BakeCurtain(bool Meshes){
    FString Program;
    if(!FFileHelper::LoadFileToString(Program,*(FPaths::ProjectDir()/TEXT("Source/PromenadeTools/Plume.ush"))))
        UE_LOG(LogTemp,Fatal,TEXT("Missing cloud material source"));
    auto* Field=Meshes?Picture(TEXT("Textures/T_Q_noise"),Root()/TEXT("bake/Q_noise.png"),TEXT("FIELD")):
        LoadObject<UTexture2D>(nullptr,TEXT("/Game/Field/Textures/T_Q_noise.T_Q_noise"));
    if(!Field)UE_LOG(LogTemp,Fatal,TEXT("Bake Curtain first"));
    // The four-channel custom node integrates one ray and carries its coverage
    // in alpha. Stop the ray at scene depth to retain foreground silhouettes.
    FString Fire;
    if(!FFileHelper::LoadFileToString(Fire,*(FPaths::ProjectDir()/TEXT("Source/PromenadeTools/Flare.ush"))))
        UE_LOG(LogTemp,Fatal,TEXT("Missing fire material source"));
    const int32 Header=Program.Find(TEXT("FlowField field;"));
    if(Header<=0)UE_LOG(LogTemp,Fatal,TEXT("Missing turbulence helper"));
    Fire=Program.Left(Header)+Fire;
    auto BuildVolume=[&](const TCHAR* Name,const FString& Source){
    auto* M=NewSurface(Name);
    M->SetShadingModel(MSM_Unlit);M->TwoSided=true;M->BlendMode=BLEND_Translucent;
    M->TranslucencyPass=MTP_BeforeDOF;M->bUseTranslucencyVertexFog=false;
    M->bEnableResponsiveAA=false;M->bDisableDepthTest=true;
    Graph G{M};
    auto* D=M->GetEditorOnlyData();
    auto* Tex=G.New<UMaterialExpressionTextureObjectParameter>(-1530,585);
    Tex->ParameterName=TEXT("Turbulence");Tex->Texture=Field;Tex->SamplerType=SAMPLERTYPE_LinearColor;
    auto* Integrate=G.Code(TEXT("Light and scattering"),*Source,CMOT_Float4,-820,0,{
        {TEXT("FieldTex"),Tex},
        {TEXT("Sight"),G.New<UMaterialExpressionCameraVectorWS>(-1460,-550)},
        {TEXT("DepthZ"),G.New<UMaterialExpressionSceneDepth>(-1460,-360)},
        {TEXT("EyeRel"),G.Colour(TEXT("Observer"),FLinearColor(100,0,20),-1470,0)},
        {TEXT("Look"),G.Colour(TEXT("ViewAxis"),FLinearColor(-1,0,0),-1470,175)},
        {TEXT("Stage"),G.Colour(TEXT("Stage"),FLinearColor(2,20,1),-1470,365)},
        {TEXT("SampleCount"),G.Number(TEXT("SampleCount"),60,-1460,690)},
        {TEXT("Variant"),G.Number(TEXT("Variant"),0,-1460,955)}});
    auto* C=G.New<UMaterialExpressionComponentMask>(-535,-95);C->Input.Connect(0,Integrate);
    C->R=C->G=C->B=true;C->A=false;D->EmissiveColor.Connect(0,C);
    auto* A=G.New<UMaterialExpressionComponentMask>(-535,185);A->Input.Connect(0,Integrate);
    A->R=A->G=A->B=false;A->A=true;D->Opacity.Connect(0,A);
    M->PostEditChange();Save(M);
    };
    BuildVolume(TEXT("M_Pillar"),Program);BuildVolume(TEXT("M_Flare"),Fire);
    if(!Meshes)return;
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/curtain.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Run Tools/curtain.py first"));
    TexMap Maps;MatMap Mats;
    auto* Master=LoadObject<UMaterial>(nullptr,TEXT("/Game/Field/M_Field.M_Field"));
    if(!Master)UE_LOG(LogTemp,Fatal,TEXT("Missing actor material"));
    for(auto& Entry:Spec->GetObjectField(TEXT("textures"))->Values){
        const FString Key(*Entry.Key);
        if(!Key.StartsWith(TEXT("T_Q_")))UE_LOG(LogTemp,Fatal,TEXT("Unexpected texture"));
        Maps.Add(Key,Picture(TEXT("Textures/")+Key,Root()/TEXT("bake")/(Key+TEXT(".png")),Entry.Value->AsString()));
    }
    for(auto& Entry:Spec->GetObjectField(TEXT("materials"))->Values){
        const FString Key(*Entry.Key);
        const auto& Values=Entry.Value->AsArray();
        if(!Key.StartsWith(TEXT("I_Q_")))UE_LOG(LogTemp,Fatal,TEXT("Unexpected material"));
        auto* MI=NewObject<UMaterialInstanceConstant>(Pkg(TEXT("Materials/")+Key),FName(*Key),RF_Public|RF_Standalone);
        MI->SetParentEditorOnly(Master,false);
        const TCHAR* Names[]={TEXT("Weave"),TEXT("Grain"),TEXT("ORM")};
        for(int N=0;N<3;N++)MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(Names[N]),Maps.FindChecked(Values[N]->AsString()));
        MI->PostEditChange();Save(MI);Mats.Add(Key,MI);
    }
    for(auto& Entry:Spec->GetObjectField(TEXT("models"))->Values)
        BuildMesh(FString(*Entry.Key),Entry.Value->AsObject(),Mats);
}

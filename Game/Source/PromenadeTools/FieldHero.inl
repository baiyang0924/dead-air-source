// The micro tile follows the authored UVs and uses hardware mip filtering.
// The distant rig shares the animation clips and skips the extra hardware.
void BakeHero(){
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/hero.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Run Tools/hero.py first"));
    TexMap Textures;MatMap Mats;
    for(auto& Entry:Spec->GetObjectField(TEXT("textures"))->Values){
        const FString Key(*Entry.Key);
        if(Key.StartsWith(TEXT("T_H_")))
            Textures.Add(Key,Picture(TEXT("Textures/")+Key,Root()/TEXT("bake")/(Key+TEXT(".png")),Entry.Value->AsString()));
    }
    auto* Master=NewSurface(TEXT("M_Kit"));
    Master->SetUsageByFlag(MATUSAGE_SkeletalMesh,true);Master->TwoSided=true;
    auto* D=Master->GetEditorOnlyData();
    Graph G{Master};
    auto* A=G.Pic(TEXT("Weave"),Textures.FindChecked(TEXT("T_H_Webbing_D")),SAMPLERTYPE_Color,-1400,-800);
    auto* N=G.Pic(TEXT("Grain"),Textures.FindChecked(TEXT("T_H_Webbing_N")),SAMPLERTYPE_Normal,-1400,-360);
    auto* P=G.Pic(TEXT("ORM"),Textures.FindChecked(TEXT("T_H_Webbing_P")),SAMPLERTYPE_Masks,-1390,180);
    auto* Coord=G.Mul(G.New<UMaterialExpressionTextureCoordinate>(-2080,765),G.Number(TEXT("Repeat"),7.f,-2070,944),-1780,772);
    auto* T=G.Pic(TEXT("Micro"),Textures.FindChecked(TEXT("T_H_Micro")),SAMPLERTYPE_Masks,-1420,688,Coord);
    auto* Tint=G.Colour(TEXT("Tint"),FLinearColor::White,-1010,-984);
    auto* Surface=G.Colour(TEXT("Response"),FLinearColor(0,0,1),-975,410);
    auto* Reflect=G.New<UMaterialExpressionReflectionVectorWS>(-977,-605);
    auto* Eye=G.New<UMaterialExpressionCameraVectorWS>(-970,-470);
    D->BaseColor.Connect(0,G.Code(TEXT("Surface and visor"),TEXT(R"(
        float grain=MicroMap.z-.5;
        float stitch=MicroMap.y-.5;
        float3 col=saturate(Albedo*Team*(1.+grain*.21+stitch*Kind.x*.55)*Kind.z);
        if(Kind.y>.5){
            float3 r=normalize(Reflection);
            float facing=sqrt(saturate(.5+.5*dot(r,normalize(Sight))));
            float rim=pow(1.-facing,3.);
            float h=r.z+grain*.002;
            float horizon=smoothstep(-.086,.159,h);
            float3 low=float3(.015,.023,.026);
            float3 sky=lerp(float3(.084,.154,.183),float3(.026,.052,.063),smoothstep(.06,.91,h));
            float3 layer=lerp(low,sky,horizon);
            float peak=pow(saturate(dot(r,normalize(float3(.62,-.62,.49)))),27.);
            float fill=pow(saturate(dot(r,normalize(float3(.71,.49,.47)))),71.);
            float3 coating=lerp(float3(.029,.073,.078),float3(.138,.081,.056),smoothstep(.14,.67,1.-facing));
            float glint=exp2(-abs(h-.138)*21.)+.44*exp2(-abs(h-.183)*40.);
            col=layer+coating*(glint+rim*3.4)+peak*float3(.17,.31,.36)+fill*float3(.49,.218,.061);
        }
        return saturate(col);
    )"),CMOT_Float3,-403,-756,{{TEXT("Albedo"),A},{TEXT("Team"),Tint},{TEXT("MicroMap"),T},
        {TEXT("Kind"),Surface},{TEXT("Reflection"),Reflect},{TEXT("Sight"),Eye}}));
    D->Normal.Connect(0,G.Code(TEXT("Woven fibres and paint"),TEXT(R"(
        float3 n=MapN;
        float2 gain=lerp((Tile.zy-.5)*.115,(Tile.xy-.5)*.64,Kind.x);
        n.xy+=gain*(1.-Kind.y);
        return normalize(n);
    )"),CMOT_Float3,-410,-221,{{TEXT("MapN"),N},{TEXT("Tile"),T},{TEXT("Kind"),Surface}}));
    D->Roughness.Connect(0,G.Code(TEXT("Fabric and metal"),TEXT(R"(
        float rough=lerp(clamp(Masks.g*.82+.049,.21,.82),clamp(Masks.g+.025,.53,.96),Kind.x);
        float scuff=(Fine.b-.5)*.16;
        return lerp(saturate(rough+scuff),.165+scuff*.071,Kind.y);
    )"),CMOT_Float1,-381,227,{{TEXT("Masks"),P},{TEXT("Fine"),T},{TEXT("Kind"),Surface}}));
    D->AmbientOcclusion.Connect(1,P);D->Metallic.Connect(3,P);
    D->EmissiveColor.Connect(0,G.Mul(A,G.Number(TEXT("Luminance"),0,-784,801),-452,771));
    Master->PostEditChange();Save(Master);
    for(auto& Entry:Spec->GetObjectField(TEXT("materials"))->Values){
        const FString Key(*Entry.Key);
        if(Key.StartsWith(TEXT("I_Detail_"))){
            FString Path=TEXT("/Game/Field/Materials/")+Key+TEXT(".")+Key;
            auto* Existing=LoadObject<UMaterialInterface>(nullptr,*Path);
            if(!Existing)UE_LOG(LogTemp,Fatal,TEXT("Missing finish %s"),*Key);
            Mats.Add(Key,Existing);continue;
        }
        const auto& Channels=Entry.Value->AsArray();
        auto* MI=NewObject<UMaterialInstanceConstant>(Pkg(TEXT("Materials/")+Key),FName(*Key),RF_Public|RF_Standalone);
        MI->SetParentEditorOnly(Master,false);
        const TCHAR* Names[]={TEXT("Weave"),TEXT("Grain"),TEXT("ORM")};
        for(int I=0;I<3;++I){
            FString Channel=Channels[I]->AsString();
            auto* Texture=Textures.FindRef(Channel);
            if(!Texture){
                Texture=LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/Field/Textures/")+Channel+TEXT(".")+Channel));
                if(!Texture)UE_LOG(LogTemp,Fatal,TEXT("Unknown kit texture %s"),*Channel);
                Textures.Add(Channel,Texture);
            }
            MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(Names[I]),Texture);
        }
        const bool Woven=Key==TEXT("I_Sleeve")||Key==TEXT("I_H_Strap")||Key==TEXT("I_H_Webbing")||Key==TEXT("I_H_Glove")||
            (Key.StartsWith(TEXT("I_soldier_tac"))&&Key!=TEXT("I_soldier_tac_6"));
        const bool Glass=Key==TEXT("I_H_Glass");
        const bool Accessory=Key.StartsWith(TEXT("I_H_"));
        const float Gain=Key==TEXT("I_Sleeve")?1.57f:Woven?1.19f:Accessory?1.07f:1.11f;
        MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Repeat")),Accessory?2.4f:Woven?12.3f:7.45f);
        MI->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Response")),FLinearColor(Woven?1:0,Glass?1:0,Gain));
        MI->PostEditChange();Save(MI);Mats.Add(Key,MI);
    }
    for(auto& Entry:Spec->GetObjectField(TEXT("models"))->Values)BuildMesh(FString(*Entry.Key),Entry.Value->AsObject(),Mats);
}

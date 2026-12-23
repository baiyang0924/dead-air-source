// All seasonal assets are separate from the original Promenade packages.
static void BorealSky(){
    UTexture2D* Map=Picture(TEXT("Textures/T_Borealis"),Root()/TEXT("bake/Borealis.png"),TEXT("BOREAL"));
    UMaterial* M=NewSurface(TEXT("M_NoelSky"));
    M->TwoSided=true;M->bIsSky=true;M->SetShadingModel(MSM_Unlit);
    Graph G{M};
    auto* T=G.New<UMaterialExpressionTextureObjectParameter>(-1560,-220);
    T->Texture=Map;T->SamplerType=SAMPLERTYPE_Color;T->ParameterName=TEXT("Curtains");
    FString Hlsl;
    const auto File=FPaths::ProjectDir()/TEXT("Source/PromenadeTools/NoelSky.ush");
    if(!FFileHelper::LoadFileToString(Hlsl,*File))UE_LOG(LogTemp,Fatal,TEXT("Aurora shader not found"));
    M->GetEditorOnlyData()->EmissiveColor.Connect(0,G.Code(TEXT("Auroral curtains and moonlight"),*Hlsl,CMOT_Float3,-670,0,{
        {TEXT("Eye"),G.New<UMaterialExpressionCameraVectorWS>(-1540,-390)},
        {TEXT("Tapestry"),T},
        {TEXT("T"),G.Number(TEXT("Seconds"),0.f,-1540,0)},
        {TEXT("Moon"),G.Colour(TEXT("MoonVector"),FLinearColor(.185f,.91f,.4f),-1540,185)},
        {TEXT("Radius"),G.Number(TEXT("MoonRadius"),.052f,-1540,401)},
        {TEXT("Twist"),G.Number(TEXT("Azimuth"),.0f,-1540,580)},
        {TEXT("Strength"),G.Number(TEXT("Aurora"),1.f,-1540,760)},
        {TEXT("SkyGain"),G.Number(TEXT("Nits"),112.f,-1540,940)}
    }));
    M->PostEditChange();Save(M);
}
static UMaterial* HolidayFinish(bool Wall,bool Lift=false){
    auto* M=NewSurface(Lift?(Wall?TEXT("M_NoelLiftWall"):TEXT("M_NoelLift")):(Wall?TEXT("M_NoelFacade"):TEXT("M_Noel")));
    M->TwoSided=true;
    Graph G{M};
    auto* D=M->GetEditorOnlyData();
    auto* C=G.New<UMaterialExpressionVertexColor>(-2370,-1280);
    auto* ST=G.New<UMaterialExpressionTextureCoordinate>(-2300,-910);
    auto* PBR=G.New<UMaterialExpressionTextureCoordinate>(-2320,-630);PBR->CoordinateIndex=1;
    auto* Info=G.New<UMaterialExpressionTextureCoordinate>(-2330,-440);Info->CoordinateIndex=2;
    auto* WS=G.New<UMaterialExpressionWorldPosition>(-2380,275);
    auto* AO=G.Mul(C,G.Value(1.f,-2080,-1460),-1820,-1460,4);
    auto* Dye=G.Code(TEXT("Enamel, fir and brushed velvet"),TEXT(R"(
        float3 col=pow(max(float3(.009,.009,.009),rgb),2.2);
        float2 p=coord*52.;
        float keep=1.-smoothstep(.14,1.,max(fwidth(p.x),fwidth(p.y)));
        float yarn=sin(p.x*3.14159)*cos(p.y*3.14159);
        float fiber=1.+.078*keep*yarn*smoothstep(.38,.82,fin.x);
        return saturate(col*fiber*lerp(.21,1.,ao));
    )"),CMOT_Float3,-1390,-1120,{{TEXT("rgb"),C},{TEXT("coord"),ST},{TEXT("fin"),PBR},{TEXT("ao"),AO}});
    D->BaseColor.Connect(0,Dye);D->AmbientOcclusion.Connect(0,AO);
    D->Roughness.Connect(0,G.Code(TEXT("Roughness"),TEXT("return r.x;"),CMOT_Float1,-1000,-923,{{TEXT("r"),PBR}}));
    D->Metallic.Connect(0,G.Code(TEXT("Metalness"),TEXT("return r.y;"),CMOT_Float1,-1000,-751,{{TEXT("r"),PBR}}));
    auto* T=G.Number(TEXT("Seconds"),0.f,-1880,-54);
    if(Lift){
        auto* Seed=G.New<UMaterialExpressionPerInstanceRandom>(-2350,1272);
        M->MaxWorldPositionOffsetDisplacement=14.f;
        D->WorldPositionOffset.Connect(0,G.Code(TEXT("Candlelight on the air"),TEXT(R"(
            float a=seed*201.325;
            float t=seconds*(.77+.39*frac(a))+a;
            float glow=smoothstep(180.,620.,info.y);
            float flick=sin(seconds*9.37+2.*a)+.48*cos(seconds*14.+a);
            return float3(1.38*sin(t*.8)+glow*.55*flick,1.8*cos(t),6.14*sin(t)+1.87*sin(t*1.73)+.69*glow*flick);
        )"),CMOT_Float3,-1280,1352,{{TEXT("seed"),Seed},{TEXT("seconds"),T},{TEXT("info"),Info}}));
    }
    auto* Power=G.Number(TEXT("Power"),1.f,-1880,139);
    auto* Wave=G.Number(TEXT("Kindle"),9999.f,-1880,331);
    auto* Pulse=G.Code(TEXT("Staggered light strings and enamel fill"),TEXT(R"(
        float base=2.4+.6*saturate(pbr.y);
        float e=max(0.,code.y);
        float flicker=1.;
        [branch] if(e>45.){
            float ph=code.x*91.7;
            float shimmer=saturate(sin(t*1.99+ph)*cos(ph*.3+t*1.71));
            flicker=.85+.74*shimmer*shimmer;
            if(code.x>=1.)flicker=1.;
        }
        float gate=smoothstep(-.52,.36,level-world.z*.01);
        return color*(base+power*e*flicker*gate);
    )"),CMOT_Float3,-850,-340,{{TEXT("color"),Dye},{TEXT("pbr"),PBR},{TEXT("code"),Info},{TEXT("t"),T},{TEXT("world"),WS},{TEXT("level"),Wave},{TEXT("power"),Power}});
    D->EmissiveColor.Connect(0,Pulse);
    if(Wall){
        auto* White=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Field/T_Intact.T_Intact"));
        auto* Coord=G.Code(TEXT("Campus cells"),TEXT(R"(
            float3 n=floor((W*float3(.01,-.01,.01)+float3(418.,64.,5.41))*.8+.002);
            return (n.xy+.5+float2(fmod(n.z,8.)*720.,floor(n.z*.125)*512.))/float2(5760.,4096.);
        )"),CMOT_Float2,-2020,921,{{TEXT("W"),WS}});
        auto* Atlas=G.Pic(TEXT("FieldAtlas"),White,SAMPLERTYPE_LinearColor,-1500,921,Coord);
        M->BlendMode=BLEND_Masked;M->OpacityMaskClipValue=.48f;
        D->OpacityMask.Connect(0,G.Code(TEXT("Support"),TEXT("return m.r;"),CMOT_Float1,-810,921,{{TEXT("m"),Atlas}}));
    }
    M->PostEditChange();Save(M);return M;
}
// Thin blown glass. The desk lights are represented by two softbox highlights
// on the curved surface. No scene capture is needed for this small souvenir.
static void DeskGlass(){
    auto* M=NewSurface(TEXT("M_NoelCrystal"));
    M->SetShadingModel(MSM_Unlit);M->BlendMode=BLEND_Translucent;
    M->TwoSided=false;M->TranslucencyPass=MTP_BeforeDOF;
    Graph G{M};
    auto* D=M->GetEditorOnlyData();
    auto* Layer=G.Code(TEXT("Hand-blown desk ornament"),TEXT(R"(
        float3 n=normalize(normal);
        float3 r=reflect(-eye,n);
        float edge=pow(1.-saturate(dot(eye,n)),3.19);
        float3 a=normalize(float3(.39,.876,1.432));
        float3 b=normalize(float3(.672,-.44,.77));
        float3 w=normalize(float3(.049,-.97,.43));
        float shine=.89*pow(saturate(dot(a,r)),142.)+.308*pow(saturate(dot(a,r)),41.);
        shine+=.26*pow(saturate(dot(b,r)),250.);
        float panel=pow(saturate(dot(w,r)),36.);
        panel*=.81+.19*cos(r.x*39.);
        float bulbs=0.;
        [unroll]for(int i=0;i<8;++i){
            float3 l=normalize(float3(.71,.411-.188*i,.396+.11*sin(i*2.18)));
            bulbs+=pow(saturate(dot(r,l)),2180.);
        }
        float hue=saturate(n.z*.86+.37);
        float3 colour=lerp(float3(44.,24.,16.),float3(45.,89.,134.),hue);
        colour+=edge*float3(109.,158.,189.)+shine*float3(365.,301.,239.);
        colour+=bulbs*float3(401.,300.,198.)+panel*float3(105.,167.,228.);
        float opacity=.032+.527*edge+.57*shine+.33*panel+.45*bulbs;
        return float4(colour,saturate(opacity));
    )"),CMOT_Float4,-1024,0,{{TEXT("eye"),G.New<UMaterialExpressionCameraVectorWS>(-1710,-50)},
        {TEXT("normal"),G.New<UMaterialExpressionPixelNormalWS>(-1710,210)}});
    D->EmissiveColor.Connect(0,G.Code(TEXT("Glass reflection"),TEXT("return layer.rgb;"),CMOT_Float3,-521,-61,{{TEXT("layer"),Layer}}));
    D->Opacity.Connect(0,G.Code(TEXT("Rim"),TEXT("return layer.a;"),CMOT_Float1,-521,201,{{TEXT("layer"),Layer}}));
    M->PostEditChange();Save(M);
}
void BakeVillage(){
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/village.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Run Tools/Noel/village.py first"));
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Field/M_Noel.M_Noel"));
    if(!Base)UE_LOG(LogTemp,Fatal,TEXT("Bake Noel before Village"));
    MatMap Mats;Mats.Add(TEXT("Yule"),Base);
    HolidayFinish(false,true);HolidayFinish(true,true);
    for(auto& Entry:Spec->GetObjectField(TEXT("models"))->Values){
        const FString Key(*Entry.Key);
        if(!Key.StartsWith(TEXT("Noel_")))UE_LOG(LogTemp,Fatal,TEXT("Bad village asset key"));
        UE_LOG(LogTemp,Display,TEXT("Baking %s"),*Key);
        BuildMesh(Key,Entry.Value->AsObject(),Mats);
    }
}
void BakeNoel(){
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/noel.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Run Tools/Noel/atelier.py first"));
    BorealSky();Flakes();DeskGlass();
    HolidayFinish(true);
    MatMap Mats;Mats.Add(TEXT("Yule"),HolidayFinish(false));
    for(auto& Entry:Spec->GetObjectField(TEXT("models"))->Values){
        const FString Key(*Entry.Key);
        if(!Key.StartsWith(TEXT("Noel_")))UE_LOG(LogTemp,Fatal,TEXT("Bad holiday asset key"));
        UE_LOG(LogTemp,Display,TEXT("Baking %s"),*Key);
        BuildMesh(Key,Entry.Value->AsObject(),Mats);
    }
}

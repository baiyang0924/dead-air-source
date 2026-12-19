// The insert uses one packed surface for all opaque finishes. Texcoord1
// carries gloss/metal, texcoord2 identifies the grain and the light level.
// The alpha channel stores ambient visibility, baked in room space.
static UMaterial* HomeFinish(UTexture* Grain,UTexture* Print,UTexture* White,bool Clear,bool Mirror=false){
    UMaterial* M=NewSurface(Mirror?TEXT("M_HomeMirror"):Clear?TEXT("M_HomeGlass"):TEXT("M_Home"));
    M->TwoSided=true;
    auto* D=M->GetEditorOnlyData();
    Graph G{M};
    auto* WS=G.New<UMaterialExpressionWorldPosition>(-2700,240);
    WS->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
    auto* Coord=G.Code(TEXT("Shared building grid"),TEXT(
        "float3 p=float3(W.x,-W.y,W.z)*.01;\n"
        "float3 t=(p+float3(418.,64.,5.41))*.8;\n"
        "float3 n=floor(t+.002);\n"
        "return (n.xy+.5+float2(fmod(n.z,8.)*720.,floor(n.z*.125)*512.))/float2(5760.,4096.);"),
        CMOT_Float2,-2400,210,{{TEXT("W"),WS}});
    auto* Atlas=G.Pic(TEXT("FieldAtlas"),White,SAMPLERTYPE_LinearColor,-2100,295,Coord);
    auto* Visible=G.Code(TEXT("Structural state"),TEXT("return step(.48,m.r);"),CMOT_Float1,-1700,285,{{TEXT("m"),Atlas}});
    if(Mirror){
        M->SetShadingModel(MSM_Unlit);
        M->BlendMode=BLEND_Masked;M->OpacityMaskClipValue=.45f;
        D->OpacityMask.Connect(0,Visible);
        auto* Eye=G.New<UMaterialExpressionCameraVectorWS>(-2680,-710);
        auto* Span=G.Number(TEXT("MirrorSpan"),1.2f,-2620,-490);
        auto* Reflection=G.Code(TEXT("Projection onto the reflected frustum"),TEXT(
            "float2 off=float2(sign(v.y)*v.x,v.z);\n"
            "return saturate(.5+.5*off/(max(.001,abs(v.y))*h));"),
            CMOT_Float2,-2230,-752,{{TEXT("v"),Eye},{TEXT("h"),Span}});
        auto* View=G.Pic(TEXT("MirrorView"),White,SAMPLERTYPE_LinearColor,-1770,-730,Reflection);
        auto* Fade=G.Number(TEXT("MirrorOn"),0.f,-1490,-275);
        auto* Fill=G.Number(TEXT("Power"),1.f,-1490,-125);
        D->EmissiveColor.Connect(0,G.Code(TEXT("Silver and edge tint"),TEXT(
            "float3 silver=float3(.82,.89,.88);\n"
            "return silver*lerp(679.*e+float3(0,16,25),max(0.,im.rgb)+28.*e,a);"),
            CMOT_Float3,-1030,-691,{{TEXT("im"),View},{TEXT("a"),Fade},{TEXT("e"),Fill}}));
    }else if(Clear){
        M->BlendMode=BLEND_Translucent;M->TranslucencyLightingMode=TLM_SurfacePerPixelLighting;
        M->TranslucencyPass=MTP_BeforeDOF;
        D->BaseColor.Connect(0,G.Colour(TEXT("Tint"),FLinearColor(.27f,.43f,.48f),-820,-500));
        D->Roughness.Connect(0,G.Value(.16f,-880,-260));
        D->Opacity.Connect(0,G.Mul(Visible,G.Number(TEXT("Opacity"),.096f,-1010,400),-510,290));
    }else{
        M->BlendMode=BLEND_Masked;M->OpacityMaskClipValue=.45f;
        D->OpacityMask.Connect(0,Visible);
        auto* Colour=G.New<UMaterialExpressionVertexColor>(-2760,-1200);
        auto* UV=G.New<UMaterialExpressionTextureCoordinate>(-2700,-1060);
        auto* Finish=G.New<UMaterialExpressionTextureCoordinate>(-2800,-610);Finish->CoordinateIndex=1;
        auto* Sheet=G.New<UMaterialExpressionTextureCoordinate>(-2700,-880);Sheet->CoordinateIndex=2;
        auto* Texture=G.Pic(TEXT("Grain"),Grain,SAMPLERTYPE_Masks,-2300,-1050,UV);
        auto* Labels=G.Pic(TEXT("Lettering"),Print,SAMPLERTYPE_Color,-2110,-1720,UV);
        auto* Groove=G.New<UMaterialExpressionTextureObjectParameter>(-1770,-428);
        Groove->ParameterName=TEXT("Fibre");Groove->Texture=Grain;Groove->SamplerType=SAMPLERTYPE_Masks;
        // Object-space UV derivatives keep the wood pores and the weave
        // stable on grazing angles. Fine detail vanishes naturally with mips.
        D->Normal.Connect(0,G.Code(TEXT("Pores and finish"),TEXT(R"(
            float kind=floor(code.x+.5);
            if(kind<.5||kind>7.5)return float3(0.,0.,1.);
            float2 texel=float2(1./2048.,0.);
            float4 dx=Texture2DSample(fibre,fibreSampler,st+texel.xy)-Texture2DSample(fibre,fibreSampler,st-texel.xy);
            float4 dy=Texture2DSample(fibre,fibreSampler,st+texel.yx)-Texture2DSample(fibre,fibreSampler,st-texel.yx);
            float4 w=kind==1.?float4(.36,0.,0.,0.):kind==2.?float4(0.,.22,0.,0.):
                (kind==3.||kind==7.)?float4(0.,0.,.55,.1):
                kind==6.?float4(0.,.053,0.,.041):float4(0.,0.,0.,.13);
            return normalize(float3(-dot(w,dx),dot(w,dy),1.));
        )"),CMOT_Float3,-900,-570,{{TEXT("code"),Sheet},{TEXT("fibre"),Groove},{TEXT("st"),UV}}));
        auto* Detail=G.Code(TEXT("Timber, stone, textile, plaster and glaze"),TEXT(
            "float k=floor(f.x+.5);float2 p=uv;\n"
            "float m=0.;\n"
            "if(k==1.)m=(d.r-.5)*.87;\n"
            "else if(k==2.)m=(d.g-.5)*.69;\n"
            "else if(k==3.)m=(d.b-.5)*.59;\n"
            "else if(k==4.)m=(d.a-.5)*.25;\n"
            "else if(k==5.)m=pow(saturate(1.-21.*abs(sin(p.x*6.28+sin(p.y*4.+d.a*1.2)*1.1+d.g*.65))),2.)*.83+(d.a-.5)*.7;\n"
            "else if(k==6.)m=(d.g-.5)*.19+(d.a-.5)*.19;\n"
            "else if(k==7.)m=(d.b-.5)*.36+smoothstep(.38,.43,length(frac(p*3.+.5)-.5))*.15;\n"
            "else if(k==8.)m=(.35*sin(p.y*38.)+.4*sin(9.*p.x+p.y*26.)+.3*(d.r-.5))*.44;\n"
            "return m;"),
            CMOT_Float1,-1720,-1210,{{TEXT("f"),Sheet},{TEXT("uv"),UV},{TEXT("d"),G.Mul(Texture,G.Value(1.f,-2350,-760),-2070,-1020,5)}});
        auto* AO=G.Mul(Colour,G.Value(1.f,-2140,-1500),-1930,-1480,4);
        auto* Albedo=G.Code(TEXT("Local occlusion and fibre"),TEXT(
            "float3 rgb=pow(max(float3(.015,.015,.015),c),2.20);\n"
            "if(id.x>8.5)rgb=words.rgb;\n"
            "return saturate(rgb*(1.+detail)*(.34+.66*ao));"),CMOT_Float3,-1330,-1265,
            {{TEXT("c"),Colour},{TEXT("ao"),AO},{TEXT("detail"),Detail},{TEXT("id"),Sheet},{TEXT("words"),Labels}});
        D->BaseColor.Connect(0,Albedo);
        D->AmbientOcclusion.Connect(0,AO);
        D->Roughness.Connect(0,G.Code(TEXT("Finish"),TEXT("return clamp(r.x-m*.25,.045,.97);"),CMOT_Float1,-940,-895,
            {{TEXT("r"),Finish},{TEXT("m"),Detail}}));
        D->Metallic.Connect(0,G.Code(TEXT("Metal"),TEXT("return r.y;"),CMOT_Float1,-930,-760,{{TEXT("r"),Finish}}));
        auto* Fill=G.Number(TEXT("Bounce"),280.f,-1340,-350);
        auto* Light=G.Number(TEXT("Power"),1.f,-1340,-165);
        auto* Glow=G.Code(TEXT("Ceiling lights, task lamps and displays"),TEXT(
            "float3 tint=float3(1.17,1.,.80);\n"
            "return c*(tint*bounce*(.45+.55*ao)*(1.-metal.y*.8)+max(0.,id.y)*power);"),
            CMOT_Float3,-885,-492,{{TEXT("c"),Albedo},{TEXT("bounce"),Fill},{TEXT("id"),Sheet},{TEXT("metal"),Finish},{TEXT("ao"),AO},{TEXT("power"),Light}});
        D->EmissiveColor.Connect(0,Glow);
    }
    M->PostEditChange();Save(M);return M;
}
void BakeResidence(){
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/residence.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Run Tools/residence.py first"));
    auto* Grain=Picture(TEXT("Textures/T_Residence"),Root()/TEXT("bake/T_Residence.png"),TEXT("PBR"));
    auto* Print=Picture(TEXT("Textures/T_HomePrint"),Root()/TEXT("bake/T_HomePrint.png"),TEXT("D"));
    auto* White=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Field/T_Intact.T_Intact"));
    if(!White)UE_LOG(LogTemp,Fatal,TEXT("Missing fallback damage state"));
    MatMap Mats;
    Mats.Add(TEXT("Surface"),HomeFinish(Grain,Print,White,false));
    Mats.Add(TEXT("Pane"),HomeFinish(Grain,Print,White,true));
    Mats.Add(TEXT("Mirror"),HomeFinish(Grain,Print,White,false,true));
    for(auto& Entry:Spec->GetObjectField(TEXT("models"))->Values){
        const FString Key(*Entry.Key);
        auto Model=Entry.Value->AsObject();
        if(!Key.StartsWith(TEXT("Home_")))UE_LOG(LogTemp,Fatal,TEXT("Bad residence asset path"));
        FString Source;
        if(Model->TryGetStringField(TEXT("shell"),Source)){
            FString Path=TEXT("/Game/Promenade/Geometry/SM_")+Source+TEXT(".SM_")+Source;
            auto* Original=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Original||Original->GetStaticMaterials().Num()!=Model->GetArrayField(TEXT("materials")).Num())
                UE_LOG(LogTemp,Fatal,TEXT("Check facade finish table %s"),*Source);
            int I=0;
            for(auto& Slot:Original->GetStaticMaterials())Mats.Add(FString::FromInt(I++),Slot.MaterialInterface);
        }
        UE_LOG(LogTemp,Display,TEXT("Residence module %s"),*Key);
        BuildMesh(Key,Model,Mats);
    }
}

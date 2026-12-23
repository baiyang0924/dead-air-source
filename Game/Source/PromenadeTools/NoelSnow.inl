// Use the ordinary game's shelter map. The flakes are shaded after temporal
// reconstruction, with an explicit soft intersection and subpixel coverage.
static void Flakes(){
    auto* Roof=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Promenade/Scans/T_WeatherRoof.T_WeatherRoof"));
    if(!Roof)UE_LOG(LogTemp,Fatal,TEXT("The campus weather roof is required for snow"));
    auto* M=NewSurface(TEXT("M_NoelSnow"));
    M->SetShadingModel(MSM_Unlit);
    M->BlendMode=BLEND_Translucent;M->TwoSided=true;
    M->MaxWorldPositionOffsetDisplacement=3090.f;
    M->TranslucencyPass=MTP_AfterMotionBlur;
    Graph G{M};
    auto* D=M->GetEditorOnlyData();
    auto* Rand=G.New<UMaterialExpressionPerInstanceRandom>(-2200,-1090);
    auto* Camera=G.New<UMaterialExpressionCameraPositionWS>(-2200,-875);
    auto* Clock=G.Number(TEXT("Seconds"),0.f,-2200,-633);
    auto* Uv=G.New<UMaterialExpressionTextureCoordinate>(-2200,-445);
    auto* Corner=G.New<UMaterialExpressionWorldPosition>(-2200,-258);
    Corner->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
    D->WorldPositionOffset.Connect(0,G.Code(TEXT("Wind over the avenue"),TEXT(R"(
        float3 span=float3(3800.,3800.,2240.);
        float3 rnd=frac(float3(97.467,517.02,827.61)*Seed);
        rnd+=dot(rnd,rnd.yzx+31.16);
        float3 start=frac((rnd.xxy+rnd.yzz)*rnd.zyx)*span;
        float phase=Seed*265.81;
        float3 v=float3(24.+8.*sin(phase),-9.,-49.-73.*frac(Seed*173.29));
        float3 w=start+v*Seconds;
        w.xy+=float2(27.*sin(Seconds*1.63+phase),28.*cos(Seconds*.98+phase));
        float3 pos=(frac((w-eye)/span+.5)-.5)*span;
        float3 right=normalize(float3(-pos.y,pos.x,.0001));
        float3 up=normalize(cross(right,pos));
        float2 q=2.*uv-1.;
        float r=.53+1.78*pow(frac(Seed*9381.09),3.);
        r*=.91+.125*sin(phase+Seconds*2.96);
        float d=length(pos);
        float bokeh=1.-smoothstep(69.,431.,d);
        r+=bokeh*bokeh*2.7;
        // Include a 1px skirt on distant flakes so that coverage falls
        // smoothly when the camera moves across a high contrast background.
        r+=d*.00069;
        return pos+(right*q.x+up*q.y)*r-(corner-eye);
    )"),CMOT_Float3,-1240,-720,{{TEXT("Seed"),Rand},{TEXT("eye"),Camera},{TEXT("Seconds"),Clock},{TEXT("uv"),Uv},{TEXT("corner"),Corner}}));
    auto* WS=G.New<UMaterialExpressionWorldPosition>(-2210,95);
    WS->WorldPositionShaderOffset=WPT_Default;
    auto* Plan=G.Code(TEXT("Campus XY"),TEXT("return saturate(w.xy/102400.+float2(.5,.75));"),
        CMOT_Float2,-1980,95,{{TEXT("w"),WS}});
    auto* Cover=G.Pic(TEXT("Campus roofs"),Roof,SAMPLERTYPE_LinearGrayscale,-1660,157,Plan);
    auto* SceneDepth=G.New<UMaterialExpressionSceneDepth>(-1540,548);
    auto* Depth=G.New<UMaterialExpressionPixelDepth>(-1540,692);
    auto* Amount=G.Number(TEXT("Intensity"),1.f,-1550,864);
    auto* Density=G.Code(TEXT("Shelter, depth and soft focus"),TEXT(R"(
        float3 v=w-eye;
        float d=length(v);
        float h=roof.r>.0001?roof.r*7650.:-10000.;
        float fade=smoothstep(79.,292.,d)*(1.-smoothstep(1050.,1820.,d));
        fade*=1.-smoothstep(855.,1110.,abs(v.z));
        fade*=smoothstep(-8.,10.,w.z-h)*smoothstep(.25,11.,scene-z);
        float2 p=uv*2.-1.;
        float edge=dot(p,p);
        float sharp=smoothstep(110.,350.,d);
        float flake=1.-smoothstep(.026,.939,edge);
        float bokeh=.416*(1.-smoothstep(.52,1.,edge));
        float light=.16+.71*frac(seed*2931.9);
        float k=.53+1.78*pow(frac(seed*9381.09),3.);
        float size=k/(k+d*.00069);
        return fade*light*lerp(bokeh,flake,sharp)*size*size*density;
    )"),CMOT_Float1,-811,298,{{TEXT("w"),WS},{TEXT("eye"),Camera},{TEXT("roof"),Cover},{TEXT("scene"),SceneDepth},{TEXT("z"),Depth},
        {TEXT("uv"),Uv},{TEXT("seed"),Rand},{TEXT("density"),Amount}});
    D->Opacity.Connect(0,Density);
    D->EmissiveColor.Connect(0,G.Colour(TEXT("Reflectance"),FLinearColor(198.f,243.f,298.f),-435,-136));
    M->PostEditChange();Save(M);
}

// Per-instance light chases on suspended LED tubes. Trunk bulbs and window
// lights share the same master, with Meteor left at zero.
if(Kind==TEXT("CampusGlow")){
    M->SetShadingModel(MSM_Unlit);
    M->TwoSided=true;
    auto* Light=G.Expression(TEXT("Falling light"),TEXT(R"SHADER(
float d=(.5-UV.z*.01)-(frac(Seed+Tick*(.26+.21*Seed))*2.-.23);
return LightColor*lerp(1.,.26+1.70*smoothstep(-.66,0.,d)*(1.-smoothstep(0.,.055,d)),Chase);
)SHADER"),CMOT_Float3,-370,0,{
        {TEXT("LightColor"),G.Vector(TEXT("Glow"),FLinearColor(230,142,66),-950,-520)},
        {TEXT("Chase"),G.Scalar(TEXT("Meteor"),0,-950,-230)},
        {TEXT("Seed"),G.Node<UMaterialExpressionPerInstanceRandom>(-950,0)},
        {TEXT("UV"),G.Node<UMaterialExpressionLocalPosition>(-950,180)},
        {TEXT("Tick"),G.Node<UMaterialExpressionTime>(-950,355)}});
    D->EmissiveColor.Connect(0,Light);
    M->PostEditChange();Persist(M,Hash);Parents.Add(Kind,M);return M;
}
if(Kind==TEXT("Flurry")||Kind==TEXT("Shower")){
    const bool Snow=Kind==TEXT("Flurry");
    M->SetShadingModel(MSM_Unlit);
    M->BlendMode=BLEND_Translucent;
    M->MaxWorldPositionOffsetDisplacement=3050.f;
    M->TwoSided=true;
    M->TranslucencyPass=MTP_BeforeDOF;
    auto* Rand=G.Node<UMaterialExpressionPerInstanceRandom>(-1580,195);
    auto* Eye=G.Node<UMaterialExpressionCameraPositionWS>(-1660,-340);
    auto* Pos=G.Node<UMaterialExpressionWorldPosition>(-1700,-835);
    Pos->WorldPositionShaderOffset=WPT_Default;
    auto* Roof=G.RoofHeight(-870,-700,Pos);
    // The component follows the camera for culling. Wrap each trajectory in
    // world space so walking and turning never drag the precipitation along.
    auto* Motion=G.Expression(TEXT("World precipitation field"),TEXT(R"SHADER(
float3 span=float3(3800.,3800.,2240.);
float3 origin=frac(float3(97.467,517.02,827.61)*Seed)*span;
float phase=Seed*265.81, speed=frac(Seed*173.29);
float3 v=lerp(float3(71.,48.,-762.-182.*speed),float3(32.,-9.,-76.-74.*speed),Ice);
float3 offset=origin+v*Tick;
offset.xy+=Ice*float2(47.*sin(Tick*1.57+phase),31.*cos(Tick*1.89+phase));
return (frac((offset-Camera)/span+.5)-.5)*span;
)SHADER"),CMOT_Float3,-570,420,{{TEXT("Seed"),Rand},{TEXT("Camera"),Eye},
        {TEXT("Tick"),G.Node<UMaterialExpressionTime>(-1430,427)},
        {TEXT("Ice"),G.Scalar(TEXT("Snow"),Snow?1.f:0.f,-1240,607)}});
    auto* Alpha=G.Expression(TEXT("Soft edges and overhead shelter"),TEXT(R"SHADER(
float3 delta=PointWS-Camera;
float d=length(delta);
float fade=smoothstep(33.,164.,d)*(1.-smoothstep(1180.,1870.,d));
fade*=1.-smoothstep(820.,1100.,abs(delta.z));
float2 p=UV*2.-1.;
float soft=1.-smoothstep(.23,1.,abs(p.y));
float streak=saturate(1.-abs(p.x))*soft;
float flake=(1.-smoothstep(.08,1.,dot(p,p)))*(.87+.13*cos(7.*p.x+Seed));
return lerp(.73*streak,flake,Ice)*fade*(.47+.53*frac(Seed*269.3))*smoothstep(-9.,19.,PointWS.z-Height);
)SHADER"),CMOT_Float1,-520,-186,{{TEXT("Seed"),Rand},{TEXT("Camera"),Eye},
        {TEXT("PointWS"),Pos},{TEXT("Height"),Roof},{TEXT("UV"),G.TexCoord(1,-1170,-264)},
        {TEXT("Ice"),G.Scalar(TEXT("Snow"),Snow?1.f:0.f,-1060,23)}});
    D->WorldPositionOffset.Connect(0,Motion);
    D->EmissiveColor.Connect(0,G.Vector(TEXT("Reflectance"),Snow?FLinearColor(6720,7430,7900):FLinearColor(3180,3670,4130),-482,-531));
    D->Opacity.Connect(0,Alpha);
    M->PostEditChange();Persist(M,Hash);Parents.Add(Kind,M);return M;
}

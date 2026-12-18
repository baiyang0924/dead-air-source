// Alternate finish masters used only by the film copy of the project.
        if(Kind==TEXT("ModelPlaster") || Kind==TEXT("PanePlaster") || Kind==TEXT("BluePrint")){
            const bool Dark=Kind==TEXT("PanePlaster");
            const bool Cyan=Kind==TEXT("BluePrint");
            auto* Body=G.Vec(Cyan?FLinearColor(.025f,.08f,.107f):Dark?FLinearColor(.36f,.403f,.445f):FLinearColor(.823f,.832f,.818f),-1000,-250);
            D->BaseColor.Connect(0,Body);
            D->Roughness.Connect(0,G.Scalar(TEXT("Diffuse finish"),Dark?.53f:.883f,-410,164));
            D->Specular.Connect(0,G.Scalar(TEXT("Clearcoat level"),.22f,-412,33));
            M->TwoSided=true;
            M->PostEditChange();Persist(M,Hash);Parents.Add(Kind,M);return M;
        }
        if(Kind==TEXT("FallingRain")){
            M->SetShadingModel(MSM_Unlit);
            M->BlendMode=BLEND_Additive;
            M->TwoSided=true;
            M->TranslucencyPass=MTP_BeforeDOF;
            auto* Rand=G.Node<UMaterialExpressionPerInstanceRandom>(-1510,235);
            auto* Travel=G.Expression(TEXT("Slant and terminal speed"),TEXT(R"SHADER(
float a=frac(.4+Seed+Tick*(.441+.133*frac(Seed*539.198)))*18.-9.;
return float3(.42,.74,-7.9)*(a*(100./7.9));
)SHADER"),CMOT_Float3,-550,250,{{TEXT("Seed"),Rand},{TEXT("Tick"),G.Node<UMaterialExpressionTime>(-1340,436)}});
            auto* Trail=G.Expression(TEXT("Defocused shutter trace"),TEXT(R"SHADER(
float2 t=2.*Texel-1.;
float beam=saturate(1.-abs(t.x));
float edge=1.-smoothstep(.26,1.,abs(t.y));
float d=length(Eye-Pos)*.01;
float soft=lerp(.13,.76,smoothstep(.31,2.1,d))*(1.-smoothstep(11.,24.,d));
float strength=(.48+.52*frac(Seed*17.56))*(.5+.5*edge)*edge*beam;
return strength*soft;
)SHADER"),CMOT_Float1,-530,-60,{{TEXT("Seed"),Rand},{TEXT("Texel"),G.TexCoord(1,-1510,-269)},
                {TEXT("Eye"),G.Node<UMaterialExpressionCameraPositionWS>(-1500,-486)},{TEXT("Pos"),G.World(-1500,-895)}});
            D->EmissiveColor.Connect(0,G.Mul(G.Vec(FLinearColor(.881f,.938f,1.f),-816,-766),G.Scalar(TEXT("Shine"),1000,-837,-523),-402,-369));
            D->WorldPositionOffset.Connect(0,Travel);
            D->Opacity.Connect(0,G.Mul(Trail,G.Scalar(TEXT("DropAlpha"),.56f,-611,111),-303,-79));
            M->PostEditChange(); Persist(M,Hash);Parents.Add(Kind,M);return M;
        }

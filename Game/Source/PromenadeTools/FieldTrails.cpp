#include "FieldKit.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionDepthFade.h"

namespace FieldKit {
// The ribbon vertices carry a world-space trajectory and a linear colour.
// Draw both surfaces with depth testing so no shot is visible through walls.
void BakeTrails(){
    for(int Kind=0;Kind<2;Kind++){
        const bool Smoke=Kind!=0;
        FString Key=Smoke?TEXT("M_Wake"):TEXT("M_Tracer");
        auto* M=NewObject<UMaterial>(Pkg(Key),FName(*Key),RF_Public|RF_Standalone);
        M->PreEditChange(nullptr);
        M->SetShadingModel(MSM_Unlit);
        M->TwoSided=true;M->bDisableDepthTest=false;
        M->BlendMode=Smoke?BLEND_Translucent:BLEND_Additive;
        M->TranslucencyPass=MTP_BeforeDOF;
        M->bEnableResponsiveAA=!Smoke;
        auto* D=M->GetEditorOnlyData();Graph G{M};
        auto* Color=G.New<UMaterialExpressionVertexColor>(-1320,-170);
        auto* UV=G.New<UMaterialExpressionTextureCoordinate>(-1320,85);
        auto* Intensity=G.Number(TEXT("Intensity"),Smoke?3800.f:96000.f,-1320,-450);
        auto* Shade=G.Mul(Color,Intensity,-915,-375);
        Graph::Expr* Opacity=nullptr;
        if(!Smoke){
            // Positive U runs along a streak. Negative U is a small glint
            // facing the observer, still visible on a head-on trajectory.
            auto* Shape=G.Code(TEXT("Hot centre and soft optical bloom"),TEXT(
                "float spot=uv.x<-.5 ? 1.0:0.0;\n"
                "float d=lerp(uv.y*uv.y,dot(float2(uv.x+2.0,uv.y),float2(uv.x+2.0,uv.y)),spot);\n"
                "float edge=lerp(smoothstep(0.,.19,uv.x)*(1.-smoothstep(.86,1.,uv.x)),1.,spot);\n"
                "return (1.7*exp2(-65.*d)+.47*exp2(-13.*d)+.095*exp2(-4.5*d))*edge*(1.-smoothstep(.7,1.,d));"),
                CMOT_Float1,-887,60,{{TEXT("uv"),UV}});
            D->EmissiveColor.Connect(0,Shade);
            Opacity=G.Mul(Shape,Color,-530,150,0,4);
        }else{
            auto* Shape=G.Code(TEXT("Breaking wake"),TEXT(
                "float x=uv.x;\n"
                "float wind=sin(x*2.8+sin(x*3.4))*.113+sin(x*.87)*.14;\n"
                "float d=uv.y+wind*(1.-uv.y*uv.y);\n"
                "float wisps=.77+.14*sin(x*6.2+d*4.1)+.09*sin(x*14.3-d*8.2+sin(x*2.5));\n"
                "return wisps*exp2(-4.1*d*d)*(1.-smoothstep(.68,1.,abs(d)));"),
                CMOT_Float1,-903,50,{{TEXT("uv"),UV}});
            D->EmissiveColor.Connect(0,Shade);
            Opacity=G.Mul(Shape,Color,-531,140,0,4);
        }
        auto* Fade=G.New<UMaterialExpressionDepthFade>(-328,167);
        Fade->FadeDistanceDefault=Smoke?28:4;Fade->InOpacity.Connect(0,Opacity);
        D->Opacity.Connect(0,Fade);
        M->PostEditChange();Save(M);
    }
}
}

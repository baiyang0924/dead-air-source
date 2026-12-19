#include "FieldKit.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"

namespace FieldKit {
// Colour only. DBuffer retains the original surface relief, lighting and
// wetness. The mask is drawn in the rotating, per-impact decal's local UVs.
void BakeScorch(){
    const FString Key=TEXT("M_Scorch");
    auto* M=NewObject<UMaterial>(Pkg(Key),FName(*Key),RF_Public|RF_Standalone);
    M->PreEditChange(nullptr);
    M->MaterialDomain=MD_DeferredDecal;
    M->BlendMode=BLEND_Translucent;
    M->SetShadingModel(MSM_DefaultLit);
    Graph G{M};auto* D=M->GetEditorOnlyData();
    auto* UV=G.New<UMaterialExpressionTextureCoordinate>(-1300,120);
    auto* Seed=G.Number(TEXT("Variation"),3.5f,-1300,378);
    auto* Shape=G.Code(TEXT("Scattered ash and scorched fragments"),TEXT(R"SCORCH(
        struct Grain {
            float hash(float2 p) {
                float3 v=frac(float3(p.xyx)*float3(.1031,.1030,.0973));
                v+=dot(v,v.yzx+33.33);
                return frac((v.x+v.y)*v.z);
            }
            float n(float2 p) {
                float2 i=floor(p),u=frac(p);
                u=u*u*(3.-2.*u);
                return lerp(lerp(hash(i),hash(i+float2(1,0)),u.x),
                            lerp(hash(i+float2(0,1)),hash(i+1.),u.x),u.y);
            }
        };
        Grain grain;
        float2 p=(uv-.5)*2.;
        float d=max(.001,length(p));
        float2 a=p/d,offset=float2(bias,bias*.68);
        float ragged=grain.n(p*4.3+offset)*.25+grain.n(p*12.5-offset)*.17;
        float bits=grain.n(p*52.+offset);
        float rays=pow(grain.n(a*16.+offset),2.)*.32;
        float r=d-ragged-rays-.14*bits;
        float ash=1.-smoothstep(.13,.55,r);
        float core=1.-smoothstep(.0,.41,d);
        return saturate(ash*(.38+.43*bits)+.38*core)*(1.-smoothstep(.77,.99,d));
    )SCORCH"),CMOT_Float1,-928,125,{{TEXT("uv"),UV},{TEXT("bias"),Seed}});
    auto* Opacity=G.Number(TEXT("ScorchAmount"),.91f,-806,480);
    D->Opacity.Connect(0,G.Mul(Shape,Opacity,-475,179));
    auto* Ash=G.Code(TEXT("Burnt earth"),TEXT("return lerp(float3(.082,.055,.039),float3(.012,.009,.007),density);"),
        CMOT_Float3,-456,-132,{{TEXT("density"),Shape}});
    D->BaseColor.Connect(0,Ash);
    M->PostEditChange();Save(M);
}
}

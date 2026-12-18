if(CoveredInSnow){
    auto* Point=G.World(-3640,3690);
    auto* Up=G.Node<UMaterialExpressionVertexNormalWS>(-2850,3360);
    auto* Roof=G.RoofHeight(-2840,3740,Point);
    auto* DriftUV=G.Expression(TEXT("Wind-combed drifts"),TEXT("return float2(Pos.x+Pos.y*.27,Pos.y*.72-Pos.x*.38)*.00076;"),
        CMOT_Float2,-3310,4080,{{TEXT("Pos"),Point}});
    auto* CrustUV=G.Expression(TEXT("Broken snow edges"),TEXT("return Pos.xy*.00871+Pos.z*.0013;"),
        CMOT_Float2,-3310,4480,{{TEXT("Pos"),Point}});
    auto* Drift=G.Map(TEXT("Drifts"),TEXT("Road_D"),SAMPLERTYPE_Color,-2890,4080,DriftUV);
    auto* Crust=G.Map(TEXT("Ice crust"),TEXT("Tarmac_N"),SAMPLERTYPE_Normal,-2890,4480,CrustUV);
    auto* Deposit=G.Expression(TEXT("Snowfall, slope, wind scour and tyre compaction"),TEXT(R"SHADER(
float3 p=Pos*.01;
float2 v=float2(p.x,-p.y);
float up=lerp(N.z,abs(N.z),Leaf);
float bulk=clamp((Banks.r-.101)*4.,-.36,.72);
float mottling=sin(v.x*.845+v.y*.66+bulk*2.2)*cos(.32*v.x-.53*v.y+sin(.75*v.x));
float lee=-N.y*.053+N.x*.048;
float shelter=1.-smoothstep(.34,1.6,Roof*.01-p.z);
float edge=clamp(Ice.y*.23+bulk*.32+.049*mottling,-.24,.31);
float cling=smoothstep(.23,.72,up+edge+lee);
float boulevard=smoothstep(10.,18.,v.y)*(1.-smoothstep(171.,176.,v.y));
float road=abs(v.x)-21.31+.113*sin(.093*v.y)+.09*cos(.17*v.y+sign(v.x));
float side=abs(road-1.73*sign(road)+.068*sin(.33*v.y+sign(road)*1.8))-.76;
float approach=abs(v.x)-2.42-.18*sin(.19*v.y)-.0016*v.y*v.y;
float tracks=min(abs(side)+4.*(1.-boulevard),
                 abs(abs(approach)-.76)+smoothstep(-9.,-2.,v.y)+1.-smoothstep(-46.,-32.,v.y));
float rolled=smoothstep(-39.,-28.,v.y)*(1.-smoothstep(-16.,-4.,v.y))+boulevard;
float tread=(1.-smoothstep(.027,.245,tracks+edge*.33))*Road*rolled;
float slush=.53+.29*mottling+.18*sin(14.*v.y+3.*Ice.y);
float packing=1.-.32*saturate(bulk+.41)-(.33+.3*slush)*tread;
float mask=smoothstep(.193,.49,LoadDepth+edge-(.072+.088*slush)*tread);
float cover=saturate(mask*cling*shelter);
float shade=clamp(.833+.099*bulk+.036*mottling+.059*Ice.x-.134*tread,.44,.94);
return float3(cover,shade,packing);
)SHADER"),CMOT_Float3,-2160,3840,{
        {TEXT("Pos"),Point},{TEXT("N"),Up},{TEXT("Roof"),Roof},{TEXT("Banks"),Drift},{TEXT("Ice"),Crust},
        {TEXT("Leaf"),G.Scalar(TEXT("Snow on leaves"),Leafy?1.f:0.f,-2770,4770)},
        {TEXT("LoadDepth"),G.Scalar(TEXT("Snow load"),.56f,-2770,4910)},
        {TEXT("Road"),G.Scalar(TEXT("Tyre paths"),0.f,-2770,5060)}});
    auto* Layer=G.Expression(TEXT("Exposed fraction"),TEXT("return Snowfall.x;"),CMOT_Float1,-1800,3610,{{TEXT("Snowfall"),Deposit}});
    auto* Powder=G.Expression(TEXT("Compacted ice and fresh powder"),TEXT("return Cover.y*lerp(float3(.71,.814,.903),float3(.971,.991,1.),Cover.z);"),
        CMOT_Float3,-1790,3830,{{TEXT("Cover"),Deposit}});
    Base=G.Lerp(Base,Powder,Layer,-1440,3810);
    auto* SnowRoughness=G.Expression(TEXT("Powder roughness"),TEXT("return .425+.465*Cover.z;"),CMOT_Float1,-1780,4050,{{TEXT("Cover"),Deposit}});
    Rough=G.Lerp(Rough,SnowRoughness,Layer,-1440,4010);
    Metal=G.Lerp(Metal,G.Scalar(TEXT("Ice metal"),0.f,-1750,4260),Layer,-1440,4250);
    Specular=G.Lerp(Specular,G.Scalar(TEXT("Snow reflectance"),.27f,-1750,4460),Layer,-1440,4460);
    if(Relief){
        auto* Dust=G.Expression(TEXT("Fine snow settling in crevices"),TEXT("return normalize(float3(Grain.xy*.17+Old.xy*.14,1.));"),
            CMOT_Float3,-1760,4650,{{TEXT("Grain"),Crust},{TEXT("Old"),Relief}});
        D->Normal.Connect(0,G.Lerp(Relief,Dust,Layer,-1440,4650));
    }
}

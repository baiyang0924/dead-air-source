// Keep the surveyed UV direction of paving joints. Break long repetitions
// with a weathered macro layer and a close, independently scaled aggregate.
auto* SoilPos=G.World(-3250,-1515);
auto* Local=G.Expression(TEXT("Mineral grain / 77cm"),TEXT("return Pos.xy*.012973;"),
    CMOT_Float2,-2990,-1380,{{TEXT("Pos"),SoilPos}});
auto* Broad=G.Expression(TEXT("Silts / 17m"),TEXT("return float2(.82*Pos.x+.57*Pos.y,.82*Pos.y-.57*Pos.x)*.000584;"),
    CMOT_Float2,-2990,-1790,{{TEXT("Pos"),SoilPos}});
auto* Grain=G.Map(TEXT("Aggregate"),TEXT("Tarmac_D"),SAMPLERTYPE_Color,-2690,-1390,Local);
auto* Pebble=G.Map(TEXT("Aggregate relief"),TEXT("Tarmac_N"),SAMPLERTYPE_Normal,-2670,-892,Local);
auto* Large=G.Map(TEXT("Deposits"),TEXT("Road_D"),SAMPLERTYPE_Color,-2660,-1780,Broad);
auto* Fine=G.Expression(TEXT("Fines, dust and contact wear"),TEXT(R"SHADER(
float2 p=Pos.xy*.01;
float coverage=1.-smoothstep(.009,.055,length(fwidth(p)));
float grit=clamp((Detail.r-.058)*18.,-.78,1.)*coverage;
float tide=clamp((Silt.r-.102)*5.,-.42,.62);
float gritMask=saturate(.85-3.*length(Bump.xy));
float deposit=sin(p.x*.232+p.y*.367+1.9*tide)*sin(p.x*.508-p.y*.116+tide);
float seam=saturate(1.-AO.r)*.65;
float wear=clamp(.113*deposit+.30*tide+.19*grit-.242*seam,-.29,.37);
return float3(1.+wear*Weight, (grit*.047+seam*.11+tide*.203)*Weight, (.12+.19*gritMask)*coverage*Weight);
)SHADER"),CMOT_Float3,-2240,-1430,{{TEXT("Detail"),Grain},{TEXT("Silt"),Large},{TEXT("Bump"),Normal},
    {TEXT("Weight"),G.Scalar(TEXT("Wear"),1.f,-2480,-1160)},{TEXT("AO"),ARM},{TEXT("Pos"),SoilPos}});
auto* Deposits=G.Expression(TEXT("Warm deposits"),TEXT("return lerp(float3(1.,1.,1.),float3(1.1,.952,.81),Shade.x-1.)*Shade.x;"),
    CMOT_Float3,-1980,-1440,{{TEXT("Shade"),Fine}});
Base=G.Mul(Base,Deposits,-1410,-1440);
Rough=G.Sum(Rough,G.Expression(TEXT("Dry grain"),TEXT("return Mask.y;"),CMOT_Float1,-1930,-1200,{{TEXT("Mask"),Fine}}),-520,470);
Relief=G.Expression(TEXT("Close mineral detail"),TEXT("return normalize(float3(Main.xy+Amount.z*Grit.xy, max(.16,Main.z)));"),
    CMOT_Float3,-530,939,{{TEXT("Main"),Relief},{TEXT("Grit"),Pebble},{TEXT("Amount"),Fine}});
// Camphor leaves collect in the 17.615 / 25.025 m gutters, with a few on
// the adjacent stone path. World anchoring keeps each leaf where it was
// when rain falls or snow covers the road.
if(Kind!=TEXT("Sward")){
    Base=G.Expression(TEXT("Leaves and sediment at the avenue kerbs"),TEXT(R"SHADER(
float2 p=Pos.xy*float2(.01,-.01);
float edge=min(abs(abs(p.x)-17.615),abs(abs(p.x)-25.025));
float footprint=max(.0003,length(fwidth(p)));
float3 color=Ground;
[branch] if(edge<4.6 && p.y>12. && p.y<175. && abs(Pos.z)<13.){
    float lane=smoothstep(12.,17.,p.y)*(1.-smoothstep(166.,175.,p.y));
    float sediment=exp2(-edge*11.)*(.24+.25*saturate(Grain.r*7.));
    color*=1.-lane*sediment*float3(.71,.83,.957);
    float focusFade=1.-smoothstep(.013,.058,footprint);
    [branch] if(focusFade>.001){
        float2 q=p*4.28;
        float2 key=floor(q);
        float3 h=frac(key.xyx*float3(.1031,.11369,.13787));
        h+=dot(h,h.yzx+33.33);
        h=frac((h.xxy+h.yzz)*h.zyx);
        float2 center=.27+.46*h.xy;
        float2 pt=(frac(q)-center)/4.28;
        float margin=min(abs(abs(p.x-pt.x)-17.615),abs(abs(p.x-pt.x)-25.025));
        float count=.44*exp2(-margin*4.3)+.104*exp2(-margin*1.044)+.017;
        float angle=h.y*38.39+h.x*12.92;
        float2 dir=float2(cos(angle),sin(angle));
        float span=.027+.028*frac(h.y*29.7+h.x);
        float x=dot(pt,dir)/span;
        float y=(dot(pt,float2(-dir.y,dir.x))/span-.135*x*x);
        float width=(1.-abs(x)*(.48+.52*abs(x)))*(.334+.124*frac(h.x*14.3));
        float d=(abs(y)-width)*span;
        float aa=min(.012,footprint*.53);
        float active=lane*focusFade*step(h.z,count);
        float leaf=active*(1.-smoothstep(-aa,aa,d));
        float vein=1.-smoothstep(.0004,.0012+aa,abs(y)*span);
        float3 pigment=lerp(float3(.044,.038,.013),float3(.207,.089,.024),frac(h.x*19.+h.y*23.));
        pigment*=.76+.29*smoothstep(-.041,.041,y)+.27*vein;
        color*=1.-.33*active*(1.-smoothstep(-.006,.008,d));
        color=lerp(color,pigment,leaf);
    }
}
return color;
)SHADER"),CMOT_Float3,-1050,-1380,{{TEXT("Pos"),SoilPos},{TEXT("Ground"),Base},{TEXT("Grain"),Grain}});
}

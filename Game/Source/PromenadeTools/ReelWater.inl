        if(Kind==TEXT("StormRoad")){
            auto* World=G.World(-2330,-2180);
            auto* MaskRoof=G.RoofHeight(-2170,-3100,World);
            auto* Facing=G.Node<UMaterialExpressionVertexNormalWS>(-2030,-2850);
            auto* Exposure=G.Expression(TEXT("Roof shadows and rain on slopes"),TEXT(R"SHADER(
float sky=1.-smoothstep(37.,133.,Roof-Pos.z);
return sky*smoothstep(.08,.58,Up.z);
)SHADER"),CMOT_Float1,-1790,-2820,{{TEXT("Pos"),World},{TEXT("Up"),Facing},{TEXT("Roof"),MaskRoof}});
            auto* Film=G.Expression(TEXT("Rain pools, road camber, capillary waves"),TEXT(R"SHADER(
struct RainMath {
 float hash(float2 p){
    float3 h=frac(float3(p.xyx)*float3(.1031,.1073,.0973));
    h+=dot(h,h.yzx+33.33);return frac((h.x+h.y)*h.z);
 }
 float n(float2 pos){
    float2 i=floor(pos),uv=frac(pos);uv=uv*uv*(3.-2.*uv);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),uv.x),lerp(hash(i+float2(0,1)),hash(i+1.),uv.x),uv.y);
 }
 float2 rings(float2 pt,float time,float scale,float rate){
    float2 p=pt*scale;
    float2 cell=floor(p),uv=frac(p),sum=0.;
    [unroll] for(int ix=-1;ix<=1;++ix){
        [unroll] for(int iy=-1;iy<=1;++iy){
            float2 c=float2(ix,iy),key=cell+c;
            float a=hash(key+3.321);
            float2 delta=(uv-c-float2(hash(key+.682),hash(key-.771)))/scale;
            float d=length(delta)+1e-4;
            float age=frac(a+time*(.61+.67*hash(key+31.53))*rate);
            float rad=.182*age*(1.31-.31*age);
            float off=d-rad;
            float envelope=smoothstep(.0,.044,age)*(1.-age)*sqrt(1.-age);
            float crest=cos(off*216.)*exp2(-3380.*off*off);
            crest-=.39*cos((off+.027)*233.)*exp2(-2137.*(off+.027)*(off+.027));
            sum+=envelope*crest*(delta/d);
        }
    }
    return sum;
 }
};
RainMath rain;
float2 p=Position.xy*.01;
float r=length(Camera-Position)*.01;
float2 q=float2(.68*p.x-.73*p.y,.73*p.x+.68*p.y);
q+=.12*float2(rain.n(q*2.61),rain.n(p*2.81-3.));
float bed=.50*rain.n(q*.466+2.57)+.275*rain.n(p*1.07-.613)+.113*rain.n(q*3.41)+.069*rain.n(p*7.56)+.037*rain.n(q*22.64)+.013*rain.n(p*52.);
float gutter=1.-smoothstep(.9,3.08,abs(abs(p.x)-23.52));
float wheel=smoothstep(.32,.97,abs(abs(p.x)-21.1))*(1.-smoothstep(1.55,2.16,abs(abs(p.x)-21.1)));
float broadpool=.067*(1.-smoothstep(3.6,10.,abs(p.x)));
float cobble=clamp(length(Stone.xy)*.057,0.,.045);
float pool=smoothstep(.45,.55,bed+gutter*.043+wheel*.036+broadpool+cobble);
pool*=Access*Capacity*smoothstep(.958,.998,Up.z);
float2 slope=.00188*float2(sin(2.94*p.x+.13*Tick+sin(p.y*2.41)),sin(2.64*q.y-.49*Tick));
slope+=.00066*float2(sin(10.2*q.x+14.1*q.y),cos(23.86*q.y));
[branch] if(pool>.001 && r<24. && RainAmount>.001){
   float2 wave=rain.rings(q,Tick,3.36,2.2);
   wave+=.56*rain.rings(p+263.453,Tick,4.83,2.84);
   slope+=.094*wave*(1.-smoothstep(6.,24.,r))*RainAmount;
}
return float3(slope,pool);
)SHADER"),CMOT_Float3,-1359,-2100,{{TEXT("Camera"),G.Node<UMaterialExpressionCameraPositionWS>(-1840,-2400)},
                    {TEXT("Position"),World},{TEXT("Tick"),G.Node<UMaterialExpressionTime>(-1840,-1975)},
                    {TEXT("Capacity"),G.Scalar(TEXT("Pooling"),1.f,-1840,-1820)},
                    {TEXT("Up"),Facing},{TEXT("Access"),Exposure},{TEXT("Stone"),Relief},
                    {TEXT("RainAmount"),G.Scalar(TEXT("Drops"),1.f,-1852,-1520)}});
            auto* Pool=G.Expression(TEXT("Thickness"),TEXT("return FlowMask.z;"),CMOT_Float1,-974,-2088,{{TEXT("FlowMask"),Film}});
            auto* Rich=G.Expression(TEXT("Wet microrelief"),TEXT("return normalize(float3(lerp(Rock.xy*lerp(1.,.59,Access),Wave.xy+.007*Rock.xy,Wave.z),1.));"),
                    CMOT_Float3,-948,-2642,{{TEXT("Wave"),Film},{TEXT("Rock"),Relief},{TEXT("Access"),Exposure}});
            D->Normal.Connect(0,Rich);
            auto* Splashes=G.Expression(TEXT("Flecks of sky catching a rim"),TEXT(R"SHADER(
float m=smoothstep(.0026,.041,length(Wave.xy))*Wave.z;
float l=saturate(.38+Wave.y*14.);
return m*(.27+l)*float3(272.,308.,354.);
)SHADER"),CMOT_Float3,-442,-911,{{TEXT("Wave"),Film}});
            D->EmissiveColor.Connect(0,Splashes);
            auto* Damp=G.Lerp(G.Scalar(TEXT("Damp"),.564f,-873,-1700),G.Scalar(TEXT("Pool"),.231f,-873,-1560),Pool,-622,-1611);
            Base=G.Lerp(Base,G.Mul(Base,Damp,-442,-1341),Exposure,-277,-1200);
            auto* Gloss=G.Lerp(G.Scale(Rough,.499f,-896,845),G.Scalar(TEXT("Water gloss"),.043f,-861,1045),Pool,-622,842);
            Rough=G.Lerp(Rough,Gloss,Exposure,-305,843);
            Metal=G.Lerp(Metal,G.Scalar(TEXT("Water metal"),0.f,-874,1208),Pool,-577,1228);
            Specular=G.Lerp(Specular,G.Scalar(TEXT("Specular water"),.435f,-826,1908),Pool,-448,1860);
        }

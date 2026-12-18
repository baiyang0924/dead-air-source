#include "BuildKit.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionPanner.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionSaturate.h"
#include "Materials/MaterialExpressionMin.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionCameraPositionWS.h"
#include "AssetCompilingManager.h"
#include "Materials/MaterialExpressionPerInstanceRandom.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace ZQBake
{
UTexture* FKit::Texture(const FString& Key)
{
    if(auto** Old=Textures.Find(Key))return *Old;
    const FString Path=Asset(TEXT("Scans/T_")+Key);
    const FJson Meta=Spec->GetObjectField(TEXT("textures"))->GetObjectField(Key);
    const FString Hash=TEXT("S4-")+S(Meta,TEXT("hash"));
    UTexture* Value=nullptr;
    if(!FreshArt && CanLoad(Path,Hash))Value=LoadObject<UTexture>(nullptr,*WithSuffix(Path));
    if(!Value)
    {
        const FString Filename=Root/S(Meta,TEXT("file"));
        UE_LOG(LogTemp,Display,TEXT("ZQ scan %s"),*Key);
        FImage Img;
        if(!FImageUtils::LoadImage(*Filename,Img))
            UE_LOG(LogTemp,Fatal,TEXT("ZQ cannot read image %s"),*Filename);
        UPackage* Package=CreatePackage(*Path);Package->FullyLoad();
        Value=FImageUtils::CreateTexture(ETextureClass::TwoD,Img,Package,Leaf(Path),RF_Public|RF_Standalone,false);
        if(Value==nullptr)UE_LOG(LogTemp,Fatal,TEXT("ZQ cannot create texture %s"),*Key);
        Value->SRGB=Key.EndsWith(TEXT("_D"));
        Value->CompressionSettings=Value->SRGB?TC_Default:TC_Masks;
        Value->LODGroup=TEXTUREGROUP_World;
        Value->NeverStream=false;
        if(Key.EndsWith(TEXT("_N"))){
            Value->CompressionSettings=TC_Normalmap;
            Value->LODGroup=TEXTUREGROUP_WorldNormalMap;
        }
        if(Key.EndsWith(TEXT("_H"))){
            Value->CompressionSettings=TC_HDR_Compressed;
            Value->LODGroup=TEXTUREGROUP_Skybox;
            Value->SRGB=false;
            Value->NeverStream=true;
        }
        Value->MipGenSettings=Value->SRGB?TMGS_Sharpen2:TMGS_FromTextureGroup;
        Value->PostEditChange();
        FAssetCompilingManager::Get().FinishAllCompilation();
        Persist(Value,Hash);
    }else { Hold(Value);Reused++; }
    Textures.Add(Key,Value);
    return Value;
}

#include "ExposureAtlas.inl"
struct FGraph
{
    using X=UMaterialExpression;
    UMaterial* M;
    FKit* Kit;
    template<class T>T* Node(int32 XPos,int32 YPos)
    {
        auto* Expr=NewObject<T>(M);
        Expr->MaterialExpressionEditorX=XPos;Expr->MaterialExpressionEditorY=YPos;
        M->GetExpressionCollection().AddExpression(Expr);
        return Expr;
    }
    X* Vec(FLinearColor C,int A,int B)
    {auto* E=Node<UMaterialExpressionConstant3Vector>(A,B);E->Constant=C;return E;}
    X* Scalar(FName Name,float Value,int A,int B)
    {auto* E=Node<UMaterialExpressionScalarParameter>(A,B);E->ParameterName=Name;E->DefaultValue=Value;return E;}
    X* Vector(FName Name,FLinearColor Value,int A,int B)
    {auto* E=Node<UMaterialExpressionVectorParameter>(A,B);E->ParameterName=Name;E->DefaultValue=Value;return E;}
    X* Map(FName Name,const FString& Key,EMaterialSamplerType Type,int A,int B,X* Coord=nullptr)
    {
        auto* E=Node<UMaterialExpressionTextureSampleParameter2D>(A,B);
        E->ParameterName=Name; E->Texture=Kit->Texture(Key); E->SamplerType=Type;
        E->SamplerSource=SSM_Wrap_WorldGroupSettings;
        if(Coord)E->Coordinates.Connect(0,Coord);
        return E;
    }
    X* Mul(X* P,X* Q,int A,int B,int I=0)
    {auto* E=Node<UMaterialExpressionMultiply>(A,B);E->A.Connect(I,P);E->B.Connect(0,Q);return E;}
    X* Scale(X* P,float V,int A,int B,int I=0)
    {auto* E=Node<UMaterialExpressionMultiply>(A,B);E->A.Connect(I,P);E->ConstB=V;return E;}
    X* Bias(X* P,float V,int A,int B,int I=0)
    {auto* E=Node<UMaterialExpressionAdd>(A,B);E->A.Connect(I,P);E->ConstB=V;return E;}
    X* Sum(X* P,X* Q,int A,int B)
    {auto* E=Node<UMaterialExpressionAdd>(A,B);E->A.Connect(0,P);E->B.Connect(0,Q);return E;}
    X* Lerp(X* P,X* Q,X* T,int A,int B)
    {auto* E=Node<UMaterialExpressionLinearInterpolate>(A,B);E->A.Connect(0,P);E->B.Connect(0,Q);E->Alpha.Connect(0,T);return E;}
    X* TexCoord(float ScaleV,int A,int B)
    {auto* E=Node<UMaterialExpressionTextureCoordinate>(A,B);E->UTiling=E->VTiling=ScaleV;return E;}
    X* World(int A,int B)
    {
        auto* E=Node<UMaterialExpressionWorldPosition>(A,B);
        E->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
        return E;
    }
    X* Expression(const TCHAR* Name,const TCHAR* Hlsl, ECustomMaterialOutputType Type,int A,int B,std::initializer_list<TPair<FName,X*>> Ports)
    {
        auto* C=Node<UMaterialExpressionCustom>(A,B);
        C->Description=Name;C->Code=Hlsl;C->OutputType=Type;C->Inputs.Reset();
        for(const auto& Port:Ports){
            auto& I=C->Inputs.AddDefaulted_GetRef();
            I.InputName=Port.Key;
            I.Input.Connect(0,Port.Value);
        }
        return C;
    }
    X* RoofHeight(int A,int B,X* Position)
    {
        auto* UV=Expression(TEXT("Campus XY"),TEXT("return saturate(Pos.xy/102400.+float2(.5,.75));"),
            CMOT_Float2,A-545,B,{{TEXT("Pos"),Position}});
        auto* Sample=Map(TEXT("Weather roof"),TEXT("WeatherRoof"),SAMPLERTYPE_LinearGrayscale,A-300,B,UV);
        return Expression(TEXT("Shelter height (cm)"),TEXT("return Cover.r>.0001?Cover.r*7650.:-10000.;"),
            CMOT_Float1,A,B,{{TEXT("Cover"),Sample}});
    }
    X* Flow(float Fx,float Fy,float T,int A,int B)
    {
        auto* E=Node<UMaterialExpressionPanner>(A,B);E->SpeedX=Fx;E->SpeedY=Fy;
        E->Coordinate.Connect(0,TexCoord(T,A-230,B));
        return E;
    }
};
static FString FinishVersion(const FString& Type)
{
    if(Type==TEXT("StormRoad"))return TEXT("StormE-");
    if(Type.StartsWith(TEXT("Snow_")))return TEXT("Snow2-")+FinishVersion(Type.RightChop(5));
    if(Type==TEXT("FallingRain")||Type==TEXT("ModelPlaster")||Type==TEXT("BluePrint")||Type==TEXT("PanePlaster"))return TEXT("cin1-");
    if(Type==TEXT("Blades"))return TEXT("09-");
    if(Type==TEXT("Sward")||Type==TEXT("Macadam")||Type==TEXT("Soil")||Type==TEXT("GroundStone"))return TEXT("Terra2-");
    if(Type==TEXT("LotusSilk")||Type==TEXT("LotusBlade"))return TEXT("01-");
    if(Type==TEXT("Floret"))return TEXT("01-");
    if(Type==TEXT("PoolSurface"))return TEXT("02-");
    if(Type==TEXT("Window"))return TEXT("02-");
    if(Type==TEXT("Atmosphere"))return TEXT("14-");
    if(Type==TEXT("Flurry")||Type==TEXT("Shower")||Type==TEXT("CampusGlow"))return TEXT("FX13b-");
    if(Type==TEXT("Glass"))return TEXT("07-");
    if(Type==TEXT("Fabric")||Type==TEXT("Leaves")||Type==TEXT("Spray")||
       Type==TEXT("Glazing")||Type==TEXT("Stone"))return TEXT("08-");
    return TEXT("06-");
}
UMaterial* FKit::Parent(const FString& MasterKind)
{
    if(UMaterial** Val=Parents.Find(MasterKind))return *Val;
    const bool CoveredInSnow=MasterKind.StartsWith(TEXT("Snow_"));
    const FString SurfaceKind=CoveredInSnow?MasterKind.RightChop(5):MasterKind;
    const FString Kind=SurfaceKind==TEXT("GroundStone")?TEXT("Stone"):SurfaceKind;
    const FString Path=Asset(TEXT("Finishes/M_")+MasterKind);
    const FString Hash=FString(TEXT("G"))+FinishVersion(MasterKind)+MasterKind;
    UMaterial* M=nullptr;
    if(!FreshArt && CanLoad(Path,Hash))M=LoadObject<UMaterial>(nullptr,*WithSuffix(Path));
    if(!M)
    {
        UPackage* P=CreatePackage(*Path); P->FullyLoad();
        M=NewObject<UMaterial>(P,*Leaf(Path),RF_Public|RF_Standalone);
        M->PreEditChange(nullptr);
        M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
        if(Kind!=TEXT("Atmosphere")&&Kind!=TEXT("Glass")&&Kind!=TEXT("FallingRain")&&Kind!=TEXT("Shower")&&Kind!=TEXT("Flurry"))M->SetUsageByFlag(MATUSAGE_Nanite,true);
        auto* D=M->GetEditorOnlyData();FGraph G{M,this};
#include "SkyDome.inl"
#include "WeatherFX.inl"
#include "ReelSurface.inl"
        const bool Mask=Kind==TEXT("Spray");
        const bool Botanical=Kind==TEXT("Botanical");
        const bool Lotus=Kind==TEXT("LotusSilk")||Kind==TEXT("LotusBlade");
        const bool Leafy=Lotus || Botanical || Kind==TEXT("Floret") || Kind==TEXT("Leaves") || Mask || Kind==TEXT("Blades");
        const bool Basin=Kind==TEXT("PoolSurface");
        const bool Flow=Kind==TEXT("Water")||Basin;
        const bool Pane=Kind==TEXT("Window");
        const bool Glazing=Kind==TEXT("Glazing")||Pane;
        const bool Course=Kind==TEXT("Macadam")||Kind==TEXT("Sward");
        const bool Mapped=Kind==TEXT("StormRoad")||Kind==TEXT("Terracotta")||Course||Botanical || Kind==TEXT("Stone") || Kind==TEXT("Soil") || Mask || Kind==TEXT("Canopy");
        const bool Soft=Kind==TEXT("Fabric");
        M->TwoSided=Leafy||Soft;
        auto* Base=G.Vector(TEXT("Pigment"),FLinearColor::White,-1640,-570);
        auto* Rough=G.Scalar(TEXT("Roughness"),.7f,-940,220);
        auto* Metal=G.Scalar(TEXT("Metal"),0,-300,56);
        auto* Specular=G.Scalar(TEXT("Specular"),.5f,-300,212);
        auto* Vertex=G.Node<UMaterialExpressionVertexColor>(-1150,-240);
        auto* Strength=Mapped||Flow?G.Scalar(TEXT("Relief"),.7f,-950,910):nullptr;
        FGraph::X* Relief=nullptr;
        if(Mapped){
            auto* Diff=G.Map(TEXT("Surface"),Mask?TEXT("Sprig_D"):TEXT("Stucco_D"),SAMPLERTYPE_Color,-1650,-950);
            auto* Normal=G.Map(TEXT("Normals"),Mask?TEXT("Sprig_N"):TEXT("Stucco_N"),SAMPLERTYPE_Normal,-1330,615);
            auto* ARM=G.Map(TEXT("Packed"),Mask?TEXT("Sprig_P"):TEXT("Stucco_P"),SAMPLERTYPE_Masks,-1330,130);
            if(Kind==TEXT("Terracotta")){
                // The athletic hall uses a uniform pink-brown facing brick. Keep the
                // relief of the brick scan but moderate its repeated sun-faded patches.
                auto* Mean=G.Vec(FLinearColor(.1227869f,.0473105f,.0166361f),-1741,-1239);
                Diff=G.Lerp(Mean,Diff,G.Scalar(TEXT("Brick contrast"),.356f,-1650,-1434),-1380,-911);
            }
            Base=G.Mul(Diff,Base,-1270,-578);
            Rough=G.Mul(G.Bias(G.Scale(ARM,.55f,-900,390,2),.52f,-700,392),Rough,-498,354);
            D->AmbientOcclusion.Connect(1,ARM);
            Relief=G.Lerp(G.Vec(FLinearColor(0,0,1),-950,655),Normal,Strength,-544,700);
            if(Course||Kind==TEXT("Soil")||SurfaceKind==TEXT("GroundStone")||Kind==TEXT("StormRoad")){
#include "GroundFinish.inl"
            }
            D->Normal.Connect(0,Relief);
        }
        if(Kind==TEXT("Stone")||Kind==TEXT("Soil")){
            // Low-frequency rain staining, fine runoff and reduced reflectance close to the ground.
            auto* Dirt=G.Scalar(TEXT("Patina"),.7f,-1890,-1910);
            auto* Weather=G.Expression(TEXT("Mineral and rain variation"),TEXT(R"SHADER(
float3 p=Position*.01;
float2 q=float2(p.x+.816*p.y+.035*p.z,p.z+.141*p.y);
float soil=sin(.514*p.x+.42*p.y+sin(p.z*.789))*sin(.326*p.x-.223*p.y+.712*p.z);
float wash=sin(q.x*14.26+.07*q.y+sin(q.x*7.58))*.26+sin(q.x*4.829+.168*q.y+sin(q.x*.4))*.46+sin(q.x*55.23+.241*q.y)*.16;
float nearfloor=1-smoothstep(.03,.84,p.z);
float streaks=pow(saturate(wash+.283),2.41);
float wide=.56*sin(q.x*1.164+cos(q.y*.87))+.425*sin(p.y*1.128+p.x*.631+sin(p.z*.396));
return 1.0+Strength*(soil*.052+wide*.056-.116*streaks-.134*nearfloor-.027);
)SHADER"),CMOT_Float1,-1473,-1755,{{TEXT("Position"),G.World(-1813,-1710)},{TEXT("Strength"),Dirt}});
            Base=G.Mul(Base,Weather,-741,-853);
        }
        if(Kind==TEXT("Macadam")){
            auto* Tarmac=G.Expression(TEXT("Wheel polish and repaired asphalt"),TEXT(R"SHADER(
float2 p=Position.xy*.01;
p.y=-p.y;
float2 q=p*float2(.13,.084);
float broad=.541*sin(q.x+sin(q.y*.637))+ .307*sin(1.71*q.y+.419*q.x);
float2 v=p*.69;
float mottling=sin(v.x+1.7*v.y+.242*sin(v.y*8.901))*sin(v.y-.763*v.x+sin(v.y*.72));
float approach=1.-smoothstep(26.,29.,abs(p.x));
float boulevard=smoothstep(11.4,17.,p.y)*(1.-smoothstep(170.,176.9,p.y))*approach;
float apron=(1.-smoothstep(-16.6,-4.5,p.y))*smoothstep(-37.,-27.41,p.y)*approach;
float curb=max(0.,1.-smoothstep(2.01,3.81,abs(abs(p.x)-21.337)));
float side=abs(abs(p.x)-21.312+.083*sin(p.y*.25));
float parallel=abs(abs(side-1.78)-.759);
float bend=abs(abs(p.x)-2.504-.171*sin(p.y*.193)-.00161*p.y*p.y);
float pathdist=abs(bend-.768);
float basewear=exp(-parallel*parallel*8.1)*boulevard*curb+exp(-pathdist*pathdist*3.19)*apron;
float grit=.5+.346*sin(p.y*.432+sin(p.x*.68)*.35)+.155*mottling;
float stain=saturate(.45+.44*mottling+.45*broad);
float run=1.-.137*basewear*(.53+grit*.824)-.092*(1.-curb)*boulevard;
float2 tiled=.0232*p+float2(.016,-.523);
float d=abs(frac(tiled.y+.00029*sin(p.x*5.22)+.00016*sin(54.*p.x))-.496)*43.;
float seam=1.-smoothstep(.004,.034,d);
float chips=saturate(mottling+.55*sin(p.x*2.8-.911*p.y));
float patch=1.-smoothstep(.15,.49,abs(p.x+4.747+.097*sin(p.y*2.084)));
float repaired=patch*apron*chips*.139;
float tone=.957+ .087*broad+.057*mottling-.083*stain-.242*seam*chips-repaired;
return (run*tone)*float3(1.+.037*stain,1.+.011*grit,1.-.032*stain);
)SHADER"),CMOT_Float3,-1356,-2143,{{TEXT("Position"),G.World(-1846,-2195)}});
            Base=G.Mul(Base,Tarmac,-772,-1044);
        }
        if(Kind==TEXT("Sward")){
            auto* Lawn=G.Expression(TEXT("Changing grass direction and colour"),TEXT(R"SHADER(
float2 p=Position.xy*.01;
p.y=-p.y;
float wash=sin(.337*p.y+.243*p.x)*sin(.341*p.x-.176*p.y+.52*sin(p.x*.852));
float fine=sin(.894*p.y+.476*p.x+.237*sin(p.x*3.88))*sin(.678*p.x-.774*p.y);
float patches=saturate(.32+.24*wash+.19*fine+.25*cos(1.174*p.x+sin(1.624*p.y))+.115*sin(2.*p.y+sin(p.x*2.432)));
float direction=sin((p.x+.046*sin(p.y*.116))*1.43+.562);
float row=smoothstep(-.12,.12,direction);
float wear=smoothstep(13.61,15.92,abs(p.x))+.24*(1.-smoothstep(.396,1.798,length(float2(p.x,p.y-19.58))));
// Mottling from small changes in ground cover, with screen-space filtering.
float2 m=float2(.792*p.x-.611*p.y,.611*p.x+.792*p.y);
float density=saturate(1.-9.*length(fwidth(m)));
float tufts=(sin(31.21*m.x+1.162*sin(22.4*p.y))*sin(38.16*m.y+sin(16.88*p.x))
          + .721*cos(16.5*p.x-23.38*p.y+1.404*sin(9.931*m.x)))*.091;
float tone=1.001+.087*wash+.05*fine+.038*(row-.5)-.083*wear+tufts*density;
return tone*lerp(float3(.884,1.015,.865),float3(1.324,1.098,.696),patches);
)SHADER"),CMOT_Float3,-1464,-2110,{{TEXT("Position"),G.World(-1883,-2190)}});
            Base=G.Mul(Base,Lawn,-689,-973);
        }
        if(Kind==TEXT("LotusBlade")){
            auto* Ribs=G.Expression(TEXT("Radial venation and waxy margin"),TEXT(R"SHADER(
float u=UV.x;
float v=saturate(UV.y);
float phase=6.2831853*u;
float2 pt=float2(cos(phase),sin(phase))*v;
float pitch=18.*u+.074*sin(7.*phase+v*2.77)+.027*sin(11.*v+phase*2.);
float band=abs(frac(pitch+.5)-.5);
float dv=min(.5,abs(ddx(pitch)) + abs(ddy(pitch)));
float rib=(1.-smoothstep(.012,.039+dv,band))*saturate(1.-3.*dv);
float ridge=pow(max(0.,.52+.48*cos(6.2831853*pitch)),5.);
float secondary=abs(frac(22.*v+band*2.95+.26*sin(phase*11.+v*6.))-.5);
float branches=(1.-smoothstep(.028,.075,secondary))*smoothstep(.013,.11,band)*saturate(1.-dv*9.);
float shade=.86+.16*smoothstep(.06,.9,v)+.079*ridge+.054*sin(9.*pt.x-3.1*pt.y);
float mottles=sin(27.2*pt.x+1.21*cos(15.73*pt.y))*cos(31.39*pt.y-1.69*sin(15.21*pt.x));
float edge=smoothstep(.941,1.,v);
float bud=1.-smoothstep(.004,.094,v);
return (shade+.039*mottles+.062*branches)*float3(.967,1.,.998)+float3(.38,.199,.047)*rib+float3(.43,.29,.069)*bud+float3(.18,.057,-.032)*edge;
)SHADER"),CMOT_Float3,-1150,-1604,{{TEXT("UV"),G.TexCoord(1,-1540,-1622)}});
            Base=G.Mul(Base,Ribs,-617,-832);
        }
        if(Kind==TEXT("LotusSilk")){
            auto* Silk=G.Expression(TEXT("Tepal filaments and carmine tips"),TEXT(R"SHADER(
float x=saturate(UV.x);
float y=2.*UV.y-1.;
float fold=abs(y);
float q=(y+.013*sin(5.6*x+6.*y))*(31.+1.49*sin(4.3*x));
float glint=pow(saturate(.5+.5*cos(q)),8.)*(1.-saturate(fwidth(q)*.481));
float shade=.526+.475*smoothstep(.03,.679,x);
float blush=saturate(.793*pow(x,2.12)+.271*smoothstep(.44,1.,fold)+.062*glint);
float3 color=lerp(float3(1.,.95,.88),float3(1.03,.103,.344),blush);
float gold=1.-smoothstep(.054,.379,x);
float3 edge=lerp(color,float3(1.,.751,.28),gold*.881);
return edge*(shade+.164*glint+.066*cos(y*7.+x*2.71));
)SHADER"),CMOT_Float3,-1082,-1380,{{TEXT("UV"),G.TexCoord(1,-1540,-1340)}});
            Base=G.Mul(Base,Silk,-586,-882);
        }
        if(Kind==TEXT("Floret")){
            auto* Veins=G.Expression(TEXT("Hydrangea petal and capillary fan"),TEXT(R"SHADER(
float radial=saturate(UV.x);
float along=UV.y*2.-1.;
float side=abs(along);
float wave=sin(31.5*side+.672*sin(8.4*radial)+.729*radial);
float vein=1.-smoothstep(.015,.066,side+.015*sin(radial*7.33));
float filaments=pow(saturate(.5+.5*wave),8.)*.176;
float ripple=.031*sin(19.58*radial-1.541*along)+.028*cos(29.*radial+7.*along);
float diffuse=.376+.604*smoothstep(.013,.949,radial)+.137*side;
float faint=(1.-smoothstep(.008,.211,radial))*.307;
float3 edge=lerp(float3(.656,.674,.907),float3(1.113,.994,1.),smoothstep(0.,1.,radial));
return edge*(diffuse+ripple+.204*vein+filaments)+faint*float3(.849,1.19,.78);
)SHADER"),CMOT_Float3,-1009,-1286,{{TEXT("UV"),G.TexCoord(1,-1366,-1456)}});
            Base=G.Mul(Base,Veins,-558,-896);
        }
        if(Leafy||Soft){
            const TCHAR* Cloth=TEXT(R"SHADER(
float u=saturate(Coords.x),v=Coords.y;
float phase=-9.25*u+Seconds*4.35+.0301*Position.y+.19*v;
float gust=.66+.32*sin(Seconds*1.01+v*.74+Position.x*.004);
float wave=sin(phase+v*.581)+.41*sin(2.04*phase-4.1*v)+.17*sin(phase*2.68+v*4.34);
return float3(u*gust*15.7*wave,u*4.88*sin(phase*.826),u*gust*7.64*sin(phase+1.65+.36*v));
)SHADER");
            const TCHAR* Wind=TEXT(R"SHADER(
float3 p=Position*.01;
float k=smoothstep(.043,1.041,p.z);
float amp=.13+smoothstep(.13,5.7,p.z);
float gust=.57+.21*sin(.67*Seconds-dot(p.xy,float2(.226,.184)))+.18*sin(1.054*Seconds+p.y*.36+p.z*.244);
float wind=sin(Seconds*2.15+.39*p.x+.59*p.y+.41*p.z)+.379*sin(Seconds*3.817+dot(p,float3(.877,.547,1.42)));
float flick=sin(5.897*Seconds+dot(p,float3(4.578,2.551,3.447)));
return Movement*(amp*(.91+.09*k))*float3((.38*flick+1.93*wind)*gust,.28*flick+1.34*wind*gust,.3*flick+.33*wind*gust);
)SHADER");
            auto* WS=G.World(-1430,2190);
            auto* T=G.Node<UMaterialExpressionTime>(-1450,2440);
            auto* Offset=Soft?
                G.Expression(TEXT("Fabric fixed at the hoist"),Cloth,CMOT_Float3,-798,2230,{{TEXT("Coords"),G.TexCoord(1,-1411,1938)},{TEXT("Position"),WS},{TEXT("Seconds"),T}}):
                G.Expression(TEXT("Light breeze"),Wind,CMOT_Float3,-798,2230,{{TEXT("Movement"),G.Scalar(TEXT("Movement"),1,-1411,1938)},{TEXT("Position"),WS},{TEXT("Seconds"),T}});
            M->MaxWorldPositionOffsetDisplacement=Soft?29.5f:5.4f;
            if(Kind==TEXT("Blades")){
                // Only the clipped lawn gets shorter in the distance. The same
                // materials are also used on tall ornamental plants elsewhere.
                auto* Turf=G.Node<UMaterialExpressionScalarParameter>(-964,2840);
                Turf->ParameterName=TEXT("Mown turf");
                Turf->DefaultValue=0.f;
                Turf->bUseCustomPrimitiveData=true;
                Turf->PrimitiveDataIndex=0;
                Offset=G.Expression(TEXT("Distant lawn fades into cut grass"),TEXT(R"SHADER(
float2 p=Position.xy*.01;
float ripple=sin(2.197*p.x+1.822*p.y)*sin(5.61*p.x-2.192*p.y);
float distanceM=length(ViewOrigin-Position)*.01;
float blend=Clipped*smoothstep(9.4,29.9,distanceM+1.14*ripple);
float tip=max(0.,Position.z-7.71);
return Breeze*(1.-blend)+float3(0.,0.,-(tip+.244)*blend);
)SHADER"),CMOT_Float3,-364,2390,{
                    {TEXT("Breeze"),Offset},{TEXT("Clipped"),Turf},{TEXT("Position"),WS},
                    {TEXT("ViewOrigin"),G.Node<UMaterialExpressionCameraPositionWS>(-932,2635)}});
                M->MaxWorldPositionOffsetDisplacement=9.5f;
            }
            D->WorldPositionOffset.Connect(0,Offset);
        }
        if(Leafy){
            M->SetShadingModel(MSM_TwoSidedFoliage);
            if(Mask){
                M->BlendMode=BLEND_Masked;M->OpacityMaskClipValue=.38f;
                auto* Cut=G.Map(TEXT("Cutout"),TEXT("Sprig_M"),SAMPLERTYPE_Masks,-810,1190);
                D->OpacityMask.Connect(1,Cut);
            }
        }
        if(Kind==TEXT("Glass")){
            M->TwoSided=true;
            M->BlendMode=BLEND_Translucent;
            M->TranslucencyLightingMode=TLM_SurfacePerPixelLighting;
            auto* Rim=G.Node<UMaterialExpressionFresnel>(-1150,-1240);
            Rim->Exponent=3.21f;
            auto* Filter=G.Scalar(TEXT("Tint density"),.174f,-929,-1054);
            D->Opacity.Connect(0,G.Sum(G.Scale(Rim,.441f,-915,-1190),Filter,-686,-1100));
        }
        if(Glazing){
            auto* Fresnel=G.Node<UMaterialExpressionFresnel>(-1110,-1100);Fresnel->Exponent=3.8f;
            Base=G.Lerp(Base,G.Vec(FLinearColor(.081f,.142f,.191f),-930,-736),Fresnel,-648,-680);
            auto* Tone=G.Expression(TEXT("Glazing and sky gradient"),TEXT(R"SHADER(
float elevation=smoothstep(-.026,.5,-Sight.z);
float3 a=lerp(float3(.816,.84,.874),float3(1.21,1.41,1.496),elevation);
float3 p=Position*.01;
float band=sin(.81*p.z+.08*(p.x+p.y))*.059+sin(.762*p.x+.91*p.y)*.063;
return a*(1+band);
)SHADER"),CMOT_Float3,-1155,-1365,{{TEXT("Sight"),G.Node<UMaterialExpressionCameraVectorWS>(-1690,-1520)},{TEXT("Position"),G.World(-1540,-1282)}});
            Base=G.Mul(Base,Tone,-454,-900);
            if(Pane){
                auto* Recess=G.Expression(TEXT("Window soffit and curtain depth"),TEXT(R"SHADER(
float2 uv=clamp(PaneUV,float2(.0005,.0005),float2(.9995,.9995));
float3 n=normalize(Facing+float3(.00001,.00001,0));
float3 side=normalize(float3(n.y,-n.x,.00001));
float normalView=max(.042,abs(dot(ViewDir,n)));
float2 slope=float2(-dot(ViewDir,side),ViewDir.z)/normalView;
float2 p=uv-.5;
float seed=floor(Shade.r*255.+.5);
float3 rnd=frac(seed*float3(.57879,.18377,.38912)+float3(.514,.082,.369));
float2 clearance=lerp(float2(.094,.094),float2(.247,.148),rnd.xy);
float3 dir=float3(slope,1.);
float3 exitPoint=(float3(.5+clearance,1.943)*sign(dir)-float3(p,0))/(dir+float3(.0000005,.0000008,.0000002));
float2 r=lerp(float2(9.,9.),exitPoint.xy,step(float2(.0001,.0001),abs(slope)));
float l=min(min(r.x,r.y),1.943);
float2 endpt=p+slope*l;
float soffit=step(r.y,min(r.x,1.943))*step(endpt.y,0.);
float sill=step(r.y,min(r.x,1.943))*step(0.,endpt.y);
float pier=step(r.x,min(r.y,1.943));
float back=step(1.94295,l);
float occ=saturate(1.-.363*l+.076*cos(16.3*endpt.x+rnd.z*13.));
float3 roomTint=lerp(float3(.742,.871,.968),float3(1.08,.958,.784),rnd.z);
float3 room=roomTint*(.33+.462*occ+.37*soffit+.14*pier-.22*sill-.102*back);
float2 cell=abs(frac(float2(endpt.x*1.33+.5,l*1.41+.1))-.5);
float light=soffit*(1.-smoothstep(.076,.104,cell.y))*(1.-smoothstep(.32,.37,cell.x));
room+=light*float3(.46,.495,.5);
float2 nearCurtain=p+slope*.142;
float width=.672-.499*smoothstep(.476,1.,rnd.y);
float q=lerp(1.,-1.,step(.49,rnd.x))*nearCurtain.x;
float curtain=smoothstep(width,width+.013,q)*step(.145,l)*step(.539,rnd.y);
float3 satin=float3(1.42,1.276,1.151)*(.93+.117*sin(nearCurtain.x*95.7)+.061*sin(104.13*nearCurtain.x));
room=lerp(room,satin,curtain);
float blind=(1.-smoothstep(-.472+rnd.z*.581,-.451+rnd.z*.581,nearCurtain.y))*step(.144,l)*step(.838,rnd.x);
room=lerp(room,float3(1.284,1.198,1.094)*(.977+.082*cos(nearCurtain.y*173.)),blind);
float2 edge=min(uv,1.-uv);
float seal=.835+.165*smoothstep(.0,.043,min(edge.x,edge.y));
float3 pane=lerp(float3(.979,.986,1.),room*(.899+.246*rnd.x),smoothstep(.173,.729,normalView))*seal;
float lit=smoothstep(.47,.54,frac(seed*.718+.1));
return pane*lerp(1.,.015+lit*(.45+.8*rnd.z),Occupancy);
)SHADER"),CMOT_Float3,-1086,-2124,{
                    {TEXT("Occupancy"),G.Scalar(TEXT("Occupancy"),0.f,-1640,-2420)},
                    {TEXT("PaneUV"),G.TexCoord(1,-1600,-2246)},{TEXT("Facing"),G.Node<UMaterialExpressionPixelNormalWS>(-1600,-2089)},
                    {TEXT("ViewDir"),G.Node<UMaterialExpressionCameraVectorWS>(-1612,-1970)},{TEXT("Shade"),Vertex}});
                Base=G.Mul(Base,Recess,-431,-1404);
            }
            auto* Imperfection=G.Expression(TEXT("Small waves in flat glass"),TEXT(R"SHADER(
float3 q=Position*.01;
float u=q.x+.866*q.y;
float2 bend=float2(sin(u*3.828+q.z*.544)*.00273+sin(u*.93+q.z*1.22)*.0041,sin(q.z*3.641+u*.386)*.0034);
return normalize(float3(bend,1));
)SHADER"),CMOT_Float3,-854,957,{{TEXT("Position"),G.World(-1206,873)}});
            D->Normal.Connect(0,Imperfection);
        }
        if(Flow){
            auto* A=G.Map(TEXT("Ripples"),TEXT("Ripples_N"),SAMPLERTYPE_Normal,-1450,660,G.Flow(.017f,-.021f,Basin?13.42f:1.f,-1710,656));
            auto* B2=G.Map(TEXT("Ripples"),TEXT("Ripples_N"),SAMPLERTYPE_Normal,-1450,1110,G.Flow(-.009f,.018f,Basin?9.53f:.72f,-1710,1110));
            auto* Normal=G.Scale(G.Sum(A,B2,-1030,1156),.5f,-780,1100);
            auto* Ripple=G.Lerp(G.Vec(FLinearColor(0,0,1),-900,668),Normal,Strength,-475,887);
            D->Normal.Connect(0,Ripple);
            if(Basin){
                // Analytic submerged markings. Refract each view ray onto a
                // sloping basin floor, then attenuate the coloured pool tiles.
                auto* Tiles=G.Expression(TEXT("Underwater tiles, caustics and lane markings"),TEXT(R"SHADER(
float2 p=(UV-.5)*float2(50.004,21.004);
float3 normal=normalize(float3(Slope.xy*.716,1.));
float3 ray=refract(-normalize(ViewVec),normal,.75188);
float depth=1.6+.016*p.x;
float t=depth/max(.2,.016*ray.x-ray.z);
float2 floorPt=p+ray.xy*t;
float2 q=clamp(floorPt,float2(-24.98,-10.49),float2(24.98,10.49));
float2 texel=abs(frac(q*float2(4.,5.))-.5);
float2 w=max(float2(.012,.012),fwidth(q)*float2(2.,2.5));
float2 seam=smoothstep(.491-w,.498+w,texel)*saturate(.238/w);
float cell=1-.398*max(seam.x,seam.y);
float v=abs(frac(q.y*.4)-.5)*2.5;
float aa=clamp(fwidth(v)*.49,.007,.116);
float mark=(1.-smoothstep(.125-aa,.125+aa,v))*(1-smoothstep(22.971,23.08,abs(q.x)));
mark=max(mark,(1.-smoothstep(.102,.179,abs(abs(q.x)-23.)))*(1.-smoothstep(.492,.541,v)));
mark*=1.-smoothstep(9.65,10.,abs(q.y));
float rippleBand=sin(q.x*5.37+q.y*8.66+Tick*.75)+sin(q.x*8.4-q.y*4.113-Tick*1.21);
rippleBand+=.5*sin(q.x*11.54+sin(q.y*7.69+Tick*.322));
float caustic=.926+.234*exp2(-abs(rippleBand)*11.46);
float3 dye=lerp(float3(.79,1.213,1.103),float3(.098,.121,.334),mark);
float3 tint=lerp(dye,float3(.358,.71,.862),saturate(.114*(t-1.2)));
float edge=smoothstep(24.8,25.02,abs(floorPt.x))+smoothstep(10.42,10.62,abs(floorPt.y));
return tint*cell*caustic*(1.-.23*saturate(edge));
)SHADER"),CMOT_Float3,-738,-2872,{
                    {TEXT("UV"),G.TexCoord(1,-1354,-2937)},{TEXT("Slope"),Ripple},
                    {TEXT("ViewVec"),G.Node<UMaterialExpressionCameraVectorWS>(-1354,-2711)},
                    {TEXT("Tick"),G.Node<UMaterialExpressionTime>(-1354,-2583)}});
                Base=G.Mul(Base,Tiles,-426,-711);
            }
        }
#include "ReelWater.inl"
        Base=G.Mul(Base,Vertex,-412,-440);
#include "SnowFinish.inl"
        D->BaseColor.Connect(0,Base);
        D->Roughness.Connect(0,Rough);D->Metallic.Connect(0,Metal);
        D->Specular.Connect(0,Specular);
        if(Leafy)D->SubsurfaceColor.Connect(0,G.Mul(Base,G.Scalar(TEXT("Transmittance"),.67f,-810,1720),-425,1570));
        if(!Leafy&&Kind!=TEXT("StormRoad"))D->EmissiveColor.Connect(0,G.Mul(Base,G.Scalar(TEXT("Glow"),0,-704,-120),-365,-143));
        M->PostEditChange();
        Persist(M,Hash);
    }else{ Hold(M);Reused++; }
    Parents.Add(MasterKind,M);return M;
}

void FKit::ImportMaterials()
{
    BakeExposure(*this);
    Parent(TEXT("ModelPlaster"));Parent(TEXT("BluePrint"));Parent(TEXT("PanePlaster"));
    Parent(TEXT("FallingRain"));Parent(TEXT("StormRoad"));
    Parent(TEXT("Flurry"));Parent(TEXT("Shower"));Parent(TEXT("CampusGlow"));
    static const TSet<FString> Hardscape{
        TEXT("Street"),TEXT("Asphalt"),TEXT("Pavers"),TEXT("Flagstone"),TEXT("SlatePavers"),TEXT("Path"),
        TEXT("Stripe"),TEXT("Marker"),TEXT("Step"),TEXT("ConcreteEdge"),TEXT("PitchLine"),TEXT("Track"),
        TEXT("BallGreen"),TEXT("BallBlue"),TEXT("Clay"),TEXT("YangtzeGranite")};
    static const TSet<FString> Roofs{TEXT("RoofSlate"),TEXT("RoofZinc"),TEXT("RoofCement"),TEXT("SlateFlash"),
        TEXT("Vermeil"),TEXT("RedRib"),TEXT("StadiumCanvas")};
    static const TSet<FString> Outside{
        TEXT("Ashlar"),TEXT("WarmAshlar"),TEXT("Limestone"),TEXT("Travertine"),TEXT("Plinth"),TEXT("Portland"),
        TEXT("RiverBank"),TEXT("LightTrim"),TEXT("ShadowTrim"),TEXT("Slats"),TEXT("MottoBoulder"),TEXT("LakeRock"),
        TEXT("Railing"),TEXT("Earth"),TEXT("Reveal"),TEXT("DustRose"),TEXT("Brick"),TEXT("BrickPanel"),TEXT("Sienna")};
    for(const int32 Variant:{0,1,2})
    for(const auto& Val:Spec->GetArrayField(TEXT("materials")))
    {
        const auto Obj=Val->AsObject();
        const FString Name=S(Obj,TEXT("name")),Kind=S(Obj,TEXT("kind")),Scan=S(Obj,TEXT("scan"));
        const bool Snow=Variant==2,Wet=Variant==1,Roof=Roofs.Contains(Name),Hard=Hardscape.Contains(Name);
        const bool Green=Kind==TEXT("Botanical")||Kind==TEXT("Leaves")||Kind==TEXT("Blades")||
            Kind==TEXT("Canopy")||Kind==TEXT("Floret");
        if(Wet&&(Scan.IsEmpty()||!(Hard||Roof)))continue;
        if(Snow&&!(Hard||Roof||Outside.Contains(Name)||Green||Kind==TEXT("Soil")||
            Kind==TEXT("Sward")||Kind==TEXT("Terracotta")))continue;
        const FString Category=Kind==TEXT("Stone")&&Hard?TEXT("GroundStone"):Kind;
        const FString MasterKind=Wet?TEXT("StormRoad"):Snow?TEXT("Snow_")+Category:Category;
        const FString Path=Asset(FString(TEXT("Finishes/MI_"))+(Wet?TEXT("Rain_"):Snow?TEXT("Snow_"):TEXT(""))+Name);
        const FString Hash=FString(TEXT("MI"))+FinishVersion(MasterKind)+S(Obj,TEXT("hash"));
        UMaterial* Master=Parent(MasterKind);
        UMaterialInstanceConstant* MI=nullptr;
        if(!FreshArt&&CanLoad(Path,Hash))MI=LoadObject<UMaterialInstanceConstant>(nullptr,*WithSuffix(Path));
        if(!MI)
        {
            UPackage* P=CreatePackage(*Path);P->FullyLoad();
            MI=NewObject<UMaterialInstanceConstant>(P,*Leaf(Path),RF_Public|RF_Standalone);
            MI->SetParentEditorOnly(Master,false);
            if(Kind==TEXT("Atmosphere")){
                MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Environment")),Texture(Name+TEXT("_H")));
                MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Radiance")),N(Obj,TEXT("power"),16800));
                MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("SkyPreset")),float(FCString::Atoi(*Name.Right(1))));
                MI->PostEditChange();Persist(MI,Hash);Materials.Add(Name,MI);continue;
            }
            MI->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Pigment")),Color(Obj,TEXT("tint")));
            auto SetF=[&](FName Param,float V){MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(Param),V);};
            if(Wet)SetF(TEXT("Pooling"),Roof?0.f:Name==TEXT("Step")?.38f:1.f);
            if(Hard||Wet)SetF(TEXT("Wear"),Roof?0.f:Scan==TEXT("Sport")?.44f:Scan==TEXT("Fiber")?.31f:1.f);
            if(Snow){
                const bool Tyres=Name==TEXT("Asphalt")||Name==TEXT("Street")||Name==TEXT("Stripe")||Name==TEXT("Marker");
                SetF(TEXT("Tyre paths"),Tyres?1.f:0.f);
                SetF(TEXT("Snow load"),Green?.42f:Roof?.61f:Tyres?.425f:Hard?.47f:.58f);
            }
            if(Kind==TEXT("LotusSilk")||Kind==TEXT("LotusBlade")||Kind==TEXT("Floret")||Kind==TEXT("Botanical")||Kind==TEXT("Leaves")||Kind==TEXT("Blades")||Kind==TEXT("Spray"))
                SetF(TEXT("Movement"),Name==TEXT("Centre")?0.f:Name.StartsWith(TEXT("Lotus"))?.176f:(Name==TEXT("WillowGreen")||Name.StartsWith(TEXT("Salix")))?1.31f:1.f);
            if(!Wet&&(Kind==TEXT("Stone")||Kind==TEXT("Soil")))
                SetF(TEXT("Patina"),Kind==TEXT("Soil")?.435f:Name==TEXT("RiverBank")?1.65f:Name==TEXT("MottoBoulder")?.3f:.74f);
            SetF(TEXT("Roughness"),N(Obj,TEXT("rough"),.72));
            SetF(TEXT("Metal"),N(Obj,TEXT("metal")));
            SetF(TEXT("Specular"),N(Obj,TEXT("spec"),.5));
            if(Kind==TEXT("Glass"))SetF(TEXT("Tint density"),Name==TEXT("CrystalBlue")?.421f:.174f);
            if(Kind==TEXT("LotusSilk")||Kind==TEXT("LotusBlade")||Kind==TEXT("Floret")||Kind==TEXT("Botanical")||Kind==TEXT("Leaves")||Kind==TEXT("Spray")||Kind==TEXT("Blades"))
                SetF(TEXT("Transmittance"),Snow?.19f:N(Obj,TEXT("sss"),.67));
            else if(!Wet)SetF(TEXT("Glow"),N(Obj,TEXT("glow")));
            if(!Scan.IsEmpty()||Kind==TEXT("Water")||Kind==TEXT("PoolSurface"))SetF(TEXT("Relief"),N(Obj,TEXT("bump"),.65));
            auto SetT=[&](FName Param,const FString& Key){MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(Param),Texture(Key));};
            if(!Scan.IsEmpty()){
                SetT(TEXT("Surface"),Scan+TEXT("_D"));SetT(TEXT("Normals"),Scan+TEXT("_N"));SetT(TEXT("Packed"),Scan+TEXT("_P"));
                if(Kind==TEXT("Spray"))SetT(TEXT("Cutout"),Scan+TEXT("_M"));
            }
            if(Kind==TEXT("Water")||Kind==TEXT("PoolSurface"))SetT(TEXT("Ripples"),TEXT("Ripples_N"));
            MI->PostEditChange();Persist(MI,Hash);
        }else{ Hold(MI);Reused++; }
        if(Variant==0)Materials.Add(Name,MI);
    }
}
}


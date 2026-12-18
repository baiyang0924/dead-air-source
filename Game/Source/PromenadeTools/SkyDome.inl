// Included inside FKit::Parent. Air0..4 are the original linear HDR panoramas.
// Snow, moonlight, mist, rain and sunbreak reuse Air3, Air0, Air1, Air3 and Air2.
if(Kind==TEXT("Atmosphere")){
    M->bIsSky=true;
    M->TwoSided=true;
    M->SetShadingModel(MSM_Unlit);
    auto* Mode=G.Scalar(TEXT("SkyPreset"),0,-1800,260);
    auto* UV=G.TexCoord(1,-1800,-320);
    auto* Time=G.Node<UMaterialExpressionTime>(-1800,30);
    auto* Wind=G.Expression(TEXT("Slow drift, fixed solar meridian"),TEXT(R"SHADER(
// Advect the photograph very gently, locking the solar core and the horizon.
// Periodic in longitude so there is no vertical seam in the capture.
float e=(.5-Coord.y)*3.14159265;
float a=(Coord.x-.60)*6.2831853;
float storm=Mode==3. || Mode==5. || Mode==8.;
float t=Seconds*lerp(.008,.014,storm);
float drift=smoothstep(.06,.62,abs(sin(.5*a)));
drift=lerp(drift,1.,(Mode==6.)?1.:.58*storm);
drift*=smoothstep(.005,.125,e)*(1.-smoothstep(1.16,1.55,e));
float2 wind=float2(.021*sin(t),.0032*(cos(t+a)-cos(a)));
return Coord+wind*drift;
)SHADER"),CMOT_Float2,-1500,-220,{{TEXT("Coord"),UV},{TEXT("Seconds"),Time},{TEXT("Mode"),Mode}});
    auto* Source=G.Map(TEXT("Environment"),TEXT("Air0_H"),SAMPLERTYPE_LinearColor,-1200,-180,Wind);
    auto* Gain=G.Scalar(TEXT("Radiance"),17400,-1170,230);
    auto* Air=G.Expression(TEXT("Estuary light, weather fronts and moonlit cloud"),TEXT(R"SHADER(
struct SkyMath {
    float3 random3(float2 p){
        float3 h=frac(p.xyx*float3(.1031,.1030,.0973));
        h+=dot(h,h.yxz+33.33);
        return frac((h.xxy+h.yzz)*h.zyx);
    }
    float n(float2 p){
        float2 k=floor(p),f=frac(p);f=f*f*(3.-2.*f);
        return lerp(lerp(random3(k).x,random3(k+float2(1,0)).x,f.x),
                    lerp(random3(k+float2(0,1)).x,random3(k+1.).x,f.x),f.y);
    }
    // Stars live on a stereographic chart, not a lat/long grid. Integrating
    // the kernel over the pixel footprint keeps distant points from flashing.
    float3 stars(float2 q,float threshold,float radius){
        float3 h=random3(floor(q));
        float2 v=frac(q)-(.19+.62*h.xy);
        float mag=saturate((h.z-threshold)/(1.-threshold));
        float r=radius*(.77+.39*mag);
        float2 fw=fwidth(q);
        float area=r*r+.055*dot(fw,fw);
        float peak=exp2(-dot(v,v)/area)*r*r/area;
        float3 hue=lerp(float3(.57,.79,1.),float3(1.,.83,.62),h.y*h.y);
        return hue*(peak*mag*(.09+.91*mag*mag*mag*mag));
    }
};
SkyMath sky;
float3 hdr=min(Scan,26.);
float l=max(dot(hdr,float3(.26,.65,.09)),.0004);
float e=(.5-Coord.y)*3.14159265;
float z=saturate(e);
float horizon=exp2(-z*8.);
float rise=smoothstep(-.018,.067,e);
float3 chroma=clamp(hdr/l,.16,1.79);

// A second, lower cloud bank comes into view above the rooftops. Project
// onto a plane to keep it continuous across the meridian and both poles.
float sheet=0.,edgeLight=0.;
[branch] if(Mode!=6.&&Mode!=4.&&Mode!=8.){
    float a=Coord.x*6.2831853;
    float2 p=float2(cos(a),sin(a))*cos(e)*1.26/(.122+sin(z));
    p+=float2(.011,-.006)*Seconds;
    float2 w=float2(sky.n(p*.75),sky.n(p*.82+3.));
    p+=.52*w;
    float h=.49*sky.n(p)+.26*sky.n(p*2.17+3.)+.14*sky.n(p*4.1)+.07*sky.n(p*9.3)+.04*sky.n(p*20.1);
    float band=smoothstep(.043,.16,e)*(1.-smoothstep(.64,1.42,e));
    sheet=band*smoothstep(.446,.71,h);
    edgeLight=band*exp2(-180.*(h-.565)*(h-.565));
}
)SHADER")
TEXT(R"SHADER(

[branch] if(Mode==6.){
    // Absolute luminances in the moonlight pass, independent of the borrowed
    // panorama gain. The azimuth matches the Air0 sun and the dome rotation.
    float az=(Coord.x-.5949707)*6.2831853;
    float3 ray=float3(cos(az)*cos(e),sin(az)*cos(e),sin(e));
    float2 chart=ray.xy/(1.+max(0.,ray.z));
    float3 moonDir=float3(.95630476,0.,.29237170);
    float separation=length(ray-moonDir);
    float2 moonUV=float2(ray.y,dot(ray,float3(-.2923717,0.,.95630476)))/.0166;
    float d=separation/.0166;
    float aa=clamp(fwidth(d)*.55,.009,.23);
    float disc=1.-smoothstep(1.-aa,1.+aa,d);

    // Coastal airglow and warm pools of light below the cloud base.
    float low=exp2(-z*3.6);
    float3 night=float3(.57,1.22,4.64)+float3(6.9,16.,38.)*low;
    float city=.49+.32*sin(az*3.+1.)+.17*cos(az*7.);
    night+=float3(29.,10.,6.)*city*exp2(-z*14.);
    float cloud=smoothstep(.39,.81,hdr.r/max(hdr.b,.001));
    // Remove the photographic solar bloom before relighting the cloud bank.
    float density=saturate(.82*cloud+.21*smoothstep(.25,1.14,l));
    float silver=smoothstep(.32,.99,l)*(1.-smoothstep(1.31,3.56,l));
    float3 bank=float3(2.42,3.72,8.7)+float3(3.6,5.96,10.2)*silver;
    bank+=low*float3(12.7,13.,20.)+city*float3(14.,6.,2.)*horizon;
    float clear=(1.-density)*smoothstep(.057,.31,e);

    // A softly broken great circle with a dark dust lane through the core.
    float belt=dot(ray,float3(.326,-.819,.476));
    float2 p=chart*13.;
    float dust=.54*sky.n(p)+.29*sky.n(2.13*p+5.)+.17*sky.n(5.37*p-9.);
    float stripe=belt+.18*(dust-.5);
    float milky=exp2(-45.*stripe*stripe);
    float lane=exp2(-805.*(stripe-.022)*(stripe-.022));
    float sheen=milky*(1.-.71*lane)*smoothstep(.23,.82,dust);
    night+=float3(5.7,5.2,9.4)*sheen;
    float3 points=sky.stars(chart*79.,.878,.037)*278.;
    points+=sky.stars(chart*163.+47.,.9,.046)*(53.+164.*sheen);
    night=lerp(night,bank,density)+points*clear;

    // Diffraction through thin cloud, small pearly aureole, gibbous terminator.
    float halo=exp2(-separation*6.5);
    night+=halo*float3(9.,17.,37.)*(.83+.61*silver);
    night+=float3(33.,49.,65.)*exp2(-separation*25.);
    night+=float3(127.,139.,143.)*exp2(-separation*78.);
    [branch] if(d<1.25){
        float3 normal=float3(moonUV,sqrt(saturate(1.-dot(moonUV,moonUV))));
        float sunlit=smoothstep(-.035,.26,dot(normal,float3(-.53,.24,.813)));
        float maria=.67*sky.n(3.94*moonUV+2.)+.33*sky.n(11.*moonUV);
        float rock=lerp(.43,1.,smoothstep(.2,.64,maria))*(.76+.24*normal.z);
        float3 surface=lerp(float3(14.,22.,35.),float3(410.,396.,359.)*rock,sunlit);
        night=lerp(night,surface,disc*(1.-.47*density));
    }
    return lerp(float3(10.,16.,32.),night,rise);
}

[branch] if(Mode==5.){
    // Snow cloud scatters a broad, muted sun. Keep gradients near the tops
    // of the clouds while the lowest layer merges with the ground fog.
    float2 sun=float2((Coord.x-.58154)*5.77,e-.405);
    float veil=exp2(-dot(sun,sun)*6.);
    float frost=pow(min(l,3.),.79);
    float3 skyIce=lerp(float3(.49,.62,.79),float3(.98,1.08,1.28),frost*.58);
    skyIce+=.34*hdr+veil*float3(.47,.26,.093);
    skyIce*=1.024+.066*edgeLight-.226*sheet;
    skyIce+=horizon*float3(.23,.087,.06);
    return lerp(float3(1940.,2060.,2360.),skyIce*Power,rise);
}
)SHADER")
TEXT(R"SHADER(
[branch] if(Mode==7.){
    float2 sun=float2((Coord.x-.60010)*6.2,e-.1595);
    float dist=length(sun);
    float aureole=exp2(-dist*5.4);
    float3 mist=lerp(float3(.41,.27,.24),float3(.215,.25,.373),smoothstep(.02,.4,e));
    float3 blue=lerp(float3(.88,.73,.69),float3(.74,.873,1.07),smoothstep(.12,.46,e));
    float3 haze=hdr*blue/(1.+.43*l);
    haze=lerp(haze,mist,.32+.49*horizon);
    haze+=edgeLight*float3(.127,.072,.063)+sheet*float3(.12,.066,.043);
    haze+=aureole*float3(.98,.53,.16)+exp2(-dist*56.)*float3(4.7,3.49,1.57);
    return lerp(float3(2180.,1910.,1890.),haze*Power*.681,rise);
}
[branch] if(Mode==8.){
    // A low ragged stratus layer moves faster than the cloud tops. Project
    // onto a horizontal plane so the underside recedes towards the horizon.
    float az=(Coord.x-.58154)*6.2831853;
    float2 p=float2(cos(az),sin(az))*cos(e)*2.1/(.23+sin(z));
    p+=float2(.027,-.013)*Seconds;
    float scud=.58*sky.n(p)+.29*sky.n(2.47*p+3.6)+.13*sky.n(5.77*p-13.8);
    float gap=smoothstep(1.04,3.73,l);
    float depth=smoothstep(.26,.82,scud)*smoothstep(.02,.29,e)*(1.-.67*gap);
    float3 steel=hdr*lerp(float3(.434,.579,.696),float3(.822,.868,.879),gap);
    steel*=1.-.47*depth;
    steel+=float3(.161,.18,.197)*exp2(-z*6.);
    return lerp(float3(823.,1040.,1265.),steel*Power,rise);
}
[branch] if(Mode==9.){
    // A faint primary bow around the antisolar point. Air2's measured
    // altitude is 19.16 degrees, so the apex sits 23 degrees above the lake.
    float az=(Coord.x-.60010)*6.2831853;
    float axis=-cos(az)*cos(e)*.9446-sin(e)*.3282;
    float3 delta=(axis-float3(.7408,.7501,.7604))/.0079;
    float3 spectrum=exp2(-delta*delta);
    float vapor=smoothstep(.37,.91,chroma.r/chroma.b);
    float3 bright=lerp(float3(.73,.933,1.116),float3(1.094,1.032,.982),vapor);
    float3 sunbreak=hdr*bright;
    sunbreak=lerp(sunbreak,float3(.92,.96,1.06)+edgeLight*float3(.191,.145,.092),.41*sheet);
    float veil=smoothstep(.017,.164,e)*(.41+.59*vapor);
    sunbreak+=veil*spectrum*float3(.22,.21,.243);
    sunbreak+=veil*float3(.053,.059,.074)*smoothstep(.748,.778,axis);
    sunbreak+=float3(.041,.022,.014)*horizon;
    return lerp(float3(4180.,4230.,4510.),sunbreak*Power,rise);
}
[branch] if(Mode==3.){
    // Steel blue shadows under the storm front. Preserve a narrow shaft of
    // pale warmth through the break in the rain, also visible in puddles.
    float silver=smoothstep(.86,2.3,l);
    float3 deck=hdr*lerp(float3(.59,.71,.82),float3(1.05,.974,.915),silver);
    deck*=lerp(1.,.817,smoothstep(.16,.58,e));
    deck*=1.-.181*sheet+.087*edgeLight;
    deck+=float3(.23,.19,.16)*exp2(-z*7.);
    return lerp(float3(1130.,1270.,1490.),deck*Power,rise);
}
[branch] if(Mode==4.){
    // Retain the sunset camera's solar placement and warm horizon, letting
    // the finer Belfast cloud texture show through the violet upper layer.
    float2 co=(Coord-float2(.604493,.48828))*float2(6.2831853,3.1415926);
    float sunDistance=length(co);
    float upper=smoothstep(.084,.207,e);
    float clarity=pow(saturate(l*.674),2.12);
    float offset=.0113*(1.-smoothstep(.645,1.4,l))-.0084*saturate(chroma.z-.67)+.003*sin(Coord.x*119.38);
    float crust=1.-smoothstep(.011,.095,abs(e-.047+offset));
    float3 cooled=lerp(float3(.166,.357,.64)*pow(min(l,1.85),2.26),float3(.53,.633,.891)*pow(min(l,2.38),.91),clarity);
    cooled*=lerp(float3(.163,.214,.265),float3(.456,.826,1.09),upper);
    cooled*=.38+1.123*saturate((l-.8)*.865);
    cooled+=smoothstep(.51,1.19,l)*float3(.287,.107,.078)*upper*pow(clarity,4.);
    float3 gold=pow(chroma,float3(.987,1.23,1.98))*float3(1.11,.387,.164)*(l/(1.+.715*l));
    cooled=lerp(cooled,float3(.441,.575,.744)*pow(min(l,1.934),.73),.293);
    cooled/=lerp(1.,1.+.541*max(l-1.81,0.),smoothstep(.095,.342,e));
    float3 dusk=lerp(gold,cooled,smoothstep(.021,.128,e+offset));
    dusk+=crust*float3(.911,.193,.041)*(.295+.493*clarity);
    dusk=lerp(float3(1.108,.623,.397),dusk,smoothstep(-.024,.032,e));
    float disc=1.-smoothstep(.0089,.0105,sunDistance);
    float rim=atan2(co.y,co.x+.000001);
    float spark=pow(abs(cos(5.*rim+.119)),87.)*exp2(-sunDistance*53.1);
    dusk+=exp2(-sunDistance*16.1)*float3(5.17,1.696,.116);
    dusk+=exp2(-sunDistance*79.9)*float3(31.7,18.47,3.604);
    dusk+=spark*float3(23.8,10.21,4.41)+disc*float3(181.,105.,51.);
    return dusk*Power;
}

// For the three daylight panoramas keep the measured dynamic range and
// separate sunlit cloud from clear air by chromaticity, not luminance.
float vapor=smoothstep(.37,.91,chroma.r/chroma.b);
float3 azure=lerp(float3(.836,.969,1.06),float3(.958,.991,1.02),horizon);
float3 pearl=lerp(float3(.963,.978,1.035),float3(1.066,1.024,.978),smoothstep(.21,1.17,l));
float3 day=hdr*lerp(azure,pearl,vapor);
if(Mode==1.){
    float dawn=exp2(-z*5.6);
    day=lerp(day,hdr*float3(1.11,.911,.752),.74*dawn);
    day+=float3(.133,.056,.039)*dawn;
}else if(Mode==2.){
    day+=vapor*float3(.059,.026,.012)*exp2(-z*2.8);
}else{
    day+=float3(.047,.025,.02)*horizon;
}
float3 cotton=lerp(float3(1.11,1.02,.959),float3(.913,.962,1.058),smoothstep(.09,.48,e));
cotton+=edgeLight*float3(.21,.163,.11);
float clarity=1.-smoothstep(.71,1.52,l);
return lerp(day,cotton,sheet*clarity*(Mode==0.?.36:.52))*Power;
)SHADER"),CMOT_Float3,-730,-160,{{TEXT("Coord"),UV},{TEXT("Mode"),Mode},{TEXT("Seconds"),Time},
        {TEXT("Scan"),Source},{TEXT("Power"),Gain}});
    D->EmissiveColor.Connect(0,Air);
    M->PostEditChange();
    Persist(M,Hash);
    Parents.Add(Kind,M);
    return M;
}

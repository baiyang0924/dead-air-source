#version 430
// Display-referred work on the offscreen UE render. Preserve the detail in the moon.
in vec2 uv;
out vec4 result;
uniform sampler2D src;
#if defined(HORIZONTAL) || defined(VERTICAL)
uniform vec2 targetSize;
float lanczos(float r) {
    float x=abs(r)*3.14159265;
    if(x<.0001)return 1.;
    if(x>=9.424778)return 0.;
    return 3.*sin(x)*sin(x/3.)/(x*x);
}
void main(){
    ivec2 full=textureSize(src,0);
    vec2 f=vec2(full)/targetSize;
    vec2 p=uv*vec2(full)-.5;
    ivec2 cell=ivec2(floor(p+.5));
    #ifdef HORIZONTAL
    const ivec2 ax=ivec2(1,0);
    float radius=max(1.,f.x);
    #else
    const ivec2 ax=ivec2(0,1);
    float radius=max(1.,f.y);
    #endif
    float sub=dot(p-vec2(cell),vec2(ax));
    vec3 c=vec3(0.);
    float total=0.;
    for(int k=-5;k<=5;k++){
        float w=lanczos((float(k)-sub)/radius);
        c+=texelFetch(src,clamp(cell+k*ax,ivec2(0),full-1),0).rgb*w;
        total+=w;
    }
    result=vec4(clamp(c/total,vec3(-.02),vec3(1.022)),1.);
}
#elif defined(LIGHTS)
void main(){
    vec2 s=.5/vec2(textureSize(src,0));
    vec3 a=vec3(0.);
    for(int i=-1;i<=1;i+=2)for(int k=-1;k<=1;k+=2){
        vec3 b=textureLod(src,uv+s*vec2(i,k),0.).rgb;
        float l=dot(b,vec3(.299,.611,.09));
        a+=b*smoothstep(.585,.924,l);
    }
    result=vec4(a*.25,1.);
}
#else
uniform sampler2D lamps;
uniform vec3 settings;  // exposure in stops, diffuse warmth, sky saturation
uniform vec3 flare;
uniform float dissolve;
uniform float seed;
float lum(vec3 c){return dot(c,vec3(.2126,.7152,.0722));}
vec3 glow(float lod){
    vec2 s=exp2(lod)*.437/vec2(textureSize(lamps,0));
    return .25*(textureLod(lamps,uv+s,lod).rgb+textureLod(lamps,uv-s,lod).rgb+
                textureLod(lamps,uv+s*vec2(1,-1),lod).rgb+textureLod(lamps,uv+s*vec2(-1,1),lod).rgb);
}
float ray(vec2 p,float len){
    vec2 d=abs(p);
    return exp(-d.x/len-d.y/(.00094+.028*d.x))+
      .56*exp(-d.x/(len*.67)-d.y/(.0049+.079*d.x));
}
float sparkle(vec2 p){
    vec2 d=mat2(.975,-.222,.222,.975)*p;
    vec2 e=mat2(.707,-.707,.707,.707)*d;
    return ray(d,.085)+ray(d.yx,.096)+.41*(ray(e,.046)+ray(e.yx,.044))+
        .5*exp(-dot(p,p)/.0035)+.285*exp(-dot(p,p)/.018);
}
void main(){
    vec3 color=textureLod(src,uv,0.).rgb;
    vec2 delta=vec2(1.)/vec2(textureSize(src,0));
    vec2 dx=vec2(delta.x,0.),dy=vec2(0.,delta.y);
    vec3 low=(textureLod(src,uv-dx,0.).rgb+textureLod(src,uv+dx,0.).rgb+
              textureLod(src,uv+dy,0.).rgb+textureLod(src,uv-dy,0.).rgb)*.25;
    // Tiny edge correction on the gate and window grilles.
    color+=clamp(color-low,vec3(-.154),vec3(.154))*.159;
    float y=max(0.,lum(color));
    vec3 chroma=color-vec3(y);
    float frosty=smoothstep(.015,.192,color.b-color.r);
    color=vec3(y)+chroma*(1.06+settings.z*frosty);
    color*=exp2(settings.x*.454);
    color+=.046*color*(1.-color)*(2.*color-1.)*2.;
    float toe=1.-smoothstep(.02,.294,y);
    color+=toe*vec3(.008,.012,.024);
    color*=vec3(.999,1.01,1.011);
    float warmth=(1.-frosty)*settings.y;
    color+=warmth*vec3(.016,.002,-.019)*smoothstep(.014,.383,y);
    // A halation from the actual LED lights, attenuated on the bright skies.
    vec3 aura=glow(1.14)*.117+glow(2.86)*.134+glow(4.65)*.211+glow(6.46)*.13;
    color+=aura*vec3(1.046,.815,.588)*(.93-.67*smoothstep(.08,.79,y))*(1.-color);
    if(flare.z>.0001){
        vec2 p=(uv-flare.xy)*vec2(1.,1.77778);
        color+=flare.z*vec3(1.,.774,.416)*sparkle(p)*.93*(1.-min(color,vec3(.749)));
    }
    color+=vec3(1.,.88,.694)*dissolve*(aura*1.98+.12)*(1.-color);
    // Sub-LSB triangular dither on the long gradients.
    vec2 pos=gl_FragCoord.xy;
    float a=fract(52.982*.999*fract(dot(pos+vec2(seed,.0),vec2(.06711056,.00583715))));
    float b=fract(52.982*.999*fract(dot(pos.yx+vec2(.0,-seed),vec2(-.06711056,.00583715))));
    color+=(a-b)*.00366;
    result=vec4(clamp(color,0.,1.),1.);
}
#endif

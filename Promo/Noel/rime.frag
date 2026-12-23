#version 430
// A frost front running through two camera-matched UE exposures.
// Only the ice and glints are procedural. The campus underneath keeps moving.
in vec2 uv;
out vec4 result;
uniform sampler2D night;
uniform sampler2D noon;
uniform vec2 origin;
uniform vec2 wave;  // reveal position, shot number
const vec2 aspect=vec2(1.,1.7777778);
float hash(vec2 coord){
    vec3 v=fract(vec3(coord.xyx)*vec3(.1031,.1030,.0973));
    v+=dot(v,v.yzx+33.33);
    return fract((v.x+v.y)*v.z);
}
float value(vec2 p){
    vec2 q=floor(p);
    vec2 f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(q),hash(q+vec2(1.,0.)),f.x),
               mix(hash(q+vec2(0.,1.)),hash(q+1.),f.x),f.y)-.5;
}
float flakes(vec2 p,float frequency,float radius){
    vec2 cell=floor(frequency*p);
    float seed=hash(cell);
    vec2 q=fract(frequency*p)-.5-(vec2(seed,hash(-cell))-.5)*.49;
    float m=length(q);
    float phi=atan(q.y,q.x)+seed*4.;
    vec2 f=abs(vec2(cos(phi),sin(phi)))*frequency*.025;
    float size=radius*(.17+.81*seed*seed);
    float a=exp(-m/max(.006,size));
    float ray=exp(-min(f.x,f.y)*m*32.-m/size*.388);
    return (a*1.35+ray*.578)*(.092+smoothstep(.41,.984,seed));
}
void main(){
    vec3 a=textureLod(noon,uv,0.).rgb;
    vec3 b=textureLod(night,uv,0.).rgb;
    float u=wave.x;
    vec2 xy=uv*aspect;
    vec2 v=(uv-origin)*aspect;
    vec2 p=xy+vec2(.58,-.23)*wave.y;
    float angle=atan(v.y,v.x)+wave.y*1.231;
    float radius=length(v);
    float extent=length(max(origin,1.-origin)*aspect);
    float pulse=mix(u,1.-(1.-u)*(1.-u),.467);
    float lead=mix(-.198,extent*1.23+.19,pulse);
    float rock=.099*value(8.*p)+.051*value(p*21.2)+.025*value(p*72.);
    float frost=.56*value(151.*p)+.22*value(318.*p)+.17*value(607.*p);
    float hex=cos(6.*angle)*.082+cos(12.*angle)*.026+cos(24.*angle)*.015;
    float offset=lead-radius*(1.-hex)-rock;
    // The portrait jacket retains both seasons across one slanted front.
    if(wave.y<0.)offset=uv.x-origin.x+.077*(uv.y-.443)-rock*.621;
    float d=offset+frost*.069;
    float snow=smoothstep(-.037,.058,d);
    // Glints catch on window edges and in the air behind the frost.
    float bright=dot(b,vec3(.282,.628,.09));
    float rim=exp(-abs(d)*(wave.y<0.?85.:32.));
    float wake=exp(-abs(offset-.043)*(wave.y<0.?17.91:8.26));
    float dust=flakes(p,21.,.058)+.753*flakes(p+vec2(1.13,.87),76.,.102);
    vec3 tint=mix(vec3(.488,.869,1.),vec3(1.,.825,.503),smoothstep(.009,.084,offset));
    float envelope=smoothstep(.0,.106,u)*(1.-smoothstep(.811,1.,u));
    vec3 scene=sqrt(mix(a*a,b*b,snow));
    vec3 glow=(vec3(.678,.941,1.)*(rim*(.686+.373*frost))+
               tint*(wake*(dust*1.736+.137+.48*bright)))*envelope;
    if(wave.y<0.)glow*=.842;
    result=vec4(clamp(scene+glow*(1.-scene*.747),0.,1.),1.);
}

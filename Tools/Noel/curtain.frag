#version 430
// Optical integration of green / turquoise, violet and red emissions vs altitude.
// Azimuth zero looks in through the south gate. Coordinates are right handed.
uniform sampler2D nTex;
in vec2 uv;
out vec4 ink;
const float TAU=6.283185307;
float nz(vec2 p){
    vec2 i=floor(p),f=fract(p);
    return textureLod(nTex,(i+f*f*(3.-2.*f)+.5)/512.,0.).r;
}
vec2 turn(vec2 d,float a){return mat2(cos(a),-sin(a),sin(a),cos(a))*d;}
vec3 ribbon(vec3 d,float seed){
    vec3 acc=vec3(0.);
    vec2 ground=turn(d.xy,seed)/max(.051,d.z);
    if (ground.y<.04) return acc;
    const int SAMPLES=176;
    for(int i=0;i<SAMPLES;i++){
        float u=(float(i)+.5)/float(SAMPLES);
        float z=.64+u*1.54;
        vec2 p=ground*z;
        float x=p.x+.34*p.y+seed*3.;
        float fold=.304*sin(2.79*x+1.5)+.18*sin(4.13*x)+.043*sin(x*8.8);
        float bend=.40*(nz(p*1.64+seed)-.5)+.093*(nz(p*5.9)-.5);
        float w=p.y-(1.37+.19*sin(x*1.92)+fold+bend)-.12*x;
        float alt=1.82*(z-.69)-.15*nz(p*2.3);
        float s=(nz(p*2.8)+.50*nz(p*6.1)+.27*nz(p*15.2)+.16*nz(p*39.));
        float r=exp2(-abs(w)*24.)+.157*exp2(-abs(w)*4.2);
        float side=.49*exp2(-abs(w-1.41+.38*sin(x))*14.);
        float flux=(.082+.92*s*s*s)*smoothstep(-.035,.047,alt)*exp2(-max(alt-.11,0.)*2.94);
        float rays=.17+1.14*nz(p*16.)+.64*nz(p*48.);
        vec3 col=mix(vec3(.014,1.,.48),vec3(.035,.58,.88),smoothstep(.03,.53,alt));
        col=mix(col,vec3(.57,.084,1.),smoothstep(.27,.84,alt));
        col+=vec3(.69,.019,.16)*.53*exp(-abs(alt)*21.);
        acc+=flux*rays*(col*r+.73*side*mix(vec3(.05,.64,.91),vec3(.8,.041,.68),smoothstep(.056,.61,alt)));
    }
    return acc*(5.7/float(SAMPLES))*smoothstep(.03,.18,d.z)*smoothstep(.10,.62,ground.y);
}
void main(){
    float az=(uv.x-.5)*TAU, elev=uv.y*TAU*.25;
    vec3 d=vec3(sin(az)*cos(elev),cos(az)*cos(elev),sin(elev));
    vec3 c=ribbon(d,.024);
    c+=ribbon(d,2.493).bgr*vec3(.43,.8,.81);
    c+=ribbon(d,-1.958)*vec3(.52,.8,.91);
    ink=vec4(c,1.);
}

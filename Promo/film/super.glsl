#version 430
in vec2 uv;
out vec4 outputColor;
uniform sampler2D img;
uniform vec4 color;
// opt.x sweep, opt.y broken scan, opt.z time, opt.w material
uniform vec4 opt;
float rand(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
void main(){
    vec2 p=uv;
    float clock=floor(opt.z*30.);
    float sl=rand(vec2(floor(p.y*28.),clock));
    if(opt.y>0.){
        p.x+=opt.y*(sl-.5)*step(.57,sl)*.185;
        if(p.x<0.||p.x>1.)discard;
    }
    vec4 a=texture(img,p)*color;
    if(opt.w>0.){
        float d=p.x-opt.x+.13*p.y;
        float h=rand(gl_FragCoord.xy)*.078;
        float k=.93+.09*sin(p.x*9.+p.y*4.)+h-.15*p.y;
        a.rgb*=k;
        a.rgb+=vec3(.32,.15,.086)*exp(-d*d*182.);
        if(opt.y>0.&&sl>.78)a.rgb*=vec3(.92,.46,.26);
    }
    outputColor=a;
}

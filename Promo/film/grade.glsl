#version 430
// All temporal functions use film time. No output depends on rendering FPS.
in vec2 uv;
out vec4 outputColor;
uniform sampler2D plate;
uniform float t;
uniform float pulse;
uniform float logo;
uniform float crash;
uniform float still;
uniform float dark;
const vec3 luma=vec3(.25,.64,.11);
float hash(vec2 p){
  vec3 p3=fract(p.xyx * vec3(.1031,.1030,.0973));
  p3+=dot(p3,p3.yzx+33.33);return fract((p3.x+p3.y)*p3.z);
}
float noise(vec2 p){
  vec2 i=floor(p);vec2 f=fract(p);f=f*f*(3.-2.*f);
  return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1)),f.x),f.y);
}
float range(float a,float b,float x){return smoothstep(a,b,x);}
float window(float a,float b,float c,float d){return range(a,b,t)*(1.-range(c,d,t));}
float drop(vec2 p,float seed,float vel){
   p.x+=p.y*.145;p.y-=t*vel;
   vec2 grid=floor(p);
   vec2 v=fract(p)-.5;
   v.x-=.89*(hash(grid+seed)-.5);
   v.y-=.4*(hash(grid-seed)-.5);
   float trail=max(0.,1.-abs(v.y*3.))*max(0.,1.-39.*abs(v.x));
   return trail*step(.865,hash(grid+17.34));
}
vec3 stock(vec3 x,float action,float warm){
   float a=dot(x,luma);
   vec3 s=mix(vec3(a),x,mix(.78,.97,action));
   s=s*vec3(.965,1.026,1.075);
   vec3 toe=mix(vec3(.008,.028,.048),vec3(.009,.019,.027),action);
   s+=toe*pow(1.-clamp(a,0.,1.),2.);
   s+=smoothstep(.38,.99,a)*mix(vec3(.071,.054,-.018),vec3(.056,.005,-.059),warm);
   s=mix(s,s*s*(3.-2.*clamp(s,0.,1.)),mix(.114,.17,action));
   return clamp(s,0.,1.);
}
vec3 get(vec2 p){return texture(plate,abs(p)).bgr;}
void main(){
    vec2 p=uv;
    if(still>.5){p.x=p.x*.827-.115;p.y=p.y*.827+.011;}
    float action=window(27.72,28.,59.96,60.02);
    float story=1.-action;
    float close=1.-step(3.,t)+window(12.95,13.,18.32,18.43)+window(21.96,22.,24.4,24.5);
    float warm=range(49.9,52.4,t);
    vec2 q=(p-.5)*vec2(1.77778,1.);
    float r=length(q);
    float filmTime=floor(t*30.);
    float line=hash(vec2(floor(uv.y*98.),filmTime));
    float wave=noise(vec2(t*34.,p.y*12.));
    p.x+=crash*(.044*(line-.5)*step(.62,line)+.057*(wave-.5));
    p.y+=crash*.00091*(hash(vec2(filmTime,457.12))-.5);
    float ca=.00022*story*r*r+.009*crash;
    vec3 src=get(p);
    src.r=get(p+q*ca).r;src.b=get(p-q*ca).b;
    // Approximate shutter response on the 180 degree in-game whip pan.
    float whip=window(41.67,42.06,42.24,42.63);
    if(whip>.001&&uv.y>.115&&uv.y<.85){
        vec3 blur=vec3(0.);
        float j=hash(gl_FragCoord.xy+filmTime)-.5;
        for(int i=0;i<31;i++){
            float dx=(float(i)-15.+j)*.0015*whip;
            blur+=get(p+vec2(dx,dx*.034));
        }
        src=mix(src,blur/31.,.94*whip*smoothstep(.115,.19,uv.y)*(1.-smoothstep(.73,.85,uv.y)));
    }
    // A shallow horizontal light response, restricted to highlights.
    vec3 light=vec3(0);
    if(story>.01&&logo<1.){
      for(int i=0;i<6;i++){
          float f=(float(i)+.5)/6.;
          vec2 d=vec2(.002+.035*f*f,.00075*sin(f*30.));
          light+=(max(get(p+d)-.71,0.)+max(get(p-d)-.71,0.))*(1.-f);
      }
    }
    vec3 col=stock(src,action,warm);
    col+=light*story*vec3(.027,.042,.062);
    col*=1.-mix(.22,.06,action)*r*r;
    if(t<28.){
        float rain=drop(q*vec2(43,8),.375,5.7)*.11+drop(q*vec2(84,17),3.2,9.)*.104;
        rain+=drop(q*vec2(13,3),41.7,3.8)*.066;
        col+=rain*vec3(.64,.84,1.);
        col+=vec3(.052,.105,.15)*exp(-7.*length(q-vec2(.76,-.23)))*(.6+.4*noise(q*4.-t*.2));
        col+=vec3(.16,.052,.009)*max(0.,1.-length(q-vec2(-.77,.05))*1.63)*close;
    }
    if(still>.5){float m=1.-smoothstep(.335,.635,uv.x);col=mix(col,vec3(.004,.028,.047)+.22*col*vec3(.82,.92,1.),m);col+=vec3(.19,.053,.009)*pow(max(0.,1.-length(q-vec2(-.7,.59))),3.);}
    float grain=hash(gl_FragCoord.xy+filmTime*163.23)-.5;
    col+=grain*(.024-.009*action);
    if(logo>0.){
        float m=noise(q*2.+vec2(-t*.28,.66));
        m+=.52*noise(q*5.+vec2(t*.43,-.44*t));
        m+=.26*noise(q*12.-vec2(t*.21,t*.12));
        vec3 haze=vec3(.013,.032,.048)+vec3(.055,.105,.128)*m*(.14+(1.-smoothstep(.14,1.,r)));
        haze+=vec3(.17,.047,.008)*(1.-smoothstep(.39,1.07,length(q-vec2(-.69,.59))))*m*m;
        haze+=vec3(.035,.070,.092)*max(.0,(.5-q.y))*pow(m,2.);
        haze+=vec3(.87,.207,.033)*exp(-abs(q.y+.026)*158.)*pulse*.4*(.3+noise(q*4.+t*.7));
        for(int k=0;k<3;k++){
            vec2 b=q*float(30-k*10)+vec2(1.+float(k),1.01+float(k)*.63)*t;
            b.x-=b.y*.46;
            vec2 cell=floor(b);vec2 f=fract(b)-.5;
            float w=hash(cell);
            f.x-=.7*(w-.5);f.y-=.7*(hash(cell+34.8)-.5);
            haze+=vec3(1.,.302,.065)*step(.78,w)*(.35+.31*sin(t*4.+w*70.))*exp(-length(f*vec2(107.,53.)));
        }
        haze+=grain*.035;
        col=mix(col,haze,logo);
    }
    if(t<28.&&still<.5)col*=1.-.28*smoothstep(.66,.895,uv.y);
    if(t>60.&&t<64.)col*=1.-.36*smoothstep(.65,.89,uv.y);
    if(t>=41.66&&t<42.67)col*=1.-.37*sin(3.14159*(t-41.66));
    if(crash>0.){
        col=mix(col,col.grb,.14*crash);
        col+=crash*((line-.5)*.075+grain*.18+sin(p.y*2300.)*.024);
    }
    float cover=window(18.2,18.6,19.82,20.04);
    col=mix(col,vec3(.011,.024,.036)+grain*.017,cover);
    col+=vec3(.47,.58,.75)*pulse*.48;
    float h=.099*story*(1.-logo)*(1.-still);
    col*=smoothstep(h-.001,h+.001,min(uv.y,1.-uv.y));
    outputColor=vec4(max(vec3(0),col*(1.-dark)),1.);
}


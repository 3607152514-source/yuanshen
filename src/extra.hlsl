// Native extensions. Styles 4..15 share one draw, a window texture and
// a constant buffer; no CPU particle updates or transient texture uploads.
cbuffer Scene:register(b0){
 float2 viewport; float2 size; float2 origin; float t; float style;
 float variant; float count; float strength; float quality;
};
Texture2D source:register(t0);
SamplerState bilinear:register(s0);
struct V {float4 p:SV_Position; float2 q:TEXCOORD0; float2 uv:TEXCOORD1;
 nointerpolation uint i:TEXCOORD2; nointerpolation float4 d:TEXCOORD3;};
float h(float n){return frac(sin(n*12.913+2.712)*7561.37);}
float h2(float2 p){
 float3 a=frac(p.xyx*float3(.1031,.103,.0973));
 a+=dot(a,a.yzx+33.33);
 return frac((a.x+a.y)*a.z);
}
float noise(float2 p){
 float2 b=floor(p),f=frac(p); f=f*f*(3-2*f);
 return lerp(lerp(h2(b),h2(b+float2(1,0)),f.x),lerp(h2(b+float2(0,1)),h2(b+1),f.x),f.y);
}
float2 rot(float2 p,float a){
 float s,c; sincos(a,s,c);return float2(c*p.x-s*p.y,s*p.x+c*p.y);
}
float petalTime(float2 uv){
 float wind=variant>.5?.13*(1-uv.y):.084*uv.y;
 return .051+.51*uv.x+wind+.053*sin(7*uv.y+uv.x*3)+.014*sin(23*uv.y-uv.x*7);
}
float fireAt(float2 uv) {
 float2 p=uv*float2(10,5)+float2(0,2.4*t);
 float n=.55*noise(p)+.28*noise(p*2.8)+.13*noise(p*6.1)+.04*noise(p*14.3);
 float tilt=variant>.5?.42*(uv.x-.5):.13*sin(3.4*uv.x-.5);
 return 1.094-1.31*t-uv.y+(.34*(n-.5)+tilt)*smoothstep(0,.2,t);
}
float feed(){return lerp(t,smoothstep(.0,.79,t),.64)+.19*t;}
float feedY(){return max(0,1-feed());
}
float seam(float y){
 return .46+.14*(.5-y)+.061*sin(y*11)+.054*(noise(float2(22*y,4))-.5)
      +.033*(noise(float2(54*y,3))-.5)+.012*(noise(float2(138*y,9))-.5);
}
float3 samplePic(float2 uv){return source.SampleLevel(bilinear,uv,0).rgb;}
float4 ink(float3 col,float a){return float4(col*a,a);}
#include "motion.hlsli"
#include "framing.hlsli"
#include "fracture.hlsli"
V vs(uint vid:SV_VertexID,uint iid:SV_InstanceID){
 V o=(V)0;
 float2 q=float2(vid==1||vid==3,vid>=2),p=origin+q*size;
 o.i=iid;o.d=0;o.q=q;o.uv=q;
 float unit=min(size.x,size.y);
 int mode=int(style)+1;
 if(variant>1.5 && t>0)geometry(o,p,q,mode);
 else if(variant<0){}
 else if(!iid){
    if(t>0 && (mode==5||mode==7))p=0;
    if(t>0 && (mode==9||mode==11||mode==14))p=q*viewport;
 }else{
    uint id=iid-1;
    uint groupID=mode==13?id/6:id;
    float a=h(groupID+10),b=h(groupID+200),c=h(groupID+97),f=0;
    float2 center=0,span=0;
    float turn=0;
    if(mode==5){
      fracture(o,p,id,vid);
    }else if(mode==7){
      float2 grid=variant>.5?float2(18,11):float2(36,22);
      uint cols=(uint)grid.x; float2 ij=float2(id%cols,id/cols),mid=(ij+.5)/grid;
      float lane=h(floor(ij.y/(variant>.5?1:3))+27);
      float born=.019+.465*(1-mid.x)+.066*lane+.025*a+.074*mid.y;
      f=saturate((t-born)/(.31+.075*b));
      float unlock=timed(0,.7,f);
      float2 delta=float2(f*f*(.12+.21*lane),-f*(.049+.07*lane)-.13*f*f)*strength;
      if(variant>.5)delta.y+=.082*sin(f*3.14159)*(lane-.2);
      delta.y+=.023*f*sin(lane*20+f*5+mid.x*3);
      p=origin+(mid+delta+(q-.5)*(1-.31*unlock-.68*f*f)/grid)*size;
      o.uv=(ij+lerp(q,.5,timed(.14,.84,f)))/grid;
      o.d=float4(f,c,a,b);
    }else if(mode==13){
      float strips=count/6;
      float x=(id/6+.5)/strips;
      // A fixed cutter in material coordinates. Each free end curls
      // while the root remains welded until the whole page has passed.
      float y=feedY(),v=(id%6+q.y)/6,cut=1-y;
      float release=timed(.711+.022*b,1,t);
      float fall=ramp(.707+.046*b,1,t);
      float2 uv=float2((id/6+q.x)/strips,y+v*cut);
      o.q.y=v;
      float arch=(.5+.5*sin(x*12+4*t))*.62+.38*b;
      float bend=timed(.13,.87,t)*(.24+.33*arch)*strength;
      float2 pos=uv;
      pos.y-=v*v*cut*bend*.81;
      pos.x+=v*v*cut*(.045*sin(x*8-5*t)+.029*(a-.5))*strength;
      pos.x+=fall*fall*(x-.5)*.09;
      pos.y+=fall*fall*(.57+.38*a);
      p=origin+pos*size;
      o.uv=uv;o.d=float4(fall,b,bend,release);
    }else{
      if(mode==4){
        float born=.106+.64*c;
        f=saturate((t-born)/(.158+.066*b));
        float2 seed=float2(a,1.094-born*1.31);
        seed.y+=fireAt(seed)+1.31*(t-born);
        center=seed+float2((.032*sin(f*3+id)+.052)*f,-f*(.17+.21*a))*strength;
        span=unit*(.004+.011*b)*float2(.56,1.34);turn=.31+.37*sin(6*f+id);
      }else if(mode==6){
        uint nx=quality>.5?9:6;
        float2 seed=(float2(id%nx,id/nx)+.1+.8*float2(a,b))/float2(nx,ceil(count/nx));
        f=saturate((t-petalTime(seed)+.038)/(.39+.106*c));
        float depth=.68+.58*c;
        float gust=sin(4*f+3.4*seed.y+2*seed.x);
        center=seed+float2(.23*f+.06*f*f,.27*f*f+.14*f*gust-.19*f+.03*f*sin(id+6*f))*depth*strength;
        float roll=cos(id+f*(6+4*b));
        span=unit*(.064+.076*c)*float2(.24+.56*abs(roll),1.);
        if(variant>.5){span*=float2(1.46,1.28);center.y+=.18*f*f;center.x-=.077*sin(3.14159*f);}
        turn=.8*sin(seed.y*5)+a*2+f*(2+b*3);o.uv=seed;
      }else if(mode==11){
        f=saturate((t-.025-.13*a)/(.24+.18*b));
        center=float2(seam(a),a)+float2((b-.5)*.96,(c-.5)*.66)*f;
        span=unit*float2(.053,.006); turn=atan2((c-.5)*size.y,(b-.5)*size.x);
      }else if(mode==14){
        f=saturate((t-.07-.59*c)/(.23+.10*a));
        float rad=length(size)*.5*(1-smoothstep(.01,.95,t));
        float angle=6.283*a+1.6*t+f*.54;
        center=.5+rot(float2(rad+unit*.22*f*b,0),angle)/size;
        span=unit*float2(.056,.008);turn=angle+1.26;
      }
      float fade=smoothstep(0,.105,f)*(1-smoothstep(.56,1,f));
      p=origin+center*size+rot((q-.5)*span*fade,turn);
      o.d=float4(f,c,fade,a);
    }
 }
 o.p=float4(p/viewport*float2(2,-2)+float2(-1,1),0,1);
 return o;
}
float inBox(float2 uv){return all(abs(uv-.5)<=.5)?1:0;}
float4 imageAt(float2 uv){return ink(samplePic(uv),inBox(uv));}
float4 glow(float3 col,float a){return float4(col*a,saturate(.72*a))*(.67*strength);}
float4 layer(V o,int mode){
 float4 result=0;
 float2 q=o.q*2-1;
 float age=o.d.x,seed=o.d.y;
 if(mode==5){
   result=silver(o);
 }
 else if(mode==7){
   float3 col=samplePic(o.uv);
   float3 dye=metal(col,.62)+float3(.12,.15,.155)*seed;
   col=lerp(col,dye,(.12+.7*o.d.z)*smoothstep(0,.23,age));
   result=ink(col,1-smoothstep(.52,1,age));
 }
 else if(mode==13){
   float roll=sin(o.q.y*6.2+seed*1.4-age*3.2);
   float light=1+o.d.z*(.33*roll-.27);
   float3 col=samplePic(o.uv)*light;
   col+=float3(.12,.12,.11)*pow(abs(q.x),16)*o.d.z;
   col*=1-.34*exp2(-o.q.y*16)*smoothstep(.06,.25,t);
   result=ink(col,1-smoothstep(.04,1,age));
 }
 else if(mode==6){
   float2 v=q; v.x+=.18*(v.y*v.y-.32);
   float notch=.27*exp2(-52*v.x*v.x)*(1-smoothstep(-.78,-.22,v.y));
   float d=length(float2(v.x*(1.22+.31*v.y),v.y-notch));
   float m=1-smoothstep(.82-.21*seed,.98,d);
   float3 col=lerp(float3(.80,.38,.49),float3(1,.87,.84),saturate(.45-.58*v.y+.26*seed));
   col+=.18*exp2(-46*abs(v.x))+.19*smoothstep(.70,.94,d);
   if(variant>.5){
     float2 leaf=float2(abs(q.x),-q.y+.18);
     float ang=atan2(leaf.x,leaf.y+.00001);
     float ray=min(2.,floor(ang/.81+.5));
     float2 l=rot(leaf,ray*.81);
     float len=1.03-ray*.168;
     float side=abs(l.x)+.021*sin(l.y*37);
     float outline=(.17+.05*ray)*saturate(1-abs(l.y/len-.45)*1.81);
     m=(1-smoothstep(outline-.04,outline+.03,side))*step(0,l.y)*step(l.y,len);
     m=max(m,(1-smoothstep(.014,.06,leaf.x))*step(-.68,leaf.y)*step(leaf.y,.04));
     col=lerp(float3(.86,.11,.024),float3(1,.67,.06),saturate(seed*.72+leaf.y*.42));
     col+=float3(.23,.21,.036)*exp2(-41*abs(l.x));
   }
   float3 original=samplePic(o.uv+q*.034);
   col=lerp(original,col*(.73+.27*seed),smoothstep(.02,.35,age));
   col*=.82+.18*cos(7*age+o.d.w*4);
   result=ink(col,m*o.d.z);
 }
 else{
 float bright=exp2(-3*dot(q,q))+1.25*exp2(-14*dot(q,q));
 result=glow(mode==11?(variant>.5?float3(1,.84,.28):float3(.73,.43,1)):(variant>.5?float3(.23,.78,1):float3(1,.54,.11)),bright*o.d.z);
 }
 return result;
}

// Particles above are instanced. The backing pass samples the captured window.
float4 dissolve(float2 uv,int mode){
 float3 col=samplePic(uv);
 float4 result=0;
 if(mode==4){
   float d=fireAt(uv);
   float n=noise(uv*float2(18,9)+float2(.62,1.55)*t);
   float heat=exp2(-abs(d)*21);
   float curl=heat*strength*smoothstep(.002,.105,t);
   float2 bend=float2((n-.5)*.049,-.025+.004*sin(uv.x*101+t*15))*curl;
   col=samplePic(uv+bend);
   float hot=exp2(-abs(d)*202);
   float ash=1-smoothstep(.005,.094,d);
   float3 flame=(float3(.63,.18,.035)*heat+float3(1,.86,.61)*hot)*strength*(.52+.61*n);
   float4 film=ink(lerp(col,float3(.044,.036,.031)*(.52+n),ash),smoothstep(-.014,.012,d));
   if(variant>.5)flame=flame.bgr*float3(.86,1.24,.94);
   result=film+float4(flame,(1-film.a)*saturate(heat*1.48))*smoothstep(.001,.068,t);
 }
 else{
 float d=petalTime(uv)-t+.08*(noise(uv*float2(18,12))-.5);
 float4 base=imageAt(uv+float2(-.021,.009)*exp2(-abs(d)*25)*strength*smoothstep(.0,.15,t));
 base.rgb+=(variant>.5?float3(1,.44,.075):float3(1,.67,.63))*exp2(-abs(d)*31)*.25*strength*smoothstep(.0,.13,t);
 result=base*smoothstep(-.069,.016,d);
 }
 return result;
}
float4 glitch(float2 uv){
 float tick=t*10;
 float block=floor(uv.y*23);
 float seed=.64*uv.y+.36*h(block);
 float band=frac(uv.y*1.12-1.55*t+.22);
 float pulse=exp2(-abs(band-.55)*15)*smoothstep(0,.19,t);
 float f=timed(.08+.52*seed,.58+.41*seed,t);
 float shift=(.024*pulse*sin(block+tick*2.3)+(seed-.5)*.44*f*f)*strength;
 float2 src=uv+float2(shift,0);
 float offset=(.4+2.4*pulse)*strength/size.x*smoothstep(.01,.19,t);
 float3 col=float3(samplePic(src+float2(offset,0)).r,samplePic(src).g,samplePic(src-float2(offset,0)).b);
 col=metal(col,.55*f);
 col+=pulse*(.1*h2(floor(uv*size))-.05);
 float lineAge=saturate(f*1.34-.32*frac(uv.y*23));
 return ink(col,(1-smoothstep(.35,1,lineAge))*inBox(src));
}
float4 television(float2 uv,float unit){
 float2 v=uv-.5;
 float close=timed(.0,.687,t), blink=timed(.604,.93,t);
 float2 scale=float2(1-.996*blink,1-.988*close);
 float2 src=v/scale;
 src.y*=1+close*.55*strength*src.x*src.x;
 float3 col=samplePic(src+.5);
 float scan=.5+.5*sin(uv.y*size.y*2.17);
 col=lerp(col,col*float3(.89,1,.95)*(.87+.16*scan),smoothstep(0,.16,t));
 float4 film=ink(lerp(col,float3(.84,1,.98),close*close),inBox(src+.5));
 float2 d=abs(v)*size/unit;
 float lineGlow=exp2(-max(0,d.x-.5*scale.x*size.x/unit)*49-abs(d.y)*92);
 float dotGlow=exp2(-length(d)*25);
 return (film+glow(float3(.81,1,.93),close*close*(lineGlow*.62+dotGlow*(.35+.77*blink))))*(1-smoothstep(.82,1,t));
}
float4 ripple(float2 uv){
 float2 p=(uv-.5)*size;
 float2 a=float2(variant>.5?.208*size.x:0,0);
 float2 v0=p-a,v1=p+a;
 float unit=min(size.x,size.y);
 float r0=length(v0),r1=length(v1);
 float extent=length(.5*size-a);
 float advance=lerp(t,timed(0,1,t),.29);
 float radius=extent*(advance*1.14-.046);
 float k=.078*unit;
 float mix=saturate(.5+.5*(r1-r0)/k);
 float r=lerp(r1,r0,mix)-k*mix*(1-mix)*step(.5,variant);
 float2 normal=lerp(v1/max(1,r1),v0/max(1,r0),mix);
 float d=(r-radius)/unit;
 float amplitude=smoothstep(.01,.16,t)*(1-smoothstep(.78,1,t));
 float slope=sin(58*d)*exp2(-abs(d)*15);
 float2 src=uv+normal*unit/size*(.039*slope*strength*amplitude);
 float rim=exp2(-abs(d)*166);
 float3 col=samplePic(src)*(1-.21*exp2(-abs(d-.025)*46)*amplitude);
 float sun=pow(saturate(.5-dot(normal,float2(.29,.38))),3);
 float3 light=float3(.83,.92,.94)*(rim*(.17+.76*sun)+.23*sun*abs(slope))*amplitude*strength;
 float alpha=smoothstep(-.014,.006,d);
 return ink(col+light,alpha);
}
float4 lightning(float2 uv){
 float strike=variant>.5?.189:.132;
 float f=ramp(strike,1,t),split=(.58*(1-pow(1-f,5))+.42*f)*strength;
 float4 outp=0;
 [unroll]for(int i=0;i<2;i++){
    float signX=i?1:-1;
    float2 shift=float2(.214*split*signX,.26*f*f-signX*(variant>.5?.155:.089)*split);
    float2 pivot=float2(.5+signX*.248,.5);
    float2 uv0=pivot+rot((uv-pivot-shift)*size,signX*.18*f)/size/(1-.52*timed(.11,1,f));
    float edge=(uv0.x-seam(uv0.y))*signX;
    float valid=step(0,edge)*inBox(uv0);
    float3 pic=samplePic(uv0)+(variant>.5?float3(1,.52,.08):float3(.53,.46,.92))*.36*exp2(-abs(edge)*93)*smoothstep(.018,.14,t)*(1-smoothstep(.05,.65,f));
    outp=lerp(outp,float4(pic,1),valid);
 }
 float x=uv.x-seam(uv.y);
 float flash=step(variant>.5?1-uv.y:uv.y,t/strike)*step(0,uv.y)*step(uv.y,1)*(1-smoothstep(strike,strike+.135,t));
 float branch=abs(x-.57*(uv.y-.37)+.023*sin(uv.y*41));
 float ray=exp2(-abs(x)*size.x*.85)*1.6+.5*exp2(-abs(x)*68)+.63*exp2(-branch*356)*step(.37,uv.y)*step(uv.y,.82);
 outp.rgb+=flash*((variant>.5?float3(1,.74,.21):float3(.74,.40,1))*ray*.78+.014*inBox(uv));
 outp.a=max(outp.a,flash*saturate(ray));
 return outp*(1-smoothstep(.52,1,f));
}
float4 bellows(float2 uv){
 float f=lerp(t,timed(.0,1,t),.71);
 float width=max(.004,1-f);
 float x=(uv.x-.07*f)/width;
 float crease=frac(x*5);
 float fold=abs(crease*2-1);
 float theta=sqrt(saturate(1-width*width))*strength;
 float z=(fold-.5)*theta*.17;
 float2 src=float2(x,.5+(uv.y-.5)/(1-z));
 float3 col=samplePic(src);
 float face=smoothstep(.485,.515,crease);
 float shadow=exp2(-fold*4.8);
 float spec=exp2(-abs(fold-.94)*27);
 float light=1+theta*(.075-.37*face-.38*shadow);
 col=col*light+(.06+.13*face)*spec*theta;
 return ink(col,inBox(src)*(1-timed(.76,.99,t)));
}
float4 shred(float2 uv){
 float d=uv.y-feedY();
 float shadow=exp2(-abs(d)*58)*smoothstep(.01,.15,t)*(1-smoothstep(.62,.76,t));
 return ink(samplePic(uv)*(1-.44*shadow),step(d,0));
}
float4 corona(float2 uv){
 float2 p=2*(uv-.5)*size/length(size);
 float r=length(p);
 float f=lerp(t,timed(0,1,t),.58);
 float radius=1.012*(1-f);
 float2 radial=p/max(.001,r);
 float angle=atan2(radial.y,radial.x+.0001);
 float key=pow(saturate(.5+.5*cos(angle+2.4-3.6*f)),4);
 float d=r-radius;
 float2 scene=.5+(uv-.5)*(1+.086*exp2(-abs(d)*29)*strength);
 float3 pic=samplePic(scene);
 float eclipse=variant>.5?smoothstep(-.019,.038,length(p+float2(.43,-.14)*radius)-.86*radius):1;
 float shade=lerp(1,.56+.44*eclipse,timed(.05,.44,t));
 float coverage=inBox(uv)*(1-smoothstep(-.004,.004,d));
 float4 base=ink(pic*shade*(1-.59*f),coverage);
 float rim=exp2(-abs(d)*length(size)*.48);
 float fire=noise(radial*14+float2(1.3,-1.6)*t);
 float halo=exp2(-abs(d)*(31-13*key))*(.2+.5*fire);
 float light=(.14+.93*key)*(rim+.48*halo);
 float3 hue=variant>.5?float3(.58,.79,.98):float3(1,.72,.42);
 float fade=timed(.02,.26,t)*(1-timed(.80,.995,t));
 float outside=length(max(0,abs(uv-.5)-.5)*size);
 light*=1-smoothstep(0,.14*min(size.x,size.y),outside);
 float3 spec=lerp(hue,1,.56*rim)*light*fade*strength;
 return (base+float4(spec,(1-base.a)*saturate(light*fade)))*(1-timed(.85,1,t));
}
float4 blinds(float2 uv){
 float y=uv.y*12;
 float order=floor(y)/12;
 float a=timed(.43*order,.59+.43*order,t);
 float c=cos(a*1.570796);
 float v=(frac(y)-.5)/max(.001,c);
 float3 pic=samplePic(float2(uv.x,(floor(y)+.5+v)/12));
 pic=pic*(.48+.52*c-.17*sin(3.14*a)*(.5+v))+float3(.22,.24,.25)*strength*exp2(-abs(v+.42)*22)*sin(3.14159*a);
 return ink(pic,step(abs(v),.5)*(1-smoothstep(.90,1,a)));
}
float4 rewind(float2 uv){
 float band=frac(uv.y+t*3.7);
 float echo=exp2(-abs(band-.58)*36);
 float lines=h2(float2(floor(uv.y*size.y),floor(t*38)));
 float amp=smoothstep(0,.2,t);
 float speed=timed(0,.93,t);
 float2 src=frac(uv+float2((lines-.5)*(.001+.024*echo)*amp*strength,1.12*speed));
 float3 pic=samplePic(src);
 pic=lerp(pic,float3(.65,.88,1)*dot(pic,float3(.24,.62,.14)),amp*.85);
 pic+=amp*(.36*lines*echo+.07*lines);
 float wipe=timed(.46,1,t);
 float mask=smoothstep(-.019,.012,1-uv.y-1.05*wipe+.008*lines*amp);
 return ink(pic,mask);
}
float4 cursorFade(float2 uv){
 float f=timed(.0,.71,t);
 float2 v=uv-.5;
 float2 scale=float2(1-.996*f,1-.67*timed(.24,.8,t));
 float2 src=v/scale+.5;
 float glow=exp2(-.19*abs(v.x)*size.x-68*max(0,abs(v.y)-.17));
 float4 pic=ink(lerp(samplePic(src),float3(.78,.97,.88),f),inBox(src));
 return (pic+float4(.25,.86,.47,.54)*glow*f*strength)*(1-.86*smoothstep(.71,.78,t)*(1-smoothstep(.78,.84,t)))*(1-smoothstep(.85,.997,t));
}
float4 effect(V o){
 if(t>=1)return 0;
 if(t<=0)return float4(samplePic(o.uv),1);
 int mode=int(style)+1;
 if(variant<0)return ink(samplePic(o.uv),1-timed(.015,.96,t));
 if(variant>1.5){
   if(o.i)return precisionLayer(o,mode);
   if(mode==8)return scan(o.uv);
   if(mode==9)return wire(o.uv);
   if(mode==14)return shutter(o.uv);
   return 0;
 }
 if(o.i)return layer(o,mode);
 float2 uv=(o.p.xy-origin)/size;
 [branch]if(mode==4||mode==6)return dissolve(uv,mode)*(1-smoothstep(.91,1,t));
 [branch]if(mode==8)return variant>.5?rewind(uv):glitch(uv);
 [branch]if(mode==9)return variant>.5?cursorFade(uv):television(uv,min(size.x,size.y));
 [branch]if(mode==10)return ripple(uv)*(1-smoothstep(.89,1,t));
 [branch]if(mode==11)return lightning(uv);
 [branch]if(mode==12)return variant>.5?blinds(uv):bellows(uv);
 [branch]if(mode==13)return shred(uv);
 [branch]if(mode==14)return corona(uv);
 return 0;
}


// Short, smooth run-out on sub-pixel features. At t=0 the texture is untouched.
float4 ps(V o):SV_Target {
 float4 c=effect(o);
 if(t<=0)return c;
 return saturate(c)*frameEdge(o.p.xy)*(1-smoothstep(.945,1,t));
}

// Inverse mappings in pixel space. Only the petal boundary emits extra quads.
// All coordinates are functions of phase, including the reverse pass.
cbuffer Frame : register(b0) {
 float2 view; float2 size; float2 origin; float t; float mode;
 float alt; float count; float strength; float full;
 float2 dock; float span; float edge;
};
Texture2D photo:register(t0);
SamplerState hold:register(s0);
static const float pi=3.14159265;
float ease(float a,float b){return smoothstep(a,b,t);}
float cosine(float x){return .5-.5*cos(pi*saturate(x));}
float bell(float x){return exp2(-x*x);}
float2 rotate(float2 v,float a){
 float sn,cs;sincos(a,sn,cs);return float2(v.x*cs-v.y*sn,v.x*sn+v.y*cs);
}
float2 orient(float2 q){return float2(alt>.5?q.x:1-q.x,q.y);}
float unit(){return min(size.x,size.y);}
float2 pin(){return min(.085,unit()*float2(.067,.057)/size);}
float4 rgba(float3 c,float a){a=saturate(a);return float4(saturate(c)*a,a);}
float3 readSheet(float2 uv){
 float2 dx=ddx(uv),dy=ddy(uv);
 float footprint=max(length(dx*size),length(dy*size));
 float3 result;
 [branch] if(full<.5||footprint<1.65)result=photo.SampleLevel(hold,uv,0).rgb;
 else {
   float2 a=(dx+dy)*.235,b=(dx-dy)*.235;
   result=(photo.SampleLevel(hold,uv-a,0).rgb+photo.SampleLevel(hold,uv+a,0).rgb+
           photo.SampleLevel(hold,uv-b,0).rgb+photo.SampleLevel(hold,uv+b,0).rgb)*.25;
 }
 return result;
}
float coverage(float2 uv){
 float2 d=min(uv,1-uv)/clamp(fwidth(uv),.000001,.35);
 return saturate(.5+min(d.x,d.y));
}
float4 sheet(float2 q,float light,float3 spec,float opacity){
 return rgba(readSheet(orient(q))*light+spec,coverage(q)*opacity);
}
float petalDist(float2 q){
 return .62*q.x+.38*q.y+.038*sin(q.y*6+q.x*3.7)+.017*sin(q.y*14-q.x*5);
}
float2 gust(float2 q,float age){
 float b=smoothstep(.05,.91,age);
 float2 warp=float2(.09*sin(4*q.y+age*4),-.09*sin(q.x*4.+age*4));
 return lerp(q+warp*b,pin(),b*.73);
}
struct V {
 float4 pos:SV_POSITION;
 float2 param:TEXCOORD0;
 nointerpolation float4 info:TEXCOORD1;
};
// Skip empty pixels on a monitor-sized overlay. A small guard band is
// retained for analytic edge coverage, even on the final few scanlines.
float2 extent(float2 st){
 if(t<=0)return origin+st*size;
 float2 lo=origin,hi=origin+size;
 if(mode<.5){
   bool side=edge>=1.5,neg=edge==1||edge==2;
   float2 dst=dock-origin,s=size;
   if(side){dst=dst.yx;s=s.yx;}
   if(neg)dst.y=s.y-dst.y;
   float h=max(s.y,dst.y),contact=acos(1-2*saturate(1-s.y/h))/pi;
   float start=max(.065,(.50-contact)/max(.01,1-contact));
   float y=h*cosine((t-start)/(1-start)),bottom=min(y+s.y,h);
   float2 a=float2(min(0,dst.x-span*.5),neg?s.y-bottom:y);
   float2 b=float2(max(s.x,dst.x+span*.5),neg?s.y-y:bottom);
   lo+=side?a.yx:a;hi=origin+(side?b.yx:b);
 }else if(mode<1.5){
   float reach=length(size)*(1-ease(.09,1));
   float2 center=origin+orient(pin())*size;
   lo=center-reach;hi=center+reach;
 }else if(mode<2.5){
   lo.y-=.095*size.y;hi.y+=.18*size.y;
 }else if(mode<3.5 || (mode>4.5&&mode<5.5) || mode>8.5){
   float w=mode<3.5?1-ease(.30,1):mode<5.5?1-ease(.095,1):1-ease(.20,1);
   float2 center=origin+orient(pin())*size;
   float2 pad=mode>8.5?.055*size*w:0;
   lo=lerp(center,lo,w)-pad;hi=lerp(center,hi,w)+pad;
 }else if(mode<4.5){
   float w=1-ease(.49,1);
   float2 center=origin+size*(alt>.5?float2(.5,.034):float2(.966,.5));
   float2 pad=size*(alt>.5?float2(.077,.005):float2(.005,.077));
   lo=lerp(center,lo,w)-pad;hi=lerp(center,hi,w)+pad;
 }else if(mode<6.5){
   lo-=size*.16;hi+=size*.16;
 }else{
   lo-=size*.1;hi+=size*.1;
 }
 return lerp(floor(lo)-3,ceil(hi)+3,st);
}
V vs(uint id:SV_VertexID,uint inst:SV_InstanceID){
 V v=(V)0;float2 st=float2(id&1,id>>1);
 float2 px=extent(st);
 v.info.w=-1;
 if(inst>0){
   float i=inst-1;
   float4 h=frac((i+.78)*float4(.618034,.324718,.754878,.414214));
   float2 seed=float2((i+.5)/max(count,1),.04+.92*h.x);
   float birth=.015+.693*(1-saturate(petalDist(seed)));
   float u=saturate((t-birth)/(.94+.055*h.z-birth));
   float f=u*u*(2.35-1.35*u);
   float2 start=gust(seed,birth),p=lerp(start,pin(),f);
   float arc=sin(u*pi)*strength;
   p+=float2(.11*(h.w-.34)*arc, (.14*sin(start.x*5.1+u*4)+.23*(h.y-.53))*arc);
   float flip=cos(u*7.4+h.z*6.28);
   float angle=atan2((start.y-pin().y)*size.y,max(.01,(start.x-pin().x)*size.x));
   float2 local=st*2-1;
   if(alt<.5)local.x=-local.x;
   float s=clamp(unit()*.047,5,32)*(.46+.74*h.w)*(1-.64*f);
   float2 d=rotate(local*float2(1.18,.22+.61*abs(flip)),angle+.7*sin(5*u+h.y*5)+u*1.5)*s;
   px=origin+orient(p+d/size)*size;
   v.param=local;
   v.info=float4(orient(seed),flip,smoothstep(0,.093,u)*(1-smoothstep(.71,1,u)));
 }
 v.pos=float4((px/view*2-1)*float2(1,-1),0,1);return v;
}
float4 petal(V v){
 float2 a=v.param;float u=saturate(.5+.5*a.x);
 float width=(.57+.44*u)*sqrt(saturate(1-a.x*a.x));
 float d=max(abs(a.y-.08*a.x*a.x)-width,abs(a.x-.085)-.87);
 d=max(d,a.x-.96+.18*bell((a.y-.08)*7));
 float3 tint=photo.SampleLevel(hold,v.info.xy,0).rgb;
 float flip=v.info.z;
 float3 col=lerp(float3(.96,.6,.74),float3(1,.91,.91),saturate(.32+flip*.5+.23*a.y));
 col=lerp(col,tint,.22)+float3(.092,.085,.06)*bell((a.y-.03)*12);
 return rgba(col,v.info.w*saturate(.5-d/max(.015,fwidth(d))));
}
// Bend the walls of a stationary funnel, then translate the unchanged scanlines.
// Rotate into taskbar coordinates first, for all four monitor edges.
float4 genie(float2 px){
 bool side=edge>=1.5,negative=edge==1||edge==2;
 float2 p=px-origin, dest=dock-origin,s=size;
 if(side){p=p.yx;dest=dest.yx;s=s.yx;}
 if(negative){p.y=s.y-p.y;dest.y=s.y-dest.y;}
 float h=max(dest.y,s.y);
 float ratio=saturate(1-s.y/h);
 float contact=acos(1-2*ratio)/pi;
 float start=max(.065,(.50-contact)/max(.01,1-contact));
 float advance=cosine((t-start)/(1-start));
 float bend=cosine(t/.50);
 float y=p.y/max(h,1);
 float pinch=bend*cosine(y);
 float width=lerp(s.x,min(span,s.x*.42),pinch);
 float center=lerp(s.x*.5,dest.x,pinch);
 float2 uv=float2((p.x-center)/width+.5,(p.y-advance*h)/s.y);
 float gate=saturate(.5+h-p.y);
 if(negative)uv.y=1-uv.y;
 if(side)uv=uv.yx;
 float rim=bell((abs((p.x-center)/width)-.47)*21);
 float silk=sin(pi*saturate(y))*bend*strength;
 return rgba(readSheet(uv)*(1-.12*silk)+float3(.055,.086,.099)*silk*rim,gate*coverage(uv));
}
float4 foldSheet(float2 q){
 // z is the extent of the trailing panel after projection. Negative means facing back.
 float angle=pi*.975*ease(.005,.756);
 float z=cos(angle),lift=sin(angle);
 float slide=ease(.49,1);
 float2 p=alt>.5?q.yx:q;
 float2 s=alt>.5?size.yx:size;
 float w=max(.0002,1-slide);
 float h=max(.0005,1-.13*lift-.99*slide);
 float x=(p.x-.034*slide)/w;
 float y=(p.y-.5)*2/h;
 float u=(x-.5)/((z<0?-1:1)*max(.0002,abs(z)));
 float2 back=float2(.5+u,.5+.5*y/(1+.26*u*lift));
 float2 face=float2(x,.5+.5*y);
 float dist=(.5-x)*s.x*w;
 float contact=(1-smoothstep(0,.026*s.x+1,abs(dist)))*lift;
 float shade=1-.25*contact-.24*lift*smoothstep(.17,.5,x)*smoothstep(.32,.61,t);
 float crease=bell(dist/1.12)*smoothstep(0,.14,t);
 float3 a=readSheet(alt>.5?face.yx:float2(1-face.x,face.y))*shade+.14*crease;
 float3 b=readSheet(alt>.5?back.yx:float2(1-back.x,back.y));
 if(z<0)b=lerp(b,float3(.75,.80,.84),.36);
 b=b*(1-.57*lift)+.22*bell((angle-.81)*3.5)+.14*crease;
 float af=coverage(float2(face.x*2,face.y)),ab=coverage(float2(u*2,back.y));
 float4 base=rgba(a,af),flap=rgba(b,ab);
 if(z>0 && abs(dist)<1.3 && abs(y)<1)return rgba(lerp(a,b,saturate(.5-dist)),1);
 return (flap+base*(1-ab))*(1-smoothstep(.946,1,t));
}
float4 drop(float2 q){
 float collect=ease(0,.68),fly=ease(.35,1),neck=sin(pi*fly)*strength;
 float2 center=lerp(.5,pin(),fly);
 center.y+=.085*neck;
 float2 dims=max(.002,lerp(size*.5,unit()*.29,collect)*(1-fly*.956));
 float2 p=(q-center)*size;
 float2 dir=normalize((pin()-.5)*size);
 float along=dot(dir,p)/max(1,min(dims.x,dims.y));
 float accel=neck*smoothstep(-.4,1.8,along);
 float2 local=p-dir*dot(dir,p)*.52*accel;
 float2 crosswind=local-dir*dot(dir,local);
 local+=crosswind*(.36*neck+accel*accel*.81);
 float radius=collect*min(dims.x,dims.y);
 float2 b=abs(local)-dims+radius;
 float d=length(max(b,0))+min(0,max(b.x,b.y))-radius;
 float2 v=local/dims;
 float2 norm=normalize(v+float2(0,.0001));
 float z=sqrt(saturate(1-dot(v,v)));
 float3 tex=readSheet(orient(.5+.5*v*(1-z*.31*collect)));
 float fresnel=exp2(-abs(d)*.23);
 float gleam=pow(saturate(dot(norm,normalize(float2(.43,-.91)))),24);
 float arc=bell((d+radius*.12)/max(1.,radius*.048))*gleam;
 float3 col=tex*(1-.17*collect*(1-z))+
    collect*float3(.77,.91,1)*(.36*fresnel+.73*arc+.12*gleam);
 return rgba(col,saturate(.5-d/max(.9,fwidth(d)))*(1-ease(.931,1)));
}
float4 ps(V v):SV_Target{
 if(t>=1)return 0;
 float2 p=(v.pos.xy-origin)/size;
 if(t<=0)return rgba(photo.SampleLevel(hold,p,0).rgb,coverage(p));
 if(mode<.5)return genie(v.pos.xy);
 float2 q=orient(p),a=pin();
 float end=1-ease(.918,1);
 float swell=sin(pi*t)*strength;
 if(mode<1.5){
   float shrink=max(.002,1-ease(.09,1));
   float2 d=(q-a)*size/shrink;
   float r=length(d)/length(size);
   float force=1/(1+4*r);
   float arc=(2.32*ease(.0,.92)+.46*swell)*force*strength;
   float2 u=rotate(d,-arc)*(1+1.62*force*ease(.005,.91))/size+a;
   float sheen=bell((r-.48+.47*t)*10)*swell;
   return sheet(u,1-.32*swell*force,float3(.09,.12,.14)*sheen,end);
 }
 if(mode<2.5){
   float slide=ease(.075,1);
   float w=max(.001,1-slide);
   float u=(q.x-a.x*slide)/w;
   float x=saturate(u);
   float bend=cosine(x);
   float wave=x*8.5-6.3*t+.55*sin(7*x+2*t);
   float fold=sin(wave)+.31*sin(wave*2+.6);
   float h=max(.001,(1-ease(.0+.39*bend,.72+.28*bend))*(1+.061*fold*swell));
   float base=a.y*(1-h)+.062*swell*fold*smoothstep(.05,.51,x);
   float y=(q.y-base)/h;
   float f=wave+.52*y;
   float shine=swell*bell(3*(sin(f)-.81));
   float3 spec=float3(.13,.16,.19)*shine;
   return sheet(float2(u,y+.036*sin(pi*saturate(y))*sin(f*2)*swell),
     1+(.125*sin(f+.61)-.08+.07*cos(2*f))*swell,spec,end);
 }
 if(mode<3.5){
   // A travelling compression front. The trailing edge moves last.
   float leading=ease(0,.64),trailing=ease(.30,1);
   float x=(q.x-a.x*trailing)/max(.001,1-trailing);
   float curve=1-saturate(x);
   float h=max(.0003,1-lerp(trailing,leading,curve*curve*(3-2*curve)));
   float y=(q.y-a.y*(1-h))/h;
   float u=x/(1+(1-saturate(x))*(leading-trailing)*1.67);
   float lane=bell((x-.48)*4)*(leading-trailing);
   return sheet(float2(u,y),1-.08*lane,.072*lane,end);
 }
 if(mode<4.5)return foldSheet(alt>.5?p:q);
 if(mode<5.5){
   float f=ease(.095,1),w=max(.001,1-f);
   float2 xy=(q-a*f)/w;
   // Two ordered, monotone stretches keep the material continuous even
   // when opposite edges are under very different tension.
   float s=saturate(xy.y);
   float bow=sin(pi*s)*swell;
   float x=(xy.x-.092*bow)/max(.15,1-.295*bow-.13*swell*(1-s));
   float u0=saturate(x);
   float pull=sin(pi*u0)*sin(pi*ease(.035,.97))*strength;
   float y=(xy.y-.07*pull)/(1-.316*pull-.38*swell*(1-u0)*(1-u0));
   float2 u=float2(x,y);
   float2 bulge=4*saturate(u)*(1-saturate(u));
   float sheen=swell*bulge.x*bulge.y;
   return sheet(u,1-.13*swell+.085*sheen,float3(.047,.076,.095)*sheen,end);
 }
 if(mode<6.5)return drop(q);
 if(mode<8.5){
   if(v.info.w>=0)return petal(v);
   float b=ease(.05,.91);
   float2 u=q;
   [unroll]for(int k=0;k<4;k++){
     u+= (q-gust(u,t))/max(.27,1-.73*b);
   }
   float d=(.015+.693*(1-petalDist(u))-t);
   float edgeFade=lerp(1,smoothstep(-.024,.032,d),ease(0,.083));
   float3 spec=float3(.25,.13,.16)*bell(d*39)*ease(0,.09);
   return sheet(u,1-.12*bell(d*13),spec,edgeFade*(1-ease(.67,.779)));
 }
 float2 d=(q-a)*size;
 float travel=ease(.126,.85);
 float r=length(d)/length(size);
 float front=r-.94*(1-(1-t)*(1-t));
 float back=r-.88*(1-travel);
 float incoming=smoothstep(.19,.59,travel);
 float wave=lerp(sin(front*41)*bell(front*6.9),-sin(back*49)*bell(back*7.5),incoming);
 float pressure=ease(.20,1);
 float z=1+.27*pressure*bell((r-.26)*3.2)+.022*wave*swell/max(.32,r+.18);
 float2 u=a+d/size*z/max(.001,1-pressure);
 float3 spec=float3(.11,.19,.225)*lerp(bell((front+.018)*73),bell((back-.016)*77),incoming)*swell;
 return sheet(u,1-.132*swell*wave,spec,end);
}


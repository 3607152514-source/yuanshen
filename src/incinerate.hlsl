// INCINERATE | All motion is sampled at absolute elapsed time.
// The immutable field encodes *when* each piece of paper lets go.
cbuffer Scene : register(b0) {
 float2 viewport, size, origin;
 float t, style, variant, count, strength, quality;
};
Texture2D<float4> photo:register(t0);
Texture2D<float> fuel:register(t3);
Texture2D<float4> noiseTile:register(t4);
SamplerState clampTex:register(s0);
SamplerState tile:register(s1);
#include "framing.hlsli"

float2 quad(uint id){return float2(id==1||id==3,id>=2);}
float4 basis(float2 p){
 float2 f=frac(p);
 return noiseTile.SampleLevel(tile,(floor(p)+f*f*(3-2*f)+.5)*(1./256.),0);
}
float2 skew(float2 p){return float2(.8*p.x+.6*p.y,.8*p.y-.6*p.x);}
struct BakeV{float4 p:SV_Position;float2 uv:TEXCOORD0;};
BakeV bake_vs(uint id:SV_VertexID){
 BakeV o;o.uv=quad(id);o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;
}
float4 bake_ps(BakeV o):SV_Target{
 float2 uv=o.uv,p=uv*float2(1.45,1);
 // Two early sites and two late ones, all on the perimeter.
 float a=.014+length((uv-float2(.215,1))*float2(1.16,.90));
 float b=.098+length((uv-float2(1,.625))*float2(1.11,1.04));
 float c=.255+length((uv-float2(.66,0))*float2(1.18,1.22));
 float d=.365+length((uv-float2(0,.26))*float2(1.22,1.18));
 float distance=min(min(a,b),min(c,d));
 float radius=min(min(a-.014,b-.098),min(c-.255,d-.365));
 // Smoothly displace the broad front, then add much smaller fibre-scale notches.
 float2 twist=basis(skew(p)*4.9+8.2).xy-.5;
 float2 wave=p+.097*twist+.027*(basis(p*17+2*twist).zw-.5);
 float coarse=basis(wave*7.7).r-.5;
 float ridges=basis(skew(wave)*20.5+coarse*1.7).g-.5;
 float breaks=basis(wave*49+twist*4).b-.5;
 float grain=basis(skew(wave)*118).r-.5;
 float pulp=basis(p*288).g-.5;
 float irregular=.153*coarse+.068*ridges+.032*breaks+.017*grain+.008*pulp;
 distance+=irregular*smoothstep(.0,.17,radius);
 float arrival=distance+.102*distance*distance+.025*smoothstep(.25,.65,distance);
 arrival=.788+min(0,arrival-.788)+.082*(1-exp2(-max(0,arrival-.788)*19));
 return float4(clamp(arrival,.008,.868),0,0,1);
}
// Orient the same material for narrow windows. Reflecting about the
// anti-diagonal keeps the first match at the lower left. The picture itself
// and the gravity vector are never transposed.
float2 fieldUV(float2 uv){return size.y>1.08*size.x?1-uv.yx:uv;}
float at(float2 uv){return fuel.SampleLevel(clampTex,fieldUV(uv),0);}
float hash(float n){return frac(sin(n*19.1453+8.7184)*2197.5);}
float2 spin(float2 v,float a){
 float s,c;sincos(a,s,c);return float2(c*v.x-s*v.y,s*v.x+c*v.y);
}
struct V{
 float4 p:SV_Position;
 float2 uv:TEXCOORD0;
 nointerpolation uint id:TEXCOORD1;
 nointerpolation float4 life:TEXCOORD2;
 nointerpolation float2 root:TEXCOORD3;
};
V vs(uint vid:SV_VertexID,uint iid:SV_InstanceID){
 V o=(V)0;
 float2 q=quad(vid);
 float unit=min(size.x,size.y);
 // Enough headroom for buoyant flames, bounded independently of the desktop size.
 float2 pos=origin+q*size;
 o.id=iid;o.uv=q;
 if(!iid){
   if(t>0){
     pos+=unit*float2((q.x-.5)*.14,lerp(-.21,.027,q.y));
     o.uv=(pos-origin)/size;
   }
 }else{
   uint i=iid-1;
   float k=float(i)+1;
   float a=hash(k),b=hash(k+53),c=hash(k+27);
   bool flake=i%4==0;
   // A low-discrepancy set keeps the compact tier a subset of the full one.
   float2 root=frac(float2(.754877666,.569840296)*k+float2(.172,.421));
   // Last glowing contacts stay near the final pocket, never at a synthetic time.
   if(i%11==1)root=float2(.21,.074)+root*float2(.22,.19);
   root=fieldUV(root);
   float birth=at(root);
   float span=flake?.24+.102*b:.20+.142*c;
   float u=saturate((t-birth)/max(.001,min(span,.997-birth)));
   float wind=.65*sin(root.x*8+birth*4+u*3)+.35*cos(root.y*9+u*5);
   float2 v=float2(.052*wind+.034*(a-.25),0);
   float turn=0;
   float2 dims=0;
   if(flake){
     float fold=cos(u*(3.1+2.5*c)+.58);
     v.x+=.042*sin(3.5*u+k);
     v.y=.174*u-.085-.04*c;
     dims=unit*(.022+.036*c)*float2(.17+.65*abs(fold),.81+.42*b);
     turn=k*1.73+u*(1.52+1.28*b);
   }else{
     v.x+=.026*sin(k+u*4.6);
     v.y=-.097-.134*b-.065*u;
     dims=float2(max(2.35,unit*(.004+.005*c)),max(4.,unit*(.012+.022*b)));
     turn=atan2(v.x,-v.y);
   }
   float visible=smoothstep(0,.094,u)*(1-smoothstep(flake?.44:.66,1,u));
   float2 center=origin+root*size+unit*v*u*strength;
   pos=center+spin((q-.5)*dims*(.48+.52*visible)*step(.00001,visible),turn);
   o.life=float4(u,visible,flake?1:0,a);
   o.root=root;
 }
 o.p=float4(pos/viewport*float2(2,-2)+float2(-1,1),0,1);
 return o;
}
float4 premul(float3 rgb,float alpha){return float4(saturate(rgb)*alpha,alpha);}
float4 over(float4 a,float4 b){return a+b*(1-a.a);}
float4 debris(V o){
 float2 q=o.uv*2-1;
 float u=o.life.x,fade=o.life.y,a=o.life.w;
 float4 result=0;
 if(o.life.z>.5){
   float tooth=basis(o.uv*float2(5,3)+a*21).x;
   float cut=max(abs(q.x+.24*q.y)+.19*q.y,abs(q.y-.23*q.x))+.31*tooth;
   cut=max(cut,.67*abs(q.x-q.y)+.19*tooth);
   cut+=.26*exp2(-abs(q.y+a-.72)*11)*saturate(q.x);
   float alpha=1-smoothstep(.69,1.01,cut);
   float3 pic=photo.SampleLevel(clampTex,o.root+q*.015,0).rgb;
   float face=abs(cos(u*4.76+a));
   float3 coal=lerp(float3(.12,.097,.086),float3(.56,.49,.413),face*tooth);
   float3 ash=lerp(pic*.52,coal,smoothstep(.0,.35,u));
   ash+=float3(1,.34,.081)*exp2(-u*6.5)*smoothstep(.26,.72,cut);
   result=premul(ash,fade*alpha);
 }else{
   float core=exp2(-5*q.x*q.x-3*q.y*q.y);
   float heat=1-smoothstep(.18,.96,u);
   result=premul(lerp(float3(.57,.12,.019),float3(1,.58+.30*a,.21),heat),
               fade*core*(.65+.35*strength));
 }
 return result;
}

// Backtrace the rising gas into nearby burning paper.
// Only recently heated points can feed light. Outside the sheet there is no fuel.
float plume(float2 uv,float amount){
 float2 hit=abs(uv-.5)-.5;
 float alive=1-smoothstep(-.008,.015,max(hit.x,hit.y));
 return alive*(1-smoothstep(.0,.032+amount*.46,abs(t-at(uv)-amount*.29)));
}
float4 burn(float2 uv){
 float unit=min(size.x,size.y);
 float2 metric=size/unit;
 float2 p=uv*metric;
 float delta=at(uv)-t;
 bool paper=all(abs(uv-.5)<.5);
 float width=clamp(.63*fwidth(delta),.0016,.012);
 // Bound the expensive turbulent region around the reaction. On intact
 // paper the cheap path returns the original texel. Both sides of the
 // active interval have a soft shoulder to avoid a moving cut-off.
 float cold=quality>.5?.234:.192;
 float spent=quality>.5?.405:.345;
 float4 outputColor=0;
 [branch] if(delta>cold){
   if(paper)outputColor=float4(photo.SampleLevel(clampTex,uv,0).rgb,1);
 }else if(delta>=-spent){
 float nearFire=smoothstep(-spent,-spent+.062,delta)*(1-smoothstep(cold-.053,cold,delta));
 float start=smoothstep(.0,.055,t)*nearFire;
 float end=1-smoothstep(.90,.999,t);
 // An updraft with steadily advected eddies. Vary both the path length
 // and lateral drift to avoid making separated copies of the isochrone.
 float2 path=p+float2(.031*sin(11*p.y+t*3),t*.69);
 float4 lift=basis(skew(path)*7.6);
 float2 drift=(lift.xy-.5)*.062;
 float4 eddy=basis((path+drift)*float2(28,13)+float2(1.3,1.94)*t);
 float4 wisps=eddy.wzxy;
 [branch] if(quality>.5)wisps=basis(skew(path+drift+(eddy.zw-.5)*.017)*46.2);
 float turbulence=.44*lift.z+.39*eddy.y+.17*wisps.z;
 float2 up=float2((lift.x-.5)*.81+(eddy.r-.5)*.39+.07,1)/metric;
 float2 from=uv+(wisps.yw-.5)*.006/metric;
 float loft=.014+.122*turbulence*turbulence+.035*eddy.z;
 float2 gas=up*loft;
 float f1=plume(from+gas*.14,loft*.14);
 float f2=plume(from+gas*.46,loft*.46);
 float f3=plume(from+gas,loft);
 float f4=0;
 [branch] if(quality>.5)f4=plume(from+gas*1.54+drift*.28/metric,loft*1.54);
 float depth=.49*f1+.335*f2+.20*f3+.103*f4;
 float turbulenceMask=smoothstep(.19,.81,turbulence+.12*(wisps.r-.5));
 float blaze=depth*(.24+1.19*turbulenceMask);
 // Cooler smoke samples the char line after the original paper has gone.
 float2 ashUV=uv+up*(.029+.108*lift.y)+.36*drift/metric;
 float age=t-at(ashUV);
 float soot=smoothstep(.018,.077,age)*(1-smoothstep(.077,.225,age));
 float smoke=soot*(.048+.15*eddy.z)*(.46+.54*lift.z)
             *(1-smoothstep(.49,.54,max(abs(ashUV.x-.5),abs(ashUV.y-.5))));
 float3 rgb=0;

 float4 sheet=0;
 [branch] if(paper && delta>-width && t<.90){
   float heat=1-smoothstep(.01,.132,delta);
   float2 flutter=(eddy.xz-.5)*.013+(wisps.xy-.5)*.004;
   float2 curl=float2(.008*(lift.y-.5),.013)*exp2(-abs(delta-.027)*49);
   float2 src=uv+(curl+flutter)*heat*start*strength/metric;
   rgb=photo.SampleLevel(clampTex,src,0).rgb;
   float lum=dot(rgb,float3(.23,.67,.10));
   float2 fiber=basis(p*float2(225,154)).xy;
   float crease=.87+.13*fiber.x;
   float scorch=1-smoothstep(.038,.12,delta*crease);
   float charred=1-smoothstep(.017,.078,delta+.013*(fiber.x-.5));
   float3 toasted=rgb*float3(.82,.52,.30)+float3(.115,.043,.011);
   float3 carbon=float3(.078,.062,.055)*(.4+.91*fiber.y+.41*lum);
   float3 dry=lerp(lerp(rgb,toasted,scorch),carbon,charred);
   // Light grazing across the curled lip picks up a sliver of pale ash.
   float mineral=exp2(-abs(delta-.022)*124)*saturate((fiber.y-.34)*2.1);
   dry+=float3(.19,.156,.121)*mineral*(.22+.78*lift.z);
   float fold=exp2(-abs(delta-.074)*62);
   dry*=1-.25*fold*strength;
   dry+=float3(.15,.115,.09)*exp2(-abs(delta-.10)*92)*lift.w;
   float heatCore=exp2(-abs(delta)*49);
   dry+=float3(.59,.083,.011)*heatCore*(.29+.86*fiber.x);
   sheet=premul(lerp(rgb,dry,start),smoothstep(-width,width,delta));
 }
 float edge=exp2(-abs(delta)/max(.0056,width*.84));
 float intensity=saturate(.34+eddy.z*.65+(wisps.x-.5)*.67);
 float filament=paper?smoothstep(.01,.74,edge*intensity*1.51):0;
 // No overbright line from grazing the final straight border of the paper.
 filament*=1-smoothstep(.83,.877,t);
 float plumeFade=1-smoothstep(.78,.923,t);
 float gasAlpha=smoothstep(.05,.91,blaze)*.85*plumeFade;
 float3 gasColor=lerp(float3(.42,.062,.018),float3(1,.39,.049),smoothstep(.11,.83,blaze));
 gasColor=lerp(gasColor,float3(1,.88,.52),smoothstep(.76,1.36,blaze));
 // Keep dark carbon visible underneath the tongues.
 gasAlpha*=1-.25*exp2(-abs(delta-.022)*46);
 float4 fire=premul(gasColor,gasAlpha*strength*start);
 float4 front=premul(lerp(float3(.90,.175,.026),float3(1,.87,.46),intensity*intensity),filament*start*(.57+.43*strength));
 float4 haze=premul(float3(.444,.424,.405),saturate(smoke*start*end));
 outputColor=over(front,over(fire,over(sheet,haze)));
 }
 return outputColor;
}
float4 ps(V o):SV_Target {
 if(t<=0)return float4(photo.SampleLevel(clampTex,o.uv,0).rgb,1);
 if(t>=1)return 0;
 float4 result=0;
 [branch] if(o.id!=0)result=debris(o);
 else result=burn((o.p.xy-origin)/size);
 return result*frameEdge(o.p.xy);
}




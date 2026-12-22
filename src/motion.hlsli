// Projection, phase offsets and surface shading for precision variants.
// id 0 draws the backing surface for single-pass effects, otherwise the
// geometry instances cover the entire window at rest.
float ramp(float a,float b,float x) {return saturate((x-a)/(b-a));}
float ease5(float x){return x*x*x*(10+x*(-15+6*x));}
float timed(float a,float b,float x){return ease5(ramp(a,b,x));}
float reflectance(float3 c){return dot(c,float3(.23,.67,.1));}
float edgeAA(float x){float w=max(.00001,.65*fwidth(x));return smoothstep(-w,w,x);}
float3 metal(float3 c,float a){
 float gray=reflectance(c);
 return lerp(c,gray*float3(.84,.93,.96)+float3(.035,.044,.05),a);
}
#include "optics.hlsli"
void geometry(inout V o,inout float2 p,float2 q,int mode){
 if(!o.i){if(mode==1||mode==7||mode==12)p=0;return;}
 uint id=o.i-1;
 if(mode==1){
   // Six planes share slanted edges. Offsets are tangent to the cut.
   const float cuts[7]={-.32,.038,.248,.56,.706,.911,1.32};
   float group=id,side=(id%2)?1:-1;
   float left=cuts[id],right=cuts[id+1];
   float x=lerp(left,right,q.x);
   float2 uv=float2(x+.32*(q.y-.5),q.y);
   float begin=.033+.043*abs(group-2.6)+.014*group;
   float f=ramp(begin,begin+.709,t);
   float move=f*f*(1.52-.52*f);
   float separate=timed(.01,.64,f);
   float2 shift=side*float2(.32,1)*move*(.89+.062*group);
   shift.x+=(group-2.5)*separate*.023*strength;
   float z=separate*side*(.058+.012*group)*strength;
   // Tilt around the long edge. Equal directional shear preserves parallel cuts.
   float hinge=timed(.08,.86,f)*strength;
   float2 bias=float2((q.x-.5)*(right-left),q.y-.5);
   shift.x-=.50*hinge*bias.x;
   shift.y+=.185*side*hinge*bias.x;
   shift.y-=.14*hinge*bias.y;
   p=origin+size*(.5+(uv-.5+shift)/(1+z));
   o.uv=uv;o.d=float4(f,side,begin,z);
 }else if(mode==7){
   // Horizontal tracks, subdivided into unequal, matching packets.
   uint cols=quality>.5?11u:7u;
   uint row=id/cols,col=id%cols;
   uint rows=quality>.5?14u:10u;
   float offset=h(row+33);
   float x0=(col+(col==0?0:(h(id+21)-.5)*.86))/cols;
   float x1=(col+1+(col+1u==cols?0:(h(id+22)-.5)*.86))/cols;
   float y0=(row+(row==0?0:(h(row+7)-.5)*.72))/rows;
   float y1=(row+1+(row+1u==rows?0:(h(row+8)-.5)*.72))/rows;
   float2 mid=float2(x0+x1,y0+y1)*.5;
   float seed=h(id+8);
   float start=.012+.448*mid.x+.078*offset+.04*seed;
   float f=ramp(start,start+.42+.053*seed,t);
   float unpack=timed(0,.62,f);
   float slide=f*f*(1.4-.4*f);
   float2 wh=float2(x1-x0,y1-y0);
   float2 uv=mid+(q-.5)*wh;
   float2 extent=float2(1-.062*unpack-.93*timed(.52,1,f),1-.92*timed(.15,1,f));
   float2 shift=float2(-slide*(.32+.21*offset),(.5-mid.y)*.30*slide+.018*(seed-.5)*unpack);
   p=origin+size*(mid+(uv-mid)*extent+shift*strength);
   o.uv=uv;o.d=float4(f,seed,unpack,offset);
 }else if(mode==12){
   silk(o,p,q,id);
 }
}
float4 precisionLayer(V o,int mode){
 float3 base=samplePic(o.uv);
 float f=o.d.x;
 float4 result=0;
 if(mode==1){
   float inside=min(o.uv.x,1-o.uv.x);
   float edge=min(o.q.x,1-o.q.x)/max(.00001,fwidth(o.q.x));
   float cut=timed(.0,o.d.z+.06,t);
   float chase=exp2(-abs(o.uv.y-1.34*f)*9);
   float sweep=exp2(-abs(o.uv.x+.31*o.uv.y-1.38*f)*23);
   float3 c=base*(1-o.d.w-.34*cut*exp2(-edge*.16));
   c+=float3(1,.95,.85)*strength*cut*(exp2(-edge*1.33)*(.23+.64*chase)+sweep*.084);
   result=ink(c,edgeAA(inside)*(1-timed(.62,.97,f)));
 }else if(mode==7){
   float d=min(o.q.y,1-o.q.y)/max(.0001,fwidth(o.q.y));
   float3 c=metal(base,o.d.z*.84);
   float2 endUV=float2(.035*f*f,0);
   if(quality>.5 && f>.03)c=lerp(c,samplePic(o.uv+endUV),.20*o.d.z);
   c+=float3(.89,.84,.72)*.37*exp2(-d)*o.d.z;
   result=ink(c*(1-.31*o.d.y*o.d.z),1-timed(.38,.995,f));
 }else{
   result=fabric(o,base);
 }
 return result;
}
float4 scan(float2 uv){
 float head=1.006-1.05*lerp(t,timed(0,1,t),.29);
 float d=(head-uv.y)*size.y;
 float2 px=1/size;
 float zone=exp2(-abs(d)*.062)*smoothstep(0,.09,t);
 float2 offset=px*float2(1.85,0)*zone*strength;
 float3 col=samplePic(uv);
 col.r=samplePic(uv+offset).r;col.b=samplePic(uv-offset).b;
 float track=frac(uv.y*size.y*.333333);
 col=metal(col,zone)*(1-.25*zone*track);
 float energy=exp2(-abs(d)*1.34)*smoothstep(0,.09,t);
 col+=float3(.96,.91,.77)*energy*.61;
 float trail=exp2(-abs(d)*.133)*(.55+.45*track)*smoothstep(0,.09,t);
 return ink(col,saturate(smoothstep(-1,1,d)+.67*trail));
}
float4 wire(float2 uv){
 float f=timed(0,.59,t);
 float pull=lerp(t,timed(.27,.998,t),.83);
 float2 v=uv-.5;
 float2 scale=float2(1-.96*pull,1-.998*pull);
 float2 src=v/scale;
 src/=max(.2,1-.66*pull*src.x*strength);
 src.y+=.12*strength*pull*sin(src.x*4);
 float mask=edgeAA(.5-max(abs(src.x),abs(src.y)));
 src+=.5;
 float3 base=samplePic(src);
 float2 dx=float2(.61,0)/size;
 float2 dy=float2(0,.61)/size;
 float edge=length(samplePic(src+dx)-samplePic(src-dx))+length(samplePic(src+dy)-samplePic(src-dy));
 float2 g=src*size/(quality>.5?24:36);
 float2 d=abs(frac(g+.5)-.5)/max(fwidth(g),.001);
 float mesh=exp2(-min(d.x,d.y)*2.62)*(1-smoothstep(.52,.93,pull));
 float pen=saturate(edge*.78+mesh*.33);
 float inked=timed(-.02,.38,f-.49*src.x-.08*src.y);
 float3 lineColor=lerp(float3(.1,.115,.13),float3(.82,.88,.87),pen);
 return ink(lerp(base,lineColor,inked),mask*(1-timed(.78,.99,t))*(1-.49*inked*(1-pen)));
}



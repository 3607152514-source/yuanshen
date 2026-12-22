#include "tracks.hlsli"
Texture2DArray sprites:register(t2);
cbuffer Scene:register(b0){
 float2 viewport; float2 size;
 float2 origin; float phase; float style;
 float variant; float count; float strength; float quality;
};
Texture2D source:register(t0);
Texture2D wingArt:register(t1);
SamplerState bilinear:register(s0);
struct Fragment {float4 pos:SV_Position; float2 uv:TEXCOORD; float2 data:TEXCOORD1; nointerpolation uint index:TEXCOORD2; float3 birth:TEXCOORD3;
 nointerpolation float4 timing:TEXCOORD4;
 nointerpolation float4 optics:TEXCOORD5;
 nointerpolation float4 motion:TEXCOORD6; nointerpolation float4 crop:TEXCOORD7;};
float rand(float x){return frac(sin(x*12.416+4.7)*7214.927);}
float2 rotate(float2 p,float a){
 float s,c;sincos(a,s,c);return float2(c*p.x-s*p.y,s*p.x+c*p.y);
}
// The mask and the swarm use exactly the same moving front.
float releaseAt(float2 uv){
 float drift=variant>.5?.112*(uv.x-.5):.064*cos(5*uv.x+.4);
 return .62*uv.y+.083+drift+.029*sin(11*uv.x+3*uv.y)+.008*sin(33*uv.x);
}
Fragment vs(uint vertex:SV_VertexID,uint instance:SV_InstanceID){
 Fragment o;
 float2 q=float2((vertex==1||vertex==3),(vertex>=2));
 float2 p=q*viewport;o.index=instance;o.data=0;o.birth=0;o.timing=0;o.optics=0;o.motion=0;o.crop=0;

 if(style>1.5){
   // Track 07 is a continuous sheet sampled in the backing pass.
   float frame=phase*72;
   float4 tm=tracks[30],sz=tracks[32],angle=tracks[33];
   float life=saturate((frame-tm.x)/tm.y);
   float ease=life*life*(.63+.37*life);
   float sheet=lerp(sz.x,sz.z,ease)*.105;
   float envelope=saturate((frame-tm.x)/tm.z)*saturate((tm.x+tm.y-frame)/tm.w);
   float twist=phase*(.21+phase*(1.72+phase*1.76))*strength;
   float shrink=1-pow(abs(phase),2.68);
   float sink=smoothstep(.04,.93,phase);
   float2 stretch=size/min(size.x,size.y);
   // Preserve the round core, limit distortion in long tool windows.
   stretch=min(1+(stretch-1)*.84,2.38);
   if(!instance){
     float extent=lerp(1,saturate(sheet),smoothstep(.90,.98,phase));
     // Restrict shading as the last sliver disappears.
     float span=min(1.,max(.016,extent));
     q=.5+(q-.5)*span;
     p=origin+q*size;
     o.timing=float4(shrink,sink,twist,1-smoothstep(.916,.999,phase));
     o.optics=float4(stretch,1/max(sheet,.014),envelope);
     o.motion=float4(lerp(angle.x,angle.y,ease),smoothstep(.05,.61,phase),
                     smoothstep(.5,.91,phase),smoothstep(.05,.28,phase));
   }else{
     uint idx=(instance>6?instance:instance-1)*5;
     float4 time=tracks[idx],pos=tracks[idx+1],sc=tracks[idx+2],spin=tracks[idx+3],col=tracks[idx+4];
     float elapsed=frame-time.x;
     float a=saturate(elapsed/time.y);
     float fade=saturate(elapsed/time.z)*saturate((time.y-elapsed)/time.w);
     float2 extent=lerp(sc.xy,sc.zw,a);
     float unit=min(size.y,size.x)*.149;
     float2 offset=0;
     float rot=-lerp(spin.x,spin.y,a);
     if(instance>6){
       // Move each dash inwards, grouped into staggered streams.
       // Tangent is computed from the radial derivative of its orbit.
       float r0=length(pos.xy);
       float r=lerp(r0,length(pos.zw),a*(.74+.26*a))*shrink;
       float k=1.81/(1+.76*r);
       float turn=-spin.x+twist*(variant>.5?.93:.68)+k-.3+.038*(rand(instance)-.5);
       offset=rotate(float2(r,0),turn);
       if(variant>.5)offset.x=-offset.x;
       rot=turn-atan(.76*r*k/(1+.76*r))-.06*phase;
       if(variant>.5)rot=-rot;
       extent*=float2(.21+.205*rand(instance+61),.57+.63*rand(instance+5))*min(1.,shrink*2.4);
       fade*=smoothstep(.07,.46,r)*(.56+.42*rand(instance+3));
     }else {
       extent*=1-.88*smoothstep(.68,.99,phase);
       if(spin.z==0)extent*=.66;
       if(spin.z==1)fade*=.59;
       if(spin.z==2)fade*=.58;
     }

     float2 v=rotate((q-.5)*extent,rot);
     p=origin+size*.5+unit*(offset+v*step(.0001,fade));
     o.birth=col.rgb*col.a*fade*strength*(instance>6?.38:.49);
     o.data.x=spin.z;
   }
 }else if(instance){
 float n=instance;
 float z=rand(n*1.72);
 if(style>.5){
   // A stratified swarm keeps the bottom edge populated at any aspect ratio.
   bool dust=n>count;
   float total=dust?count*3:count;
   float id=dust?n-count-1:n-1;
   float rows=clamp(round(sqrt(total*size.y/size.x)),1,total);
   float row=floor(id*rows/total);
   float start=ceil(row*total/rows);
   float cols=ceil((row+1)*total/rows)-start;
   float2 grid=float2(id-start,row);
   float2 seed=(grid+.16+.68*float2(rand(n+1),rand(n+47)))/float2(cols,rows);
   float born=max(.003,releaseAt(seed)-.041);
   float age=saturate((phase-born)/min(.56,1-born));
   float open=smoothstep(0,.143,age);
   o.birth=float3(seed,1-smoothstep(.05,.235,age));
   float fade=1-smoothstep(.49,1,age);
   float span=min(136,min(size.y*.282,size.x*.21))*(.61+.63*z);
   float distinct=variant>.5?1:0;
   float bend=.62*sin(4.1*seed.x+age*4.7)+.38*sin(n*4.1+age*4.7);
   float2 center=origin+size*seed;
   float rise=(.68*age+.32*age*age)*(.72+.39*rand(n+3));
   float sweep=sin(3.14159*age)*(.048+.074*distinct)*sin(3*seed.y+3*age);
   center.x+=size.x*sweep*strength;
   center.y-=min(size.y*.91,max(center.y*.44,center.y-span*.47))*rise;
   center.x+=min(size.x,size.y*1.8)*age*((seed.x-.5)*.17+.118*bend)*strength;
   if(dust){
     p=center+(q-.5)*min(12,span*.15)*open*fade;
     o.data=float2(0,fade);
   }else{
     float beat=cos(age*(12.7+z*6+distinct*3.1)+n*2.39-.9*age*age);
     float fold=.19+.81*sqrt(.5+.5*beat);
     float roll=.38*bend+.72*sweep+(seed.x-.5)*.61+.19*sin(n);
     span*=open*(.52+.48*fade);
     p=center+rotate((q-.5)*span,roll);
     o.data=float2(fold,open*fade);
   }
 }else{
 bool second=variant>.5&&instance>24;
 float u=saturate((phase-(second?.232:.13))/.49);
 float x=rand(n);float2 v=float2(rand(n+12)-.26,rand(n+2)-.5)*size*.45;
 float2 center=origin+size*float2(x,second?.22+.56*x:.78-.56*x)+u*v;
 p=center+rotate((q-.5)*float2(5+length(v)*.087,2+z*2),atan2(v.y,v.x));
 o.data.y=(1-u)*saturate(u*15);
 }
 }
 o.pos=float4(p/viewport*float2(2,-2)+float2(-1,1),0,1);o.uv=q;return o;
}
float4 sampleFrame(float2 uv){
 if(any(uv<0)||any(uv>1))return 0;
 return float4(source.SampleLevel(bilinear,uv,0).rgb,1);
}
float4 tint(float3 rgb,float alpha){return float4(rgb*alpha,alpha);}


// Inverse map of a rotating sink. At fixed material radius a pixel
// moves inward; its angular velocity rises as it approaches the axis.
float4 spiral(Fragment f){

 float2 v=f.uv*2-1;
 float2 axis=f.optics.xy;
 float2 p=v*axis;
 float r2=dot(p,p);
 float r=sqrt(r2+.00001);
 float shrink=max(.0001,f.timing.x);
 float pull=f.timing.y,spin=f.timing.z;
 float dim=f.motion.y;

 float nearCore=1/(.37+r);
 float rim=smoothstep(.36,1.48,r);
 float bend=spin*(.055+1.23*nearCore)*(1-.88*rim*(1-f.motion.z));
 float2 back=rotate(p,variant>.5?bend:-bend);
 float2 src=back*(sqrt(1+.53*pull*pull/(r2+.0003))/shrink)/axis;
 float box=max(abs(src.x),abs(src.y));
 float rect=max(abs(v.x),abs(v.y));
 float edge=1-smoothstep(1-.15*pull,1.008,box);
 float2 wave=float2(v.y,v.x);
 float2 border=abs(v)+.103*pull*(1-f.motion.z)*sin(7*wave+2*spin)*v;
 float lip=max(border.x,border.y);
 float cover=1-smoothstep(1-.33*pull,1.001,max(rect,lip));
 float3 pic=source.SampleLevel(bilinear,.5+.5*src,0).rgb;
 // Keep the entire surface continuous as the curled edges go under.
 float2 map=rotate(variant>.5?float2(-p.x,p.y):p,f.motion.x-.60*spin*nearCore+.20)*f.optics.z;
 float3 field=sprites.SampleLevel(bilinear,float3(.5+.5*map,4),0).rgb;
 float reach=1-smoothstep(.61,.964,length(map));
 float density=f.optics.w*reach;
 float vanish=f.timing.w;
 edge*=1-f.motion.z*(1-reach);
 float opacity=max(edge,density)*cover*vanish;
 float3 color=pic*edge*(1-.48*dim);
 float lum=dot(pic,float3(.25,.58,.17));
 color+=float3(.08,.13,.23)*lum*edge*dim;
 color+=field*f.optics.w*float3(.74,.76,.80)*.63*strength;
 color+=float3(.014,.019,.053)*density;
 float hot=exp2(-r2*(3.25+52*f.motion.z));
 color+=float3(.12,.12,.13)*hot*strength*f.motion.w*vanish*reach;
 float vignette=1-.30*dim*smoothstep(.37,1.34,r)*(1-f.motion.z);
 return float4(saturate(color*vignette)*cover*vanish,opacity);
}
#include "blade.hlsli"
#include "framing.hlsli"
float4 ps(Fragment f):SV_Target{
 float edgeFade=frameEdge(f.pos.xy);
 float t=phase;
 if(style>1.5){
   if(!f.index){
     if(t<=0)return float4(source.SampleLevel(bilinear,f.uv,0).rgb,1);
     if(t>=1)return float4(0,0,0,0);
     return spiral(f);
   }
   float2 edge=abs((f.pos.xy-origin)/size-.5)*2;
   float mask=1-smoothstep(.82,1,max(edge.x,edge.y));
   float3 c=sprites.Sample(bilinear,float3(f.uv,f.data.x)).rgb;
   if(f.data.x==3){
     float2 h=abs(f.uv-.5);
     float dash=(1-smoothstep(.21,.41,h.x))*(1-smoothstep(.075,.21,h.y));
     c=.33*c+.83*dash;
   }
   return float4(c*f.birth*mask,0);
 }
 if(f.index){
 float2 q=f.uv*2-1;
 if(style<.5)return tint(float3(.62,.97,1),f.data.y*saturate(1-dot(q,q)));
 if(float(f.index)>count){
   float spark=saturate(1-length(q));
   return tint(float3(.56,.95,1),spark*spark*f.data.y);
 }
 // Fold the wings around a rigid body with a slight asymmetric bank.
 float x=abs(q.x);
 float fold=f.data.x;
 float wingX=x/(fold+.15*sign(q.x)*sin(f.index*4)*(1-fold));
 float wingY=q.y+.29*(1-fold)*wingX;
 float2 tex=float2(wingX,(wingY*128+112)/224);
 float4 wing=wingArt.SampleBias(bilinear,tex,.04);
 wing*=1-smoothstep(.93,1.0,max(tex.x,abs(tex.y*2-1)));
 wing.rgb*=float3(.87+.18*sin(f.index),.85+.16*fold,1.03);
 float aa=min(.09,max(.009,fwidth(q.y)));
 float shaft=length(float2(x,q.y-clamp(q.y,-.13,.28)));
 float thick=.047-.022*saturate(q.y*4);
 float body=1-smoothstep(thick-aa,thick+aa,shaft);
 float feeler=abs(x-.025-1.7*(q.y+.16)*(q.y+.16));
 float antenna=(1-smoothstep(.006,.012+aa,feeler))*step(-.45,q.y)*step(q.y,-.15);
 float core=max(body,antenna);
 float3 ink=lerp(float3(.045,.11,.28),float3(.73,1,1),saturate(1-x*38));
 float4 insect=tint(ink,core)+wing*(1-core);
 if(f.birth.z>0){
   float3 captured=source.SampleLevel(bilinear,f.birth.xy+q*.074,0).rgb;
   insect.rgb=lerp(insect.rgb,(captured+float3(.04,.16,.22))*insect.a,.94*f.birth.z);
 }
 if(variant>.5)insect.rgb=lerp(insect.rgb,float3(insect.b*.78,insect.g*.66,insect.b*.96),1-f.birth.z);
 insect.rgb=lerp(insect.rgb,dot(insect.rgb,float3(.22,.65,.13)),.18);
 return insect*edgeFade*f.data.y*(1-smoothstep(.92,1,t));
 }
 float2 p=f.pos.xy-origin,uv=p/size;
 if(t<=0)return sampleFrame(uv);

 if(style>.5){
 if(any(uv<0)||any(uv>1))return 0;
 float edge=releaseAt(uv)-t;
 if(edge<-.034)return 0;
 float4 col=sampleFrame(uv);
 if(edge>.044)return col;
 float grain=rand(dot(floor(p/1.65),float2(1,511)));
 edge+=.012*(grain-.5)+.005*sin(uv.x*79);
 float heat=saturate(1-abs(edge)*35);
 col.rgb=lerp(col.rgb,variant>.5?float3(.52,.36,.75):float3(.24,.45,.69),heat*.34);
 col.rgb+=float3(.36,.58,.72)*heat*heat*(.12+grain*.17)*strength;
 return col*smoothstep(-.02,.006,edge);
 }
 return sword(p,uv,t,variant>.5)*edgeFade;
}

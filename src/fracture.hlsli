// A shared polar mesh: each boundary point is a function of integer
// spoke/ring IDs. Neighbours therefore meet even on a tall window.
static const float2 strikeUV=float2(.413,.438);
float2 glassNode(uint spoke,uint ring,uint edges,uint rings) {
 if(!ring)return strikeUV;
 uint j=spoke%edges,n=edges/4,side=j/n,k=j%n;
 float shift=k==0?0:(h(j+54)-.5)*.76;
 float u=(k+shift)/n;
 float2 end=side==0?float2(u,0):side==1?float2(1,u):side==2?float2(1-u,1):float2(0,1-u);
 if(ring==rings)return end;
 float noise=h(17+j*7+ring*29)-.5;
 float r=(ring+noise*.78)/rings;
 return lerp(strikeUV,end,r*(.23+.77*r));
}
void fracture(inout V o,inout float2 p,uint id,uint vid) {
 uint edges=quality>.5?20:16,rings=quality>.5?5:4;
 uint cell=id/2,ring=cell/edges,j=cell%edges;
 float2 A=glassNode(j,ring,edges,rings),B=glassNode(j,ring+1,edges,rings);
 float2 C=glassNode(j+1,ring+1,edges,rings),D=glassNode(j+1,ring,edges,rings);
 // Split a few larger polygons. Most diagonals are invisible and both
 // triangles share a single rigid transform. Centre triangles have no mate.
 bool second=(id&1)!=0;
 float2 tip=second?D:B,pt=vid==0?A:vid==1?C:tip;
 bool split=ring>0&&h(cell+71)<.19;
 float2 mid=split?(A+C+tip)/3:(ring?(A+B+C+D)*.25:(A+B+C)/3);
 float key=cell+(split&&second?197:0);
 float a=h(key+112),b=h(key+27),c=h(key+53);
 float2 delta=(mid-strikeUV)*size;
 float unit=min(size.x,size.y);
 float dist=length(mid-strikeUV);
 float large=float(ring)/rings;
 float start=.063+.30*dist+.027*c;
 float f=ramp(start,.88+.10*b,t);
 float impulse=(1-exp2(-6.4*f))*(.68+.32*f);
 float2 normal=delta/max(.001,length(delta));
 float2 tangent=float2(-normal.y,normal.x);
 float2 drift=normal*unit*(.048+.14*a)*(1-.45*large)+delta*.25;
 drift+=tangent*unit*(b-.5)*.116;
 float2 shift=drift*impulse;
 shift.y+=unit*f*(.56*f-.16-.055*b);
 float recess=timed(.09,.96,f);
 if(variant>.5){
   float gather=lerp(f,timed(0,1,f),.64);
   shift=rot(delta,.85*gather)*(1-gather)-delta;
   shift+=tangent*unit*.046*sin(3.14159265*f);
 }
 float2 local=(pt-mid)*size;
 float tilt=atan2(normal.y,normal.x+.0001)+.8*(a-.5);
 float angle=(1.55+1.8*c-.87*large)*f*strength;
 float sn,cs;sincos(angle,sn,cs);
 local=rot(local,-tilt);
 float z=local.x*sn/max(size.x,size.y);
 local.x*=cs;
 local=rot(local,tilt+(b-.5)*f*1.87);
 float scale=1-(variant>.5?.93:.35+.27*(1-large))*recess;
 p=origin+mid*size+shift*strength+local*scale/(1+z*.60);
 o.uv=pt;
 // At the shared diagonal, the third barycentric weight is zero.
 o.q=float2(vid==0,vid==1);
 o.d=float4(f,cs,sn*cos(tilt+.78),split||!ring?1:0);
}
float4 silver(V o){
 float f=o.d.x;
 float3 bary=float3(o.q,1-o.q.x-o.q.y);
 float3 distancePx=bary/max(.00001,fwidth(bary));
 float e=min(min(distancePx.x,distancePx.y),o.d.w>.5?distancePx.z:10000.);
 float2 v=o.uv-strikeUV;
 float r=length(v);
 float arrival=.005+.215*r;
 float pulse=smoothstep(arrival,arrival+.036,t);
 float edge=exp2(-max(e,0)*2.22)*pulse;
 float ca=o.d.y;
 float light=saturate(.52+.48*o.d.z);
 float glint=exp2(-abs(o.d.z-.57)*17);
 float travel=exp2(-abs(o.uv.x+.39*o.uv.y-1.66*f-.04)*19);
 float3 face=samplePic(o.uv);
 face=lerp(face,metal(face,.87)*.46+float3(.026,.035,.043),smoothstep(0,.15,-ca));
 face*=1-.27*(1-abs(ca))-.095*pulse;
 float3 sky=float3(.76,.89,.99);
 float reflection=(.31*glint+.19*travel)*smoothstep(.0,.18,f);
 float3 c=face*(1-.61*edge)+sky*strength*(reflection+edge*(.12+.67*light*light));
 return ink(saturate(c),1-timed(.48,1,f));
}

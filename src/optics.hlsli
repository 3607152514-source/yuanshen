// Mechanical iris. The angular seam of each blade starts at a vertex of
// the aperture and sweeps back along its tangent, not along a radial spoke.
float4 shutter(float2 uv){
 float diag=length(size);
 float2 p=(uv-.5)*size;
 float r=length(p);
 float press=lerp(t,timed(0,.89,t),.47);
 float turn=press*(1.08+.16*strength);
 float a=atan2(p.y,p.x+.0001)+turn;
 const float pitch=.7853981634;
 float local=(frac(a/pitch+.5)-.5)*pitch;
 float hole=.504*diag*max(0,1-1.035*press);
 float lip=r*cos(local)-hole;
 float reach=max(1,hole*1.0823922);
 // Angle offset is zero where two inner facets meet.
 float trail=max(0,r-reach);
 float offset=trail/(.19*reach+.044*diag+trail);
 float sector=(a-.39269908-1.04*offset)/pitch;
 float u=frac(sector);
 float blade=(floor(sector)+.5)*pitch+.39269908-turn;
 float light=.5+.5*cos(blade+.79);
 float d=r*pitch/max(1,1.72*offset);
 float lead=u*d,under=(1-u)*d;
 float rim=exp2(-abs(lip)*1.12);
 float overlap=exp2(-under*.19);
 float shine=exp2(-lead*1.16);
 float brush=cos((r+8*u)*1.72)*.006;
 float band=exp2(-abs(u-.19-.29*light)*7.6);
 float shade=.119+.118*light+.051*u+.054*band+brush;
 shade*=1-.50*overlap;
 float alloy=.29*shine*(.32+.68*light)+rim*(.15+.42*light);
 float3 steel=float3(.84,.93,1)*shade+alloy*float3(1,.97,.886)*strength;
 float3 pic=samplePic(uv);
 pic*=1-.37*exp2(-abs(lip)*.156)*smoothstep(.0,.17,t);
 float3 col=lerp(pic,steel,smoothstep(-.76,.76,lip));
 // The trailing edge follows the inner aperture with enough lag for a
 // blade to have a readable width. Fade the final subpixel hub.
 float follow=lerp(t,timed(.19,.996,t),.36);
 float back=max(hole+.95,.505*diag*(1-follow));
 float silhouette=lerp(r*cos(local),r,.67);
 float alpha=1-smoothstep(back-.84,back+.84,silhouette);
 return ink(col,alpha*(1-timed(.90,.99,t)));
}

// Project a continuous two-sided sheet. Torsion travels along its length.
// The cross-section cups as the leading edge catches and rises.
void silk(inout V o,inout float2 p,float2 q,uint id){
 uint rows=quality>.5?6:3;
 float s=(id/rows+q.x)/(count/rows);
 float v=(id%rows+q.y)/rows-.5;
 float drive=timed(.0,.89,t);
 float draw=lerp(timed(.25,.998,t),smoothstep(.20,1,t),.58);
 float lift=timed(.015,.52,t);
 float turn=timed(.02+.35*s,.76+.24*s,t);
 float theta=(turn*(3.72-1.75*s)+.38*draw)*strength;
 float curl=sin(s*3.14159265);
 float cup=.53*lift*curl;
 float sa,ca;sincos(theta+cup*v,sa,ca);
 float y=v*(1-.54*draw);
 float along=5.16*s-3.72*t;
 float axis=lift*(.129*sin(along)+.23*(s-.5));
 float slope=lift*(.129*5.16*cos(along)+.23);
 float2 normal=normalize(float2(-slope*size.y/size.x,1));
 float3 width=float3(normal*ca,sa);
 float z=y*sa+.14*drive*cos(4*s-3*t);
 float2 ctr=float2((s-.5)*(1-.33*draw),axis);
 float2 pos=ctr+width.xy*y*float2(min(1.12,size.y/size.x),1);
 pos.x+=y*lift*.112*sa;
 pos/=1+.46*z;
 pos+=float2(.68,-.29)*draw*draw;
 p=origin+size*(.5+pos);
 o.uv=float2(s,v+.5);
 o.q=float2(ca,sa);
 o.d=float4(lift,draw,0,0);
}
float4 fabric(V o,float3 base){
 float face=o.q.x,tilt=o.q.y;
 float v=o.uv.y;
 float shine=exp2(-abs(tilt-.76)*12);
 float remote=exp2(-abs(face+.46)*8);
 float edge=min(v,1-v)/max(.00001,fwidth(v));
 float fold=abs(face);
 float glaze=.42*shine+.19*remote;
 float3 reverse=float3(.088,.125,.145)+float3(.18,.227,.24)*(.31+.69*abs(tilt));
 float3 surface=lerp(reverse,base,smoothstep(-.05,.09,face));
 surface*=.62+.38*fold;
 surface+=float3(.90,.965,1)*(glaze+.22*exp2(-edge*1.34))*strength;
 surface*=1-.27*exp2(-fold*7);
 return ink(lerp(base,surface,o.d.x),1-smoothstep(.40,1,o.d.y));
}


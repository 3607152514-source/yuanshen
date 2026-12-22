// A single window capture is carried by a two-sided sheet. Screen axes are
// right/down, positive z projects toward the viewer. No frame-to-frame state.
cbuffer Scene:register(b0){
 float2 viewport; float2 size; float2 origin; float t; float ball;
 float variant; float count; float strength; float quality;
 float2 destination;float slotWidth;float dockEdge;
};
Texture2D photo:register(t0);
SamplerState linearHold:register(s0);
static const float PI=3.141592654;
static const float halfSheet=.31;
static const float keel=.105;
float ease(float a,float b){return smoothstep(a,b,t);}
float2 turn(float2 p,float radians){
 float s,c;sincos(radians,s,c);
 return float2(c*p.x-s*p.y,s*p.x+c*p.y);
}
float2 hash(float2 p){
 float3 q=frac(float3(p.xyx)*float3(.1031,.1030,.0973));
 q+=dot(q,q.yzx+33.33);
 return frac((q.xx+q.yz)*q.zy);
}
float2 quad(uint k){
 return float2(k==1||k==4||k==5,k==2||k==3||k==5);
}
struct V {
 float4 pos:SV_Position;
 float3 world:TEXCOORD0;
 float2 uv:TEXCOORD1;
 float4 material:TEXCOORD2;
 nointerpolation float kind:TEXCOORD3;
};
float4 project(float3 xyz){
 float w=1-xyz.z/(max(size.x,size.y)*3.65);
 float2 p=origin+.5*size+xyz.xy/w;
 return float4((p/viewport*2-1)*float2(1,-1)*w,(.5-.73*xyz.z/max(size.x,size.y))*w,w);
}
// Reflect a complete packet of layers behind an axis through the nose. Each
// crease coincides with a mesh edge, including the reflected second creases.
float3 hinge(float3 p,float slope,float angle){
 float2 axis=normalize(float2(1,slope)),normal=float2(-axis.y,axis.x);
 float across=dot(normal,p.xy);
 if(across>1e-6){
   float2 q=turn(float2(across,p.z),angle);
   p.xy+=normal*(q.x-across);
   p.z=q.y;
 }
 return p;
}
// The tail corner and every layer break are rays in a fan. Both halves share
// the same nose. Projecting the image uses the original flat sheet coordinates.
float2 fan(uint k){
 const float a=.4142135624;
 const float cut=(1-keel)/(1+keel);
 const float2 rays[10]={
   float2(1,0),float2(1,keel),float2(1,halfSheet),
   float2(halfSheet/a,halfSheet),float2(halfSheet/cut,halfSheet),
   float2(halfSheet,halfSheet),float2(halfSheet*cut,halfSheet),
   float2(halfSheet*a,halfSheet),float2(halfSheet*keel,halfSheet),float2(0,halfSheet)};
 return rays[k];
}
float planeDir(){return ball<-.5?(destination.x<origin.x+size.x*.5?-1:1):(variant>.5?-1:1);}
float2 homeVector(){return (destination-origin-.5*size)*float2(planeDir(),1);}
float flight(){return ball<-.5?ease(.552,1):ease(.632,1);}
float airplaneAngle(){
 float tilt=-.038*ease(.25,.39)-.525*ease(.337,.618)-.065*ease(.65,.89);
 if(ball<-.5){
   float2 d=homeVector();
   float arch=.28*min(size.x,size.y)*strength;
   tilt= -.32*ease(.29,.57)*(1-ease(.58,.84))+
     atan2(d.y+arch*(2*flight()-1),max(.1,d.x))*ease(.54,.795);
 }
 return tilt;
}
float planeScale(){return 1-.064*ease(.36,.61)-(ball<-.5?.906:.841)*flight();}
float2 planeSize(){
 float w=min(size.x,1.72*size.y);
 return lerp(size,float2(w,.62*w),ease(.155,.535))*planeScale();
}
float2 planeOffset(){
 float f=flight(),sit=ease(.245,.55);
 if(ball<-.5)return homeVector()*f+float2(-.041*size.x*sit*(1-f),-.28*min(size.x,size.y)*strength*f*(1-f));
 return float2(-.041*sit+.48*f,-.004*sit-.393*f-.052*sin(f*PI))*size;
}
V dart(uint id){
 V v=(V)0;
 uint sector=(id/3)%9;
 bool top=id<27;
 float side=top?-1:1;
 float dir=planeDir();
 float2 flat=id%3==0?float2(0,0):fan(sector+id%3-1);
 v.uv=float2(.5+dir*(.5-flat.x),.5+side*flat.y/(2*halfSheet));
 float shortFold=top?ease(.008,.121):ease(.066,.179);
 float longFold=top?ease(.192,.310):ease(.243,.36);
 float close=ease(.333,.46);
 float bank=ease(.455,.59);
 float wing=top?ease(.475,.602):ease(.522,.648);
 float3 p=hinge(float3(flat,0),1,-3.134*shortFold);
 // The second fold traps the first flap inside the nose.
 p=hinge(p,.41421356,-3.119*longFold);
 // Wing folds are done in the sheet frame, then the entire wing rotates
 // about the centreline. A narrow keel remains between the two large faces.
 p=hinge(p,keel,wing*(top?-1.62:1.496));
 p.yz=turn(p.yz,top?.83*bank:-2.89*close+.647*bank);
 float2 extent=planeSize();
 float3 q=float3((.5-p.x)*extent.x,p.y*side*extent.y/(2*halfSheet),p.z*extent.y/(2*halfSheet));
 q.xy=turn(q.xy,airplaneAngle())+planeOffset();
 q.x*=dir;
 v.world=q;v.pos=project(q);
 // Barycentric distance to the two possible edges of this folded panel.
 v.material=float4(id%3==1,id%3==2,sector+(top?0:9),0);
 v.kind=1;
 return v;
}
// A fixed pattern in material space. Compression pushes valleys inwards
// more than crests can expand. Neither the triangulation nor the paper grain
// changes during playback, reversal or dragging the preview timeline.
float rib(float x){return 1-4*abs(frac(x)-.5);}
float2 relief(float2 p){
 float2 q=p+float2(.034*sin(4.1*p.y+3.6*p.x),.057*sin(4.9*p.x-2.1*p.y));
 float broad=.5*rib(1.98*q.x-.33*q.y+.12)+.27*rib(1.16*q.y+.52*q.x+.56)
             +.23*rib(1.32*q.y-1.2*q.x);
 float small=.30*rib(2.23*q.y+1.12*q.x+.3)+.41*rib(3.37*q.x-1.3*q.y)
             +.29*rib(2.83*q.y-1.26*q.x+.46);
 return float2(broad,small);
}
float firstPress(){return ease(.161,.32);}
float secondPress(){return ease(.314,.493);}
float toss(){return saturate((t-.574)/.426);}
float loft(){float u=toss();return u*(1.46-.46*u);}
float2 ballOffset(){
 float d=variant>.5?-1:1;
 float u=loft(),hold=ease(.42,.58);
 return float2(d*(.024*ease(0,.18)-.044*firstPress()+.545*u),
    -.021*ease(.01,.14)+.046*firstPress()+.018*hold-.396*u-.19*4*u*(1-u))*size;
}
float ballScale(){return 1-.78*smoothstep(.015,1,loft());}
float radius(){return min(size.y*.223,size.x*.196);}
V crumple(uint id){
 V v=(V)0;
 uint2 divs=quality>.5?uint2(56,44):uint2(36,28);
 uint2 cell=uint2((id/6)%divs.x,(id/6)/divs.x);
 float2 offset=quad(id%6);
 if(((cell.x+cell.y)&1)!=0)offset=float2(1-offset.y,offset.x);
 float2 key=cell+offset;
 float2 edge=min(key,divs-key);
 float2 jitter=(hash(key)-.5)*.56*min(1,edge);
 v.uv=(key+jitter)/divs;
 float2 p=2*v.uv-1;
 float2 grain=relief(p);
 float a=firstPress(),b=secondPress(),u=loft();
 float begin=ease(.006,.169);
 float edgeRoll=smoothstep(.45,1,max(abs(p.x),abs(p.y)));
 float pinch=saturate(.615*a+.385*b);
 float2 square=p*sqrt(max(.5,1-.5*p.yx*p.yx));
 float r=length(square);
 float2 radial=square/max(r,.00001);
 float shortSide=min(size.x,size.y);
 // Asymmetric bends along long score lines. The corners buckle first.
 float2 s=(.50-.009*begin)*p*size;
 // Three long scores bend the print before the smaller folds engage.
 float2 crease=float2(p.x-.23*p.y+.26,p.x+.31*p.y-.34);
 float score=.42*abs(crease.x)-.49*abs(crease.x+.34)+.31*abs(crease.y)
             -.39*abs(crease.y-.26)-.16*abs(p.y+.42*p.x-.18);
 float3 sheet=float3(s,shortSide*begin*(.49*score+.007*grain.x));
 float2 cornerNormal=float2(-.66,.751265);
 float tip=dot(s,cornerNormal)-dot(size*.5,abs(cornerNormal))+shortSide*.153;
 if(tip>0){
   float2 bent=turn(float2(tip,0),ease(.042,.161)*2.77);
   sheet.xy+=cornerNormal*(bent.x-tip);
   sheet.z+=bent.y;
 }
 // A disk with a pleated return at the back closes the bundle. The angular
 // map keeps more of the printed centre in view than a uniform sphere.
 float phi=r*(1.47+(PI-1.47)*r*r);
 float sn,cs;sincos(phi,sn,cs);
 float3 ray=float3(radial*sn,cs);
 float rho=(1+.161*grain.x+.085*grain.y+.033*sin(p.x*8+p.y*5))*radius();
 rho=lerp(rho,radius()*.84,smoothstep(.92,1,r));
 float3 bundle=ray*rho;
 bundle.x*=1.03+.075*(1-b);
 bundle.y*=.974;
 float wrap=pinch+.53*edgeRoll*pinch*(1-pinch);
 float3 q=lerp(sheet,bundle,wrap);
 float gather=sin(pinch*PI)*shortSide;
 q.z+=(.043*grain.y+.053*grain.x)*gather;
 q.y+=(.023*grain.x+.016*grain.y)*gather;
 q.x+=gather*(.038*grain.x+.031*grain.y);
 q.x+=radius()*pinch*(.124*grain.y+.131*grain.x)*(1-smoothstep(.67,.95,r));
 float d=variant>.5?-1:1;
 q.xy=turn(q.xy,d*(.043*begin-.103*a+.025*b));
 q.yz=turn(q.yz,-.085*a+.275*b-4.86*u);
 q.xz=turn(q.xz,d*(.08*a-.185*b+2.67*u));
 q.xy=turn(q.xy,d*(2.96*u));
 q*=ballScale();
 q.xy+=ballOffset();
 v.pos=project(q);v.world=q;
 v.material=float4(grain,r,begin);
 v.kind=2;
 return v;
}
V shadeQuad(uint id){
 V v=(V)0;
 float2 coords=2*quad(id)-1;
 float2 screen;
 if(ball>.5){
   float2 span=lerp(size*.48,radius().xx,.615*firstPress()+.385*secondPress())*ballScale();
   float2 lift=float2(.023,.052+.12*loft())*min(size.x,size.y)*ease(.005,.26);
   screen=ballOffset()+lift+coords*span*1.57;
 }else{
   float2 span=planeSize()*float2(.64,.71);
   float2 lift=float2(.016,.064+.047*flight())*min(size.x,size.y)*ease(.19,.515);
   screen=turn(span*coords,airplaneAngle())+planeOffset()+lift;
   screen.x*=planeDir();
 }
 v.pos=project(float3(screen,0));v.pos.z=.972;
 v.uv=coords;v.kind=0;
 return v;
}
V vs(uint id:SV_VertexID){
 if(id<6)return shadeQuad(id);
 if(ball>.5)return crumple(id-6);
 return dart(id-6);
}
float shadow(float2 q){
 float amount;
 if(ball>.5){
   float2 f=abs(q)*1.57;
   float d=lerp(max(f.x,f.y),length(f),firstPress());
   amount=(1-smoothstep(.59,1.42,d))*.34*ease(.015,.27)*(1-smoothstep(.56,.791,t));
 }else{
   float x=q.x*.64+.5;
   float f=lerp(.445,min(.445,(.974-x)*.66),ease(.11,.29));
   float y=q.y*.71;
   float upper=f*(1-.29*ease(.49,.60));
   float lower=f*(1-.944*ease(.338,.412)+.279*ease(.536,.64));
   float2 outside=float2(max(-x,x-.931),max(y-lower,-y-upper));
   float d=length(max(0,outside))+min(0,max(outside.x,outside.y));
   d+=.056*smoothstep(.75,1,x);
   amount=(1-smoothstep(-.102,.112,d))*.23*ease(.11,.45)*(1-smoothstep(.59,.833,t));
 }
 return amount*strength;
}
float creaseEdge(float b){
 float pixel=length(float2(ddx(b),ddy(b)));
 return abs(b)/max(pixel,.0000001);
}
// Only a hinge which has already bent catches a glint. The other rays are
// interior triangulation edges and must stay invisible on the flat sheet.
float scored(uint ray,bool top){
 if(ray==0)return ease(.336,.46);
 if(ray==5)return top?ease(.024,.113):ease(.079,.175);
 if(ray==3||ray==7)return top?ease(.198,.304):ease(.25,.359);
 if(ray==1||ray==4||ray==6||ray==8)return top?ease(.475,.60):ease(.522,.643);
 return 0;
}
float4 ps(V v,bool front:SV_IsFrontFace):SV_Target{
 if(v.kind==0){
   float2 safe=min(v.pos.xy,viewport-v.pos.xy);
   return float4(0,0,0,shadow(v.uv)*smoothstep(0,12,min(safe.x,safe.y)));
 }
 float3 tex=photo.SampleLevel(linearHold,v.uv,0).rgb;
 float3 n=normalize(cross(ddx(v.world),ddy(v.world)));
 float3 light=normalize(float3(-.48,-.58,.87));
 float diffuse=dot(n,light);
 float3 col;
 if(v.kind<1.5){
   uint sector=(uint)round(v.material.z)%9;
   float facing=step(v.material.z,8.5);
   float halfBank=ease(.33,.47);
   float inner=sector==0||sector==4||sector==5||sector==8;
   float top=facing;
   float d0=creaseEdge(v.material.y),d1=creaseEdge(v.material.x);
   float a=scored(sector,top>.5),b=scored(sector+1,top>.5);
   float rim=max((1-smoothstep(.06,1.14,d0))*a,(1-smoothstep(.06,1.14,d1))*b);
   float valley=max(exp2(-.44*d0)*a,exp2(-.44*d1)*b);
   float shade=clamp(1+.485*(diffuse-light.z),.51,1.06);
   shade*=1-.35*inner*halfBank-.095*(1-top)*halfBank;
   shade*=1-.19*valley;
   col=tex*shade+float3(.123,.145,.17)*rim+(.016+.013*top)*halfBank;
   col+=float3(.032,.042,.058)*inner*halfBank;
   float span=abs(v.uv.y-.5)*.62-keel*(planeDir()<0?v.uv.x:1-v.uv.x);
   // Grazing light on the ridge, occlusion on the lower wing immediately
   // beyond the binding. Distance is measured in the flat sheet.
   float under=(1-top)*ease(.55,.648);
   float lift=saturate(span*6.1);
   float groove=exp2(-abs(span)*41);
   col+=float3(.067,.079,.089)*lift*under;
   col*=1-.46*groove*under;
   col+=float3(.123,.14,.161)*exp2(-abs(span)*375)*top*ease(.466,.586);
   col+=float3(.019,.024,.027)*(1-lift)*top*ease(.49,.614);
 }else{
   float2 g=v.material.xy;
   float r=v.material.z,alive=v.material.w;
   float crimp=ease(.16,.478);
   float occlusion=saturate(.57+.59*g.x+.33*g.y);
   float shade=clamp(.571+.525*diffuse,.185,1.12)*lerp(1,.70+.39*occlusion,crimp);
   float score=v.uv.x+.147*v.uv.y;
   shade*=1-.315*smoothstep(.596,.611,score)*(1-crimp);
   float fold=smoothstep(.645,.668,r+.18*g.y-.191*g.x+.084*sin(v.uv.x*26));
   float back=front?fold*smoothstep(.026,.48,crimp):1;
   float3 pulp=float3(.875,.852,.795)*(.91+.09*g.y)+.046*tex;
   float3 paper=lerp(tex,pulp,back);
   float ridge=pow(saturate(dot(n,normalize(float3(-.32,-.344,.88)))),15);
   col=lerp(tex,paper*shade+float3(.054,.053,.051)*ridge*lerp(.64,.47+occlusion,crimp),alive);
 }
 float alpha=1-smoothstep(ball<-.5?.942:.864,1,t);
 return float4(saturate(col)*alpha,alpha);
}

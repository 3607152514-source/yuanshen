// PEEL. The two visible faces of a rolling sheet, inverted in screen space.
// The source is the same clamped, opaque window snapshot as the other styles.
cbuffer Scene : register(b0) {
  float2 viewport,size,origin;
  float t,style,variant,count,strength,quality;
};
Texture2D source : register(t0);
SamplerState linearClamp : register(s0);
float3 picture(float2 p) {
  if (variant<.5) p.x=size.x-p.x;
  return source.SampleLevel(linearClamp,p/size,0).rgb;
}
float bell(float x) { return exp2(-x*x); }
float3 imprint(float2 p, float2 along, float2 across, float footprint) {
  // Light scattered by the satin coating. No sharp mirrored text.
  float2 a=along*footprint, b=across*(footprint*.78);
  float3 low=(picture(p-a)+picture(p+a)+picture(p-b)+picture(p+b))*.25;
  if(quality>.5) {
    low=low*.46+.22*picture(p)+.08*(picture(p+a+b)+picture(p-a-b)+picture(p+a-b)+picture(p-a+b));
  }
  return low;
}
float4 ps(float4 pos:SV_Position):SV_Target {
  float2 local=pos.xy-origin;
  if(t<=0)return float4(source.SampleLevel(linearClamp,local/size,0).rgb,1);
  if(t>=1)return 0;
  if(variant<.5)local.x=size.x-local.x;
  float unit=min(size.x,size.y);
  // Turn the pulling hand gradually towards the far corner.
  float travel=t+t*(1-t)*(1.12*t-.61);
  float open=smoothstep(0,.17,t);
  float release=smoothstep(.54,.985,t);
  float2 axis=normalize(size*float2(1,1.32-.54*smoothstep(.02,.61,t)+.45*smoothstep(.55,.91,t)));
  float2 side=float2(-axis.y,axis.x);
  float full=dot(size,axis);
  float q=dot(local,side);
  float s=dot(local,axis);
  // The ends of the unrolled strip through the current pixel.
  float2 crossPoint=q*side;
  float2 inPlane=-crossPoint/axis, outPlane=(size-crossPoint)/axis;
  float lo=max(inPlane.x,inPlane.y), hi=min(outPlane.x,outPlane.y);
  float a=(q-dot(size,side)*travel)/unit;
  float tension=4*t*(1-t);
  float nose=full*travel+unit*(.181*a*a+.047*a)*tension*strength;
  float rad=max(.1,unit*(.054+.081*tension)*(.30+.70*open)
                  *(1-.64*release)*(.74+.26*strength)*clamp(1+.46*a,.6,1.48));
  // Once the crease has passed the centre, tilt the last attached section
  // as well. Its far edge lifts from the desk before the roll disappears.
  float tilt=1-smoothstep(.52,.95,t)*(.67+.09*a)*strength;
  float z=(s-nose)/tilt;
  float maxReach=max(.001,full*(1-travel));
  float reach=max(0,hi-nose);
  float backEdge=(hi-nose-z)*tilt;
  float attached=saturate(.5+backEdge/max(1,fwidth(backEdge)));
  // The hand first lays the turned corner over the window, then raises
  // the free end toward the viewer. Its projected length contracts.
  float k=(.97-.21*t-.38*release)*(.77+.23*strength);
  float r2=rad*k*k;
  float root=nose-.570796327*rad;
  float loose=max(0,root-lo);
  float unbounded=sqrt(k*k*loose*loose+r2*r2)-r2;
  // Allow the elevated corner to round the diagonal of the far end.
  float band=max(1,min(.71*unit,.90*maxReach));
  float rounding=saturate(1-abs(outPlane.x-outPlane.y)/band);
  float envelope=reach-.25*band*rounding*rounding;
  float span=max(.001,envelope*(.97-.06*release));
  float tip=unbounded*rsqrt(1+unbounded*unbounded/(span*span));
  float penumbra=.7+min(.074*unit,rad*.17+.133*tip);
  float hot=smoothstep(.0,.045,t);
  float edge=saturate(z*tilt/max(1,fwidth(z*tilt))+.5);
  float dist=(tip-z)*tilt;
  float aa=clamp(fwidth(dist),1,4);
  float taper=smoothstep(0,.72*rad,reach);
  float margin=min(min(local.x,local.y),min(size.x-local.x,size.y-local.y));
  float shadowIn=.19*strength*hot*smoothstep(0,.55*rad,margin)*taper;
  // Extremely small contact shadow on the newly exposed desktop.
  if(z*tilt<-.5 || backEdge<-.5) {
    float h=exp2(min(z*tilt,backEdge)*4.2/max(1,rad));
    float shadow=shadowIn*h*smoothstep(0,.65*rad,loose);
    return float4(float3(.022,.033,.050)*shadow,shadow);
  }
  if(z>max(tip+3.5*penumbra,rad*1.45)&&tilt==1)return float4(picture(local),1);

  // Front face. The tip of the cylinder is its shared tangent with the return face.
  float u=saturate(1-z/rad);
  float sFront=z>=rad?nose+z:nose+rad*(1-asin(u));
  float2 frontAt=crossPoint+sFront*axis;
  float frontCover=saturate(.5+min(frontAt.x,frontAt.y)*sqrt(max(.04,1-u*u)));
  float3 front=picture(frontAt);
  float lifted=smoothstep(0,.83*rad,loose);
  float shadow=lifted*(1-smoothstep(tip-penumbra*.42,tip+penumbra*1.94,z));
  float bounce=exp2(-max(0,z-tip)*3.1/penumbra);
  float occlusion=(.302*shadow+.126*lifted*bounce+.35*u*u+.14*release)*strength;
  front=front*(1-occlusion)+float3(.12,.16,.19)*u;
  front+=float3(.24,.25,.26)*bell((u-.85)*8)*hot;

  // Distance to the free edge in projected pixels. Use its local slope
  // to keep the paper lip one pixel wide at different angles.
  float backCover=saturate(.5+dist/aa)*saturate(loose*1.5);
  float3 face=front;
  [branch] if(backCover>0) {
    // Invert the smooth perspective limit, then the convex return profile.
    float dz=clamp(z,0,tip);
    float v=dz*rsqrt(max(.00001,1-dz*dz/(span*span)));
    float lengthOnBack=min(loose,sqrt(v*(v+2*r2))/k);
    float2 paper=crossPoint+(root-lengthOnBack)*axis;
    float arm=lengthOnBack/max(1,loose);
    float angle=sqrt(saturate(1-r2*r2/((v+r2)*(v+r2))));
    float3 tint=imprint(paper,axis,side,max(.8,unit*(.004+.007*arm)));
    // A broad reflected softbox, a cool turning band, then a warm matte lip.
    float3 base=lerp(float3(.405,.523,.662),float3(.955,.961,.969),angle);
    base+=float3(.068,.044,.019)*a;
    base*=.865+.096*arm-.10*release;
    float through=.103+.108*angle+.022*arm;
    float3 back=lerp(base,tint,through);
    back-=float3(.115,.098,.077)*bell((angle-.44)*5.2);
    back+=float3(.248,.237,.211)*bell((angle-.82+.056*a+.08*t)*7.3);
    // Integrate the glancing reflection over at least a pixel. An angular
    // highlight alone shimmers on the silhouette at small window sizes.
    back+=float3(.151,.148,.137)*bell(dz*tilt/max(1.20,rad*.033));
    back+=float3(.068,.064,.062)*bell((arm-.81+.18*a)*5.1);
    back*=1-.081*smoothstep(.87,1,arm);
    // Soft shoulder for ink-free areas on bright document windows.
    back=min(back,.84)+.155*(1-exp2(-9.30*max(0,back-.84)));
    float lip=1-smoothstep(0,aa*1.36,dist);
    back=lerp(back,float3(.993,.987,.957),lip*.75);
    face=lerp(front,saturate(back),backCover);
  }
  float coverage=attached*edge*(backCover+frontCover*(1-backCover));
  return float4(saturate(face)*coverage,coverage);
}

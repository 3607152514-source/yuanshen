// Reconstruct both faces in material space. All distances for the bevel
// and absorption line are in pixels, independent of the screenshot aspect.
float windowDistance(float2 src){
 float2 edge=min(src,1-src)*size;
 return min(edge.x,edge.y);
}
float3 cutFace(float3 pic,float dist,float2 uv,float side,float age){
 float turn=age*(side>0?1.31:1.48);
 float lift=sin(turn);
 float shine=exp2(-abs(uv.x+.44*uv.y-1.91*age-.09)*12);
 float bevel=exp2(-abs(dist)*1.27);
 float shadow=exp2(-abs(dist)*.24);
 float3 steel=side>0?float3(.68,.86,.98):float3(1,.89,.75);
 float3 col=pic*(1-lift*(side>0?.17:.33)-.31*shadow);
 col+=steel*(.57*bevel*(1-.65*age)+.15*shine*lift)*strength;
 return col;
}
float4 swordWake(float2 uv,float clock,bool reverse){
 float u=reverse?1-uv.x:uv.x;
 float2 axis=float2(size.x,.56*size.y);
 float lengthPx=length(axis);
 float travel=clock/.139;
 float run=lerp(travel,travel*(1.35-.35*travel),.62);
 float head=(run*1.13-.06-u)*lengthPx;
 float dist=abs(uv.y-.78+.56*u)*size.y*size.x/lengthPx;
 float within=saturate(1+min(u,1-u)*lengthPx*.058);
 float gate=smoothstep(0,.017,clock)*(1-smoothstep(.126,.204,clock))*within;
 float trace=smoothstep(-2,2,head)*(.21+.79*exp2(-abs(head)*5/lengthPx));
 float focus=exp2(-abs(head)*.052);
 float shaft=trace*(.19*exp2(-dist*.32)+1.52*exp2(-dist*1.2));
 float flash=focus*(1.64*exp2(-dist*.21)+.28*exp2(-dist*.062));
 float power=gate*(shaft+flash)*strength;
 float3 hue=reverse?float3(1,.81,.59):float3(.56,.84,1);
 return float4(lerp(hue,1,saturate(power*.62))*power,saturate(power));
}
float4 sword(float2 p,float2 uv,float clock,bool crossed){
 // The two strikes meet from opposite directions. Separation starts just
 // behind the blade tip. Each pivot belongs to its own cut-out.
 float start=crossed?.219:.127;
 float f=saturate((clock-start)/(1-start));
 float recoil=(.73*(1-pow(1-f,5))+.27*f)*strength;
 float gravity=f*f;
 float settle=smoothstep(.08,.98,f);
 float2 extent=float2(size.x,size.y);
 float unit=min(size.x,size.y);
 float normalPx=size.x*size.y/length(float2(size.x,.56*size.y));
 float4 result=0;
 if(clock<=start){
   result=sampleFrame(uv);
 }else if(!crossed){
   [unroll]for(int j=0;j<2;j++){
     float side=j?1:-1;
     float2 pivot=size*(j?float2(.41,.267):float2(.59,.734));
     float2 launch=float2(-side*.218,j?-.346:.177)*unit;
     float2 offset=launch*recoil;
     offset.y+=size.y*(.48*gravity-.107*f);
     float tilt=(j?.31:-.392)*(.59*recoil+.41*f);
     float2 d=rotate(p-pivot-offset,tilt);
     float pitch=(j?1.24:1.39)*settle;
     // Invert a pinhole projection of a pitched plane.
     float inv=1/max(.12,cos(pitch)+side*d.y/max(size.x,size.y)*sin(pitch)*.39);
     float y=d.y*inv;
     float2 src=(pivot+float2(d.x*(1-y*side*sin(pitch)*.39/max(size.x,size.y)),y)/(1-.28*settle))/extent;
     float dist=(.78-.56*src.x-src.y)*normalPx*side;
     float mask=smoothstep(-.67,.67,min(dist,windowDistance(src)));
     if(mask>0){
       float3 col=cutFace(source.SampleLevel(bilinear,src,0).rgb,dist,src,side,f);
       float a=mask*(1-smoothstep(.55,1,f));
       result=tint(col,a)+result*(1-a);
     }
   }
 }else{
   [unroll]for(int j=0;j<4;j++){
     float2 dir=j==0?float2(0,-1):j==1?float2(0,1):j==2?float2(-1,0):float2(1,0);
     float2 pivot=(.5+dir*float2(.345,.30))*size;
     float2 offset=dir*unit*(.265+.027*j)*recoil;
     offset.y+=size.y*(.43*gravity-.17*f);
     float spin=(j==0||j==3?1:-1)*(.21*recoil+.31*f);
     float2 foreshorten=1-settle*(.28+abs(dir)*(.46+.045*j));
     float2 src=(pivot+rotate(p-pivot-offset,spin)/foreshorten)/size;
     float2 v=src-.5;
     float d1=v.y+.56*v.x,d2=v.y-.56*v.x;
     float signedD=j==0?min(-d1,-d2):j==1?min(d1,d2):j==2?min(-d1,d2):min(d1,-d2);
     float dist=signedD*normalPx;
     float a=smoothstep(-.68,.68,min(dist,windowDistance(src)))*(1-smoothstep(.54,1,f));
     if(a>0){
       float3 col=cutFace(source.SampleLevel(bilinear,src,0).rgb,dist,src,j%2?1:-1,f);
       result=tint(col,a)+result*(1-a);
     }
   }
 }
 if(clock<.31){
   float4 wake=swordWake(uv,clock,false);
   if(crossed)wake+=swordWake(uv,clock-.092,true);
   result.rgb+=wake.rgb;
   result.a=max(result.a,wake.a);
 }
 return saturate(result);
}


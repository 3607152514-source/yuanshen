// Daily interactions, one quad. Only the departing snapshot is sampled.
// kind = Style - SoftClose, in order: soft close, still, defocus, drift, feather.
cbuffer Scene:register(b0){
  float2 viewport,size,origin;
  float t,kind,variant,count,strength,quality;
};
Texture2D snapshot:register(t0);
SamplerState linearClamp:register(s0);
struct Vertex{
  float4 screen:SV_Position;
  nointerpolation float4 motion:TEXCOORD0;
};
// Invert the x coordinate of cubic-bezier(.32,0,.25,1) once per vertex.
float pull(float phase){
  float u=phase;
  [unroll]for(int i=0;i<4;i++){
    float x=u*(.96+u*(-1.17+1.21*u));
    u=saturate(u-(x-phase)/(.96+u*(-2.34+3.63*u)));
  }
  return u*u*(3-2*u);
}
Vertex vs(uint id:SV_VertexID){
  Vertex o;
  float2 q=float2(id==1||id==3,id>=2);
  float unit=clamp(min(size.x,size.y)/800,.22,1.5);
  float ease=pull(t);
  float delta=kind==3?(variant>.5?-1:1)*6*unit*strength*ease:0;
  float2 p=origin+size*q;
  if(kind==3 && t>0)p.y+=(2*q.y-1)*(1+6*unit);
  o.screen=float4(p/viewport*float2(2,-2)+float2(-1,1),0,1);
  o.motion=float4(ease,unit,delta,4*t*(1-t));
  return o;
}
float3 sampleInk(float2 p){return snapshot.SampleLevel(linearClamp,p/size,0).rgb;}
float3 softLens(float2 p,float radius){
  // All weights sum to one. This also preserves a white page at the edges.
  float2 a=float2(radius*.67,0),b=a.yx;
  float3 center=sampleInk(p);
  float3 sides=sampleInk(p+a)+sampleInk(p-a)+sampleInk(p+b)+sampleInk(p-b);
  if(quality<.5)return .36*center+.16*sides;
  float3 corners=sampleInk(p+a+b)+sampleInk(p+a-b)+sampleInk(p-a+b)+sampleInk(p-a-b);
  return center*.25+sides*.125+corners*.0625;
}
float boxCover(float2 p,float2 halfSize,float radius){
  float2 d=abs(p)-halfSize+radius;
  float sd=length(max(0,d))+min(max(d.x,d.y),0)-radius;
  return saturate(.5-sd);
}
float4 ps(Vertex v):SV_Target{
  float2 p=v.screen.xy-origin;
  if(t<=0)return float4(sampleInk(p),1);
  if(t>=1)return 0;
  float ease=v.motion.x,unit=v.motion.y,pulse=v.motion.w;
  float2 halfSize=size*.5;
  float2 centered=p-halfSize;
  float2 n=abs(centered)/halfSize;
  bool alt=variant>.5;
  float2 src=p;
  float opacity=1-lerp(smoothstep(0,1,t),t,.15);
  float gain=1,blur=0;
  if(kind==0){
    // Corners start first, then the whole sheet follows. The centre stays registered.
    float2 scaleBy=1-strength*ease*min(float2(.04,.04),float2(72,48)/size);
    float corner=12*unit*strength*pulse*(1-ease*.43);
    float2 curve=corner*n.yx*n.yx;
    float2 ext=max(.5,halfSize*scaleBy-curve);
    float rad=min(18*unit*strength*(.33*pulse+.84*ease),min(ext.x,ext.y));
    opacity*=boxCover(centered,ext,rad);
    src=halfSize+centered*halfSize/ext;
    blur=alt?0:5*unit*strength*smoothstep(.15,.91,t);
    gain=1-.04*ease*strength;
  }else if(kind==1){
    // Pixel-locked mode for text. No resampling offsets, no brightness pulse.
    float a=alt?1-(1-t)*(1-t):t;
    opacity=1-lerp(smoothstep(0,1,a),a,.22);
  }else if(kind==2){
    float edge=saturate(dot(n,n)*.67);
    float start=alt?.035:.215-.21*edge;
    blur=unit*strength*(alt?6.5:5.25+2.5*edge)*smoothstep(start,.82,t);
    opacity=1-lerp(smoothstep(0,1,t),ease,.22);
  }else if(kind==3){
    // The trailing edge moves first. Keep both edges inside the overscan quad.
    // Both edges advance in the same direction, even on the first sample.
    float squeeze=1.10*unit*strength*4*ease*(1-ease);
    float2 ext=float2(halfSize.x,max(.5,halfSize.y-squeeze));
    centered.y-=v.motion.z;
    src.y=halfSize.y+centered.y*halfSize.y/ext.y;
    opacity*=boxCover(centered,ext,0);
  }else{
    float2 dist=halfSize-abs(centered);
    float reach=min(min(size.x,size.y)*.27,124*unit)*strength;
    float2 shoulder=smoothstep(0,1,dist/max(1,reach*(.14+.86*ease)));
    float depth=alt?shoulder.x:shoulder.x*shoulder.y;
    // Fade monotonically even at the old frame boundary.
    opacity*=1-strength*(1-depth)*smoothstep(.0,.67,t);
  }
  [branch] if(opacity<=0)return 0;
  float3 rgb;
  [branch] if(blur>.01)rgb=softLens(src,blur);
  else rgb=sampleInk(src);
  return float4(saturate(rgb*gain)*opacity,opacity);
}

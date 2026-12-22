// An impulse travels through a single captured surface. All clocks are absolute.
cbuffer Scene:register(b0){
  float2 viewport,size,origin;
  float t,kind,variant,count,strength,quality;
};
Texture2D photo:register(t0);
Texture2D<float4> grain:register(t4);
SamplerState hold:register(s0);
SamplerState cycle:register(s1);
#include "framing.hlsli"
static const float PI=3.14159265;
float shortEdge(){return min(size.x,size.y);}
float h(float k){float p=frac(k*.1031);p*=p+33.33;p*=p+p;return frac(p);}
float2 spin(float2 p,float angle){
  float s,c;sincos(angle,s,c);return float2(c*p.x-s*p.y,s*p.x+c*p.y);
}
float sq(float a){return a*a;}
float gauss(float a){return exp2(-a*a);}
float3 readPic(float2 p){return photo.SampleLevel(hold,p/size,0).rgb;}
float inside(float2 p){float2 edge=min(p,size-p);return min(edge.x,edge.y);}
float4 ink(float3 rgb,float a){a=saturate(a);return float4(saturate(rgb)*a,a);}
float4 over(float4 a,float4 b){return a+b*(1-a.a);}
float2 corner(){return float2(size.x,0)+float2(-.065,.058)*shortEdge();}
float windAt(float2 uv){
  float2 d=float2(1-uv.x,uv.y);
  float w=sin(8*d.y-4*d.x)+.39*sin(19*d.y+6*d.x)+.22*sin(37*d.y+3*d.x);
  float v=.55*d.x+.30*d.y+.15*length(d)*.707;
  return .017+.723*v+.040*w*smoothstep(0,.32,v);
}
float waveAt(float2 p){
  float r=length(p-corner())/length(corner()-float2(0,size.y));
  return .012+.72*r+.175*r*r;
}
struct V {
  float4 pos:SV_Position;
  float2 uv:TEXCOORD0;
  float2 loc:TEXCOORD1;
  nointerpolation float4 data:TEXCOORD2;
  nointerpolation float4 attr:TEXCOORD3;
  nointerpolation uint id:TEXCOORD4;
};
float2 petalVertex(inout V v,float2 quad,uint index){
  float i=index+1;
  float a=h(i+15.3),b=h(i+63.77),c=h(i+139.1);
  float2 uv=.04+.92*frac(float2(.754877666,.56984029)*i+float2(.193,.71));
  if(index==0)uv=corner()/size+float2(-.025,.03);
  float2 seed=uv*size;
  float born=kind<.5?windAt(uv):waveAt(seed);
  float life=min(.996-born,.305+.163*b);
  float f=saturate((t-born+.022)/max(.01,life));
  float open=smoothstep(0,.19,f)*(1-smoothstep(.52,1,f));
  float fall=(.071+.14*b)*f*f-.025*f;
  float2 carry=float2(-(.18+.22*c)*f,fall+.066*f*sin(4*f+uv.y*5));
  if(kind<.5&&variant>.5)
    carry=float2(-.204*sin(3.2*f),.19*f+.11*sin(5*f+uv.x*2)*f-.072*f);
  if(kind>.5)carry=(.19+.08*c)*normalize(seed-corner())*f+
                    float2(-.092*f*f,fall*.44);
  float roll=cos(i*2.7+f*(3.76+2.03*a));
  float turn=1.57+2.15*a+f*(2.1+2.6*c)+.38*sin(5*f+uv.x*6);
  float unit=shortEdge();
  float2 dims=unit*(.061+.074*b*b)*(kind>.5?.82:1)*float2(.24+.57*abs(roll),1);
  float2 local=(quad-.5)*dims*(.45+.55*sqrt(open))*step(.0001,open);
  v.data=float4(uv,roll,open);v.attr=float4(a,b,f,c);
  v.loc=quad*2-1;
  return seed+unit*carry*strength+spin(local,turn);
}
float2 panelVertex(inout V v,float2 q,uint index){
  uint nx=uint(count)/32,ny=uint(count)%32;
  float2 grid=float2(nx,ny),cell=float2(index%nx,index/nx);
  float2 low=round(size*cell/grid),high=round(size*(cell+1)/grid);
  float2 dims=high-low,center=(high+low)*.5,uv=center/size;
  float2 start=variant<.5?corner():.5*size;
  float2 diff=center-start;
  float2 axis=diff/max(length(diff),1.);
  float r=length(diff)/max(length(start-float2(0,size.y)),1.);
  float seed=h(index+17.314);
  float phase=sin(dot(cell,float2(.97,1.11))-.66*r+seed*.53);
  float arrive=max(0,.36*r+.016*phase-.023);
  float f=saturate((t-arrive)/(.605+.028*seed));
  float kick=1-pow(1-saturate(f/.49),3);
  float end=smoothstep(.42,1,f);
  float front=sin(PI*min(f*1.17,1));
  float open=kick*(1-.25*end);
  float wave=sin(uv.x*7+uv.y*12+r*4-.6);
  float2 flow=float2(-axis.y,axis.x);
  float2 delta=(uv-.5)*min(.095*size,shortEdge()*.17)*open;
  delta+=dims*(axis*(.22+.11*wave)+flow*(.22*phase+.14*wave))*front;
  delta+=dims*float2(-.21,.49)*end*end;
  float tilt=(.45*phase+.20*wave)*kick+.21*phase*end;
  float pitch=(.23+.28*abs(phase))*kick+end;
  float2 scale=(1-.109*open-.68*end)*float2(1-.056*front,max(.09,cos(pitch)));
  scale=lerp(scale,1,.21*(1-strength)*(1-end));
  float2 padding=1.15*open/max(.08,scale);
  float2 raw=(q-.5)*(dims+2*padding);
  float2 p=raw*scale;
  p.x+=p.y*.13*phase*open;
  float taper=1+.076*(q.y-.5)*phase*open;
  v.uv=center;
  v.loc=raw;
  v.attr=float4(dims*.5,scale);
  v.data=float4(f,open,phase,wave);
  return center+strength*delta+spin(p*taper,tilt*strength);
}
V vs(uint vid:SV_VertexID,uint iid:SV_InstanceID){
  V v=(V)0;
  float2 q=float2(vid==1||vid==3,vid>=2);
  float2 p=q*size;
  v.id=iid;v.uv=q;
  if(t>0){
    if(kind==4)p=panelVertex(v,q,iid);
    else if(iid>0)p=petalVertex(v,q,iid-1);
    else if(kind==2||kind==3){
      float2 pad=min(shortEdge()*(kind==2?float2(.235,.20):float2(.124,.26)),max(viewport-size,0));
      p+=(2*q-1)*pad;
    }
  }
  v.pos=float4((p+origin)/viewport*float2(2,-2)+float2(-1,1),0,1);
  return v;
}
float4 blossom(V v){
  float2 p=v.loc;
  float roll=v.data.z;
  float bend=.28*roll*(1-p.y*p.y);
  p.x+=bend;
  float vein=p.x+.06*sin(4*p.y);
  float notch=.31*gauss((p.x+.06)*7.8)*(1-smoothstep(-.77,-.25,p.y));
  float edge=length(float2(p.x*(1.18+.32*p.y),p.y-notch));
  float aa=max(.018,fwidth(edge)*.64);
  float mask=1-smoothstep(.84-aa,.84+aa,edge);
  float light=saturate(.44-.34*p.y+.17*roll+.14*vein+.15*v.attr.y);
  float3 base=lerp(float3(.80,.30,.43),float3(1,.929,.91),light);
  float3 print=photo.SampleLevel(hold,v.data.xy+.021*v.loc,0).rgb;
  float3 color=lerp(print,base,.84+.14*smoothstep(0,.5,v.attr.z));
  color+=.12*gauss(vein*12)+.16*smoothstep(.58,.89,edge);
  color-=float3(.014,.12,.095)*gauss((vein+.15)*6)*smoothstep(-.8,.75,p.y);
  return ink(color,mask*v.data.w*(.62+.38*strength));
}
float4 wind(float2 p){
  float2 uv=p/size;
  float d=windAt(uv)-t;
  float unit=shortEdge();
  float reach=smoothstep(.0,.064,t);
  float move=gauss((d-.012)*16)*strength*reach;
  float2 sampleP=p+unit*move*float2(.032,.014*cos(12*uv.x+6*uv.y));
  float3 col=readPic(sampleP);
  float f=exp2(-abs(d-.007)*62)*strength*reach;
  float ridge=gauss((d-.005)*119)*strength*reach;
  col=lerp(col,col*float3(1,.81,.84)+float3(.20,.077,.064),move*.61);
  col=lerp(col,float3(1,.75,.78),.42*f);
  col+=float3(.43,.23,.22)*ridge*(.65+.35*cos(17*uv.y+7*t));
  return ink(col,smoothstep(-.043,.016,d));
}
float4 water(float2 p){
  float d=waveAt(p)-t;
  float2 delta=p-corner();
  float2 n=delta/max(1,length(delta));
  float power=smoothstep(0,.084,t)*strength;
  float front=exp2(-abs(d)*29);
  float bow=sin((d+.004)*100)*front;
  float refraction=.034*shortEdge()*power*bow;
  float3 col=readPic(p-n*refraction);
  float light=.37+.63*sq(saturate(dot(n,float2(-.91,.415))));
  float ridge=gauss((d-.004)*216);
  float trough=gauss((d-.017)*66);
  col*=1-.42*trough*power;
  col+=float3(.69,.91,1)*power*light*(.68*ridge+.19*abs(bow)+.105*gauss((d-.046)*115));
  return ink(col,smoothstep(-.031,.008,d));
}
float4 panels(V v){
  float4 m=v.data;
  float2 margin=(v.attr.xy-abs(v.loc))*v.attr.zw;
  float d=min(margin.x,margin.y);
  float2 extent=max(0,v.attr.xy-.5);
  float3 rgb=readPic(v.uv+clamp(v.loc,-extent,extent));
  float reveal=m.y*strength;
  float top=margin.x<margin.y?-sign(v.loc.x)*.65:-sign(v.loc.y);
  float flash=gauss((m.x-.19)*7);
  float rim=1-smoothstep(.35,1.47,d);
  float gleam=(.53+.47*top)*(.19+.17*flash);
  rgb*=1+reveal*(.135*m.z+.09*m.w-.085-.31*smoothstep(.35,.9,m.x));
  rgb+=float3(.73,.87,1)*reveal*(rim*(gleam+.046)+.063*flash);
  float alpha=saturate(.5+d)*(1-smoothstep(.61,.99,m.x));
  return ink(rgb,alpha);
}

// Two rigid sections. A short, complete through-cut precedes their recoil.
float4 strike(float2 p){
  float unit=shortEdge();
  float2 start=float2(0,.815*size.y);
  float2 axis=float2(size.x,-.66*size.y);
  float span=length(axis);
  float2 n=float2(-axis.y,axis.x)/span;
  float2 tangent=axis/span;
  float along=dot(p-start,tangent);
  float alongFlip=variant>.5?along:span-along;
  float gap=dot(p-start,n);
  float f=saturate((t-.205)/.795);
  float kick=1-pow(1-f,7.5);
  float depth=smoothstep(.175,1,f);
  float4 sheet=0;
  if(f<=0)sheet=ink(readPic(p),saturate(.5+inside(p)));
  else{
    [unroll] for(int j=0;j<2;j++){
      float side=j?1:-1;
      float2 pivot=size*(j?float2(.62,.735):float2(.38,.265));
      float2 push=side*unit*(n*(j?.128:.171)+tangent*.054)*kick;
      push.y+=unit*(.17*f*f-.05*f);
      float2 projected=spin(p-pivot-strength*push,side*(.078*kick+.129*f)*strength);
      float2 uv=pivot+projected/float2(1-.125*depth,1-.54*depth);
      float cut=dot(uv-start,n)*side;
      float d=min(inside(uv),cut);
      float a=saturate(.5+d)*(1-smoothstep(.18,.995,f));
      if(a>0){
        float3 col=readPic(uv);
        float rim=exp2(-abs(cut)*.94);
        float edgeShade=exp2(-abs(cut)*.204);
        col*=1-strength*(.39*edgeShade+.18*depth);
        col+=float3(.66,.87,1)*rim*(.96-.62*f)*strength;
        sheet=over(ink(col,a),sheet);
      }
    }
  }
  if(t>=.413)return sheet;
  float k=clamp(unit/300,.82,2.65);
  float progress=saturate(t/.182);
  float headDist=span*lerp(-.14,1.145,progress*(1.12-.12*progress))-alongFlip;
  float taper=1-smoothstep(0,unit*.152,max(-along,along-span));
  float pulse=smoothstep(0,.042,t)*(1-smoothstep(.212,.397,t));
  float wake=smoothstep(-3*k,4*k,headDist)*taper*pulse;
  float head=gauss(headDist/(unit*.089));
  float dist=abs(gap)/k;
  float energy=wake*strength;
  float slope=saturate(alongFlip/span);
  float streak=.80+.29*slope+.46*head;
  float glint=gauss((slope-.38)*31)+.73*gauss((slope-.73)*44);
  float core=gauss(dist/(.74+.60*slope+.82*head));
  float beam=gauss(dist/2.44)*.40+gauss(dist/6.2)*.265+gauss(dist/15.9)*.139;
  float facet=slope-.41+.12*(t-.17);
  float glintLine=gauss((gap/k+facet*span*.42)/1.12)*gauss(facet*span/(13*k));
  float scratch=gauss((gap/k-4.1)/.92)*gauss((slope-.78)*34);
  float sparkle=(.45*head+.30*glint)*gauss(dist/6.1);
  float absorption=.57*gauss((dist-2.62)/1.72)*energy;
  sheet.rgb*=1-absorption;
  float intensity=(beam*streak+sparkle)*energy;
  float3 light=float3(.31,.84,1)*intensity+float3(.92,1,1)*(core*1.49+glintLine*1.1+scratch*.58)*energy;
  float a=saturate(max(light.r,max(light.g,light.b)));
  float alpha=sheet.a+(1-sheet.a)*a;
  return float4(min(alpha,sheet.rgb+light),alpha);
}

// Project an advected column of hot gas along the consuming edge.
// The central band is white only in the short-lived hottest folds.
float4 sampleField(float2 p){
  float2 f=frac(p);
  return grain.SampleLevel(cycle,(floor(p)+f*f*(3-2*f)+.5)/256,0);
}
float2 skew(float2 p){return float2(.8*p.x+.6*p.y,.8*p.y-.6*p.x);}
// Offset counter-rotating pockets on the hot and cool sides of the front.
// Each pocket has zero displacement at its boundary.
float2 pocket(float2 p,float pitch,float y,float seed,float rate){
  float i=floor(p.x/pitch);
  float2 c=float2((i+.5)*pitch,y+(h(i+seed)-.5)*.135);
  float2 q=p-c;
  float inside=saturate(1-dot(q,q)*4.12/(pitch*pitch));
  return c+spin(q,rate*inside*inside*(.49+.72*h(i+seed*2)));
}
float4 flame(float2 p){
  float unit=shortEdge();
  float2 uv=p/size;
  float2 plane=p/unit;
  float side=inside(p);
  float rise=t+t*(1-t)*(.52*t-.24);
  float ignition=smoothstep(0,.152,t)*(1-smoothstep(.69,.976,t));
  float2 normal=variant>.5?normalize(float2(-.65,.78)):float2(0,-1);
  float direction=variant>.5?dot(float2(size.x-p.x,p.y),abs(normal)):size.y-p.y;
  float dist=variant>.5?dot(size,abs(normal)):size.y;
  float arc=variant>.5?0:.084*unit*sq(uv.x*2-1);
  float d=(direction-(rise*1.245-.092)*dist+arc)/unit;
  float4 result=0;
  [branch] if(d>.51)result=ink(readPic(p),saturate(.5+side));
  else if(d>=-.56){
  float outsideX=(abs(uv.x-.5)-.5)*size.x/unit;
  // Larger, slow-moving lobes carry smaller, rapidly curling filaments.
  float2 q=plane+float2(-.13*t,t*.74);
  float4 field=sampleField(q*3.73+4.23);
  float2 flow=field.xy-.5;
  float2 uv0=q+flow*.173;
  float4 flow2=sampleField(skew(uv0)*7.44+float2(-1.04,.66)*t);
  float2 bent=uv0+float2(flow2.g-.5,.5-flow2.b)*.094;
  float4 rolls=sampleField(bent*float2(15,13)+float2(.32,1.78)*t);
  float2 vapor=bent+.032*(rolls.zw-.5);
  float4 wisp=sampleField(skew(vapor)*34+float2(-2.1,.21)*t);
  float4 fiber=quality>.5?sampleField(vapor*86+rolls.yx*.74):wisp.wxyz;
  float rough=.52*(field.z-.5)+.28*(flow2.x-.5)+.14*(rolls.y-.5)+.06*(wisp.w-.5);
  float curl=.185*rough+.053*(rolls.g-.5)+.027*(wisp.b-.5)+.008*(fiber.g-.5);
  float heat=saturate(.42+.37*flow2.z+.35*rolls.x+.28*wisp.r-.16*field.a);
  float variation=smoothstep(.025,.18,t)*(1-smoothstep(.74,.94,t));
  float front=d+curl*variation;
  // The outer tips lose fuel unevenly, before they reach the quad.
  float edgeOffset=.058*(rolls.b-.5)+.034*(wisp.y-.5)+.017*(fiber.x-.5);
  float above=1-smoothstep(.028,.211,-p.y/unit+edgeOffset);
  float below=1-smoothstep(-.035,.112,(p.y-size.y)/unit+edgeOffset);
  float coast=1-smoothstep(-.083,.116,outsideX+edgeOffset+.29*abs(front));
  float window=coast*above*below;
  float flowHeight=.036+.142*sq(heat)+.036*flow2.b;
  float depth=front>0?front/flowHeight:-front/(.075+.092*heat);
  float tongues=saturate(1-depth+.68*rough+.46*(rolls.b-.5)+.31*(wisp.y-.5)+.14*(fiber.x-.5));
  float fire=pow(tongues,1.35);
  float core=gauss((front+.012*(fiber.r-.5))/(.006+.031*sq(heat)));
  float glow=exp2(-abs(front)*12.6);
  float veil=saturate(1.58*fire+.04*glow);
  float hot=ignition*window*lerp(.47,1.,window);
  float tang=dot(plane,float2(-normal.y,normal.x));
  float2 stream=float2(tang-.245*t,d+.11*rough)+.10*flow+.066*(flow2.xy-.5)+.026*(rolls.gb-.5);
  float2 eddy=pocket(stream,.422,.128,23.5,2.51+1.36*t);
  eddy.x+=.136;
  eddy=pocket(eddy,.281,-.134,44.21,-1.97-1.44*t);
  float2 gas=eddy+.032*flow+.021*(rolls.rg-.5);
  float4 vaporRoll=sampleField(gas*8.6+float2(.24,-.37)*t);
  float4 wisps=sampleField(skew(gas+.036*vaporRoll.wy)*18.7+float2(.41,-.8)*t);
  float density=.57*vaporRoll.y+.32*wisps.w+.11*fiber.z;
  float drift=lerp(stream.y,eddy.y,.62)+.113*(vaporRoll.x-.5)+.059*rough;
  float charge=saturate(1.04-abs(drift)*3.29+.91*(density-.46)+.25*(wisp.r-.5));
  float mantle=smoothstep(.065,.92,charge)*(.53+.47*density);
  float plumeEdge=1-smoothstep(-.048,.111,outsideX+.072*(wisps.r-.5)+.11*abs(drift));
  float gasAlpha=mantle*plumeEdge*above*below*ignition*strength;
  float3 color=0;
  float cover=smoothstep(-.044,.022,front)*saturate(.5+side);
  if(cover>0){
    float2 refract=(flow2.zw-.5)*.047+(wisp.zw-.5)*.013;
    color=readPic(p+unit*(refract-normal*.021)*strength*glow*hot);
    color=lerp(color,color*float3(.74,.43,.27),glow*.86*hot);
  }
  float3 plume=lerp(float3(.22,.076,.042),float3(.91,.362,.114),smoothstep(.05,.84,fire));
  plume=lerp(plume,float3(1,.694,.382),smoothstep(.4,.99,fire*heat));
  plume=lerp(plume,float3(1,.960,.84),saturate(core*(.22+.82*heat)));
  float a=hot*strength*saturate(veil*(.52+.25*heat)+core*.52);
  float4 base=ink(color,cover);
  float3 amber=lerp(float3(.204,.088,.054),float3(.82,.398,.177),sq(charge));
  amber+=float3(.24,.14,.078)*smoothstep(.45,.86,density);
  base=over(ink(amber,gasAlpha*.86),base);
  result=over(ink(plume,a),base);
  float halo=(hot*glow*(.084+.14*heat)*strength+gasAlpha*.15);
  result.rgb+=float3(.99,.51,.214)*halo;
  result.a=saturate(result.a+halo);
  float smoke=hot*(.057+.16*rolls.z)*gauss((front+.073)*6.5)*(1-veil);
  result=over(result,ink(float3(.218,.159,.136),smoke));
  }
  return saturate(result);
}
float4 ps(V v):SV_Target{
  float2 p=v.pos.xy-origin;
  if(t<=0)return float4(readPic(p),1);
  if(t>=1)return 0;
  float4 c=0;
  [branch] if(kind==4)c=panels(v);
  else if(v.id)c=blossom(v);
  else if(kind==0)c=wind(p);
  else if(kind==1)c=water(p);
  else if(kind==2)c=strike(p);
  else c=flame(p);
  return c*frameEdge(v.pos.xy);
}

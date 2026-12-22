// Only taper outside the captured rectangle, on sides with actual overscan.
float frameEdge(float2 p){
 float4 border=float4(origin,viewport-origin-size);
 float4 d=float4(p,viewport-p);
 float4 u=saturate((d-1)/max(1,border*.60));
 float4 k=lerp(1,u*u*(3-2*u),step(3,border));
 return min(min(k.x,k.y),min(k.z,k.w));
}

// Diagnostic SDR path. Decode RGB with a provisional sRGB curve. Validate
// transfer separately before using the result in a visible composite.
Texture2D<float4> scene : register(t0);
Texture2D<float4> packedMotion : register(t1);
Texture2D<float> viewDepth : register(t2);
Buffer<float4> camera : register(t3);
Buffer<float4> previous : register(t4);
Buffer<float4> taa : register(t5);
RWTexture2D<float4> color : register(u0);
RWTexture2D<float> depth : register(u1);
RWTexture2D<float2> motion : register(u2);

float2 sky(float2 uv) {
    float4 c=float4(uv*float2(2,-2)+float2(-1,1),camera[53].y,1);
    float4 v=float4(dot(c,camera[68]),dot(c,camera[69]),dot(c,camera[70]),dot(c,camera[71]));
    v.xyz/=v.w; v.w=1;
    float4 w=float4(dot(v,camera[5]),dot(v,camera[6]),dot(v,camera[7]),1);
    float2 ndc=float2(dot(w,previous[12]),dot(w,previous[13]))/dot(w,previous[15]);
    return (ndc*float2(.5,-.5)+.5-uv)*taa[2].xy;
}
[numthreads(16,8,1)]
void normalizeInputs(uint3 tid:SV_DispatchThreadID) {
    uint2 p=tid.xy;
    uint width,height;
    scene.GetDimensions(width,height);
    if (p.x>=width || p.y>=height) return;
    float3 c=scene[p].rgb;
    float z=viewDepth[p];
    float4 f=taa[7];
    float farPlane=(f.x-f.y)/(f.z-f.w);
    uint3 b=(uint3)round(packedMotion[p].rgb*255);
    uint2 q=uint2((b.r<<4)|(b.g>>4), ((b.g&15)<<8)|b.b);
    float2 d=clamp(q*asfloat(0x3a001002)-1,-1,1);
    float2 mv=-.2*sign(d)*(d*d)*(d*d)*taa[2].xy;
    if (z>=farPlane) mv=sky((float2(p)+.5)*taa[2].zw);
    motion[p]=all(isfinite(mv)) && all(abs(mv)<65504) ? mv : 0;
    depth[p]=z>0 ? saturate((rcp(z)-camera[71].w)/camera[71].z) : 0;
    color[p]=float4(lerp(c/12.92,pow((c+.055)/1.055,2.4),step(.04045,c)),1);
}

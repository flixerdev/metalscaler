// The RGB-only write mask preserves stock alpha. Rejected pixels keep stock RGB too.
Texture2D<float4> reconstructed : register(t0);
Texture2D<float4> stock : register(t1);
SamplerState linearClamp : register(s0);
float4 fullscreen(uint vertex : SV_VertexID) : SV_Position {
    return float4(vertex==1 ? 3 : -1, vertex==2 ? -3 : 1, 0, 1);
}
float4 compositeScene(float4 position : SV_Position) : SV_Target {
    float3 c=reconstructed.Load(int3(position.xy,0)).rgb;
    if (any(!isfinite(c)) || any(c<=-3.99)) {
#ifdef MS_SCALE70
        return stock.SampleLevel(linearClamp,position.xy/float2(1920,1080),0);
#else
        discard;
#endif
    }
    c=saturate(c);
    return float4(lerp(12.92*c,1.055*pow(c,1.0/2.4)-0.055,step(.0031308,c)),1);
}

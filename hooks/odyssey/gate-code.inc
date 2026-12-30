static const char gateShader[]=R"shader(#define MS_ODYSSEY_CAMERA
// D3D11 validation for the fixed 1920 x 1080 output, 120 x 135 groups.
// Snapshot all words (3 by default, 17 with MS_ODYSSEY_CAMERA) after dispatch and before consumer ticket retirement.
// The reset entry point is used only when a reset is issued to the scaler.
Texture2D<float4> fx : register(t0);
StructuredBuffer<uint> prior : register(t2);
RWStructuredBuffer<uint> rejected : register(u1);
groupshared uint invalidGroup;

#ifdef MS_ODYSSEY_CAMERA
// Fixed profile. Use the existing b2/b4 snapshots, not a second readback.
// Words 3..14 retain three world-from-view rows, 15..16 the lens scales.
Buffer<float4> camera : register(t3);
Buffer<float4> previous : register(t4);

bool finite4(float4 a) {
    return !any((asuint(a) & 0x7f800000u) == 0x7f800000u);
}
void storeRow(uint i, float4 a) {
    rejected[i] = asuint(a.x);
    rejected[i+1] = asuint(a.y);
    rejected[i+2] = asuint(a.z);
    rejected[i+3] = asuint(a.w);
}
float4 oldRow(uint i) {
    return asfloat(uint4(prior[i], prior[i+1], prior[i+2], prior[i+3]));
}
bool matches(float4 projected, float3 axis, float3 origin, float inverseScale) {
    // Keep scale as well as direction. A rescaled row can still map the eye to zero.
    // Translation residual is measured in clip coordinates at the old eye.
    return finite4(projected) && abs(dot(projected, float4(origin,1))) < .02 &&
           all(abs(projected.xyz * inverseScale - axis) < .002);
}
void checkCamera(bool reset) {
    float4 x = camera[5], y = camera[6], z = camera[7];
    float2 lens = float2(camera[68].x, camera[69].y);
    storeRow(3,x);
    storeRow(7,y);
    storeRow(11,z);
    rejected[15] = asuint(lens.x);
    rejected[16] = asuint(lens.y);
    bool ok = finite4(x) && finite4(y) && finite4(z) &&
              finite4(camera[68]) && finite4(camera[69]) &&
              finite4(camera[70]) && finite4(camera[71]) && camera[71].z > 0 &&
              finite4(previous[12]) && finite4(previous[13]) && finite4(previous[15]) &&
              all(lens > .001) && all(lens < 100) &&
              abs(dot(x.xyz,x.xyz)-1) < .002 && abs(dot(y.xyz,y.xyz)-1) < .002 &&
              abs(dot(x.xyz,y.xyz)) < .002 && all(abs(cross(x.xyz,y.xyz)-z.xyz) < .002);
    // A malformed pose is a hard failure even when the predecessor was rejected.
    if (!ok) {
        InterlockedOr(rejected[0], 8);
        return;
    }
    if (!reset && !prior[0]) {
        float4 a = oldRow(3), b = oldRow(7), c = oldRow(11);
        float3 eye = float3(a.w,b.w,c.w);
        float3 delta = float3(x.w,y.w,z.w) - eye;
        float trace = dot(x.xyz,a.xyz) + dot(y.xyz,b.xyz) + dot(z.xyz,c.xyz);
        float2 lastLens = asfloat(uint2(prior[15],prior[16]));
        ok = ok && dot(delta,delta) < 1 && trace > 2.932 &&
             all(abs(lens - lastLens) < .05 * lastLens) &&
             matches(previous[12], float3(a.x,b.x,c.x), eye, lastLens.x) &&
             matches(previous[13], float3(a.y,b.y,c.y), eye, lastLens.y) &&
             matches(previous[15], -float3(a.z,b.z,c.z), eye, 1.0);
    }
    if (!ok) InterlockedOr(rejected[0], 4);
}

#endif

void checkOutput(uint3 id, uint index) {
    if (!index) invalidGroup = 0;
    GroupMemoryBarrierWithGroupSync();
    float4 value = fx[id.xy];
    if (any((asuint(value) & 0x7f800000u) == 0x7f800000u) || any(value <= -3.99)) InterlockedOr(invalidGroup, 1);
    GroupMemoryBarrierWithGroupSync();
    if (!index) {
        if (invalidGroup) InterlockedOr(rejected[0], 1);
        InterlockedAdd(rejected[1], 1);
    }
}

[numthreads(16, 8, 1)]
void validateReset(uint3 id : SV_DispatchThreadID, uint index : SV_GroupIndex) {
    checkOutput(id, index);
#ifdef MS_ODYSSEY_CAMERA
    if (!id.x && !id.y) checkCamera(true);
#endif
}

[numthreads(16, 8, 1)]
void validate(uint3 id : SV_DispatchThreadID, uint index : SV_GroupIndex) {
    checkOutput(id, index);
    if (!id.x && !id.y) {
#ifdef MS_ODYSSEY_CAMERA
        checkCamera(false);
#endif
        uint stamp = rejected[2];
        if (!stamp || !prior[2] || prior[2] + 1 != stamp || prior[1] != 16200)
            InterlockedOr(rejected[0], 8);
        else if (prior[0])
            InterlockedOr(rejected[0], 2);
    }
}
Texture2D<float4> source : register(t1);
RWTexture2D<float4> target : register(u0);
[numthreads(16,8,1)]
void convert(uint3 id : SV_DispatchThreadID) {
    float3 c = saturate(fx[id.xy].rgb);
    float3 rgb = lerp(12.92*c,1.055*pow(c,1.0/2.4)-0.055,step(.0031308,c));
    target[id.xy] = float4(rgb,source[uint2((float2(id.xy)+.5)*.7)].a);
}
[numthreads(16,8,1)]
void selectOutput(uint3 id : SV_DispatchThreadID, uint index : SV_GroupIndex) {
    if (!rejected[0] && rejected[1]==16200) {
        target[id.xy] = float4(fx[id.xy].rgb, source[id.xy].a);
        if (!index) InterlockedAdd(rejected[2],1);
    }
}
struct Vertex {
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};
Vertex fullscreen(uint id : SV_VertexID) {
    Vertex result;
    result.uv = float2(id==1 ? 2 : 0,id==2 ? 2 : 0);
    result.pos = float4(result.uv*float2(2,-2)+float2(-1,1),0,1);
    return result;
}
)shader";
static const unsigned char sdrShader[]={68,88,66,67,153,43,66,170,103,197,23,83,48,253,230,149,236,199,170,71,1,0,0,0,100,5,0,0,5,0,0,0,52,0,0,0,204,2,0,0,36,3,0,0,88,3,0,0,200,4,0,0,82,68,69,70,144,2,0,0,1,0,0,0,76,1,0,0,4,0,0,0,60,0,0,0,0,5,255,255,0,1,0,0,104,2,0,0,82,68,49,49,60,0,0,0,24,0,0,0,32,0,0,0,40,0,0,0,36,0,0,0,12,0,0,0,0,0,0,0,188,0,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,1,0,0,0,1,0,0,0,231,0,0,0,2,0,0,0,5,0,0,0,4,0,0,0,255,255,255,255,85,0,0,0,1,0,0,0,13,0,0,0,8,1,0,0,2,0,0,0,5,0,0,0,4,0,0,0,255,255,255,255,86,0,0,0,1,0,0,0,13,0,0,0,41,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,0,0,0,1,0,0,0,1,0,0,0,70,114,97,109,101,80,97,114,97,109,115,95,100,101,102,97,117,108,116,83,97,109,112,108,101,114,115,95,116,114,105,108,105,110,101,97,114,67,108,97,109,112,0,85,73,67,111,109,112,111,115,105,116,105,110,103,80,97,114,97,109,101,116,101,114,115,95,116,101,120,116,117,114,101,48,0,85,73,67,111,109,112,111,115,105,116,105,110,103,80,97,114,97,109,101,116,101,114,115,95,116,101,120,116,117,114,101,49,0,85,73,67,111,109,112,111,115,105,116,105,110,103,80,97,114,97,109,101,116,101,114,115,95,99,98,117,102,102,101,114,0,171,171,171,41,1,0,0,1,0,0,0,100,1,0,0,16,0,0,0,0,0,0,0,0,0,0,0,140,1,0,0,0,0,0,0,12,0,0,0,2,0,0,0,68,2,0,0,0,0,0,0,255,255,255,255,0,0,0,0,255,255,255,255,0,0,0,0,85,73,67,111,109,112,111,115,105,116,105,110,103,80,97,114,97,109,101,116,101,114,115,95,99,111,110,115,116,97,110,116,115,0,85,73,67,111,109,112,111,115,105,116,105,110,103,80,97,114,97,109,101,116,101,114,115,95,67,111,110,115,116,97,110,116,115,0,66,114,105,103,104,116,110,101,115,115,0,102,108,111,97,116,0,171,171,171,0,0,3,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,219,1,0,0,112,97,112,101,114,87,104,105,116,101,0,77,97,120,78,105,116,115,72,68,82,84,86,0,208,1,0,0,228,1,0,0,0,0,0,0,8,2,0,0,228,1,0,0,4,0,0,0,19,2,0,0,228,1,0,0,8,0,0,0,5,0,0,0,1,0,3,0,0,0,3,0,32,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,174,1,0,0,77,105,99,114,111,115,111,102,116,32,40,82,41,32,72,76,83,76,32,83,104,97,100,101,114,32,67,111,109,112,105,108,101,114,32,49,48,46,49,0,73,83,71,78,80,0,0,0,2,0,0,0,8,0,0,0,56,0,0,0,0,0,0,0,1,0,0,0,3,0,0,0,0,0,0,0,15,0,0,0,68,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,1,0,0,0,3,3,0,0,83,86,95,80,111,115,105,116,105,111,110,0,84,69,88,67,79,79,82,68,0,171,171,171,79,83,71,78,44,0,0,0,1,0,0,0,8,0,0,0,32,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,15,0,0,0,83,86,95,84,97,114,103,101,116,0,171,171,83,72,69,88,104,1,0,0,80,0,0,0,90,0,0,0,106,8,0,1,89,0,0,4,70,142,32,0,6,0,0,0,1,0,0,0,90,0,0,3,0,96,16,0,2,0,0,0,88,24,0,4,0,112,16,0,85,0,0,0,85,85,0,0,88,24,0,4,0,112,16,0,86,0,0,0,85,85,0,0,98,16,0,3,50,16,16,0,1,0,0,0,101,0,0,3,242,32,16,0,0,0,0,0,104,0,0,2,3,0,0,0,69,0,0,139,194,0,0,128,67,85,21,0,242,0,16,0,0,0,0,0,70,16,16,0,1,0,0,0,70,126,16,0,86,0,0,0,0,96,16,0,2,0,0,0,69,0,0,139,194,0,0,128,67,85,21,0,242,0,16,0,1,0,0,0,70,16,16,0,1,0,0,0,70,126,16,0,85,0,0,0,0,96,16,0,2,0,0,0,0,0,0,8,18,0,16,0,2,0,0,0,58,0,16,128,65,0,0,0,1,0,0,0,1,64,0,0,0,0,128,63,50,0,0,9,242,0,16,0,0,0,0,0,6,0,16,0,2,0,0,0,70,14,16,0,0,0,0,0,70,14,16,0,1,0,0,0,47,0,0,6,114,0,16,0,0,0,0,0,70,2,16,128,129,0,0,0,0,0,0,0,54,0,0,5,130,32,16,0,0,0,0,0,58,0,16,0,0,0,0,0,56,0,0,8,114,0,16,0,0,0,0,0,70,2,16,0,0,0,0,0,6,128,32,0,6,0,0,0,0,0,0,0,25,0,0,5,114,32,16,0,0,0,0,0,70,2,16,0,0,0,0,0,62,0,0,1,83,84,65,84,148,0,0,0,9,0,0,0,3,0,0,0,0,0,0,0,2,0,0,0,5,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

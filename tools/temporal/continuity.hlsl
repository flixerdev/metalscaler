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

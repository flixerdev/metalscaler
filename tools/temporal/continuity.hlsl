// D3D11 validation for the fixed 1920 x 1080 output, 120 x 135 groups.
// Snapshot the three words after dispatch and before consumer ticket retirement.
// The reset entry point is used only when a reset is issued to the scaler.
Texture2D<float4> fx : register(t0);
StructuredBuffer<uint> prior : register(t2);
RWStructuredBuffer<uint> rejected : register(u1);
groupshared uint invalidGroup;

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
}

[numthreads(16, 8, 1)]
void validate(uint3 id : SV_DispatchThreadID, uint index : SV_GroupIndex) {
    checkOutput(id, index);
    if (!id.x && !id.y) {
        uint stamp = rejected[2];
        if (!stamp || !prior[2] || prior[2] + 1 != stamp || prior[0] || prior[1] != 16200)
            InterlockedOr(rejected[0], 2);
    }
}

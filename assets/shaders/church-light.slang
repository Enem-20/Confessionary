#include "AlphaEngine.slangh"

uniform float scatterPass;
uniform float time;
uniform float4 view;
uniform float energyRange;
uniform float glareThreshold;

float4 shade(float2 uv, float4 tint) {
    float4 field = albedo.Sample(uv);
    float3 light = sqrt(energyRange * field.rgb);
    if (scatterPass < 0.5)
        return float4(saturate(light), tint.a);

    float2 world = view.xy + (uv * 2.0 - 1.0) * view.zw * float2(1.0, -1.0);
    float wisps = sin(dot(world, float2(4.6, 9.8)) + time * 0.52);
    float drift = sin(dot(world, float2(-9.7, 3.1)) - time * 0.31);
    float scattering = field.a * (0.91 + 0.08 * wisps + 0.05 * drift);
    float glare = max(0.0, light.r - glareThreshold) * 0.12;
    float3 skylight = float3(0.64, 0.79, 1.0) * scattering;
    float3 lamplight = float3(1.0, 0.92, 0.80) * glare;
    return float4(saturate(skylight + lamplight), tint.a);
}

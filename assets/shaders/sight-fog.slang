#include "SightFog2D.slangh"

float4 shade(float2 uv, float4 tint) {
    return float4(0.0, 0.0, 0.0, sightFog(uv) * tint.a);
}

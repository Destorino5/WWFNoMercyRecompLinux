#include "pyro_emitters.hlsli"

// The three original glow padding scalars preserve the existing RT64 shader
// ABI, and the four permanent venue lights remain available to the user.
// Trace from the actual world-space surface towards each active hot column.
float3 pyroLight(float3 hitPos, float3 normal) {
    uint rig = (uint)gParams.glowPadding0;
    float t = gParams.glowPadding1;
    if (rig == 0u || t >= 1.81f) return 0;
    float3 sum = 0;
    float range = rig == KaneRing ? 565.0f : 525.0f;
    for (uint n = 0; n < 4; ++n) {
        float age = t - ignition(rig, n);
        float power = hotColumn(rig, age, n);
        if (power <= 0.002f) continue;
        float3 src = nozzle(rig, n);
        src.y += (rig == TazzStage ? 62.0f : 88.0f) + power * 56.0f;
        float3 delta = src - hitPos;
        float dist2 = dot(delta, delta);
        if (dist2 >= range * range || dist2 < 1.0f || dot(normal,delta) <= 0) continue;
        float dist = sqrt(dist2);
        float3 dir = delta / dist;
        RayDesc ray;
        ray.Origin = hitPos + normal * 0.5f;
        ray.Direction = dir;
        ray.TMin = 0.5f;
        ray.TMax = max(0.6f, dist - 5.0f);
        RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> shadow;
        shadow.TraceRayInline(gScene, RAY_FLAG_NONE, 0xFF, ray);
        while (shadow.Proceed()) {
            if (candidateIsSolid(shadow.CandidateInstanceID(), shadow.CandidateGeometryIndex(),
                    shadow.CandidatePrimitiveIndex(), shadow.CandidateTriangleBarycentrics())) {
                shadow.CommitNonOpaqueTriangleHit();
            }
        }
        if (shadow.CommittedStatus() == COMMITTED_TRIANGLE_HIT) continue;
        float atten = 1.0f - dist2 / (range * range);
        float3 color = rig == TazzStage ? float3(1.0f, 0.54f, 0.095f) : float3(1.0f, 0.157f, 0.027f);
        sum += color * (2.4f * power * dot(normal, dir) * atten * atten);
    }
    return sum;
}

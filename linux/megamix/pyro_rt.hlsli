#include "pyro_emitters.hlsli"

// The three original glow padding scalars preserve the existing RT64 shader
// ABI, and the four permanent venue lights remain available to the user.
// Trace from the actual world-space surface towards each active hot source.
float3 pyroLight(float3 hitPos, float3 normal) {
    uint flags = (uint)gParams.glowPadding0;
    uint rig = flags & RigMask;
    if (!rig) return 0;
    bool extended = (flags & Extended) != 0;
    float t = gParams.glowPadding1;
    float blastAge = gParams.glowPadding2;
    bool jets = t >= 0.0f && t < (rig == TazzStage ? 10.22f : 1.52f);
    float flash = rig == TazzStage ? blastPower(blastAge, extended) : 0.0f;
    if (!jets && flash < 0.002f) return 0;
    float3 sum = 0;
    for (uint n = jets ? 0u : 4u; n < (flash >= 0.002f ? 5u : 4u); ++n) {
        bool blast = n == 4u;
        float power = blast ? flash : hotColumn(rig, t, n, extended);
        if (power <= 0.002f) continue;
        float range = blast ? 810.0f : (rig == KaneRing ? 565.0f : 525.0f);
        float3 src = nozzle(rig, n);
        src.y += (rig == TazzStage ? 62.0f : 88.0f) + power * 56.0f;
        if (blast) src = blastCenter(blastAge);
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
        if (blast) color = lerp(float3(1.0f, 0.25f, 0.025f), float3(1.0f, 0.84f, 0.51f), flash);
        sum += color * ((blast ? 6.5f : 2.4f) * power * dot(normal, dir) * atten * atten);
    }
    return sum;
}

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
    // Follow the two entrance cameras in their own scene coordinates.
    // Keep the bulbs on the overhead truss and trace toward each bulb.
    // Only sample the two nearest pools, even on Ultra.
    bool water = rig==WaterStage || rig==WaterApron;
    bool show = water || rig==Canopy;
    if (show) {
        float3 centre=rig==WaterStage ? float3(0,120,-512) :
            rig==WaterApron ? float3(-261,210,0) : float3(0,120,230);
        float reach=water?460.0f:1380.0f;
        float3 off=hitPos-centre;
        if (dot(off,off)>reach*reach) return 0;
        float3 light=0;
        for (uint lamp=0;lamp<2u;lamp++) {
            float angle=t*(water?1.68f:0.56f)+lamp*3.14159f;
            float3 src=centre+float3(cos(angle),water?1.21f:1.4f,sin(angle))*(water?273:725);
            float3 to=src-hitPos;
            float dist=length(to);
            float3 dir=to/max(dist,0.1f);
            float beam=dot(normalize(src-centre),dir);
            float power=smoothstep(0.71f,0.97f,beam)*saturate(dot(normal,dir));
            if (power<0.01f || dist<3) continue;
            RayDesc ray;
            ray.Origin=hitPos+normal*0.6f;
            ray.Direction=dir;
            ray.TMin=0.5f; ray.TMax=dist-1.0f;
            RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> shadow;
            shadow.TraceRayInline(gScene,RAY_FLAG_NONE,0xff,ray);
            while (shadow.Proceed()) {
                if (candidateIsSolid(shadow.CandidateInstanceID(),shadow.CandidateGeometryIndex(),
                        shadow.CandidatePrimitiveIndex(),shadow.CandidateTriangleBarycentrics()))
                    shadow.CommitNonOpaqueTriangleHit();
            }
            if (shadow.CommittedStatus()==COMMITTED_TRIANGLE_HIT) continue;
            // Opposite lamps previously added complementary colours to
            // near-white on the shoulders. Sweep related hues together.
            float beat=3.15f*t+lamp*0.93f;
            float3 band=saturate(0.5f+0.5f*cos(beat+float3(0,2.094f,4.189f)));
            float3 rgb=water ? 0.038f+band*band : float3(.42f,.46f,.55f);
            float bow=rig==WaterStage ? 1-smoothstep(3.6f,4.6f,t) : 0;
            light+=rgb*(power*(water?1.82f+0.88f*bow:0.65f));
        }
        return light;
    }
    bool diamond = rig == DiamondStage;
    float blastAge = diamond ? t : gParams.glowPadding2;
    bool jets = !diamond && t >= 0.0f && t < (rig == TazzStage ? 10.22f : 1.52f);
    float flash = (diamond || rig == TazzStage) ? blastPower(blastAge, extended) : 0.0f;
    if (!jets && flash < 0.002f) return 0;
    float3 sum = 0;
    uint end = diamond ? 3u : (flash >= 0.002f ? 5u : 4u);
    for (uint n = (jets || diamond) ? 0u : 4u; n < end; ++n) {
        bool blast = diamond || n == 4u;
        float power = blast ? flash : hotColumn(rig, t, n, extended);
        if (power <= 0.002f) continue;
        float range = diamond ? 455.0f : blast ? 810.0f : (rig == KaneRing ? 565.0f : 525.0f);
        float3 src = nozzle(flags, n);
        src.y += (rig == TazzStage ? 62.0f : 88.0f) + power * 56.0f;
        if (blast) src = blastCenter(flags,n,blastAge);
        if (diamond) src.y *= 0.61f;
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
        if (diamond) color = float3(0.48f,0.49f,0.50f);
        sum += color * ((blast ? 6.5f : 2.4f) * power * dot(normal, dir) * atten * atten);
    }
    return sum;
}

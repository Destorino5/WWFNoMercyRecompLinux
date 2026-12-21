#include "pyro_emitters.hlsli"
// Sum the nearby light pools, then cast one visibility ray to the
// strongest contributing fixture, including each sweep of the laser.
float3 iceLight(uint flags,float t,float3 p,float3 normal) {
    uint group=(flags>>11)&7;
    float3 lamp=0, energy=0;
    float best=0;
    bool stage=group==2 || (group==1 && p.z>980);
    if (!stage && (abs(p.x)>610 || abs(p.z)>700)) return 0;
    float snow=gParams.glowPadding2;
    if (!stage && snow>=0) t=snow;
    for (uint n=0;n<(stage?12u:4u);n++) {
        bool laser=n>=6;
        float3 a=!stage?iceAbove(n):laser?iceMount(flags,n-6):iceLamp(flags,n);
        float3 b=!stage?iceOnMat(n,t):laser?iceLaser(flags,n-6,t):iceTarget(flags,n,t);
        float3 delta=p-a;
        float h=dot(delta,b-a)/max(dot(b-a,b-a),1.);
        if (h<0 || h>1.18) continue;
        float gap=length(delta-h*(b-a));
        float reach=laser?11:lerp(21,stage?119.:158.,saturate(h));
        float power=(1-smoothstep(.08,1.,gap/reach))*(.21+.79*saturate(dot(normal,normalize(-delta))));
        energy+=power*(laser?float3(1.7,1.9,2):float3(.06,.36,1.46));
        if (power>best) { best=power; lamp=a; }
    }
    if (group==4) {
        float radius=length(p.xz), spread=abs(radius-161);
        float wheel=iceWheel(atan2(p.z,p.x),gParams.glowPadding1);
        float strength=wheel*(1-smoothstep(0,50,spread))*(1-smoothstep(1,100,abs(p.y-90)));
        energy+=strength*float3(.47,.84,1.66);
        if (strength>best) { best=strength; lamp=float3(0,724,0); }
    }
    if (best<.006 || length(lamp-p)<3.) return 0;
    RayDesc ray;
    ray.Origin=p+normal*.6;
    ray.Direction=normalize(lamp-p);
    ray.TMin=.5;ray.TMax=length(lamp-p)-1.;
    RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> q;
    q.TraceRayInline(gScene,RAY_FLAG_NONE,0xff,ray);
    while (q.Proceed()) {
        if (candidateIsSolid(q.CandidateInstanceID(),q.CandidateGeometryIndex(),
                q.CandidatePrimitiveIndex(),q.CandidateTriangleBarycentrics()))
            q.CommitNonOpaqueTriangleHit();
    }
    return q.CommittedStatus()==COMMITTED_TRIANGLE_HIT?0:energy;
}


// The three original glow padding scalars preserve the existing RT64 shader
// ABI, and the four permanent venue lights remain available to the user.
// Trace from the actual world-space surface towards each active hot source.
float3 pyroLight(float3 hitPos, float3 normal) {
    uint flags = (uint)gParams.glowPadding0;
    uint rig = flags & RigMask;
    if (!rig || rig==Haze || rig==Graves) return 0;
    bool extended = (flags & Extended) != 0;
    float t = gParams.glowPadding1;
    if (rig==Glacier) return iceLight(flags,t,hitPos,normal);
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
    bool rack=battery(rig);
    // The incoming light hands off to the regular group at impact.
    // Use one shadow query for the whole flare, including its trail.
    // The native blast envelope starts at zero. Keep the flare lit on
    // that first sample too so there is no dark frame at the handoff.
    bool flare=rig==DudleyStage && blastAge>=0 && blastAge<=1 && t<=0;
    float jetEnd=rig==Goldberg ? returnSalvo+1.f : rig==Booker ? 1.52f+bookerHold :
        rack ? 2.95f : 1.52f;
    bool jets = flare || (!diamond && rig!=TazzStage && t>=0 && t<jetEnd);
    float flash = (diamond || rig == TazzStage) ? blastPower(blastAge, extended) : 0.0f;
    if (!jets && flash < 0.002f) return 0;
    // Limit the multi-charge rigs to the nearest lit pair per surface.
    // Decorative particles never add shadow rays.
    float3 sum=0;
    uint end=flare ? 1u : rack ? 2u : diamond ? 3u : rig==TazzStage ? 5u : 4u;
    // The first salute uses just the outside pair.
    if (rig==Goldberg && t>=endSalvo && t<armSalvo) end=2u;
    uint2 closest=uint2(99,99);
    if (flare) closest.x=0;
    else if (rack) {
        float2 best=1e8f;
        for (uint i=0;i<12;i++) {
            bool bomb;
            float age=socketAge(flags,i,t,bomb);
            if (age<=0 || age>=1.52f) continue;
            float3 diff=anchor(flags,i)-hitPos;
            float d=dot(diff,diff);
            if (d<best.x) { best.y=best.x; closest.y=closest.x; best.x=d; closest.x=i; }
            else if (d<best.y) { best.y=d; closest.y=i; }
        }
    }
    for (uint idx = (jets || diamond) ? 0u : 4u; idx < end; ++idx) {
        uint n=rack?closest[idx&1u]:idx;
        if (n>=12) continue;
        bool blast=diamond || rig==TazzStage;
        float age=t;
        if (rack && !flare) age=socketAge(flags,n,t,blast);
        float power=flare ? 1 : blast ? (rack?blastPower(age,extended):flash) : hotColumn(rig,age,n,extended);
        if (rig==Goldberg) power=curtainPower(t)*(.6f+.11f*sin(87*t+n))+saluteLight(t);
        if (power <= 0.002f) continue;
        float range = diamond ? 455.0f : blast ? 810.0f : (rig == KaneRing ? 565.0f : 525.0f);
        float3 src = rack ? anchor(flags,n) : nozzle(flags, n);
        if (rig==Goldberg && t>=endSalvo) src=saluteTube(flags,n,t>=armSalvo);
        src.y += (rig == TazzStage ? 62.0f : 88.0f) + power * 56.0f;
        if (blast && !rack) src = blastCenter(flags,n,blastAge);
        if (diamond) src.y *= 0.61f;
        if (flare) src=flareAt(flags,blastAge)+float3(0,6,0);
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
        if (rack) color=tint(rig)*0.68f;
        if (flare) color=float3(.91f,.024f,.01f);
        if (rig==Goldberg) color=float3(.8f,.82f,1);
        if (diamond) color = float3(0.48f,0.49f,0.50f);
        sum += color * ((blast ? 6.5f : 2.4f) * power * dot(normal, dir) * atten * atten);
    }
    return sum;
}

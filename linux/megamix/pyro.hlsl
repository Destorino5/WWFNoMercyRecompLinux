// Each nozzle has independent pressure and deterministic particle births.
// Positions are evaluated analytically from the entrance animation clock,
// including RT64 in-between draws. Pausing or skipping never leaks particles.
#include "pyro_emitters.hlsli"

struct PyroCB {
    float4x4 viewProjection;
    float4 rightTime;
    float4 upRig;
    float4 blast;
};
[[vk::push_constant]] ConstantBuffer<PyroCB> cb : register(b0);

struct Fragment {
    float4 clip : SV_Position;
    float2 uv : TEXCOORD0;
    nointerpolation float4 params : TEXCOORD1;
};

float hash(float2 p) {
    float3 q = frac(float3(p.xyx) * float3(0.1031f, 0.1030f, 0.0973f));
    q += dot(q, q.yzx + 33.33f);
    return frac((q.x + q.y) * q.z);
}

float noise2(float2 p) {
    float2 g = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0f - 2.0f * f);
    return lerp(lerp(hash(g), hash(g + float2(1,0)), f.x),
                lerp(hash(g + float2(0,1)), hash(g + 1.0f), f.x), f.y);
}

// A rotated second and third octave break up the axis-aligned lattice.
float churn(float2 p) {
    const float2x2 rot = float2x2(1.65f, -1.26f, 1.26f, 1.65f);
    float f = 0.56f * noise2(p);
    p = mul(rot, p) + 7.31f;
    f += 0.29f * noise2(p);
    p = mul(rot, p) + 5.73f;
    return f + 0.15f * noise2(p);
}

Fragment VSMain(uint v : SV_VertexID, uint instance : SV_InstanceID) {
    Fragment o = (Fragment)0;
    // Cull inactive quads before rasterisation.
    o.clip = float4(-2.0f, -2.0f, 0.5f, 1.0f);
    uint flags = (uint)cb.upRig.w;
    uint rig = flags & RigMask;
    bool diamond = rig == DiamondStage;
    bool blast = diamond || instance >= 320u;
    uint n = diamond ? instance / 112u : instance % 4u;
    uint part = diamond ? instance % 112u : blast ? instance - 320u : instance / 4u;
    bool extended = (flags & Extended) != 0;
    bool fountain = rig == TazzStage && !blast;
    float t = blast && !diamond ? cb.blast.x : cb.rightTime.w;
    if (t < 0.0f) return o;
    float jet = blast ? blastPower(t, extended) : hotColumn(rig, t, n, extended);
    float3 base = blast ? blastBase(flags, n) : nozzle(flags, n);
    float3 right = normalize(cb.rightTime.xyz);
    float3 up = normalize(cb.upRig.xyz);
    float3 sky = float3(0,1,0);
    float2 uv = float2((v == 1u || v >= 4u) ? 1.0f : -1.0f, (v == 2u || v == 3u || v == 5u) ? 1.0f : 0.0f);
    float2 seed = float2(n + 2, part + (blast ? 97 : 3));
    float a = hash(seed);
    float b = hash(seed.yx + 31.123f);
    float c = hash(seed + 23.98f);
    float side = ((n & 1u) == 0) ? -1.0f : 1.0f;
    float3 p = base;
    float scale = rig == KaneRing ? 0.87f : (!blast && n >= 2u ? 1.12f : 1.0f);
    if (blast && part < 24u) {
        // One sharp flash then rolling fire inside a shell of rising ash.
        // Offset each lobe in three dimensions about the original centre.
        float angle = part * 2.39996f;
        float3 axis = float3(cos(angle), 0, sin(angle));
        float2 local = float2(uv.x, 2.0f * uv.y - 1.0f);
        float3 quad = right * local.x + up * local.y;
        float spread = 1.0f - exp(-6.3f * t);
        p = blastCenter(flags,n,t);
        if (part < 12u) {
            float life = (extended ? 3.1f : 2.45f) + 0.7f * c;
            if (t >= life) return o;
            float radius = 28.0f + 125.0f * sqrt(t) * (0.73f + b * 0.4f);
            p += axis * (97.0f + 134.0f * a) * spread;
            p.y += (b - 0.35f) * 157.0f * spread + (38.0f + 39.0f * c) * t;
            p += radius * quad;
            float density = smoothstep(0.08f, 0.48f, t) * (1.0f - smoothstep(life * 0.4f, life, t));
            o.params = float4(5, density, a, jet);
        } else if (part == 12u) {
            if (jet <= 0.002f) return o;
            p += (206.0f + 235.0f * spread) * quad;
            o.params = float4(1, 2.7f * jet, a, 0);
        } else {
            if (jet <= 0.002f) return o;
            bool core = part == 23u;
            float radius = (core ? 189.0f : 83.0f + 54.0f * a) * (0.23f + 0.77f * spread);
            if (!core) {
                p += axis * (0.76f + b * 0.55f) * 140.0f * spread;
                p.y += (c - 0.37f) * 161.0f * spread + 37.0f * t;
            }
            p += radius * quad;
            o.params = float4(4, jet, a, core ? 1.0f : 0.7f);
        }
    }
    else if (!blast && part < 8u) {
        // Rising, cooling smoke puffs expand as their upward velocity decays.
        float age = fountain ? volley(t, part % 3u, 3u) - 0.2f * b :
            t - (float(part) + b * 0.4f) * (extended ? 0.15f : 0.101f);
        float life = 2.05f + 0.52f * a;
        if (age <= 0 || age >= life) return o;
        float rise = 1.0f - exp(-1.12f * age);
        float radius = scale * (15.0f + (56.0f + 58.0f * c) * sqrt(age));
        p.y += scale * (20.0f + (fountain ? 128.0f : 234.0f) * rise + age * 57.0f);
        p.x += side * 27.0f * age + (a - 0.5f) * 98.0f * rise + 15.0f * sin(4.6f * age + b * 6.28f);
        p.z += (b - 0.5f) * 109.0f * rise;
        p += radius * (right * uv.x + up * (2.0f * uv.y - 1.0f));
        float opacity = smoothstep(0.0f, 0.33f, age) * (1.0f - smoothstep(0.36f * life, life, age));
        o.params = float4(0, opacity, a, jet * exp(-1.8f * age));
    }
    else if (part == 8u) {
        // Soft optical bloom is independent of the RT light on nearby surfaces.
        if (jet < 0.001f) return o;
        p.y += (fountain ? 36.0f : 74.0f) * jet;
        p += (fountain ? 101.0f : 159.0f) * scale * (right * uv.x + up * (2.0f * uv.y - 1.0f));
        o.params = float4(1, jet, a, 0);
    }
    else if (part < 12u) {
        // Three tongues peel apart with pressure. The root stays on the nozzle.
        if (jet < 0.001f) return o;
        bool main = part == 9u;
        float h = scale * (fountain ? 88.0f : 327.0f) * sqrt(jet) * (main ? 1.0f : 0.53f + 0.27f * b);
        float r = scale * (fountain ? 21.0f : 51.0f) * (main ? 1.0f : 0.72f);
        float bend = main ? 0.0f : (part == 10u ? -0.87f : 0.87f);
        p.y += h * uv.y;
        p.x += side * (fountain ? 0.23f : 0.047f) * h * uv.y;
        p += right * r * (uv.x + bend * uv.y * uv.y);
        o.params = float4(2, jet, a, main ? 1.0f : 0.55f);
    }
    else {
        // Velocity-aligned streaks with distinct launch time, lateral drag,
        // gravity and cooling. The amber fountain has a much wider fan.
        float birth = a * (blast ? 0.12f : fountain ? (extended ? 0.5f : 0.33f) : (extended ? 1.2f : 0.78f));
        float age = (fountain ? volley(t, part % 2u, 2u) : t) - birth;
        float life = (blast ? 1.17f : fountain ? 0.94f : 0.74f) + 0.38f * b;
        if (age < 0.0f || age >= life) return o;
        float along = age + (uv.y - 1.0f) * (rig == TazzStage ? 0.058f : 0.027f);
        along = max(0.0f, along);
        float phase = c * 6.2831853f;
        float v0 = (fountain ? 435.0f : 322.0f) + 305.0f * b;
        float radial = (fountain ? 213.0f : 116.0f) * (0.24f + 0.76f * hash(seed + 127.8f));
        if (blast) {
            // A broad dome of fast embers explodes out of the central mortar.
            v0 = 297.0f + 545.0f * b;
            radial = 231.0f + 464.0f * (1.0f - b * b);
        }
        float3 horizontal = float3(cos(phase),0,sin(phase)) * radial;
        if (!blast) horizontal.x += side * (fountain ? 93.0f : 17.0f);
        float drag = exp(-1.24f * along);
        p += scale * (horizontal * ((1.0f - drag) / 1.24f) + sky * along * (v0 - 398.0f * along));
        if (age * 398.0f > v0) return o;
        float3 vel = horizontal * drag + sky * (v0 - 796.0f * along);
        float2 projected = float2(dot(vel, right), dot(vel, up));
        projected /= max(length(projected), 0.01f);
        float halfWidth = (blast ? 2.0f : fountain ? 1.2f : 0.78f) * (0.7f + 0.54f * b);
        p += (projected.x * up - projected.y * right) * (halfWidth * uv.x);
        float energy = (1.0f - smoothstep(life * 0.37f, life, age)) * (0.55f + b * 0.45f);
        o.params = float4(3, energy, a, 1.0f - age / life);
    }
    // The local lens is much closer than the wide arena camera.
    // Preserve the distinct centres and let the smoke drift outwards.
    if (diamond) {
        float spread = 1.0f - exp(-1.9f*t);
        p = base + (p-base) * 0.61f;
        if (part<12u) p.x += (float(n)-1.0f)*74.0f*spread;
    }
    float4 clip = mul(cb.viewProjection, float4(p, 1.0f));
    // AKI uses painter ordering rather than a hardware Z buffer. Keep the
    // homogeneous near clip and let subsequent actor/HUD layers cover us.
    clip.z = 0.5f * clip.w;
    o.clip = clip;
    o.uv = uv;
    return o;
}

float4 PSMain(Fragment i) : SV_TARGET {
    bool diamond = ((uint)cb.upRig.w & RigMask) == DiamondStage;
    float t = !diamond && i.params.x >= 4 ? cb.blast.x : cb.rightTime.w;
    bool gold = ((uint)cb.upRig.w & RigMask) == TazzStage;
    float x = i.uv.x;
    float y = i.uv.y;
    float2 d = float2(x, y * 2.0f - 1.0f);
    float energy = i.params.y;
    float s = i.params.z * 71.4f;
    float3 warm = gold ? float3(1.0f, 0.59f, 0.084f) : float3(1.0f, 0.136f, 0.018f);
    if (diamond) warm = float3(0.95f,0.97f,1.0f);
    if (i.params.x == 4) {
        float rr = dot(d,d);
        if (rr >= 1.0f) discard;
        float2 v = d * 2.1f + float2(s, s - 2.9f * t);
        float f = churn(v + 1.8f * churn(v * 0.7f + t));
        float heat = saturate(0.82f - rr + (f - 0.5f) * 1.65f + energy * 0.22f);
        float edge = 1.0f - smoothstep(0.54f, 1.0f, rr);
        float3 color = lerp(float3(0.97f, 0.092f, 0.003f), warm, smoothstep(0.2f, 0.78f, heat));
        color = lerp(color, float3(1.1f, 1.0f, 0.79f), smoothstep(0.37f, 0.82f, heat * energy));
        if (diamond) color = lerp(float3(0.66f,0.69f,0.75f),float3(1.13f,1.12f,1.1f),heat);
        float alpha = heat * edge * energy * i.params.w;
        return float4(color * (1.46f * alpha), alpha);
    }
    if (i.params.x == 0 || i.params.x == 5) {
        float rr = dot(d, d);
        if (rr >= 1.0f) discard;
        float2 v = d * 2.46f + float2(s, s - 0.53f * t);
        float cloud = churn(v + 1.42f * churn(v * 0.81f + float2(t, 0)));
        float density = smoothstep(0.25f, 0.73f, cloud - 0.31f * rr) * (1.0f - rr);
        float3 body = lerp(float3(0.135f, 0.137f, 0.152f), float3(0.51f, 0.49f, 0.46f), cloud);
        if (diamond) body = lerp(float3(0.26f,0.28f,0.32f),float3(0.89f,0.90f,0.94f),cloud);
        body += warm * i.params.w * (1.0f - 0.65f * y);
        float alpha = density * energy * (i.params.x == 5 ? 0.67f : gold ? 0.32f : 0.46f);
        return float4(body * alpha, alpha);
    }
    if (i.params.x == 1) {
        float halo = max(0.0f, exp2(-6.4f * dot(d,d)) - 0.012f);
        return float4(warm * halo * energy * 0.47f, 0.0f);
    }
    if (i.params.x == 2) {
        float2 v = float2(2.18f * x + s, y * 4.88f - 6.8f * t);
        float r = churn(v * 0.56f);
        float f = churn(v + float2(1.75f * r, -r));
        float drift = (r - 0.5f) * (0.31f + 0.99f * y);
        float contour = abs(x + drift) / (0.36f + 0.23f * sin(3.48f * y));
        float temp = 1.10f - contour - y * 0.92f + (f - 0.5f) * (0.47f + 1.09f * y);
        float edge = (1.0f - smoothstep(0.77f, 1.0f, abs(x))) * (1.0f - smoothstep(0.74f, 1.0f, y));
        float heat = saturate(1.21f * temp) * edge;
        float3 rgb = warm * smoothstep(-0.26f, 0.48f, temp);
        rgb += float3(0.38f, 0.75f, 0.12f) * smoothstep(0.17f, 0.72f, temp);
        rgb += float3(0.14f, 0.21f, 0.83f) * smoothstep(0.58f, 0.97f, temp);
        float amount = edge * i.params.w * sqrt(energy) * smoothstep(0.0f, 0.015f, y);
        return float4(rgb * amount, amount * heat * 0.84f);
    }
    float streak = (1.0f - abs(x)) * smoothstep(0.0f, 0.78f, y);
    float3 color = lerp(warm, float3(1.0f, 0.95f, 0.72f), i.params.w * y);
    if (diamond) color = warm;
    return float4(color * energy * streak * (gold ? 2.1f : 1.36f), 0.0f);
}

// The stage opener and post salute use arena space. The diamond pose
// is shot on the local entrance set. Share its sources with the RT pass.
static const uint KaneStage = 1, TazzStage = 2, KaneRing = 3, DiamondStage = 4;
static const uint WaterStage = 5, WaterApron = 6, Canopy = 7;
static const uint RigMask = 7u, Extended = 8u, FlatDeck = 32u;

float3 blastBase(uint flags, uint n) {
    bool flat = (flags & FlatDeck) != 0;
    if ((flags & RigMask) == DiamondStage) {
        // DDP stops at local Z -654 on Nitro or -218 on the other sets.
        // Flank his shoulders, with a third, deeper charge on the centreline.
        return float3((float(n)-1.0f) * 226.0f, 0, (flat ? -654.0f : -218.0f) + (n == 1u ? 225.0f : 128.0f));
    }
    return float3(0, flat ? 0.0f : 160.0f, 2350.0f);
}

float3 nozzle(uint flags, uint n) {
    uint rig = flags & RigMask;
    float signX = ((n & 1u) == 0u) ? -1.0f : 1.0f;
    if (rig == KaneRing) {
        return float3(270.0f * signX, 240.0f, (n < 2u ? 270.0f : -270.0f));
    }
    return blastBase(flags,n) + float3(signX * (n < 2u ? 160.0f : 260.0f), 0.0f, 0.0f);
}

// Tazz fires eleven times at 28-tick intervals. Alternate the particle
// pools so old sparks and smoke keep moving when a new volley starts.
float volley(float t, uint slot, uint count) {
    const float interval = 28.0f / 30.0f;
    float latest = min(10.0f, floor((t + 0.00013f) / interval));
    if (latest < slot) return -1.0f;
    float index = slot + count * floor((latest - slot) / count);
    return max(0.0f, t - index * interval);
}

float hotColumn(uint rig, float t, uint n, bool extended) {
    float jet;
    if (rig == TazzStage) {
        float age = volley(t, 0, 1);
        jet = smoothstep(0.0f, 0.05f, age) * (1.0f - smoothstep(0.23f, extended ? 0.88f : 0.62f, age));
    } else {
        float decay = extended ? 1.52f : 1.04f;
        jet = smoothstep(0.0f, 0.08f, t) * (1.0f - smoothstep(0.43f, decay, t));
    }
    float phase = 1.71f * n;
    float jitter = 0.91f + 0.065f * sin(t * 31.0f + phase) + 0.025f * sin(t * 53.0f + phase);
    return jet * jitter;
}

float blastPower(float age, bool extended) {
    if (age < 0.0f) return 0.0f;
    float tail = 1.0f - smoothstep(0.13f, extended ? 1.45f : 1.0f, age);
    return smoothstep(0.0f, 0.035f, age) * (0.65f * tail + 0.35f * exp(-8.0f * age));
}

float3 blastCenter(uint flags, uint n, float age) {
    return blastBase(flags,n) + float3(0, 35.0f + 96.0f * (1.0f - exp(-5.0f * age)) + 50.0f * age, 0);
}

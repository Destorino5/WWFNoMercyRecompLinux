// Shared by the scene draw and the ray-traced lighting pass. Ring and
// entrance-local coordinates are distinct in No Mercy. Never mix them.
static const uint KaneStage = 1, TazzStage = 2, KaneRing = 3;

float3 nozzle(uint rig, uint n) {
    float signX = ((n & 1u) == 0u) ? -1.0f : 1.0f;
    if (rig == KaneRing) {
        return float3(270.0f * signX, 240.0f, (n < 2u ? 270.0f : -270.0f));
    }
    return float3(signX * (n < 2u ? 139.0f : 242.0f), 0.5f, (n < 2u ? -178.0f : -225.0f));
}

float ignition(uint rig, uint n) {
    if (rig == KaneRing) return 0.0f;
    if (rig == TazzStage) return n < 2u ? 0.0f : 0.28f;
    return n < 2u ? 0.0f : 0.095f;
}

float pressure(uint rig, float t) {
    float first = smoothstep(0.0f, 0.08f, t) * (1.0f - smoothstep(0.43f, 1.04f, t));
    if (rig == TazzStage) {
        float second = smoothstep(0.60f, 0.81f, t) * (1.0f - smoothstep(1.12f, 1.52f, t));
        return first + 0.82f * second;
    }
    return first;
}

float hotColumn(uint rig, float t, uint n) {
    float phase = 1.71f * n;
    float jitter = 0.91f + 0.065f * sin(t * 31.0f + phase) + 0.025f * sin(t * 53.0f + phase);
    return pressure(rig, t) * jitter;
}

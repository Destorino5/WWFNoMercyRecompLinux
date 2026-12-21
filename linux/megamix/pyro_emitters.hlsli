// The stage opener and post salute use arena space. The diamond pose
// is shot on the local entrance set. Share its sources with the RT pass.
static const uint KaneStage = 1, TazzStage = 2, KaneRing = 3, DiamondStage = 4;
static const uint WaterStage = 5, WaterApron = 6, Canopy = 7;
static const uint Glacier = 16384u, RigMask = 16455u, Extended = 8u, FlatDeck = 32u;

// Rev 1 stage table 80132CC0, rows 20..29. The Rumble aisle fans out
// from a narrow portal. The smaller stages have no secondary aisle row.
static const uint DudleyStage=64, JerichoStage=65, GoldStage=66, SilverStage=67, Haze=68;
static const uint Booker=69, Goldberg=70, Graves=71;
float stopZ(uint flags) { return ((flags>>7)&15u)==10u ? -654.f : -218.f; }
static const float endSalvo = 11.2f;
static const float armSalvo = 382.0f/30.0f;
static const float returnSalvo = 401.0f/30.0f;
static const float bookerHold = 2.0f;
float curtainPower(float t) {
    return smoothstep(0,.17f,t)*(1-smoothstep(6.8f,7.45f,t));
}
uint venueIndex(uint flags) { return min((flags>>7)&15u,9u); }
float3 anchor(uint flags,uint slot) {
    uint v=venueIndex(flags);
    // Portal depth, inner/outer X, and first aisle Z.
    const float4 deck[10]={
        float4(2350,160,260,2080), float4(2320,220,320,1680),
        float4(2500,160,260,2090), float4(2200,160,260,1750),
        float4(1920,160,260,0), float4(1800,200,300,0),
        float4(1930,100,0,1500), float4(2230,160,260,1740),
        float4(2130,160,260,1680), float4(1700,160,260,0)
    };
    float4 s=deck[v];
    float y=(flags&FlatDeck)!=0 ? 0 : v==2u ? 180 : 160;
    if (slot==0 || slot==11) return float3(0,y,s.x);
    if (slot<5u && (v!=6 || slot<3u))
        return float3(((slot&1u)!=0 ? -1:1)*(slot<3 ? s.y:s.z),y,v==9 ? 1750:s.x);
    uint j=slot-(v==6 ? 3u : 5u);
    float x=v==1 ? 190:v==6 ? 200:v==7 ? 180:160;
    return float3(j<3 ? -x:x,0,s.w+(j%3u)*(v==0 || v==7 ? 100:150));
}
// The cable crosses the aisle from the rafters. Its lower end is the
// exact centre charge, including raised RAW and SmackDown stages.
static const float3 flarePath = float3(-750,900,-480);
float3 flareAt(uint flags, float flight) {
    return anchor(flags,0) + (1-saturate(flight))*flarePath;
}
bool battery(uint rig) { return rig>=DudleyStage && rig<=SilverStage; }
// Return a negative age for every socket which isn't installed or hasn't
// received its native group command. Three Dudley volleys overlap.
float socketAge(uint flags,uint slot,float t,out bool bomb) {
    uint rig=flags&RigMask, v=venueIndex(flags);
    bool shortSet=v==4 || v==5 || v==9;
    uint last=shortSet ? 4u : v==6 ? 8u : 10u;
    bomb=false;
    if (rig==DudleyStage) {
        if (slot>last && slot!=11) return -1;
        uint group=slot==0 ? 0u : slot==11 ? (shortSet || v==6 ? 1u : 2u) :
            slot<=(v==6 ? 2u:4u) ? (shortSet || v==6 ? 2u : 1u) : 2u;
        if (((flags>>11)&(1u<<group))==0) return -1;
        bomb=slot<=(v==6 ? 2u:4u) || slot==11;
        return t-float(group)*(20.0f/30.0f);
    }
    if (rig==JerichoStage) {
        bomb=v!=6;
        return slot>0 && slot<=(v==6 ? 8u:4u) ? t:-1;
    }
    return slot<=last ? t:-1;
}
float3 tint(uint rig) {
    if (rig==SilverStage || rig==JerichoStage) return float3(.78,.88,1);
    if (rig==DudleyStage) return float3(1,.32,.086);
    if (rig==GoldStage || rig==TazzStage) return float3(1,.59,.084);
    return float3(1,.136,.018);
}

float3 blastBase(uint flags, uint n) {
    bool flat = (flags & FlatDeck) != 0;
    if ((flags & RigMask) == DiamondStage) {
        // DDP stops at local Z -654 on Nitro or -218 on the other sets.
        // Flank his shoulders, with a third, deeper charge on the centreline.
        return float3((float(n)-1.0f) * 226.0f, 0, stopZ(flags) + (n == 1u ? 225.0f : 128.0f));
    }
    return anchor(flags,0);
}

float3 nozzle(uint flags, uint n) {
    uint rig = flags & RigMask;
    float signX = ((n & 1u) == 0u) ? -1.0f : 1.0f;
    if (rig==Booker) return float3((n<2?118:232)*signX,0,stopZ(flags)+(n<2?67:152));
    if (rig==Goldberg) return float3((n<2?102:168)*signX,0,stopZ(flags)+(n<2?-35:52));
    if (rig == KaneRing) {
        return float3(270.0f * signX, 240.0f, (n < 2u ? 270.0f : -270.0f));
    }
    return anchor(flags,n+1);
}

// Both the particles and the RT lights follow the four floor tubes.
float3 saluteTube(uint flags, uint n, bool fan) {
    float side=(n&1u)?1:-1;
    bool inner=fan && n<2;
    return float3((inner?104:179)*side,0,stopZ(flags)+(inner?69:132));
}
float hotColumn(uint rig, float t, uint n, bool extended) {
    if (rig==TazzStage) return 0;
    float decay=extended ? 1.52f:1.04f;
    float hold=rig==Booker ? bookerHold : 0;
    float jet=smoothstep(0.0f,0.08f,t)*(1.0f-smoothstep(0.43f+hold,decay+hold,t));
    float phase = 1.71f * n;
    float jitter = 0.91f + 0.065f * sin(t * 31.0f + phase) + 0.025f * sin(t * 53.0f + phase);
    return jet * jitter;
}

float blastPower(float age, bool extended) {
    if (age < 0.0f) return 0.0f;
    float tail = 1.0f - smoothstep(0.13f, extended ? 1.45f : 1.0f, age);
    return smoothstep(0.0f, 0.035f, age) * (0.65f * tail + 0.35f * exp(-8.0f * age));
}

float saluteLight(float t) {
    return blastPower(t-endSalvo,false)+blastPower(t-armSalvo,false)+blastPower(t-returnSalvo,false);
}

float3 blastCenter(uint flags, uint n, float age) {
    return blastBase(flags,n) + float3(0, 35.0f + 96.0f * (1.0f - exp(-5.0f * age)) + 50.0f * age, 0);
}

// Both the translucent pass and ray queries use these endpoints. Stage
// space has its own origin and faces down -Z. Keep the swing horizontal.
float3 iceStage(uint flags) {
    // The detailed WCW set has a 105 cm-deep portal. Its emitter bar
    // stays with the portal even when the performer walks to -654 cm.
    if (((flags>>11)&7)==2) return float3(0,0,((flags>>7)&15)==10?105:-13);
    return ((flags>>7)&15)==10 ? float3(0,0,2380) : anchor(flags,0);
}
float3 iceLamp(uint flags,uint n) {
    return iceStage(flags)+float3(134*(int(n%3)-1), n<3 ? 333:22, -14);
}
float3 iceTarget(uint flags,uint n,float t) {
    float pan=sin(t*(.62+.119*n)+n*2.22);
    return iceStage(flags)+float3(599*pan,n<3?47:267,-911);
}
float3 iceAbove(uint n) {
    return float3(n%2==0?-378:378,840,n<2?-246:275);
}
float3 iceOnMat(uint n,float t) {
    float p=t*(.68+.19*n)+n*1.571;
    return float3(191*sin(p),90,176*cos(p*1.31));
}
float3 iceLaser(uint flags,uint n,float t) {
    return iceStage(flags)+float3(561*sin(.89*t+n*1.37),5+202*(.5+.5*sin(1.17*t+n*2.1)),-1005);
}
float3 iceMount(uint flags,uint n) {
    return iceStage(flags)+float3(n%2==0? -113:113,354,-22);
}
float iceWheel(float a,float t) {
    float sector=frac((a-1.67*t)*.95493);
    return (.16+.84*smoothstep(.065,.15,sector))*(.74+.26*cos(12*t))+
           1.4*exp(-148*(sector-.86)*(sector-.86));
}

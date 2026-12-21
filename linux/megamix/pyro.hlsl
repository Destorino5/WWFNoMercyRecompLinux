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
    float3 volume : TEXCOORD2;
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

// Emit on the neck and bottle keys of 43B0. Evaluate each parcel at its
// birth time so the spray keeps travelling when the head comes down.
Fragment sprayVertex(uint v, uint instance, bool apron, Fragment o) {
    float a=hash(float2(instance,1.9f)), b=hash(float2(73.1f,instance));
    float c=hash(float2(instance,81.5f)), k=hash(float2(35.1f,instance));
    bool stream=instance<190u;
    bool mist=instance>=252u;
    float release=stream ? 98.0f+63.0f*a : 176.0f+12.0f*a;
    float age=cb.rightTime.w-release/30.0f;
    float life=stream ? 0.35f+0.20f*k : mist ? 0.56f+0.40f*k : 0.60f+0.50f*k;
    if (age<0 || age>life) return o;

    float3 at, velocity;
    float shake=b*6.2831853f;
    float3 radial=float3(cos(shake),0,sin(shake));
    if (stream) {
        float lift=smoothstep(117.0f,137.0f,release);
        at=lerp(float3(2,170,-28),float3(3,179,-8),lift);
        velocity=float3(0,-65,18)+radial*(8+21*c);
        // The stream strikes the forehead, then fans around the shoulders.
        float split=0.083f;
        if (age>split) {
            at+=split*velocity-float3(0,490*split*split,0);
            age-=split;
            velocity=radial*(24+72*k)+float3(0,-25+61*c,-18);
        }
    } else {
        // Sample the mouth at the parcel's birth. During the twelve
        // emission ticks the neck recedes as the shoulders pull back.
        // The stage head faces along -Z. The apron head faces up.
        float pull=smoothstep(176.0f,188.0f,release);
        float neck=apron ? lerp(2.0f,8.0f,pull) : lerp(1.0f,7.0f,pull);
        at=apron ? float3(0,166.5f,neck+11) : float3(0,161,neck-12);
        float cone=sqrt(c)*(mist?0.48f:0.32f);
        float pressure=mist ? 307+241*k : 344+167*k;
        float3 axis=apron ? float3(0,1,-0.07f) : float3(0,0.12f,-1);
        float3 scatter=apron ? radial : radial.xzy;
        velocity=normalize(axis+scatter*cone)*pressure;
    }
    // Closed form of dv/dt = g - drag*v, in centimetres and seconds.
    float drag=mist ? 4.3f : 0.94f;
    float tau=(1.0f-exp(-drag*age))/drag;
    float gravity=mist?337:981;
    float3 pos=at+tau*velocity;
    pos.y-=gravity*(age-tau)/drag;
    if (pos.y<1.0f) return o;
    velocity=velocity*(1-drag*tau)-float3(0,gravity*tau,0);
    if (apron) {
        pos=float3(-261,90,0)+float3(pos.z,pos.y,-pos.x);
        velocity=float3(velocity.z,velocity.y,-velocity.x);
    } else pos.z-=512;
    float2 uv=float2((v==1u||v>=4u)?1.0f:-1.0f,(v==2u||v==3u||v==5u)?1.0f:-1.0f);
    float3 right=normalize(cb.rightTime.xyz), up=normalize(cb.upRig.xyz);
    float2 projected=float2(dot(velocity,right),dot(velocity,up));
    float len=length(projected);
    projected=len<0.01f ? float2(0,1) : projected/len;
    float3 axis=right*projected.x+up*projected.y;
    float3 across=up*projected.x-right*projected.y;
    float radius=mist ? 1.8f+age*(16+31*k) : stream ? 0.39f+0.51f*k : 0.24f+0.21f*k;
    pos+=across*(uv.x*radius)+axis*(uv.y*(radius+min(3.1f,len*0.008f)));
    float fade=1-smoothstep(life*0.38f,life,age);
    o.clip=mul(cb.viewProjection,float4(pos,1));
    o.clip.z=0.5f*o.clip.w;
    o.uv=uv;
    o.params=float4(6,fade*(mist ? (apron ? 0.094f : 0.11f) : stream ? 0.81f : 0.42f),b,mist?1:0);
    return o;
}

// One bounded, world-space cloud. Integrate transmittance through it, so a
// blade of light, an approaching camera and a cut see the same density.
float field3(float3 p) {
    float3 g=floor(p), f=frac(p);
    f=f*f*(3-2*f);
    float k=dot(g,float3(1,59,113));
    float4 cell=k+float4(0,1,59,60);
    float4 a=frac(cell*.1031f), b=frac((cell+113)*.1031f);
    a*=a+33.33f; b*=b+33.33f;
    float4 v=lerp(frac(a*(a+a)),frac(b*(b+b)),f.z);
    float2 rows=lerp(v.xz,v.yw,f.x);
    return lerp(rows.x,rows.y,f.y);
}

float3 fogSource(uint flags) {
    if ((flags&RigMask)==Haze) return float3(0,135,-110);
    return anchor(flags,0)+float3(0,163,0);
}

float4 mist(Fragment i) {
    uint flags=(uint)cb.upRig.w;
    bool local=(flags&RigMask)==Haze;
    float age=local ? cb.rightTime.w+1.12f : max(0,cb.blast.x);
    float t=local ? age+10 : cb.rightTime.w;
    float fill=smoothstep(0,7.6f,t);
    float tail=local ? 1-smoothstep(0,3.9f,cb.rightTime.w):1;
    float3 eye=cb.blast.yzw-fogSource(flags);
    float3 ray=normalize(i.volume-eye);
    float3 extent=local ? float3(472,211,260) : float3(610,315,325);
    float3 d=ray/extent, q=eye/extent;
    float a=dot(d,d), b=dot(d,q);
    float disc=b*b-a*(dot(q,q)-1);
    if (disc<=0 || tail<=0 || fill<=0) discard;
    float near=max(0,(-b-sqrt(disc))/a), far=(-b+sqrt(disc))/a;
    if (near>=far) discard;
    float shock=1-exp(-5.8f*age);
    float flash=exp(-3.9f*age)*smoothstep(0,.05f,age);
    float3 color=0;
    float trans=1;
    const int steps=16;
    float stepSize=(far-near)/steps;
    [loop] for (int j=0;j<steps;++j) {
        float3 p=eye+ray*(near+(j+.5f)*stepSize);
        float floorH=p.y+(local?135:163);
        if (floorH<=0) continue;
        float3 uv=p/extent;
        float edge=saturate((1-dot(uv,uv))*1.7f)*smoothstep(0,46,floorH);
        // Twin low jets drift into one another. After ignition the
        // pressure front sweeps the old bank out into a turbulent rim.
        float3 delta=p+float3(0,85,0);
        float r=length(delta);
        float wave=r-409*shock;
        float rim=shock*exp(-wave*wave*.00008f-1.17f*age);
        float clear=shock*(1-smoothstep(-102,12,wave));
        float3 flow=p-delta/max(r,1)*(125*clear+63*rim);
        flow.y-=36*t;
        flow.x+=23*sin(p.z*.017f+t*.82f);
        float billow=field3(flow/139);
        float curl=field3(flow.zxy/53+billow*1.8f+.24f*t);
        float n=.58f*billow+.29f*curl+.13f*field3(flow.yzx/21+curl);
        float dx=(abs(p.x)-185)/(85+166*fill);
        float dy=(floorH-54-82*fill)/(68+155*fill);
        float bg=exp(-dx*dx*.56f-dy*dy)*(.04f+.96f*smoothstep(.29f,.74f,n));
        float bank=bg*(1-.97f*clear+rim)*fill;
        bank*=smoothstep(.09f,.52f,n+.28f*(1-dot(uv,uv)));
        // Separate, hotter plume rises out of the hole left by the shock.
        float3 hot=delta-float3(0,121*age,0);
        float plume=exp(-dot(hot,hot)/(2200+36000*shock))*smoothstep(.04f,.38f,age);
        float ash=plume*(.12f+n)*exp(-.43f*age);
        float tau=stepSize*edge*tail*(bank*.011f+ash*.014f);
        float alpha=1-exp(-tau);
        float3 warm=lerp(float3(.175,.106,.058),float3(.81,.56,.25),n);
        float3 lit=lerp(warm,float3(.62,.56,.52),saturate(ash+shock*.4f));
        lit*=.67f+.36f*saturate(floorH/243)+.31f*rim;
        lit+=float3(2.1,1.22,.45)*flash*exp(-r*.0027f);
        color+=trans*alpha*lit;
        trans*=1-alpha;
        if (trans<.018f) break;
    }
    return float4(color,1-trans);
}

// A hot head, a tapered exhaust and four successive cohorts of sparks.
// Reconstruct each birth in world space so the trail survives a moving
// camera and the embers keep falling as the centre charge goes off.
Fragment flareVertex(uint v, uint part, uint flags, Fragment o) {
    float t=cb.blast.x;
    float2 uv=float2((v==1u||v>=4u)?1:-1,(v==2u||v==3u||v==5u)?1:0);
    float3 right=normalize(cb.rightTime.xyz), up=normalize(cb.upRig.xyz);
    float3 p=flareAt(flags,t);
    float3 side=normalize(cross(flarePath,cb.blast.yzw-p));
    if (part==0) {
        uv.y=uv.y*2-1;
        p+=95*(right*uv.x+up*uv.y);
        o.params=float4(8,1-smoothstep(1,1.07f,t),0,0);
    } else if (part==1) {
        float lag=min(.2f,t)*uv.y;
        p=flareAt(flags,t-lag)+side*uv.x*(8+lag*89);
        o.params=float4(9,1-smoothstep(1,1.04f,t),0,0);
    } else {
        float seed=(part-2+hash(float2(part,9)))/126;
        float cycle=floor(4*t-seed);
        float born=.25f*(cycle+seed);
        if (born<0 || born>1) return o;
        float age=t-born;
        float2 key=float2(part,cycle+1);
        float a=hash(key), b=hash(key+31), c=hash(key+17);
        float life=.15f+.1f*c;
        if (age>=life) return o;
        float phi=6.283185f*a;
        float3 velocity=flarePath*(.13f+.32f*b)+float3(cos(phi),0,sin(phi))*(95+200*c);
        float dt=max(0,age-(1-uv.y)*.038f);
        p=flareAt(flags,born)+velocity*dt;
        p.y-=475*dt*dt;
        p+=side*uv.x*(1.5f+2.1f*b);
        o.params=float4(10,1-smoothstep(.12f,1,age/life),b,0);
    }
    o.clip=mul(cb.viewProjection,float4(p,1));
    o.clip.z=.5f*o.clip.w;
    o.uv=uv;
    return o;
}

// Both grave banks live in stage space. Integrate only the interval
// between the entry and exit of each ellipsoid. The spill at floor
// level is cooler and denser than the vapour above the charges.
float3 bankCentre(uint flags, float side) {
    if ((flags&RigMask)==Graves) return float3(324*side,47,-236);
    return float3(0,122,stopZ(flags)+20);
}
float4 stageBank(Fragment i) {
    uint flags=(uint)cb.upRig.w;
    float t=cb.rightTime.w;
    bool chill=(flags&RigMask)==Graves;
    float3 eye=cb.blast.yzw-bankCentre(flags,i.params.y);
    float3 ray=normalize(i.volume-eye);
    float3 span=chill ? float3(259,99,292):float3(350,286,223);
    float3 d=ray/span, q=eye/span;
    float a=dot(d,d), b=dot(d,q);
    float disc=b*b-a*(dot(q,q)-1);
    if (disc<=0) discard;
    float start=max(0,(-b-sqrt(disc))/a), end=(-b+sqrt(disc))/a;
    if (start>=end) discard;
    int steps=chill?11:20;
    float stepSize=(end-start)/steps;
    float alpha=0;
    float3 colour=0;
    float heat=curtainPower(t);
    float flash=saluteLight(t);
    [loop] for (int j=0;j<steps;j++) {
        float3 p=eye+ray*(start+(j+.5f)*stepSize);
        float h=p.y+(chill?47:122);
        if (h<0) continue;
        float3 uv=p/span;
        float edge=saturate(1.8f*(1-dot(uv,uv)))*smoothstep(0,14,h);
        float3 coord=p*float3(.011,.018,.009);
        coord.x+=i.params.y*23;
        coord+=t*(chill?float3(.21,-.13,.11):float3(.19,-.79,.28));
        float n=field3(coord)*.7f+field3(coord*2.38f-.32f*t)*.3f;
        float depth=chill ? .0145f*exp(-h*.013f) :
            (.0027f+.0075f*smoothstep(0,3.4f,t))*(1-.67f*smoothstep(7,8.6f,t))*(1-smoothstep(11,14,t));
        float tau=stepSize*edge*depth*smoothstep(.19,.74,n);
        float3 lit=chill ? lerp(float3(.12,.20,.28),float3(.66,.71,.84),n) :
            lerp(float3(.25,.18,.36),float3(.77,.75,.94),n)+
            (heat*.55f+flash*1.2f)*float3(.8,.76,1)*saturate(1-abs(p.x)*.003f);
        float scatter=(1-alpha)*(1-exp(-tau));
        colour+=lit*scatter;
        alpha+=scatter;
    }
    return float4(colour,alpha);
}

Fragment sparks(uint v,uint id,uint flags,Fragment o) {
    float t=cb.rightTime.w;
    float2 uv=float2((v==1u||v>=4u)?1:-1,(v==2u||v==3u||v==5u)?1:0);
    float3 right=normalize(cb.rightTime.xyz),up=normalize(cb.upRig.xyz);
    if ((flags&RigMask)==Graves || id==0) {
        float side=id==0?-1:1;
        o.volume=right*uv.x*595+up*(uv.y*2-1)*422;
        o.clip=mul(cb.viewProjection,float4(bankCentre(flags,side)+o.volume,1));
        o.clip.z=o.clip.w*.5f;
        o.params=float4(11,side,0,0);
        return o;
    }
    float a=hash(float2(id,29)), b=hash(float2(37,id));
    float c=hash(float2(id,17));
    float3 pos;
    if (id<202) {
        // Separate wisps, born at the lips as the shoulders rise.
        float birth=8.62f+.57f*a;
        float age=t-birth;
        if (age<0 || age>1.55f) return o;
        float dist=124*(1-exp(-2.5f*age));
        // 1D14 rolls the chin up over the first 38 ticks. Sample the
        // mouth at emission, then let the parcel rise independently.
        float lift=smoothstep(8.64f,9.16f,birth);
        float radius=4.6f+age*(22+29*c);
        pos=float3((b-.5f)*.43f*dist,lerp(151,166,lift)+
                   (.056f+.49f*lift+.29f*(c-.5f))*dist+24*age*age,
                   stopZ(flags)-lerp(21,14,lift)-dist);
        uv.y=uv.y*2-1;
        pos+=radius*(uv.x*right+uv.y*up);
        o.params=float4(12,.24f*(1-smoothstep(.4f,1.55f,age)),a,0);
    } else {
        // Four inward-facing gerbs. Each hot particle traces a short
        // ballistic segment, then coasts under gravity and air drag.
        uint n=id%4;
        float signX=(n&1u)?1:-1;
        // Reuse the spent curtain particles for a wider, sustained fan
        // on the last arm sweep. Keep the earlier punch at 336.
        bool arms=t>=armSalvo && id<2002;
        bool follow=arms && id>=1302;
        bool finale=arms || id>=2002;
        float life=.57f+.56f*b;
        float born=finale ? endSalvo+a*.08f : floor(t-a)+a;
        if (arms) {
            born=(follow ? returnSalvo : armSalvo)+hash(float2(id,109))*(follow ? .19f : .42f);
            if (follow) life=.48f+.07f*b;
        }
        float age=t-born;
        if (born<0 || (!finale && born>7.25f) || age<0 || age>life) return o;
        float along=max(0,age-(.004f+.019f*c)*(1-uv.y));
        float3 start=nozzle(flags,n);
        float3 velocity=float3(-signX*(189+290*a),443+446*b,164*(c-.5f));
        if (finale) {
            start=saluteTube(flags,n,arms);
            velocity=arms ? float3(signX*(240*a-35),440+472*b,190*(c-.5f)) :
                float3(signX*(390*a-153),661+562*b,317*(c-.5f));
        }
        float drag=exp(-along*1.21f);
        pos=start+velocity*((1-drag)/1.21f);
        pos.y-=428*along*along;
        if (pos.y<0) return o;
        float3 dv=velocity*drag-float3(0,856*along,0);
        float2 proj=float2(dot(right,dv),dot(up,dv));
        proj/=max(.01f,length(proj));
        pos+=(proj.x*up-proj.y*right)*uv.x*(.59f+1.22f*c);
        o.params=float4(13,(1-smoothstep(.29f,life,age))*(.4f+b),c,age);
    }
    o.clip=mul(cb.viewProjection,float4(pos,1));
    o.clip.z=o.clip.w*.5f;
    o.uv=uv;
    return o;
}

Fragment winter(uint v,uint id,uint flags,Fragment o) {
    float t=cb.rightTime.w, snow=cb.blast.x;
    float2 uv=float2((v==1u||v>=4u)?1:-1,(v==2u||v==3u||v==5u)?1:0);
    float3 right=normalize(cb.rightTime.xyz),up=normalize(cb.upRig.xyz);
    uint group=(flags>>11)&7;
    float3 p;
    if (id>=106) {
        // World-space particles persist through the cut to the corner.
        float seed=id*.1763;
        float a=hash(float2(seed,11)), b=hash(float2(seed,41)), c=hash(float2(seed,81));
        float fall=frac(c+snow*(.074+.059*b));
        float radius=.71+1.48*hash(float2(seed,97));
        float wind=snow*1.45+a*52;
        p=float3((a-.5)*1590+23*sin(wind)+snow*1.6, 895-842*fall, b*1890-680+24*cos(wind*.8));
        float dist=length(cb.blast.yzw-p);
        float opacity=smoothstep(0,1.6,snow)*smoothstep(58,175,dist)*(1-smoothstep(.83,.99,fall));
        radius*=clamp(dist/490,.56,1.81);
        uv.y=uv.y*2-1;
        p+=radius*(right*uv.x+up*uv.y*1.31);
        o.params=float4(18,opacity*(.38+.62*c),0,0);
    } else if (id>=100) {
        // Small luminous lenses, three above and three at floor level.
        if (group>2) return o;
        uv.y=uv.y*2-1;
        p=iceLamp(flags,id-100)+27*(right*uv.x+up*uv.y);
        o.params=float4(19,1,0,0);
    } else if (id>=96) {
        // Track the four moving beams on the mat in the same space
        // used by the ray queries. Keep the pools inside the ropes.
        if (group==2 || (group==3 && snow<2)) return o;
        uv.y=uv.y*2-1;
        p=iceOnMat(id-96,snow>=0?snow:t)+float3(86*uv.x,1,91*uv.y);
        o.params=float4(20,1,0,0);
    } else if (id>=16) {
        if (group!=4) return o;
        float a=6.283185*(id-16+uv.y)/80;
        float width=5.5*uv.x;
        p=float3(cos(a)*(161+width),91.7,sin(a)*(161+width));
        o.params=float4(17,iceWheel(a,t),0,0);
    } else {
        bool ceiling=id>=12,laser=id>=6 && id<12;
        if (ceiling && group==2) return o;
        if (!ceiling && group>2) return o;
        float3 a,b;
        if (ceiling) {a=iceAbove(id-12);b=iceOnMat(id-12,snow>=0?snow:t);}
        else if (laser) {a=iceMount(flags,id-6);b=iceLaser(flags,id-6,t);}
        else {a=iceLamp(flags,id);b=iceTarget(flags,id,t);}
        float3 across=cross(b-a,cb.blast.yzw-a);
        across/=max(length(across),.001);
        p=lerp(a,b,uv.y)+across*uv.x*(laser?2.9:lerp(10.,ceiling?135.:78.,uv.y));
        o.params=float4(laser?15:16,ceiling?.7:1.,0,0);
    }
    o.clip=mul(cb.viewProjection,float4(p,1));
    o.clip.z=o.clip.w*.5;
    o.uv=uv;
    return o;
}

Fragment VSMain(uint v : SV_VertexID, uint instance : SV_InstanceID) {
    Fragment o = (Fragment)0;
    // Cull inactive quads before rasterisation.
    o.clip = float4(-2.0f, -2.0f, 0.5f, 1.0f);
    uint flags = (uint)cb.upRig.w;
    uint rig = flags & RigMask;
    if (rig==Glacier) return winter(v,instance,flags,o);
    if (rig==Graves || rig==Goldberg) return sparks(v,instance,flags,o);
    if (rig==DudleyStage && cb.blast.x>=0) {
        if (instance<128u) return flareVertex(v,instance,flags,o);
        instance-=128u;
    }
    if (rig==WaterStage || rig==WaterApron) return sprayVertex(v,instance,rig==WaterApron,o);
    bool fog=rig==TazzStage || rig==Haze;
    if (fog && instance==0) {
        if (cb.rightTime.w<0) return o;
        float2 corner=float2((v==1u||v>=4u)?1:-1,(v==2u||v==3u||v==5u)?1:-1);
        float3 centre=fogSource(flags);
        float3 right=normalize(cb.rightTime.xyz), up=normalize(cb.upRig.xyz);
        o.volume=right*corner.x*882+up*corner.y*737;
        o.clip=mul(cb.viewProjection,float4(centre+o.volume,1));
        o.clip.z=.5f*o.clip.w;
        o.params.x=7;
        return o;
    }
    bool diamond=rig==DiamondStage, rack=battery(rig);
    uint width=venueIndex(flags)==6 && rig==KaneStage ? 8u:4u;
    uint n=(rack || diamond) ? instance/112u : fog ? 0u : instance%width;
    uint part=(rack || diamond) ? instance%112u : fog ? instance-1u : instance/width;
    bool extended=(flags&Extended)!=0;
    bool blast=diamond || fog;
    float t=fog ? cb.blast.x : cb.rightTime.w;
    if (rack) t=socketAge(flags,n,t,blast);
    if (t<0) return o;
    bool fountain=rack && !blast;
    float jet=blast ? blastPower(t,extended) : hotColumn(rig,t,n,extended);
    float3 base=rack ? anchor(flags,n) : blast ? blastBase(flags,n) : nozzle(flags,n);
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
    if (rack) scale=blast ? .73f : (rig==SilverStage ? 1.12f : .92f);
    if (blast && part < 24u) {
        // One sharp flash then rolling fire inside a shell of rising ash.
        // Offset each lobe in three dimensions about the original centre.
        float angle = part * 2.39996f;
        float3 axis = float3(cos(angle), 0, sin(angle));
        float2 local = float2(uv.x, 2.0f * uv.y - 1.0f);
        float3 quad = right * local.x + up * local.y;
        float spread = 1.0f - exp(-6.3f * t);
        p = rack ? base+sky*(35+83*spread+42*t) : blastCenter(flags,n,t);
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
        float age = t - (float(part) + b * 0.4f) * (extended ? 0.15f : 0.101f);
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
        if (rig==Booker) birth+=clamp(floor(t-birth),0.0f,bookerHold);
        float age = t - birth;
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
    if (rack && blast) p=base+(p-base)*scale;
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
    // Additive light keeps the stage visible behind the red halo.
    if (i.params.x==20) {
        float d=dot(i.uv,i.uv);
        return float4(float3(.061,.21,.59)*exp(-2.3*d)*(1-smoothstep(.63,1,d)),0);
    }
    if (i.params.x==19) {
        float d=dot(i.uv,i.uv);
        return float4(exp(-24*d)*float3(.83,.94,1.11)+exp(-4*d)*float3(.06,.34,1.5),0);
    }
    if (i.params.x==18) {
        float d=dot(i.uv,i.uv);
        return float4(float3(.72,.86,1)*saturate(1-d)*i.params.y,0);
    }
    if (i.params.x>=15) {
        float x2=i.uv.x*i.uv.x;
        if (i.params.x==16) {
            float scatter=exp(-4*x2)*(.28+.54*exp(-5*i.uv.y))*(1-smoothstep(.91,1,i.uv.y));
            return float4(float3(.034,.36,1.52)*scatter*i.params.y,0);
        }
        float a=i.params.x==17 ? i.params.y : .78*(1-smoothstep(.54,1,i.uv.y));
        return float4(a*(exp(-29*x2)*float3(.96,1,1.09)+exp(-4*x2)*float3(.13,.33,.8)),0);
    }
    if (i.params.x==11) return stageBank(i);
    if (i.params.x==12) {
        float rim=saturate(1-dot(i.uv,i.uv));
        float d=i.params.y*rim*rim*churn(i.uv*1.47f+i.params.z*24);
        return float4(float3(.92,.96,1.04)*d,d);
    }
    if (i.params.x==13) {
        float core=exp(-4*i.uv.x*i.uv.x);
        float3 light=lerp(float3(1.13,.97,1.42),float3(1,.41,.1),smoothstep(.35,.87,i.params.w));
        return float4(light*core*i.params.y*(.37+.98*i.uv.y),0);
    }
    if (i.params.x==8) {
        float r2=dot(i.uv,i.uv);
        float halo=.58f*exp(-5*r2)+1.6f*exp(-54*r2);
        return float4((float3(1,.008f,.003f)*halo+1.48f*exp(-250*r2))*i.params.y,0);
    }
    if (i.params.x==9) {
        float x2=i.uv.x*i.uv.x;
        float fade=(1-i.uv.y)*i.params.y;
        return float4((float3(1,.035f,.008f)*exp(-3*x2)+
            float3(1.6f,1.35f,.85f)*exp(-11*x2)*fade)*fade,0);
    }
    if (i.params.x==10) {
        float d=(1-i.uv.x*i.uv.x)*i.params.y*(.3f+.7f*i.uv.y);
        return float4(lerp(float3(1,.08f,.01f),float3(1.55f,1.19f,.8f),i.params.z*i.params.y)*d,0);
    }
    if (i.params.x==7) return mist(i);
    if (i.params.x==6) {
        float rr=dot(i.uv,i.uv);
        if (rr>=1) discard;
        float rim=1-rr;
        if (i.params.w>0) {
            float2 p=i.uv*1.6f+float2(i.params.z*39,cb.rightTime.w*0.81f);
            float cloud=churn(p);
            float alpha=i.params.y*rim*rim*smoothstep(0.14f,0.78f,cloud);
            return float4(float3(0.84f,0.93f,1)*alpha,alpha);
        }
        float alpha=i.params.y*rim;
        float glint=pow(saturate(1-abs(i.uv.x+0.25f)),5);
        float3 hue=lerp(float3(0.36f,0.67f,0.96f),float3(0.93f,0.7f,1),i.params.z);
        return float4((hue+0.79f*glint)*alpha,alpha);
    }
    bool diamond = ((uint)cb.upRig.w & RigMask) == DiamondStage;
    float t = !diamond && i.params.x >= 4 ? cb.blast.x : cb.rightTime.w;
    uint rig=(uint)cb.upRig.w & RigMask;
    if (battery(rig)) t=cb.rightTime.w;
    bool gold=rig==TazzStage || battery(rig);
    float x = i.uv.x;
    float y = i.uv.y;
    float2 d = float2(x, y * 2.0f - 1.0f);
    float energy = i.params.y;
    float s = i.params.z * 71.4f;
    float3 warm=tint(rig);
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
        if (diamond || rig==JerichoStage) color = lerp(float3(0.66f,0.69f,0.75f),float3(1.13f,1.12f,1.1f),heat);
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

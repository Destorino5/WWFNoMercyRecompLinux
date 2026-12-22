// A private entrance set, submitted in the same perspective pass as the
// entrant. No additional player records, manager pointers or actor slots.
// Included inside the importer so the uniforms can use its bound meshes.
namespace escort {
constexpr unsigned page=0x7e0000, pageBytes=0x10000, vertexOffset=0x4000;
constexpr unsigned faceBytes=2048+512, materialOffset=pageBytes-2*faceBytes;
static_assert(page+2*pageBytes<=0x800000);
using Pose=std::array<Transform,hair>;
using Colour=uint32_t;

Colour tint(Colour c,float amount) {
    Colour result=0;
    for (unsigned shift:{16u,8u,0u})
        result|=unsigned(std::clamp(float((c>>shift)&255)*amount,0.f,255.f))<<shift;
    return result;
}

// One task page per parity. Share indexed vertices within a part and
// always bound both sides of the command/vertex partition.
struct Set {
    uint8_t* r;
    unsigned start,cmd,vtx;
    bool valid=true;
    Set(uint8_t* ram,unsigned parity) : r(ram),start(page+parity*pageBytes),
        cmd(start+64),vtx(start+vertexOffset) {}
    void emit(unsigned hi,unsigned lo) {
        if (cmd+8>start+vertexOffset) { valid=false; return; }
        write(r,cmd,hi); write(r,cmd+4,lo); cmd+=8;
    }
    void begin() {
        // Already in arena coordinates. Pack the current camera once,
        // including the sampled view for the intermediate Smooth pose.
        const auto view=read<std::array<float,16>>(r,0x62ba8);
        for (unsigned i=0;i<16;i+=2) {
            auto fixed=[&](float x){
                if (!std::isfinite(x) || std::abs(x)>=32768) { valid=false; return 0u; }
                return unsigned(int32_t(x*65536.f));
            };
            unsigned a=fixed(view[i]),b=fixed(view[i+1]);
            write(r,start+i*2,(a&0xffff0000)|(b>>16));
            write(r,start+32+i*2,(a<<16)|(b&0xffff));
        }
        emit(0xdc38000e,start); emit(0xdb0c0000,0x10000);
        emit(0xe7000000,0); emit(0xd7000000,0);
        emit(0xd9fff9ff,0);
        emit(0xe200001c,0x0f0a7008);
        emit(0xfcffffff,0xfffe793c); // both cycles pass vertex shade
    }
    void load(unsigned n) {
        for (unsigned i=0;i<n;i+=32) {
            const unsigned count=std::min(32u,n-i);
            emit(0x01000000|(count<<12)|((i+count)<<1),vtx+16*i);
        }
    }
    void vertex(Vec v,Colour c,unsigned uv=0,unsigned shade=255) {
        if (vtx+16>start+materialOffset) { valid=false; return; }
        auto pos=[&](float x) {
            if (!std::isfinite(x) || std::abs(x)>32000) { valid=false;return 0u; }
            return unsigned(uint16_t(std::lround(x)));
        };
        const unsigned x=pos(v.x),y=pos(v.y),z=pos(v.z);
        write(r,vtx,(x<<16)|y); write(r,vtx+4,z<<16);
        write(r,vtx+8,uv); write(r,vtx+12,(c<<8)|shade);
        vtx+=16;
    }
    // Only the face needs CI4/CI8 detail. Rebase its two image commands
    // into the current task so a later actor cannot change the material.
    void face(const Outfit& kit,const Part& part,bool second) {
        const unsigned addr=start+materialOffset+(second?faceBytes:0);
        const unsigned begin=(part.material-kit.page)/4;
        const unsigned bytes=(begin-part.texWord)*4;
        if (bytes>faceBytes) { valid=false;return; }
        std::memcpy(r+addr,kit.gfx.data()+part.texWord,bytes);
        emit(0xe7000000,0);
        for (unsigned k=0;k<20;k++) {
            unsigned data=kit.gfx[begin+2*k+1];
            if (k==5 || k==11) data=addr+(data-kit.page-part.texWord*4);
            emit(kit.gfx[begin+2*k],data);
        }
    }
    void quad(Vec a,Vec b,Vec c,Vec d,Colour top,Colour bottom) {
        load(4);
        vertex(a,top); vertex(b,top); vertex(c,bottom); vertex(d,bottom);
        emit(0x06000204,0x00000406);
    }
    void front(float x,float y,float z,float w,float h,Colour c) {
        quad({x,y+h,z},{x+w,y+h,z},{x+w,y,z},{x,y,z},c,tint(c,.72f));
    }
    void wall(float x,float y,float z,float length,float h,Colour c) {
        quad({x,y+h,z},{x,y+h,z+length},{x,y,z+length},{x,y,z},c,tint(c,.57f));
    }
    void flat(float x,float y,float z,float w,float length,Colour c) {
        quad({x,y,z},{x+w,y,z},{x+w,y,z+length},{x,y,z+length},c,tint(c,.84f));
    }

    // Each bay is brighter under its fluorescent strip. Match the rim of
    // a contact shadow to the floor so it can stay in the opaque pass.
    static Colour floorTone(float z) {
        const float d=std::abs(std::remainder(z-810.f,220.f))/110.f;
        return tint(0x484d54,1.07f-.29f*d);
    }
    void contact(float x,float z,float width) {
        constexpr unsigned sides=12;
        load(sides+1);
        vertex({x,1,z},tint(floorTone(z),.26f));
        for (unsigned i=0;i<sides;i++) {
            const float angle=i*6.2831853f/sides;
            const float t=z+35*std::sin(angle);
            vertex({x+width*std::cos(angle),1,t},floorTone(t));
        }
        for (unsigned i=0;i<sides;i++) emit(0x05000000|((i+1)<<9)|(((i+1)%sides+1)<<1),0);
    }
    void corridor() {
        // Concrete service hall, inset shutters, steel door frames,
        // fluorescent strips and two wheeled equipment trunks.
        for (int bay=0;bay<6;bay++) {
            const float z=700+bay*220;
            const Colour light=bay&1 ? 0x888d93 : 0x768598;
            for (float edge:{z,z+110.f})
                quad({-201,0,edge},{201,0,edge},{201,0,edge+110},{-201,0,edge+110},
                     floorTone(edge),floorTone(edge+110));
            flat(-201,258,z,402,220,0x202733);
            flat(-78,249,z+88,156,28,0x384455);
            for (float tube:{94.f,105.f}) flat(-72,248,z+tube,144,5,0xfffae5);
            for (float side:{-1.f,1.f}) {
                wall(200*side,0,z,220,258,light);
                wall(199*side,0,z,220,93,0x24364c);
                wall(199*side,94,z,220,6,0xd89936);
                wall(198*side,0,z,220,10,0x111724);
                front(188*side-9,0,z,18,258,0x303741);
                wall(179*side,0,z,13,258,0x161f29);
                flat(123*side-2,1,z,4,209,0xd09736);
                flat(144*side-3,236,z,6,220,0x52565a);
                if (bay==2 || bay==4) {
                    wall(197*side,0,z+55,115,209,0x1b222d);
                    wall(195*side,0,z+61,103,203,0x4a5262);
                    wall(194*side,138,z+84,57,36,0x171f29);
                    wall(194*side,95,z+66,10,19,0xc8c6bc);
                }
            }
            front(-199,238,z,398,20,0x343b44);
        }
        front(-202,-1,2020,404,262,0x424855);
        front(-107,0,2016,214,219,0x121922);
        for (float x:{-101.f,3.f}) {
            front(x,1,2014,98,212,0x323b4b);
            front(x+24,136,2012,50,40,0x151821);
            front(x+6,92,2012,86,8,0x949ca8);
        }
        front(-32,223,2010,64,16,0xb52e1d);
        for (float side:{-1.f,1.f}) {
            float z=side<0?1461:1781,x=side*170-28;
            front(x,9,z,56,96,0x161d26);
            wall(142*side,9,z,125,96,0x232933);
            for (float y:{9.f,83.f,102.f}) {
                front(x-1,y,z-1,58,4,0xb5b6ad);
                wall(141*side,y,z,125,4,0x8b989f);
            }
            for (float edge:{x,x+52}) {
                front(edge,0,z-2,4,104,0x8e9aa1);
                front(edge-3,0,z,10,10,0x1c2022);
            }
            front(x+14,46,z-2,28,13,0x778492);
            front(x+17,49,z-3,22,8,0x101319);
        }
    }
};

struct Stride {
    Pose pose;
    float z;
};
thread_local std::array<Stride,40> strides;
thread_local int last=-1,first=-1;

// Two independent gait phases of the entrance walk. Relative translations
// remove the distance walked between samples. The guards can have distinct
// builds and kit without reusing Goldberg's head, outfit or animation slot.
void guard(Set& out,const Stride& sample,float z,int side,unsigned tick) {
    const bool left=side<0;
    const auto& kit=fighters[roster::edition(roster::participant(
        left?Wrestler::Meng:Wrestler::Bulldog98))]->outfits[0];
    const float peel=std::clamp((float(tick)-116.f)/36.f,0.f,1.f);
    const float ease=peel*peel*(3-2*peel);
    const float x=(left?99.f:101.f)+12*ease;
    const float depth=z+(left?34.f:60.f)+44*ease;
    const float scale=left?.99f:.95f;
    const unsigned skin=left?0x8a4935:0xd78f65;
    const float lamp=.91f+.12f*std::cos(depth*.02856f);
    auto point=[&](unsigned joint,Vec p) {
        const auto& m=sample.pose[joint];
        auto q=m.rotate(p);
        return Vec{side*x+(q.x+m.rows[3][0])*(left?.89f:1.f),
            (q.y+m.rows[3][1])*scale,depth+(q.z+m.rows[3][2]-sample.z)*scale};
    };
    out.contact(side*x,depth,std::min(39.f,120.f-x));
    out.emit(0xd9ffffff,0x400);
    for (unsigned i=1;i<hair;i++) {
        const auto& p=kit.parts[i];
        if (i==headJoint) out.face(kit,p,left);
        out.load(p.count);
        for (unsigned n=0;n<p.count;n++) {
            auto a=&kit.vertices[p.vertices/4+4*n];
            const unsigned joint=n<p.high?joints[i][0]:n<p.high+p.low?joints[i][1]:i;
            Vec v{float(int16_t(a[0]>>16)),float(int16_t(a[0])),float(int16_t(a[1]>>16))};
            // The crown sits under the cap, clear of its front panel.
            if (i==headJoint && v.y>=80) {
                v.z=std::clamp(v.z,-8.f,9.f);
                v.x=std::clamp(v.x,-8.f,8.f);
                v.y=std::min(v.y,85.f);
            }
            const Vec normal=sample.pose[joint].rotate({
                float(int8_t(a[3]>>24)),float(int8_t(a[3]>>16)),float(int8_t(a[3]>>8))}).normal();
            const float key=.59f+.46f*normal.y-.22f*normal.z-.08f*normal.x;
            const bool arm=i==9 || i==10 || i==11 || i==16 || i==17 || i==18;
            unsigned c=arm || i==neck || i==headJoint ? skin :
                i==8 || i==15?0x15191f:i==2 || i==3 || i==12 || i==19?0x253043:0x343f50;
            if (i==headJoint) out.vertex(point(joint,v),0,a[2],
                unsigned(std::clamp(155.f+75.f*key,115.f,245.f)*lamp));
            else out.vertex(point(joint,v),tint(c,std::clamp(key,.32f,1.18f)*lamp));
        }
        const unsigned first=(p.material-kit.page)/4+40;
        for (unsigned k=first;k+1<kit.gfx.size();k+=2) {
            const auto opcode=kit.gfx[k]>>24;
            if (opcode!=5 && opcode!=6) break;
            out.emit(kit.gfx[k],kit.gfx[k+1]);
        }
        if (i==headJoint) {
            out.emit(0xe7000000,0); out.emit(0xd7000000,0);
            out.emit(0xfcffffff,0xfffe793c);
        }
    }
    out.emit(0xd9fff9ff,0);
    auto panel=[&](unsigned joint,float x,float y,float z,float w,float h,Colour c) {
        out.quad(point(joint,{x,y+h,z}),point(joint,{x+w,y+h,z}),
                 point(joint,{x+w,y,z}),point(joint,{x,y,z}),c,tint(c,.67f));
    };
    // Wraparound shades, radio, brass shield and breast pocket.
    for (float sign:{-1.f,1.f}) {
        auto lens=[&](float x,float y,float z){return point(5,{sign*x,y,z});};
        out.quad(lens(0,79,15),lens(9,79,11),lens(8,74,11),lens(1,74,15),
                 0x304056,0x080e1c);
        out.quad(lens(8,79,11),lens(10,78,0),lens(10,76,0),lens(8,77,11),
                 0x0c1119,0x111621);
    }
    panel(3,6,43,21,7,8,0x151925);
    panel(3,7,45,22,5,6,0xe6b85c);
    panel(3,-15,43,21,7,9,0x0b1017);
    panel(3,-14,52,21,1,6,0x101622);
    panel(3,-14,49,22,2,1,0xe33124);
    panel(2,-15,21,16,30,5,0x121416);
    panel(2,-3,21,17,6,5,0x88704c);
    // Soft peaked duty cap. The brim follows the head joint during the walk.
    auto head=[](float angle,float y,float radius) {
        return Vec{radius*std::sin(angle),y,radius*std::cos(angle)};
    };
    const Colour cap=left?0x243146:0x1b2430;
    for (int i=0;i<10;i++) {
        float a=i*.62831853f,b=a+.62831853f;
        out.quad(point(5,head(a,90,10)),point(5,head(b,90,10)),
                 point(5,head(b,80,14)),point(5,head(a,80,14)),cap,tint(cap,.62f));
        out.quad(point(5,{0,91,0}),point(5,head(a,90,10)),point(5,head(b,90,10)),
                 point(5,{0,91,0}),cap,cap);
    }
    panel(5,-2,82,14,4,4,0xd6ae6c);
    out.quad(point(5,{-11,81,6}),point(5,{11,81,6}),point(5,{9,80,18}),
             point(5,{-9,80,18}),cap,tint(cap,.5f));
}

unsigned assemble(uint8_t* r,unsigned parity,const Pose& body,int frame) {
    const float z=1200+4*(layers::escortTicks-frame);
    if (frame<0 || unsigned(frame)>=layers::escortTicks) return 0;
    if (last<0 || frame<last || frame>last+1) first=frame;
    const bool second=last==frame;
    last=frame;
    // Store both samples of a Smooth tick. Original supplies one pose,
    // so initialise both halves before the optional second submission.
    auto at=[](int t)->Stride& { return strides[t%strides.size()]; };
    const int now=2*frame+int(second);
    at(now)={body,z};
    if (!second) at(now+1)=at(now);
    auto previous=[&](int delay) {
        // Ease into formation while the camera is still tight. Holding
        // frame zero until a full history exists freezes both guards.
        const float since=std::max(0.f,(now-2*first)*.5f-3.f);
        const float time=now-2*delay*std::min(since/35.f,1.f);
        const auto& a=at(int(time));
        const auto& b=at(std::min(int(time)+1,now));
        const float fraction=time-int(time);
        Stride result=a;
        result.z+=(b.z-a.z)*fraction;
        for (unsigned i=1;i<hair;i++) for (int j=0;j<4;j++) for (int k=0;k<3;k++) {
            float& c=result.pose[i].rows[j][k];
            c+=(b.pose[i].rows[j][k]-c)*fraction;
        }
        return result;
    };
    Set stage(r,parity);
    stage.begin();
    stage.corridor();
    stage.contact(0,z,46);
    guard(stage,previous(7),z,-1,frame);
    guard(stage,previous(16),z,1,frame);
    stage.emit(0xe7000000,0); stage.emit(0xd7000002,0xffffffff);
    stage.emit(0xdf000000,0);
    return stage.valid ? stage.start+64 : 0;
}
} // namespace escort

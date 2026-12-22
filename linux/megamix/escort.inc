// The game loads the arena and backstage as mutually exclusive rooms.
// Keep a read-only copy of the hallway and two CAW kits for the shot.
// No room change, player slot, manager pointer, save slot or ROM write.
namespace escort {
using Pose=std::array<Transform,hair>;
constexpr unsigned materials=0x700000, limit=0x750000; // below the music bank
constexpr unsigned page=0x7e0000, pageBytes=0x10000, vertexOffset=0x4000;
constexpr unsigned materialOffset=pageBytes;
using Colour=uint32_t;
static_assert(page+2*pageBytes<=0x800000);

struct Piece {
    Part part;
    unsigned joint=0, high=0, low=0;
    std::vector<Vec> points;
    std::vector<unsigned> shade;
};
struct Resources {
    Outfit bank;
    std::vector<Piece> room;
    std::array<std::vector<Piece>,2> guards;

    void load(Bytes rom) {
        using reels::localFile;
        if (rom.size()!=0x2000000 || u32(rom,0x3b)!=0x4e573445 || rom[0x3f]!=1)
            throw std::runtime_error("Expected NW4E Rev 1");
        bank.page=materials;
        // The two 41-entry arrays at 80051960 and 800519b4 are the
        // corridor's native mesh list and palette list. Each leaf of the
        // side door rotates inward about its outer edge.
        auto scenery=[&](unsigned i,bool interior=false) {
            auto id=u16(rom,0x52560+2*i), pal=u16(rom,0x525b4+2*i);
            if (id<0x5f5 || id>0x63d || pal<0x945 || pal>0x957)
                throw std::runtime_error("Unknown hallway list");
            auto model=localFile(rom,id);
            if (model.size()<8 || model[0]!=11 || model[1]>32 ||
                model.size()<8+8*model[1]+3*model[2]) throw std::runtime_error("Bad hallway mesh");
            Piece part;
            for (unsigned v=0;v<model[1];++v) {
                const auto at=8+8*v;
                auto axis=[&](unsigned k){return 12.f*(int8_t(model[at+k])+16*int8_t(model[4+k]));};
                float x=axis(0),y=axis(1),z=axis(2);
                if (interior) x-=360;
                if (!interior && (id==0x5fb || id==0x5fc)) {
                    const float reach=108-std::abs(z);
                    x-=.985f*reach;
                    z=(id==0x5fb?-1:1)*(108-.174f*reach);
                }
                part.points.push_back({x,y,z+layers::hallOrigin});
                const auto light=model[at+5]+model[at+6]+model[at+7];
                part.shade.push_back(std::clamp(light/3,30,255));
            }
            model[0]=0; // world coordinates already decoded above
            encode(bank,part.part,model,localFile(rom,pal+1),localFile(rom,pal));
            room.push_back(std::move(part));
        };
        // Reuse the adjoining floor and wall sections to give the open
        // doorway depth. Both use the same origin and 12-unit grid.
        for (unsigned i:{4,7,16,18,21,22,23,24,27,30,34,35,37}) scenery(i,true);
        for (unsigned i=0;i<41;i++) scenery(i);

        // Resolved NW4E Create a Wrestler parts (80018A3C). Body 3,
        // Boss Man trousers 0x33 and Boss Man (old) upper body 0x4d.
        // Unlike NW2E the two hip halves and the back of each shirt panel
        // are separate meshes. The upper head is part 5 and the face 20.
        struct Kit { unsigned mesh, skin, overlay, joint, high=0, low=0; };
        constexpr Kit body[]{
            {0x1275,0x2961,0x1974,1,14},{0x1276,0x2967,0x1976,1,0,7},
            {0x15eb,0x295f,0x2385,2,3,1},{0x15ed,0x2965,0x2389,2,3,1},
            {0x15ea,0x295d,0x2383,3,5},{0x15ec,0x2963,0x2387,3},
            {0x1278,0x2971,0x197a,6,7,8},{0x1277,0x296f,0x1978,7},
            {0x1116,0x2973,0x284d,8},{0x1112,0x296d,0,9},{0x1113,0x296d,0,10},
            {0x1111,0x296b,0,11,12,9},{0x1110,0x2969,0x238b,12},
            {0x127a,0x2971,0x197a,13,14,15},{0x1279,0x296f,0x1978,14},
            {0x111d,0x2973,0x284d,15},{0x1118,0x296b,0,16,19,17},
            {0x1119,0x296d,0,17},{0x111a,0x296d,0,18},{0x1117,0x2969,0x238d,19}
        };
        const auto dyes=localFile(rom,0x10f5);
        for (unsigned side=0;side<2;side++) {
            const unsigned tone=side ? 2 : 6;
            auto dress=[&](Kit k,unsigned image) {
                Data colors=localFile(rom,k.skin), tex=localFile(rom,image);
                if (colors.size()!=512 || tex.size()<8 || u16(tex,2)!=256)
                    throw std::runtime_error("Invalid CAW skin");
                std::copy_n(colors.begin()+tone*32,32,colors.begin());
                if (k.overlay) {
                    auto coat=localFile(rom,k.overlay), pattern=localFile(rom,k.overlay+1);
                    if (coat.size()!=64 || pattern.size()<8 || pattern[0]!=tex[0] ||
                        pattern[1]!=tex[1] || 2*(pattern.size()-8)!=tex.size()-8)
                        throw std::runtime_error("Invalid CAW layer");
                    // Two independent fabric dyes and a transparent texel
                    // over the base skin. Preserve badges, belt and trim.
                    dye(dyes,k.overlay<0x2100 ? 1 : 24,1,coat);
                    std::copy_n(coat.begin(),32,colors.begin()+32);
                    for (unsigned j=0;j<tex.size()-8;j++) {
                        unsigned c=(pattern[8+j/2]>>(j%2?0:4))&15;
                        if (coat[2*c+1]&1) tex[8+j]=16+c;
                    }
                }
                auto& part=guards[side].emplace_back();
                part.joint=k.joint; part.high=k.high; part.low=k.low;
                encode(bank,part.part,localFile(rom,k.mesh),tex,colors);
                if ((part.part.high && !k.high) || (part.part.low && !k.low))
                    throw std::runtime_error("Missing CAW weld");
            };
            for (auto k:body) dress(k,k.skin+1);
            dress({0x1500,0x1f6b,0,5,3},0x1f6c);
            dress({0x13e8,side?0x1e1eu:0x1e28u,0,5},side?0x1e1f:0x1e29);
        }
        if (bank.cursor()>limit) throw std::runtime_error("Backstage material bank overflow");
    }
} set;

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
    // These actors are skinned into world space. Quantising the moving
    // vertices to whole units makes the diagonals of the uniforms swim.
    // Preserve eighths through the vertex buffer and cancel the scale in
    // the basis of the shared view. Translation stays in world units.
    static constexpr float precision=8.f;
    void begin() {
        // Already in arena coordinates. Pack the current camera once,
        // including the sampled view for the intermediate Smooth pose.
        const auto view=read<std::array<float,16>>(r,0x62ba8);
        for (unsigned i=0;i<16;i+=2) {
            auto fixed=[&](float x){
                if (!std::isfinite(x) || std::abs(x)>=32768) { valid=false; return 0u; }
                return unsigned(int32_t(std::lround(x*(i<12?65536.f/precision:65536.f))));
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
            x*=precision;
            if (!std::isfinite(x) || std::abs(x)>32000) { valid=false;return 0u; }
            return unsigned(uint16_t(std::lround(x)));
        };
        const unsigned x=pos(v.x),y=pos(v.y),z=pos(v.z);
        write(r,vtx,(x<<16)|y); write(r,vtx+4,z<<16);
        write(r,vtx+8,uv); write(r,vtx+12,(c<<8)|shade);
        vtx+=16;
    }
    void draw(const Part& p) {
        emit(0xe7000000,0);
        emit(0xde000000,p.material);
    }
    void corridor() {
        for (const auto& piece:set.room) {
            const auto& p=piece.part;
            load(p.count);
            for (unsigned i=0;i<p.count;i++)
                vertex(piece.points[i],0xffffff,set.bank.vertices[p.vertices/4+4*i+2],piece.shade[i]);
            draw(p);
        }
    }
};

Vec rotate(Vec v,float angle) {
    const float c=std::cos(angle),s=std::sin(angle);
    return {v.x*c-v.z*s,v.y,v.x*s+v.z*c};
}
float ease(float x) { x=std::clamp(x,0.f,1.f); return x*x*(3-2*x); }

// Store poses relative to the walker's heading and route. The guards
// wait at the jambs, then turn in succession and fall into step behind
// the entrant. A subframe uses the corresponding subframe of the gait.
struct Walk {
    std::array<Pose,78> samples;
    int last=-1;
    unsigned capture(const Pose& pose,unsigned tick) {
        const bool second=int(tick)==last;
        const auto pos=layers::hallway(tick);
        Pose local=pose;
        for (unsigned j=1;j<hair;j++) {
            auto& m=local[j];
            m.rows[3][0]-=pos.x;
            m.rows[3][2]-=pos.z;
            for (auto& row:m.rows) {
                const Vec p=rotate({row[0],row[1],row[2]},-pos.turn);
                row[0]=p.x; row[2]=p.z;
            }
        }
        const auto i=2*(tick%39);
        if (last<0 || int(tick)<last || int(tick)>last+1) samples.fill(local);
        if (!second) samples[i]=local;
        samples[i+1]=local;
        last=tick;
        return second;
    }
} gait;

void guard(Set& out,unsigned side,int frame,int half) {
    const float t=frame+.5f*half;
    // The far escort crosses behind him and rounds the corner first.
    // The near escort holds his post until the entrant has passed.
    const float travel=std::max(0.f,t-(side?24.f:99.f));
    float x,z,heading,stride;
    if (side) {
        const float distance=4.4f*travel+.48f*std::max(0.f,travel-66);
        const float arc=std::clamp((distance-135.f)/90.f,0.f,1.57079633f);
        x=std::min(0.f,distance-135.f)+90*std::sin(arc);
        z=layers::hallOrigin+38+90*std::cos(arc)-std::max(0.f,distance-276.372f);
        heading=1.57079633f-arc;
        stride=distance/4;
    } else {
        heading=1.43f*(1-ease((t-56)/43.f));
        x=-135+43*ease(travel/34.f);
        z=layers::hallOrigin-128-3.94f*travel;
        stride=travel;
    }
    const float scale=side?.97f:.94f;
    const float sample=2*stride;
    const auto& first=gait.samples[unsigned(sample)%78];
    const auto& second=gait.samples[(unsigned(sample)+1)%78];
    const float f=sample-std::floor(sample);
    for (const auto& piece:set.guards[side]) {
        const auto& p=piece.part;
        out.load(p.count);
        for (unsigned n=0;n<p.count;n++) {
            auto a=&set.bank.vertices[p.vertices/4+4*n];
            const auto j=n<p.high?piece.high:n<p.high+p.low?piece.low:piece.joint;
            auto m=first[j];
            for (int row=0;row<4;row++)
                for (int col=0;col<3;col++)
                    m.rows[row][col]+=f*(second[j].rows[row][col]-m.rows[row][col]);
            Vec v=m.rotate({float(int16_t(a[0]>>16)),float(int16_t(a[0])),float(int16_t(a[1]>>16))});
            v=rotate({v.x+m.rows[3][0],v.y+m.rows[3][1],v.z+m.rows[3][2]},heading);
            const Vec normal=rotate(m.rotate({
                float(int8_t(a[3]>>24)),float(int8_t(a[3]>>16)),float(int8_t(a[3]>>8))}),heading).normal();
            float light=185+50*normal.y-28*normal.z+14*std::cos(z*.0131f);
            out.vertex({x+v.x*scale,v.y*scale,z+v.z*scale},0xffffff,a[2],
                       unsigned(std::clamp(light,90.f,255.f)));
        }
        out.draw(p);
    }
}
unsigned assemble(uint8_t* r,unsigned parity,const Pose& body,int frame) {
    if (frame<0 || unsigned(frame)>=layers::escortTicks || set.bank.gfx.empty()) return 0;
    if (gait.last<0 || frame<gait.last || frame>gait.last+1 ||
        (frame==0 && gait.last==0 && std::memcmp(r+materials,set.bank.gfx.data(),set.bank.gfx.size()*4)))
        std::memcpy(r+materials,set.bank.gfx.data(),set.bank.gfx.size()*4);
    const unsigned half=gait.capture(body,frame);
    Set stage(r,parity);
    stage.begin();
    stage.corridor();
    guard(stage,1,frame,half);
    guard(stage,0,frame,half);
    stage.emit(0xe7000000,0);
    stage.emit(0xd7000002,0xffffffff);
    stage.emit(0xdf000000,0);
    return stage.valid ? stage.start+64 : 0;
}
// The harness and tether share the in-ring camera, including both
// samples of Smooth 60. Render behind the actor, using the same scratch
// page as the mutually exclusive corridor shot.
unsigned cable(uint8_t* r,unsigned parity,const Pose& body,int tick) {
    Set out(r,parity);
    out.begin();
    const auto& joint=body[chest].rows[3];
    const float rise=std::max(0,tick-146)*float(std::max(0,tick-146))*2.4f;
    const Vec hook{joint[0],joint[1]+60+rise,joint[2]+5};
    auto strand=[&](Vec a, Vec b, float w) {
        out.load(6);
        for (int i=-1;i<=1;i++) {
            const unsigned color=i<0?0x171822:i?0x393b47:0x838491;
            out.vertex({a.x+w*i,a.y,a.z},color);
            out.vertex({b.x+w*i,b.y,b.z},color);
        }
        out.emit(0x06000204,0x00040602);
        out.emit(0x06040608,0x00080a06);
    };
    strand(hook,{0,2900,12},2.3f);
    for (int sign:{-1,1})
        strand({hook.x+sign*14,joint[1]+25+rise,hook.z},hook,1.6f);
    out.emit(0xe7000000,0);
    out.emit(0xd7000002,0xffffffff);
    out.emit(0xdf000000,0);
    return out.valid ? out.start+64 : 0;
}
} // namespace escort

// NW2E 42/43. Both views use the same 0358 display texture. Only the
// face is a movie surface. The fascia and three backdrops keep their art.
constexpr uint16_t jart(unsigned id) { return 0x7200+id-0x350; }
constexpr uint16_t januaryPad=0x7210, scaffold=0x7220, backdrop=0x7240, portal=0x7260;
std::array<Part,13> distantSouled{};
std::array<Part,73> closeSouled{};
constexpr Part souledMat[]={{canvasFrame,jart(0x35c)}};
constexpr Part souledOutside[]={{ringside,jart(0x350)},{ringside+1,jart(0x350)}};
void loadSouled(Files& target,Bytes rom) {
    using namespace megamix::revenge;
    for (unsigned n=0x350;n<=0x35e;n+=2) {
        auto p=megamix::revenge::file(rom,n), t=megamix::revenge::file(rom,n+1);
        if ((p.size()!=32 && p.size()!=512) || p.size()!=u16(t,2)*2u ||
            t.size()!=2056 || (t[0]+1)*(t[1]+1)*(p.size()==32?1:2)!=4096)
            throw std::runtime_error("Invalid Souled Out material");
        t[4]=t[5]=2;
        file(target,jart(n))=std::move(p);
        file(target,jart(n)+1)=std::move(t);
    }
    // The stock pad takes a 64x32 image on opaque vinyl.
    auto& ink=file(target,januaryPad);
    ink=file(target,jart(0x35a));
    auto& vinyl=file(target,januaryPad+1);
    vinyl=resize(file(target,jart(0x35b)),64,32);
    for (unsigned y=0;y<32;y++) for (unsigned x=0;x<64;x++)
        setCi4(vinyl,x,y,x<9 || x>54 || y<2 || y>29 ? 15 :
               ci4(file(target,jart(0x35b)),(x-9)*64/46,(y-2)*64/28));
    ink[30]=8; ink[31]=0x45;
    for (unsigned i=1;i<32;i+=2) ink[i]|=1;

    distantSouled.fill({vfile(0x2f4),0});
    for (unsigned i=0;i<8;i++) {
        const unsigned model=u16(rom,0x373fa+2*i), paint=u16(rom,0x37432+2*i);
        if ((model!=0x314 && (model<0x348 || model>0x34e)) || paint<0x352 || paint>0x358)
            throw std::runtime_error("Unexpected Souled Out set");
        const auto key=uint16_t(model==0x314?vfile(0x314):portal+i);
        if (model!=0x314) file(target,key)=convertModel(rom,model,true);
        distantSouled[i]={key,jart(paint)};
    }
    distantSouled[10]={aisle,jart(0x356)};
    distantSouled[11]={wings,jart(0x356)};
    distantSouled[12]={0x581,rail};
    auto bank=megamix::revenge::file(rom,0x42), textures=megamix::revenge::file(rom,0x43);
    auto mark=member(textures,23,24);
    if (mark.size()!=2096 || u32(mark,4)!=0x00400040) throw std::runtime_error("Invalid Souled Out badge");
    file(target,megamix::venue::souledBadge)={mark.begin(),mark.end()};
    for (int i=0;i<=20;i+=2) {
        const auto p=member(textures,i,24),t=member(textures,i+1,24);
        if (p.size()!=32 || u16(t,2)!=16 || t[6]>7 || t[7]>7 || t.size()!=8+(1u<<(t[6]+t[7]))/2)
            throw std::runtime_error("Invalid Souled Out archive");
        file(target,backdrop+i)={p.begin(),p.end()};
        auto& b=file(target,backdrop+i+1);
        b.assign(t.begin(),t.end());
        b[0]=(1<<b[6])-1; b[1]=(1<<b[7])-1;
    }
    closeSouled.fill({vfile(0x2f4),0});
    closeSouled[0]={matchFloor,backdrop};
    closeSouled[1]={approach,backdrop};
    unsigned used=2;
    auto mesh=[&](unsigned n,unsigned color) {
        auto v=member(bank,n,30),f=member(bank,n+1,30);
        if (v.size()%16 || f.size()%4 || v.size()>32*16 || f.size()>32*4)
            throw std::runtime_error("Bad Souled Out mesh");
        Blob b={4,0,0,0,0,3,3,0};
        for (unsigned off=0;off<v.size();off+=16) {
            auto coord=[&](int k){return int(std::lround(.3*int16_t(u16(v,off+k))));};
            int s=int16_t(u16(v,off+8))/32, t=int16_t(u16(v,off+10))/32;
            if (n>=24) { s=std::clamp(s+32,0,255); t=std::clamp(t-129,0,255); }
            else { s-=n==2?257:129; t-=n==2?65:129; }
            vertex(b,coord(0),coord(2),coord(4)+105,s,t,n==16?168:255);
        }
        for (unsigned off=0;off<f.size();off+=4) {
            for (unsigned k=0;k<3;k++) {
                if (f[off+k]>=b[1]) throw std::runtime_error("Invalid Souled Out triangle");
                b.push_back(f[off+k]);
            }
            ++b[2];
        }
        file(target,scaffold+n)=std::move(b);
        closeSouled[used++]={uint16_t(scaffold+n),uint16_t(backdrop+color)};
    };
    mesh(18,16); mesh(20,14); mesh(22,18);
    for (int n:{4,6,8}) mesh(n,12);
    for (int n:{24,26,28}) mesh(n,20);
    mesh(16,10); mesh(2,2);
    // Join the three NW2E screen strips using their outer corners. One
    // continuous UV range prevents a one-frame tear between movie rows.
    Blob face={2,0,2,0,0,3,2,0};
    for (auto [n,i]:std::array<std::pair<int,int>,4>{{{10,0},{10,1},{14,0},{14,1}}}) {
        auto v=member(bank,n,30);
        auto xy=[&](int k){return int(std::lround(.3*int16_t(u16(v,16*i+k))));};
        vertex(face,xy(0),xy(2),105,u16(v,16*i+8)/32>300?63:0,n==10?0:63,255);
    }
    face.insert(face.end(),{0,2,1,0,3,2});
    file(target,scaffold+10)=std::move(face);
    closeSouled[used++]={scaffold+10,jart(0x358)};
    closeSouled[used]={walkRails,rail};
}

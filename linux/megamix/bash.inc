// NW2E event 3. The boardwalk, dunes, parasol and hut are individual
// meshes. The second picture on the four hut panels shares the first
// picture's geometry. Pick one complete picture to avoid coplanar faces.
constexpr uint16_t beachArt(unsigned id) { return 0x7280+id-0x3b8; }
constexpr uint16_t beachPad=0x7290, horizon=0x7292, resort=0x72a0, sand=0x72d0;
std::array<Part,13> distantBash{};
std::array<Part,73> closeBash{};
constexpr Part beachMat[]={{canvasFrame,beachArt(0x3c6)}};

void loadBash(Files& target,Bytes rom) {
    using namespace megamix::revenge;
    auto paint=[&](unsigned id,Bytes p,Bytes t) {
        if ((p.size()!=32 && p.size()!=512) || t.size()<8 || p.size()!=u16(t,2)*2u ||
            t[6]>7 || t[7]>7 || t.size()!=8+(1u<<(t[6]+t[7]))/(p.size()==32 ? 2 : 1))
            throw std::runtime_error("Invalid Bash at the Beach material");
        file(target,id)={p.begin(),p.end()};
        auto& pixels=file(target,id+1);
        pixels.assign(t.begin(),t.end());
        pixels[0]=(1<<pixels[6])-1; pixels[1]=(1<<pixels[7])-1;
    };
    for (unsigned id=0x3b8;id<=0x3c6;id+=2) {
        paint(beachArt(id),megamix::revenge::file(rom,id),megamix::revenge::file(rom,id+1));
        auto& t=file(target,beachArt(id)+1);
        t[4]=t[5]=2;
    }
    // This event supplies its square emblem as a ring texture. Give its
    // graphics to the standard 64x64 PPV card and the padded corner.
    const auto& logo=file(target,beachArt(0x3c5));
    auto& ink=file(target,beachPad);
    ink=file(target,beachArt(0x3c4));
    if (ink.size()!=32 || logo.size()!=2056) throw std::runtime_error("Invalid beach emblem");
    auto& mark=file(target,megamix::venue::bashBadge);
    mark=file(target,megamix::venue::souledBadge);
    std::copy(ink.begin(),ink.end(),mark.begin()+16);
    std::copy(logo.begin()+8,logo.end(),mark.begin()+48);
    auto& padImage=file(target,beachPad+1);
    padImage=resize(logo,64,32);
    for (unsigned y=0;y<32;y++) for (unsigned x=0;x<64;x++)
        setCi4(padImage,x,y,x<10 || x>53 || y<2 || y>29 ? 15 :
               ci4(logo,(x-10)*64/44,(y-2)*64/28));
    ink[30]=8; ink[31]=0x45;
    for (unsigned i=1;i<32;i+=2) ink[i]|=1;

    // Give the glass its own opaque key. The separate sign, ring,
    // apron, event badge and photo textures must never sample a movie.
    constexpr unsigned beachWall=0x729c;
    static_assert(horizon+8<beachWall && beachWall+1<resort);
    file(target,beachWall)=file(target,beachArt(0x3c0));
    file(target,beachWall+1)=file(target,beachArt(0x3c1));
    for (unsigned k=1;k<32;k+=2) file(target,beachWall)[k]|=1;
    distantBash.fill({vfile(0x2f4),0});
    for (unsigned i=0;i<7;i++) {
        const auto id=u16(rom,0x37702+2*i), pal=u16(rom,0x37732+2*i);
        if (id<0x3b0 || id>0x3b6 || pal<0x3b8 || pal>0x3c2 || (pal&1))
            throw std::runtime_error("Unexpected Bash at the Beach set");
        file(target,horizon+i)=convertModel(rom,id,true);
        distantBash[i]={uint16_t(horizon+i),beachArt(pal)};
    }
    // The two stock sand halves cover the rear part of the apron
    // approach already. Extend them to the ring without layering three
    // coplanar floor polygons on top of one another.
    Blob shore={9,0,0,0,0,0,0,0};
    tile(shore,file(target,vfile(0x314)),-55,55,-97,26);
    file(target,horizon+7)=std::move(shore);
    distantBash[10]={horizon+7,beachArt(0x3bc)};
    // Native screen footprint on the slanted face of the distant hut.
    Blob hut={9,0,0,0,0,0,5,0};
    vertex(hut,424,20,808,0,63,255); vertex(hut,240,20,880,63,63,255);
    vertex(hut,250,190,890,63,0,255); vertex(hut,434,190,818,0,0,255);
    hut.insert(hut.end(),{0,1,2,2,3,0}); hut[2]=2;
    file(target,horizon+8)=std::move(hut);
    distantBash[11]={horizon+8,beachWall};
    distantBash[12]={0x581,rail};

    const auto bank=megamix::revenge::file(rom,0x3c), textures=megamix::revenge::file(rom,0x3d);
    for (int i=0;i<48;i+=2) paint(sand+i,member(textures,i,49),member(textures,i+1,49));
    closeBash.fill({vfile(0x2f4),0});
    closeBash[0]={matchFloor,sand+42};
    closeBash[1]={approach,sand+42};
    unsigned used=2;
    auto mesh=[&](unsigned n,unsigned mat) {
        auto v=member(bank,n,50),f=member(bank,n+1,50);
        if (v.size()%16 || f.size()%4 || v.size()>32*16 || f.size()>40*4)
            throw std::runtime_error("Invalid Bash mesh");
        const auto& tex=file(target,sand+mat+1);
        const bool panel=n>=34 && n<=40;
        const bool left=n==34 || n==38, top=n==34 || n==36;
        // Batches in the native scenery engine can hold 32 triangles.
        for (unsigned start=0;start<f.size();start+=128) {
            Blob b={5,0,0,0,0,0,0,0};
            for (unsigned off=0;off<v.size();off+=16) {
                auto coord=[&](int k){return int(std::lround(.3*int16_t(u16(v,off+k))));};
                int s=int16_t(u16(v,off+8))/32-2*(tex[0]+1)-1;
                int t=int16_t(u16(v,off+10))/32-2*(tex[1]+1)-1;
                if (panel) {
                    s=std::min(63,32*(!left+(coord(0)<(left?340:220))));
                    t=std::min(63,32*(!top+(coord(2)<(top?200:70))));
                }
                vertex(b,coord(0),coord(2),coord(4)+(panel?99:105),s,t,255);
            }
            for (unsigned off=start;off<f.size() && off<start+128;off+=4) {
                if (u32(f,off)==0xffffffff) break;
                for (unsigned k=0;k<3;k++) {
                    if (f[off+k]>=b[1]) throw std::runtime_error("Invalid beach triangle");
                    b.push_back(f[off+k]);
                }
                ++b[2];
            }
            if (!b[2]) continue;
            file(target,resort+used)=std::move(b);
            closeBash[used]={uint16_t(resort+used),uint16_t(panel?beachWall:sand+mat)};
            ++used;
        }
    };
    for (unsigned i:{2,4,6,18,20,22,24,14,16,44,46,8,10,12,34,36,38,40,0}) mesh(i,i);
    mesh(48,46);
    // Share the donor boardwalk boundary with both dunes. The rectangular
    // match-room floor under them used to win alternating depth tests.
    // The front edge rounds to -648 on the local six-unit mesh grid.
    mesh(42,42);
    closeBash[0]=closeBash[--used];
    Blob path={9,0,0,0,0,0,248,0};
    strip(path,-150,150,-1770,-650,0,0,172);
    file(target,resort+1)=std::move(path);
    closeBash[1].model=resort+1;
    closeBash[used]={walkRails,rail};
}

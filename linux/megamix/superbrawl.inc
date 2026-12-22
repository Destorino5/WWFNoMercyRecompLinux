// SuperBrawl VIII. All three logos are static signs. The tower sections
// use repeating UVs and the signed local coordinates of the close set.
constexpr uint16_t brawlArt(unsigned id) { return 0x7410+id-0x383; }
constexpr uint16_t brawlPad=0x7420,brawlFar=0x7430,brawlSet=0x7440,brawlPaint=0x7450;
std::array<Part,13> distantBrawl{};
std::array<Part,73> closeBrawl{};
// The second material in the ring list is empty in this arena. Use
// the uninterrupted canvas rather than a mesh with a centre cutout.
constexpr Part brawlMat[]={{vfile(0x2f6),jart(0x35c)}};

void loadBrawl(Files& target,Bytes rom) {
    using namespace megamix::revenge;
    if (u16(rom,0x37568)!=0x35c || u16(rom,0x3756a)!=0)
        throw std::runtime_error("Unexpected SuperBrawl canvas");
    for (unsigned i=0;i<4;++i) if (u16(rom,0x3756c+2*i)!=0x38f)
        throw std::runtime_error("Unexpected SuperBrawl apron");
    auto paint=[&](unsigned id,Bytes pal,Bytes tex,bool repeat) {
        if ((pal.size()!=32 && pal.size()!=512) || tex.size()<8 || pal.size()!=u16(tex,2)*2u ||
            tex[6]>7 || tex[7]>7 || tex.size()!=8+(1u<<(tex[6]+tex[7]))/(pal.size()==32 ? 2 : 1))
            throw std::runtime_error("Invalid SuperBrawl material");
        file(target,id)={pal.begin(),pal.end()};
        auto& data=file(target,id+1);
        data.assign(tex.begin(),tex.end());
        data[0]=(1<<data[6])-1; data[1]=(1<<data[7])-1;
        data[4]=data[5]=repeat?0:2;
    };
    for (unsigned i=0x383;i<=0x38f;i+=2)
        paint(brawlArt(i),megamix::revenge::file(rom,i),megamix::revenge::file(rom,i+1),false);
    const auto bank=megamix::revenge::file(rom,0x44), textures=megamix::revenge::file(rom,0x45);
    for (unsigned i=0;i<10;i+=2) paint(brawlPaint+i,member(textures,i,11),member(textures,i+1,11),i==2 || i==8);
    const auto badge=member(textures,10,11);
    if (badge.size()!=2096 || u32(badge,0)!=0x54455800 || u32(badge,4)!=0x00800020)
        throw std::runtime_error("Invalid SuperBrawl emblem");
    // This event uses a wide TEX header. Centre the complete sign in
    // the square badge expected by the No Mercy matchup card.
    auto& emblem=file(target,megamix::venue::superBadge);
    emblem=file(target,megamix::venue::souledBadge);
    std::copy_n(badge.begin()+16,32,emblem.begin()+16);
    std::fill(emblem.begin()+48,emblem.end(),0xff);
    emblem[47]&=0xfe;
    for (unsigned y=0;y<20;++y) for (unsigned x=0;x<32;++x) {
        const unsigned p=48+64*(y*32/20)+2*x;
        emblem[48+32*(y+22)+x]=(badge[p]&0xf0)|(badge[p+1]>>4);
    }

    auto& ink=file(target,brawlPad);
    ink=file(target,brawlPaint+4);
    const auto& logo=file(target,brawlPaint+5);
    auto& vinyl=file(target,brawlPad+1);
    vinyl=resize(logo,64,32);
    for (unsigned y=0;y<32;++y) for (unsigned x=0;x<64;++x)
        setCi4(vinyl,x,y,x<5 || x>58 || y<7 || y>24 ? 15 : ci4(logo,(x-5)*128/54,(y-7)*32/18));
    ink[30]=8; ink[31]=0x45;
    for (unsigned k=1;k<32;k+=2) ink[k]|=1;

    distantBrawl.fill({vfile(0x2f4),0});
    for (unsigned i=0;i<8;++i) {
        const unsigned id=u16(rom,0x3757e + 2*i), mat=u16(rom,0x375b6+2*i);
        if (id<0x37b || id>0x382 || mat<0x385 || mat>0x38d || !(mat&1))
            throw std::runtime_error("Unexpected SuperBrawl distant set");
        // Revenge 382 is the red carpet on the same plane as the fitted
        // blue deck and aisle. Leave its slot empty, like slot 9. Both
        // floor pieces and the rails retain their shared edges.
        if (id==0x382) {
            if (mat!=0x38d) throw std::runtime_error("Unexpected SuperBrawl carpet");
            continue;
        }
        file(target,brawlFar+i)=convertModel(rom,id,true);
        distantBrawl[i]={uint16_t(brawlFar+i),brawlArt(mat)};
    }
    distantBrawl[8]={vfile(0x314),brawlArt(0x38f)};
    distantBrawl[10]={aisle,brawlArt(0x38f)};
    distantBrawl[11]={wings,brawlArt(0x38f)};
    distantBrawl[12]={0x581,rail};

    closeBrawl.fill({vfile(0x2f4),0});
    closeBrawl[0]={matchFloor,brawlArt(0x38f)};
    closeBrawl[1]={approach,brawlArt(0x38f)};
    unsigned used=2;
    for (unsigned n:{2,4,6,8,10,12,14,16}) {
        auto v=member(bank,n,18),f=member(bank,n+1,18);
        if (v.size()%16 || f.size()%4 || v.size()>32*16 || f.size()>32*4)
            throw std::runtime_error("Invalid SuperBrawl model");
        const unsigned surface=n==6?4:(n==8 || n==10)?6:n>=14?8:2;
        auto& tex=file(target,brawlPaint+surface+1);
        Blob b={5,0,0,0,0,0,0,0};
        for (unsigned p=0;p<v.size();p+=16) {
            auto xyz=[&](int o){return int(std::lround(.3*int16_t(u16(v,p+o))));};
            int s=int(u16(v,p+8))/32-2*(tex[0]+1)-1;
            int t=int(u16(v,p+10))/32-2*(tex[1]+1)-1;
            // Shift the entire strip by three periods. Wrapping negative
            // coordinates per vertex pinches the UVs across a triangle.
            if (surface==2 || surface==8) s+=3*(tex[0]+1);
            int height=xyz(2);
            if (n==2 || n==4) {
                // Fit the uprights to the underside of the crossbar.
                height=height>0 ? 424 : 0;
                t=height ? 0 : 255;
            }
            vertex(b,xyz(0),height,xyz(4)+105,std::clamp(s,0,255),std::clamp(t,0,255),255);
        }
        for (unsigned p=0;p<f.size();p+=4) {
            if (u32(f,p)==0xffffffff) continue;
            for (unsigned j=0;j<3;j++) {
                if (f[p+j]>=b[1]) throw std::runtime_error("Bad SuperBrawl index");
                b.push_back(f[p+j]);
            }
            ++b[2];
        }
        file(target,brawlSet+used)=std::move(b);
        closeBrawl[used]={uint16_t(brawlSet+used),uint16_t(brawlPaint+surface)};
        ++used;
    }
    closeBrawl[used]={walkRails,rail};
}

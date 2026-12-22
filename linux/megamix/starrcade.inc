// The four screens share one 64x64 CI4 material and one decoded frame.
// Positive world X is screen left. Keep the UV split at the same texel on
// both sets, including when a camera cut occurs between two video frames.
constexpr uint16_t starArt(unsigned id) { return 0x7310+id-0x3d0; }
constexpr uint16_t starPad=0x731a, starWall=0x731c, starFar=0x7320, starSet=0x7330, starPaint=0x7360;
std::array<Part,13> distantStar{};
std::array<Part,73> closeStar{};
constexpr Part starMat[]={{canvasFrame,jart(0x35c)}};

void loadStarrcade(Files& target, Bytes rom) {
    using namespace megamix::revenge;
    const auto bank=megamix::revenge::file(rom,0x40), textures=megamix::revenge::file(rom,0x41);
    auto save=[&](unsigned id, Bytes p, Bytes t) {
        if (p.size()!=32 || t.size()<8 || u16(t,2)!=16 || t[6]>7 || t[7]>7 ||
            t.size()!=8+(1u<<(t[6]+t[7]))/2) throw std::runtime_error("Invalid Starrcade material");
        file(target,id)={p.begin(),p.end()};
        auto& data=file(target,id+1);
        data.assign(t.begin(),t.end());
        data[0]=(1<<data[6])-1; data[1]=(1<<data[7])-1;
        data[4]=data[5]=2;
    };
    for (unsigned i=0x3d0;i<=0x3d8;i+=2)
        save(starArt(i),megamix::revenge::file(rom,i),megamix::revenge::file(rom,i+1));
    for (unsigned i=0;i<24;i+=2) save(starPaint+i,member(textures,i,25),member(textures,i+1,25));
    const auto badge=member(textures,24,25);
    if (badge.size()!=2096 || u32(badge,0)!=0x54455800 || u32(badge,4)!=0x00400040)
        throw std::runtime_error("Invalid Starrcade event emblem");
    file(target,megamix::venue::starBadge)={badge.begin(),badge.end()};
    file(target,starWall)=file(target,starArt(0x3d0));
    file(target,starWall+1)=file(target,starArt(0x3d1));
    auto& ink=file(target,starPad);
    ink=file(target,starArt(0x3d0));
    const auto& logo=file(target,starWall+1);
    auto& canvas=file(target,starPad+1);
    canvas=resize(logo,64,32);
    for (unsigned y=0;y<32;++y) for (unsigned x=0;x<64;++x)
        setCi4(canvas,x,y,x<10 || x>53 || y<2 || y>29 ? 15 : ci4(logo,(x-10)*64/44,(y-2)*64/28));
    ink[30]=8; ink[31]=0x45;
    for (int k=1;k<32;k+=2) {
        ink[k]|=1;
        file(target,starWall)[k]|=1;
    }

    distantStar.fill({vfile(0x2f4),0});
    for (unsigned i=0;i<7;++i) {
        const auto id=u16(rom,0x377a6+2*i), mat=u16(rom,0x377de + 2*i);
        if (id<0x3c8 || id>0x3ce || mat<0x3d0 || mat>0x3d6 || (mat&1))
            throw std::runtime_error("Unexpected Starrcade distant set");
        // The Revenge red glints are a separate effect over the tubes.
        // Keep the picture unobstructed during an entrance.
        if ((id==0x3cb || id==0x3cc) && mat==0x3d4) continue;
        auto model=convertModel(rom,id,true);
        if (id==0x3c9 || id==0x3ca) {
            // Two concrete housings, each with an upper and a lower tube.
            // Slice in the local grid so the frames stay aligned at distance.
            const bool left=id==0x3c9;
            Blob pair={9,0,0,0,0,0,5,0};
            for (int row:{0,1}) {
                const int base=pair[1];
                for (auto [col,v]:std::array<std::pair<int,int>,4>{{{0,0},{0,1},{1,1},{1,0}}}) {
                    int outer=left?!col:col;
                    vertex(pair,(left?1:-1)*(outer?480:254),278-row*118-v*112,
                           outer?830:920,std::min(63,32*(!left+col)),std::min(63,32*(row+v)),255);
                }
                for (int k:{0,1,2,2,3,0}) pair.push_back(base+k);
                pair[2]+=2;
            }
            model=std::move(pair);
        }
        file(target,starFar+i)=std::move(model);
        distantStar[i]={uint16_t(starFar+i),uint16_t(mat==0x3d2 ? starWall : starArt(mat))};
    }
    distantStar[7]={vfile(0x314),starPaint};
    distantStar[10]={aisle,starPaint};
    distantStar[11]={wings,starPaint};
    distantStar[12]={0x581,rail};

    closeStar.fill({vfile(0x2f4),0});
    closeStar[0]={matchFloor,starPaint};
    closeStar[1]={approach,starPaint};
    unsigned used=2;
    auto add=[&](Blob b,unsigned mat) {
        if (!b[2] || b[2]>32 || used>=starPaint-starSet) throw std::runtime_error("Invalid Starrcade batch");
        file(target,starSet+used)=std::move(b);
        closeStar[used]={uint16_t(starSet+used),uint16_t(mat)};
        ++used;
    };
    auto mesh=[&](unsigned n,int side=0) {
        const auto v=member(bank,n,26),f=member(bank,n+1,26);
        if (v.size()%16 || f.size()%4 || v.size()>34*16 || f.size()>38*4)
            throw std::runtime_error("Invalid Starrcade model");
        const bool screen=n==14 || n==16;
        const unsigned surface=n>=18 ? n-2 : n;
        const auto& tex=file(target,starPaint+surface+1);
        // The top rim has 37 faces followed by a fresh three-vertex cache.
        for (unsigned first=0;first<f.size()/4;) {
            const unsigned end=std::min<unsigned>(f.size()/4,n==18 && first<37?std::min(37u,first+32):first+32);
            unsigned offset=n==18 && first==37?31:0;
            Blob b={5,0,0,0,0,0,0,0};
            std::array<int,34> indices;
            indices.fill(-1);
            Blob triangles;
            for (;first<end;first++) {
                if (u32(f,first*4)==0xffffffff) continue;
                for (unsigned k=0;k<3;++k) {
                    unsigned index=offset+f[first*4+(screen && side>0?2-k:k)];
                    if (index>=v.size()/16) throw std::runtime_error("Bad Starrcade index");
                    if (indices[index]<0) {
                        const unsigned p=16*index;
                        auto xy=[&](int o){return int(std::lround(.3*int16_t(u16(v,p+o))));};
                        int x=xy(0),y=xy(2),z=xy(4);
                        int s=int(u16(v,p+8))/32-2*(tex[0]+1)-1;
                        int t=int(u16(v,p+10))/32-2*(tex[1]+1)-1;
                        if (screen) {
                            const bool outer=x<-540;
                            x=side*std::abs(x);
                            s=std::min(63,32*((side<0)+(side>0?!outer:outer)));
                            t=std::min(63,32*((n==16)+(y<(n==16?80:250))));
                        } else if (side) x+=side*450;
                        if (n==18) s=(s+64)%64;
                        indices[index]=b[1];
                        vertex(b,x,y,z+105,std::clamp(s,0,255),std::clamp(t,0,255),255);
                    }
                    triangles.push_back(indices[index]);
                }
                ++b[2];
            }
            b.insert(b.end(),triangles.begin(),triangles.end());
            add(std::move(b),screen?starWall:starPaint+surface);
        }
    };
    for (unsigned n:{12,10,8,2,4,6,24}) mesh(n);
    for (int sign:{-1,1}) for (unsigned n:{18,20,22,14,16}) mesh(n,sign);
    closeStar[used]={walkRails,rail};
}

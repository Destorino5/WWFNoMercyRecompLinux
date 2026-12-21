// NW2E event 4. Keep the actor/contact geometry, the native 13-object
// distant list and the 73-object close list. The stage archive is a set
// of vertex and triangle banks with local index resets, not a display list.
constexpr uint16_t hall=0x7150, mausoleum=0x7170, graveyard=0x7190;
constexpr uint16_t haunt=0x71b0, shroud=0x71d0;
constexpr uint16_t art(unsigned id) { return haunt+id-0x39a; }
std::array<Part,13> distantHavoc{};
std::array<Part,73> closeHavoc{};
constexpr Part havocMat[]={{vfile(0x2f6),art(0x3ac)}};
constexpr Part havocOutside[]={{ringside,art(0x39a)},{ringside+1,art(0x39a)}};

// Revenge gives this canvas a second decal draw. Rev 1 has a single
// canvas slot. Merge both CI4 layers at the original 220/560 width,
// retaining the skirt draw count that the corner lighting pass needs.
void havocCanvas(Files& target) {
    const auto& emblem=file(target,art(0x3aa)+1);
    auto& canvas=file(target,art(0x3ac)+1);
    const auto gray=file(target,art(0x3ac));
    auto& pal=file(target,art(0x3ac));
    pal=file(target,art(0x3aa));
    if (canvas.size()!=2056 || emblem.size()!=2056 || canvas[0]!=63 || emblem[0]!=63)
        throw std::runtime_error("Havoc canvas layout");
    // Reuse four unused or near-duplicate ink colours for the canvas.
    constexpr unsigned ink[]={4,5,8,15}, levels[]={1,2,5,7};
    constexpr unsigned shade[]={4,4,5,4,4,8,8,15,15,0};
    for (unsigned i=0;i<4;++i) {
        pal[2*ink[i]]=gray[2*levels[i]];
        pal[2*ink[i]+1]=gray[2*levels[i]+1];
    }
    for (int y=0;y<64;++y) for (int x=0;x<64;++x) {
        unsigned g=ci4(canvas,x,y);
        if (g>=std::size(shade)) throw std::runtime_error("Havoc canvas index");
        unsigned c=shade[g];
        if (x>=19 && x<45 && y>=19 && y<45) {
            // Keep fine strokes by choosing the most frequent covered
            // ink within each footprint. Paper uses the mat underneath.
            unsigned votes[16]={}, hits=0, best=0;
            for (int j=0;j<3;++j) for (int i=0;i<3;++i) {
                unsigned v=ci4(emblem,(3*(x-19)+i)*64/78,(3*(y-19)+j)*64/78);
                if (!v) continue;
                if (v==8) v=7;
                if (v==11) v=10;
                ++hits;
                if (++votes[v]>votes[best]) best=v;
            }
            if (hits>=4) c=best;
        }
        setCi4(canvas,x,y,c);
    }
}
void loadHavoc(Files& target,Bytes rom) {
    using namespace megamix::revenge;
    using namespace megamix::venue;
    auto donor=[&](unsigned id) { return megamix::revenge::file(rom,id); };
    for (unsigned n=0x39a;n<0x3b0;n+=2) {
        auto p=donor(n), t=donor(n+1);
        if (p.size()!=32 || t.size()<8 || u16(t,2)!=16 || t.size()!=8u+(t[0]+1)*(t[1]+1)/2)
            throw std::runtime_error("Invalid Havoc material");
        t[4]=t[5]=2;
        file(target,art(n))=std::move(p);
        file(target,art(n)+1)=std::move(t);
    }
    havocCanvas(target);
    for (unsigned i=0;i<10;++i) {
        const unsigned model=u16(rom,0x3763a+2*i), paint=u16(rom,0x37676+2*i);
        if ((model!=0x314 && (model<0x391 || model>0x399)) || paint<0x39c || paint>0x3a8)
            throw std::runtime_error("Unexpected Havoc set");
        const auto key=uint16_t(model==0x314?vfile(0x314):hall+i);
        if (model!=0x314) file(target,key)=convertModel(rom,model,true);
        distantHavoc[i]={key,art(paint)};
    }
    distantHavoc[10]={aisle,art(0x3a4)};
    distantHavoc[11]={wings,art(0x3a4)};
    distantHavoc[12]={0x581,rail};
    file(target,shroud)=file(target,art(0x39e));
    file(target,shroud+1)=file(target,art(0x39f));
    // Replace the preview, PPV badge, ringside and close-up in one
    // transaction. Every texture cache key is disjoint from Nitro's.
    file(target,havocLabel)=donor(0x92);
    const auto bank=donor(0x46), tiles=donor(0x47);
    const auto mark=member(tiles,22,23);
    if (mark.size()!=2096 || u32(mark,4)!=0x00400040 || file(target,havocLabel).size()!=2096)
        throw std::runtime_error("Unexpected Havoc emblem");
    file(target,havocBadge)={mark.begin(),mark.end()};
    for (unsigned n=0;n<22;n+=2) {
        auto p=member(tiles,n,23), t=member(tiles,n+1,23);
        if (p.size()!=u16(t,2)*2u || t.size()!=2056 || t[6]!=6 || t[7]!=(p.size()==32?6:5))
            throw std::runtime_error("Invalid Havoc texture");
        file(target,mausoleum+n)={p.begin(),p.end()};
        auto& tex=file(target,mausoleum+n+1);
        tex.assign(t.begin(),t.end());
        tex[0]=63;
        tex[1]=(1u<<tex[7])-1;
    }

    closeHavoc.fill({vfile(0x2f4),0});
    unsigned used=2;
    // Source pieces such as the two grave markers are instanced. Bake
    // their transforms once. Split large faces at the RSP cache boundary.
    auto piece=[&](unsigned id,unsigned paint,int x,int z,int y=0,
                   unsigned start=0,unsigned nv=0,unsigned face=0,unsigned nf=0) {
        const auto v=member(bank,id,32), f=member(bank,id+1,32);
        if (!nv) nv=v.size()/16;
        if (!nf) nf=f.size()/4;
        if (nv>32 || nf>34 || start+nv>v.size()/16 || face+nf>f.size()/4 || used>=32)
            throw std::runtime_error("Invalid Havoc batch");
        auto position=[&](unsigned i,unsigned axis) {
            return int(std::lround(.3*int16_t(u16(v,(start+i)*16+2*axis))))+
                   (axis==0?x:axis==1?y:z);
        };
        const int scale=id==0?4:2;
        Blob m={uint8_t(scale-1),0,0,0,0,0,0,0};
        for (unsigned a=0;a<3;++a) {
            int lo=position(0,a), hi=lo;
            for (unsigned i=1;i<nv;i++) {
                lo=std::min(lo,position(i,a));
                hi=std::max(hi,position(i,a));
            }
            m[4+a]=uint8_t(std::lround(double(hi+lo)/(32*scale)));
        }
        for (unsigned i=0;i<nv;i++) {
            const unsigned at=16*(start+i);
            const int u=int(u16(v,at+8)/32)-(id==22?124:129);
            const int t=int(u16(v,at+10)/32)-(id==24||!id?65:129);
            const auto light=(id==2||id==4||id==18||id==20||id==22||id==26)
                ?std::clamp(166+(int8_t(v[at+13])-int8_t(v[at+14]))/2,77,255):255;
            vertex(m,position(i,0),position(i,1),position(i,2),u,t,light);
        }
        for (unsigned i=0;i<nf;i++) {
            for (unsigned a=0;a<3;a++) {
                auto k=f[4*(face+i)+a];
                if (k>=nv) throw std::runtime_error("Bad Havoc stage triangle");
                m.push_back(k);
            }
            ++m[2];
        }
        const auto key=uint16_t(graveyard+used);
        file(target,key)=std::move(m);
        closeHavoc[used++]={key,uint16_t(mausoleum+paint)};
    };
    // Keep the mask behind room 10's playable plane and both graves
    // outside the walkable aisle. The overhead WCW letters share the
    // centreline of the face. The two facades leave an exit either side.
    piece(8,8,0,105);
    piece(14,10,0,105); piece(16,12,0,105);
    piece(6,6,0,60);
    for (int side:{-1,1}) {
        int x=side*470;
        piece(18,16,x,75,0,0,28,0,24);
        piece(18,16,x,75,0,0,28,24,17);
        for (unsigned post:{20,22}) {
            piece(post,18,x,75,0,0,31,0,post==20?32:31);
            piece(post,18,x,75,0,31,27,post==20?32:31,post==20?28:29);
        }
        piece(24,14,x,75);
        piece(26,16,x,75);
        piece(side<0?2:4,side<0?2:4,side*316,-178);
        piece(side<0?4:2,side<0?4:2,side*403,-368);
        piece(side<0?30:28,20,side*89,189);
    }
    // Keep the donor floor emblem in front of the mask, separate from
    // the aisle. The small elevation prevents z fighting at long range.
    piece(0,0,0,107,2);
    closeHavoc[0]={matchFloor,art(0x3a4)};
    closeHavoc[1]={approach,art(0x3a4)};
    closeHavoc[used]={walkRails,rail};
}

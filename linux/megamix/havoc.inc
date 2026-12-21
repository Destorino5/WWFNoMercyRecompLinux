// NW2E event 4. Keep the actor/contact geometry, the native 13-object
// distant list and the 73-object close list. The stage archive is a set
// of vertex and triangle banks with local index resets, not a display list.
constexpr uint16_t hall=0x7150, mausoleum=0x7170, graveyard=0x7190;
constexpr uint16_t haunt=0x71b0, shroud=0x71d0, canvasFrame=0x71d2;
constexpr uint16_t art(unsigned id) { return haunt+id-0x39a; }
std::array<Part,13> distantHavoc{};
std::array<Part,73> closeHavoc{};
constexpr Part havocMat[]={{canvasFrame,art(0x3ac)}};
constexpr Part havocOutside[]={{ringside,art(0x39a)},{ringside+1,art(0x39a)}};

// Use a separate decal as in Revenge. The second (unused) face of
// the first apron pair gives it a native arena draw without increasing
// the eight-entry batch or perturbing the corner lighting table.
void havocCanvas(Files& target) {
    const auto& emblem=file(target,art(0x3aa)+1);
    if (emblem.size()!=2056 || emblem[0]!=63 || emblem[1]!=63)
        throw std::runtime_error("Havoc canvas layout");
    // Share the exact boundary. Some camera passes draw the apron
    // group before the mat with depth disabled, so omit the central
    // two triangles instead of stacking transparent coplanar surfaces.
    Blob weave={9,0,0,0,0,0,0,0};
    constexpr int pos[]={-280,-110,110,280},uv[]={0,19,44,63};
    for (int row=0;row<4;row++) for (int col=0;col<4;col++)
        vertex(weave,pos[col],90,-pos[row],uv[col],uv[row],255);
    for (int row=0;row<3;row++) for (int col=0;col<3;col++) {
        if (row==1 && col==1) continue;
        for (int i:{0,1,5,5,4,0}) weave.push_back(row*4+col+i);
        weave[2]+=2;
    }
    file(target,canvasFrame)=std::move(weave);
    Blob print={9,0,2,0,0,0,0,0};
    vertex(print,-110,90, 110, 0, 0,255);
    vertex(print, 110,90, 110,63, 0,255);
    vertex(print, 110,90,-110,63,63,255);
    vertex(print,-110,90,-110, 0,63,255);
    print.insert(print.end(),{0,1,2,2,3,0});
    file(target,vfile(0x2f7))=std::move(print);
}

// The stage sign is transparent. Give the four corners their own
// opaque vinyl surround, with a rolled edge and a highlight on top.
// Never change the shared sign on the set or in the preview.
void havocPads(Files& target) {
    auto& ink=file(target,shroud);
    auto& padFace=file(target,shroud+1);
    ink=file(target,art(0x39e));
    const auto& sign=file(target,art(0x39f));
    if (sign[0]!=63 || sign[1]!=31) throw std::runtime_error("Havoc pad dimensions");
    padFace=sign;
    constexpr unsigned swatch[]={15,11,6,4,0};
    constexpr unsigned vinyl[]={0x0845,0x1087,0x18cb,0x210d,0x39d3};
    for (int i=0;i<5;i++) {
        ink[2*swatch[i]]=vinyl[i]>>8;
        ink[2*swatch[i]+1]=uint8_t(vinyl[i]);
    }
    for (int y=0;y<32;y++) for (int x=0;x<64;x++) {
        int edge=std::min({x,63-x,y,31-y});
        int shade=y<4 ? 4 : y<11 ? 3 : y<27 ? 2 : 1;
        int c=swatch[edge<2 ? edge : shade];
        if (x>=4 && x<60 && y>=3 && y<29) {
            int k=ci4(sign,(x-4)*64/56,(y-3)*32/26);
            if (k!=15) c=k==4?5:k==6?7:k==11?12:k;
        }
        setCi4(padFace,x,y,c);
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
    havocPads(target);
    // Replace the preview, PPV badge, ringside and close-up in one
    // transaction. Every texture cache key is disjoint from Nitro's.
    const auto bank=donor(0x46), tiles=donor(0x47);
    const auto mark=member(tiles,22,23);
    if (mark.size()!=2096 || u32(mark,4)!=0x00400040)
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

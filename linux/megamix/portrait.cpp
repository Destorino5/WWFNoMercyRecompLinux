// Encode an optional local headshot for the original US Rev 1 portrait
// cache. Game art is loaded locally, never baked into the executable.
#include "roster.h"
#include "display.h"
#include "revenge_files.h"
#include <cmath>
#include "../../lib/rt64/src/contrib/stb/stb_image.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <vector>

namespace megamix::roster {
namespace {
constexpr unsigned side=64, colors=15, header=16, palette=32;
std::array<uint8_t,header+palette+side*side/2> texture{};
constexpr const char* alternate[]{"mortis","juventud-unmasked","sting-crow","sting-three"};
constexpr unsigned total=std::size(imports)+std::size(alternate);
static_assert(total<=128);
std::array<decltype(texture),total> portraits{};
std::array<bool,total> loaded{};

struct Color {
    int r{},g{},b{};
    void add(Color p) { r+=p.r; g+=p.g; b+=p.b; }
    Color mean(int n) const { return {r/n,g/n,b/n}; }
    int luma() const { return r*3+g*6+b; }
    int distance(Color p) const {
        return (r-p.r)*(r-p.r)+(g-p.g)*(g-p.g)+(b-p.b)*(b-p.b);
    }
};

bool encode(const uint8_t* src, unsigned w, unsigned h) {
    if (!src || !w || !h || w>4096 || h>4096) return false;
    std::array<Color,side*side> pixels{};
    std::array<unsigned,side*side> indices{};
    std::vector<Color> samples;
    // Average only covered samples. Index 15 is the transparent background.
    for (unsigned y=0;y<side;y++) for (unsigned x=0;x<side;x++) {
        unsigned i=y*side+x, n=0, covered=0;
        const auto x0=x*w/side, y0=y*h/side;
        for (unsigned v=y0;v<std::max(y0+1,(y+1)*h/side);v++)
            for (unsigned u=x0;u<std::max(x0+1,(x+1)*w/side);u++) {
                const auto p=src+4*(v*w+u);
                n++;
                if (p[3]<128) continue;
                pixels[i].add({p[0],p[1],p[2]});
                covered++;
            }
        if (covered*2<n) { indices[i]=colors; continue; }
        pixels[i]=pixels[i].mean(covered);
        samples.push_back(pixels[i]);
    }
    if (samples.empty()) return false;
    std::sort(samples.begin(),samples.end(),[](Color a,Color b){return a.luma()>b.luma();});
    std::array<Color,colors> centers{};
    for (unsigned i=0;i<colors;i++) centers[i]=samples[(2*i+1)*samples.size()/(colors*2)];
    for (int pass=0;pass<12;pass++) {
        std::array<Color,colors> sums{};
        std::array<unsigned,colors> hits{};
        for (unsigned i=0;i<pixels.size();i++) {
            auto& best=indices[i];
            if (best==colors) continue;
            for (unsigned k=0;k<colors;k++)
                if (pixels[i].distance(centers[k])<pixels[i].distance(centers[best])) best=k;
            sums[best].add(pixels[i]);
            hits[best]++;
        }
        for (unsigned i=0;i<colors;i++) if (hits[i]) centers[i]=sums[i].mean(hits[i]);
    }
    texture={'T','E','X',0,0,side,0,side,4,2,0,16};
    for (unsigned i=0;i<colors;i++) {
        const auto c=centers[i];
        const unsigned rgba=((c.r>>3)<<11)|((c.g>>3)<<6)|((c.b>>3)<<1)|1;
        texture[header+2*i]=rgba>>8;
        texture[header+2*i+1]=rgba&255;
    }
    for (unsigned i=0;i<indices.size();i+=2)
        texture[header+palette+i/2]=(indices[i]<<4)|indices[i+1];
    return true;
}
// Draw a cutout with the actual Type 1 face, skull and hair. Keep the
// regular 15-colour menu palette and alpha edge. A local headshot wins.
bool headshot(std::span<const uint8_t> rom,unsigned source) {
    using namespace revenge;
    constexpr int size=192;
    std::vector<uint8_t> pixels(size*size*4);
    std::vector<float> depth(size*size,-100.f);
    auto ptr=[&](unsigned p) {
        const auto value=u32(rom,p);
        if (value<0x80000400 || value>=0x80040000) throw std::runtime_error("Invalid NW2E head");
        return value-0x80000000+0xc00;
    };
    const auto group=ptr(0x33744+4*(source>>8));
    const auto head=ptr(ptr(group+4*((source&255)-1)));
    struct Vertex { float x,y,z,s,t; };
    for (unsigned part:{0u,2u,1u}) {
        if (part==2 && !u16(rom,head+4) && !u32(rom,head+14)) continue;
        auto m=file(rom,u16(rom,head+2*part));
        auto pal=file(rom,u16(rom,head+6+4*part));
        auto tex=file(rom,u16(rom,head+8+4*part));
        const int width=tex.at(0)+1, height=tex.at(1)+1;
        const bool ci8=u16(tex,2)==256;
        std::vector<Vertex> points;
        for (int j=0;j<(m.at(1)&127);j++) {
            int at=8+8*j;
            auto axis=[&](int k) { return float(int8_t(m.at(at+k))+16*int8_t(m.at(4+k))); };
            float x=axis(0), y=axis(1), z=axis(2);
            points.push_back({96+6.3f*(.99f*x+.145f*z-1),6.35f*(90-y),
                              .99f*z-.145f*x,float(m.at(at+3)),float(m.at(at+4))});
        }
        for (unsigned j=0;j<m[2];j++) {
            unsigned k=8+points.size()*8+3*j;
            auto a=points.at(m.at(k)), b=points.at(m.at(k+1)), c=points.at(m.at(k+2));
            float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if (std::abs(area)<.01f) continue;
            int top=std::max(0,int(std::min({a.y,b.y,c.y})));
            int left=std::max(0,int(std::min({a.x,b.x,c.x})));
            for (int y=top;y<size && y<=std::max({a.y,b.y,c.y});y++)
                for (int x=left;x<size && x<=std::max({a.x,b.x,c.x});x++) {
                    float v=((x-a.x)*(c.y-a.y)-(y-a.y)*(c.x-a.x))/area;
                    float w=((b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x))/area;
                    float u=1-v-w;
                    if (u<-.0001f || v<-.0001f || w<-.0001f) continue;
                    int i=y*size+x;
                    float z=u*a.z+v*b.z+w*c.z;
                    if (z<depth[i]) continue;
                    int s=int(u*a.s+v*b.s+w*c.s+.5f);
                    int t=int(u*a.t+v*b.t+w*c.t+.5f);
                    int p=(t%height)*width+s%width;
                    auto index=ci8?tex.at(8+p):((tex.at(8+p/2)>>(p%2?0:4))&15);
                    auto rgba=u16(pal,2*index);
                    if (!(rgba&1)) continue;
                    depth[i]=z;
                    for (int ch=0;ch<3;++ch)
                        pixels[4*i+ch]=uint8_t(((rgba>>(11-ch*5))&31)*255/31);
                    pixels[4*i+3]=255;
                }
        }
    }
    return encode(pixels.data(),size,size);
}

}
void loadPortrait(std::span<const uint8_t> rom) {
    for (unsigned i=0;i<loaded.size();++i) {
        int w=0,h=0;
        const std::string path="assets/megamix/"+std::string(i<std::size(imports) ? imports[i].slug : alternate[i-std::size(imports)])+".png";
        loaded[i]=false;
        if (stbi_info(path.c_str(),&w,&h,nullptr) && w>0 && h>0 && w<=4096 && h<=4096) {
            auto p=stbi_load(path.c_str(),&w,&h,nullptr,4);
            loaded[i]=encode(p,w,h);
            stbi_image_free(p);
        }
        if (!loaded[i] && i<std::size(imports) && !rom.empty()) loaded[i]=headshot(rom,imports[i].source);
        const auto& pic=display::portrait;
        if (!i && !loaded[i] && pic.rgba.size()==4u*pic.width*pic.height)
            loaded[i]=encode(reinterpret_cast<const uint8_t*>(pic.rgba.data()),pic.width,pic.height);
        if (loaded[i]) portraits[i]=texture;
    }
}
}
extern "C" uint32_t nm_roster_portrait(uint32_t id,uint32_t type,uint32_t original) {
    using namespace megamix::roster;
    if (!imported(id)) return original;
    const auto fighter=resolve(id);
    unsigned slot=edition(id);
    if (mortis(id,type)) slot=std::size(imports);
    if (fighter==megamix::Wrestler::Juvi && !(type&1)) slot=std::size(imports)+1;
    if (fighter==megamix::Wrestler::Sting && (type&3))
        slot=std::size(imports)+(type&1 ? 2 : 3);
    if (loaded[slot]) return portraitFile+slot;
    return loaded[edition(id)] ? portraitFile+edition(id) : original;
}
extern "C" int nm_roster_file(uint8_t* ram,uint32_t desc,uint32_t id,uint32_t dest) {
    using namespace megamix::roster;
    constexpr uint32_t length=texture.size();
    const auto slot=id-portraitFile;
    if (slot>=loaded.size() || !loaded[slot] || desc<0x80000400 || desc>0x80800000-16 ||
        (dest && (dest<0x80000400 || dest>0x80800000-length))) return 0;
    const uint32_t fields[]={0,length,length,0};
    std::memcpy(ram+(desc&0x7fffff),fields,sizeof(fields));
    if (dest) for (unsigned i=0;i<length;i++) ram[((dest&0x7fffff)+i)^3]=portraits[slot][i];
    return 1;
}

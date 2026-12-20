// Encode an optional local headshot for the original US Rev 1 portrait
// cache. Game art is loaded locally, never baked into the executable.
#include "roster.h"
#include "display.h"
#include "../../lib/rt64/src/contrib/stb/stb_image.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <vector>

namespace megamix::roster {
namespace {
constexpr unsigned side=64, colors=15, header=16, palette=32;
std::array<uint8_t,header+palette+side*side/2> texture{};
bool loaded=false;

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
}
void loadPortrait() {
    int w=0,h=0;
    const char* path="assets/megamix/ddp.png";
    loaded=false;
    if (stbi_info(path,&w,&h,nullptr) && w>0 && h>0 && w<=4096 && h<=4096) {
        auto p=stbi_load(path,&w,&h,nullptr,4);
        loaded=encode(p,w,h);
        stbi_image_free(p);
    }
    const auto& pic=display::portrait;
    if (!loaded && pic.rgba.size()==4u*pic.width*pic.height)
        loaded=encode(reinterpret_cast<const uint8_t*>(pic.rgba.data()),pic.width,pic.height);
}
}
extern "C" uint32_t nm_roster_portrait(uint32_t id,uint32_t original) {
    using namespace megamix::roster;
    return loaded && imported(id) ? portraitFile : original;
}
extern "C" int nm_roster_file(uint8_t* ram,uint32_t desc,uint32_t id,uint32_t dest) {
    using namespace megamix::roster;
    constexpr uint32_t length=texture.size();
    if (!loaded || id!=portraitFile || desc<0x80000400 || desc>0x80800000-16 ||
        (dest && (dest<0x80000400 || dest>0x80800000-length))) return 0;
    const uint32_t fields[]={0,length,length,0};
    std::memcpy(ram+(desc&0x7fffff),fields,sizeof(fields));
    if (dest) for (unsigned i=0;i<length;i++) ram[((dest&0x7fffff)+i)^3]=texture[i];
    return 1;
}

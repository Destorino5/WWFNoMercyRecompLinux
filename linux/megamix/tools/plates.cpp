// Build local AKI CI4 textures from the six user-supplied broadcast samples.
// Run from the extracted WCW Arena Graphics directory. Pass the output
// directory and the directory of 512x384 empty stage captures (slug.jpg).
// No example wrestler's letters or background footage go into the label area.
#define STB_IMAGE_IMPLEMENTATION
#include "../../../lib/rt64/src/contrib/stb/stb_image.h"
#include "../venue.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
struct Sample {
    const char* name;
    int w,h;
};
constexpr Sample source[]{
    {"Nitro Matchup Screen.png",788,173}, {"Halloween Havoc.png",924,166},
    {"Souled Out Nameplate.png",930,254}, {"Bash At The Beach Nameplate.png",886,163},
    {"Starrcade.png",945,163}, {"Superbrawl.png",917,168}
};
static_assert(std::size(source)==megamix::venue::eventCount);
struct Color {
    int r=0,g=0,b=0;
    int dist(Color a) const {
        return (r-a.r)*(r-a.r)+2*(g-a.g)*(g-a.g)+(b-a.b)*(b-a.b);
    }
    void add(Color a) { r+=a.r;g+=a.g;b+=a.b; }
    Color div(int n) const { return {r/n,g/n,b/n}; }
};
struct Pixel { Color rgb; bool visible=false; };
int reflect(int x,int w) { return std::min(x%(2*w),2*w-1-x%(2*w)); }

// The transparent edges follow the original bugs and side ornaments.
// Repeat clean sections of each broadcast strip under the dynamic name.
Pixel sample(int event,const unsigned char* image,int u,int v) {
    int x=u*source[event].w/1024,y=v*source[event].h/256;
    int level=100;
    switch (event) {
    case 0: // Nitro. Keep the steel header, light edge and copper grain.
        x=u*744/1024;
        if (x<152) {
            if (x<8 || y<11 || (y>148 && (y>164 || x<44 || x>113))) return {};
        } else if (y<25 || y>=149) return {};
        if (x>=223 && x<685 && y>=58) x=184+reflect(x-223,39);
        if (x>=153 && y>58) level=73;
        break;
    case 1: // Halloween Havoc. Mask the bat wings above the torn banner.
        if (x<7 || x>913 || y>155) return {};
        if (y<39 && (x<96 || x>377 || y<8 || (x>187 && x<271 && y<17))) return {};
        if (y>119 && x>458 && x<474) x=485;
        if (x>447 && x<741 && y>48 && y<125) x=741+reflect(x-448,116);
        if (x>=400) level=78;
        break;
    case 2: // Souled Out. Burnt paper, including the uneven top edge.
        y=v*224/256;
        x=u*863/1024;
        if (x<292) {
            if (y<((x>=131 && x<251)?30:std::min(53,16+x/6))) return {};
        } else {
            if (y<77+int(4*std::sin(x*.08)+3*std::sin(x*.13)) || y>221) return {};
            if (x>=342 && x<846 && y>95) x=306+reflect(x-342,35);
            level=64;
        }
        break;
    case 3: // Bash. Narrow side slats taper at the far edge.
        if (y<29 && (y<7 || x<77 || x>226 || (x>112 && x<195 && y<23))) return {};
        if (y>133 && (y>151 || x<78 || x>227 || (x>123 && x<187))) return {};
        if (x>864-(y-29)/4) return {};
        if (x>267 && x<475) x=475+reflect(x-268,201);
        break;
    case 4:
        if (x<14 || x>938 || y<7) return {};
        if (x>259 && x<868) x=870+reflect(x-260,65);
        break;
    case 5: // SuperBrawl has no side logo. Preserve its burgundy field.
        x=u<512 ? reflect(u,137) : 916-reflect(1023-u,135);
        break;
    }
    const auto p=image+4*(y*source[event].w+x);
    return {{p[0]*level/100,p[1]*level/100,p[2]*level/100},true};
}

// For the recording supplied with Test 12.6 use the settled frame 3.25s
// into the clip, cropped to 960x220 at (160,440). The bat stays intact.
// Sample clean vertical runs either side of the guest's lettering and
// interpolate a straight strip so no shake or name survives the conversion.
Pixel settledHavoc(const unsigned char* image,int u,int v) {
    const int x=32+u*900/1024, y=20+v*184/256;
    auto pixel=[&](int a,int b)->Color {
        const auto p=image+4*(960*b+a);
        return {p[0],p[1],p[2]};
    };
    constexpr int top=65,bottom=183;
    auto cut=[](int x) {
        constexpr int edge[][2]={{103,66},{116,49},{126,35},{141,31},{153,32},{184,46},
            {203,47},{205,61},{214,60},{226,41},{264,35},{302,35},{315,42},{323,39},
            {367,32},{389,36},{400,48},{413,66}};
        for (unsigned i=1;i<std::size(edge);i++) if (x>=edge[i-1][0] && x<=edge[i][0]) {
            auto a=edge[i-1], b=edge[i];
            return a[1]+(b[1]-a[1])*(x-a[0])/(b[0]-a[0]);
        }
        return 66;
    };
    if (y<top) return y>=cut(x) ? Pixel{pixel(x,y),true} : Pixel{};
    if (y>=bottom)
        return std::abs(x-260)<(197-y)*3 ? Pixel{pixel(x,y),true} : Pixel{};
    if (x<37 || x>=925 || (y<top+4 && (x<104 || x>412)) || y>=bottom-6)
        return {{7,6,19},true};
    auto band=[&](int col) {
        Color sum;
        for (int i=-7;i<=7;i++) sum.add(pixel(col+i,y));
        return sum.div(15);
    };
    const Color left=band(68), mid=band(445), right=band(848);
    auto mix=[](Color a,Color b,int weight) {
        const int n=std::clamp(weight,0,100);
        return Color{(a.r*(100-n)+b.r*n)/100,(a.g*(100-n)+b.g*n)/100,(a.b*(100-n)+b.b*n)/100};
    };
    // Taper the bright section behind the typography. Keep the original
    // torn lower keyline inside the level outer silhouette.
    Color field=x<445 ? mix(left,mid,(x-68)*100/377) : mix(mid,right,(x-445)*100/403);
    field=mix(field,{10,10,28},std::min(22,(x-365)/4));
    const int bat=std::min({x-90,439-x,158-std::abs(x-259)-(y-113)*2});
    return {mix(field,pixel(x,y),bat*5),true};
}

void writeTiles(std::ostream& out,int event,const unsigned char* image,bool settled=false) {
    std::array<Pixel,64*256> pixels;
    for (int y=0;y<64;y++) for (int x=0;x<256;x++) {
        Color sum;
        int n=0;
        for (int j=0;j<4;j++) for (int i=0;i<4;i++) {
            auto p=settled ? settledHavoc(image,4*x+i,4*y+j) : sample(event,image,4*x+i,4*y+j);
            if (p.visible) { sum.add(p.rgb); ++n; }
        }
        if (n>=8) pixels[y*256+x]={sum.div(n),true};
    }
    // One palette per tile, transparent index 15. Pick farthest samples
    // first so that small white lettering survives next to dark steel.
    for (int tile=0;tile<4;tile++) {
        std::array<uint8_t,2096> tex{'T','E','X',0,0,64,0,64,4,2,0,16};
        std::vector<Color> samples;
        for (int y=0;y<64;y++) for (int x=0;x<64;x++) {
            auto p=pixels[y*256+x+64*tile];
            if (p.visible) samples.push_back(p.rgb);
        }
        std::array<Color,15> palette{};
        auto near=[&](Color c,int n) {
            int best=0;
            for (int k=1;k<n;k++) if (c.dist(palette[k])<c.dist(palette[best])) best=k;
            return best;
        };
        for (int n=1;n<15;n++) {
            int error=-1;
            for (auto p:samples) {
                int d=p.dist(palette[near(p,n)]);
                if (d>error) { error=d; palette[n]=p; }
            }
        }
        for (int iter=0;iter<9;iter++) {
            std::array<int,15> count{};
            std::array<Color,15> sum{};
            for (auto p:samples) {
                auto k=near(p,15);
                sum[k].add(p); ++count[k];
            }
            for (int k=0;k<15;k++) if (count[k]) palette[k]=sum[k].div(count[k]);
        }
        for (int k=0;k<15;k++) {
            auto c=palette[k];
            unsigned v=((c.r>>3)<<11)|((c.g>>3)<<6)|((c.b>>3)<<1)|1;
            tex[16+k*2]=v>>8;
            tex[17+k*2]=v&255;
        }
        for (int y=0;y<64;y++) for (int x=0;x<64;x++) {
            auto p=pixels[y*256+x+64*tile];
            int k=p.visible?near(p.rgb,15):15;
            tex[48+y*32+x/2]|=k<<(x%2?0:4);
        }
        out.write(reinterpret_cast<const char*>(tex.data()),tex.size());
    }
}
// Rev 1 loads one palette with the first of forty 64x30 strips. The
// background fills the same 320x240 grid as RAW. Keep enough contrast for
// the foreground actors and the white letters without changing either.
void stage(std::ostream& out,const unsigned char* image) {
    std::vector<Color> pixels(320*240);
    for (int y=0;y<240;y++) for (int x=0;x<320;x++) {
        Color c;
        for (int j=0;j<8;j++) for (int i=0;i<8;i++) {
            auto p=image+3*((y*8+j)/5*512+(x*8+i)/5);
            c.add({p[0]*3,p[1]*3,p[2]*3});
        }
        pixels[320*y+x]=c.div(256);
    }
    std::array<Color,16> pal{};
    auto nearest=[&](Color p,int n) {
        int k=0;
        for (int i=1;i<n;i++) if (p.dist(pal[i])<p.dist(pal[k])) k=i;
        return k;
    };
    for (int i=1;i<16;i++) {
        int worst=-1;
        for (auto p:pixels) {
            int err=p.dist(pal[nearest(p,i)]);
            if (err>worst) { worst=err; pal[i]=p; }
        }
    }
    for (int i=0;i<12;i++) {
        std::array<Color,16> sums{};
        std::array<int,16> hits{};
        for (auto p:pixels) {
            int k=nearest(p,16);
            sums[k].add(p); hits[k]++;
        }
        for (int k=0;k<16;k++) if (hits[k]) pal[k]=sums[k].div(hits[k]);
    }
    for (auto c:pal) {
        unsigned v=((c.r>>3)<<11)|((c.g>>3)<<6)|((c.b>>3)<<1)|1;
        out.put(char(v>>8)); out.put(char(v));
    }
    for (int row=0;row<8;row++) for (int col=0;col<5;col++)
        for (int y=0;y<30;y++) for (int x=0;x<64;x+=2) {
            int t=320*(row*30+y)+col*64+x;
            out.put(char(nearest(pixels[t],16)*16+nearest(pixels[t+1],16)));
        }
}
}

int main(int argc,char** argv) {
    if (argc==4 && std::string_view(argv[1])=="--havoc-frame") {
        int w,h;
        auto pixels=stbi_load(argv[2],&w,&h,nullptr,4);
        if (!pixels || w!=960 || h!=220) {
            std::fprintf(stderr,"Expected the settled 960x220 crop.\n");
            stbi_image_free(pixels);
            return 1;
        }
        std::ofstream file(argv[3],std::ios::binary);
        writeTiles(file,1,pixels,true);
        stbi_image_free(pixels);
        file.close();
        return file ? 0 : 1;
    }
    if (argc!=3) return 2;
    for (unsigned i=0;i<std::size(source);i++) {
        int w,h;
        auto p=stbi_load(source[i].name,&w,&h,nullptr,4);
        if (!p || w!=source[i].w || h!=source[i].h) {
            std::fprintf(stderr,"Missing or unexpected sample: %s\n",source[i].name);
            stbi_image_free(p);
            return 1;
        }
        std::ofstream out(std::filesystem::path(argv[1])/
            (std::string(megamix::venue::events[i].slug)+".plate"),std::ios::binary);
        writeTiles(out,i,p);
        stbi_image_free(p);
        out.close();
        if (!out) return 1;
        auto slug=std::string(megamix::venue::events[i].slug);
        auto path=std::filesystem::path(argv[2])/(slug+".jpg");
        p=stbi_load(path.c_str(),&w,&h,nullptr,3);
        if (!p || w!=512 || h!=384) {
            std::fprintf(stderr,"Missing or unexpected stage: %s\n",path.c_str());
            stbi_image_free(p);
            return 1;
        }
        std::ofstream bg(std::filesystem::path(argv[1])/(slug+".stage"),std::ios::binary);
        stage(bg,p);
        stbi_image_free(p);
        bg.close();
        if (!bg) return 1;
    }
}

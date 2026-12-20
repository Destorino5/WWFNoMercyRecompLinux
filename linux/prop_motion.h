#pragma once
#include <array>
#include <cmath>

namespace nomercy::prop {
using Matrix = std::array<float, 16>;
struct Sample {
    unsigned parent, geometry, object;
    Matrix world;
};

// A released weapon can rotate on all three axes. Halfway between two
// rigid transforms, the polar factor of the mean rotation is the shortest
// half-turn. Preserve scale and reject changes of model, spawn and warp.
inline bool halfway(const Sample& a, const Sample& b, Matrix& out) {
    if (!a.object || a.object!=b.object || !a.geometry || a.geometry!=b.geometry) return false;
    Matrix m=b.world;
    float scale[3];
    for (unsigned i=0;i<3;++i) {
        float delta=b.world[12+i]-a.world[12+i];
        if (!(std::abs(delta)<=100.f)) return false;
        m[12+i]-=.5f*delta;
        float aa=0,bb=0;
        for (unsigned j=4*i;j<4*i+3;++j) {
            aa+=a.world[j]*a.world[j];
            bb+=b.world[j]*b.world[j];
        }
        if (!(aa>1.e-8f && bb>1.e-8f && aa<1.e6f && bb<1.e6f)) return false;
        const float x=std::sqrt(aa), y=std::sqrt(bb);
        scale[i]=.5f*(x+y);
        for (unsigned j=4*i;j<4*i+3;++j) m[j]=.5f*(a.world[j]/x+b.world[j]/y);
    }
    // Newton's iteration R <- (R + inverse(transpose(R))) / 2.
    // A large rotation or reflection between ticks is a discontinuity.
    for (unsigned pass=0;pass<4;++pass) {
        Matrix cofactor{};
        for (unsigned i=0;i<3;++i) {
            const unsigned u=4*((i+1)%3),v=4*((i+2)%3);
            for (unsigned j=0;j<3;++j) {
                const unsigned k=(j+1)%3,l=(j+2)%3;
                cofactor[4*i+j]=m[u+k]*m[v+l]-m[u+l]*m[v+k];
            }
        }
        const float det=m[0]*cofactor[0]+m[1]*cofactor[1]+m[2]*cofactor[2];
        if (!(det>=.25f && det<=(pass ? 2.f : 1.01f))) return false;
        for (unsigned j=0;j<12;++j) m[j]=.5f*(m[j]+cofactor[j]/det);
    }
    for (unsigned j=0;j<12;++j) m[j]*=scale[j/4];
    out=m;
    return true;
}
}

#pragma once
#include "Drive.h"

namespace bw::road {
// The ribbon still has 32 spans. Spend them on wheel paths and drainage
// instead of spacing samples evenly across featureless parts of the lane.
constexpr double halfSection[]={
    0.,.33,.92,1.28,1.48,1.66,1.86,2.13,2.5,
    2.88,3.14,3.34,3.54,3.87,4.82,5.54,6.
};
constexpr int middle=int(sizeof(halfSection)/sizeof(double))-1;
constexpr int columns=middle*2+1;
constexpr int rows=960,span=120;
static_assert(rows%span==0);
constexpr double offset(int j){
    return j<middle?-halfSection[middle-j]:halfSection[j-middle];
}
struct Surface {
    double u,v;
    std::uint8_t r,g,b,roughness;
};

inline double smooth(double x){
    x=limit(x,0.,1.);
    return x*x*(3.-2.*x);
}

// Coherent, non-repeating variation in world coordinates. All sampling is
// done once at mesh creation, with no material instructions or extra maps.
inline double mottling(double x,double y){
    auto hash=[](int i,int j){
        auto h=std::uint32_t(i)*0xa511e9b3u+std::uint32_t(j)*0x63d83595u;
        h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16;
        return double(h&65535u)/65535.;
    };
    const int i=int(std::floor(x)),j=int(std::floor(y));
    const double a=smooth(x-i),b=smooth(y-j);
    return (1.-b)*((1.-a)*hash(i,j)+a*hash(i+1,j))+
            b*((1.-a)*hash(i,j+1)+a*hash(i+1,j+1));
}

inline Surface sample(double s,double d,Pose p){
    const double x=p.x,y=p.y;
    // Preserve the scan's real-world scale. Bend and offset the tile grid
    // so that successive patches of cracked aggregate don't line up.
    const double u=x*.186+y*.035+.36*mottling(x*.18+7.,y*.18);
    const double v=y*.186-x*.035+.36*mottling(x*.18,y*.18-7.);
    const double wide=mottling(x*.091+2.,y*.091);
    const double grit=mottling(x*.92,y*.92+5.);
    const double damp=mottling(x*.38+11.,y*.38);
    const double lateralDistance=std::abs(d);
    const double drift=(wide-.5)*.25;
    const double trackError=std::abs(lateralDistance-2.5-drift)-.84;
    const double track=std::exp(-trackError*trackError*17.);
    const double gutter=smooth((lateralDistance-4.85)/1.12);
    // A darker, burnished strip develops in each wheel path. Brake dust
    // builds up on the approach to the crossing, on the correct side only.
    const double approach=(d>0?89.-s:s-95.);
    const double braking=smooth(approach/2.)*smooth((19.-approach)/14.);
    const double wear=track*(.68+.26*wide+.30*braking);
    // Higher aggregate dries first. Retain isolated darker pools at the
    // gutters and in the worn ruts, without making the entire street glossy.
    const double water=smooth((.56*damp+.29*wide+.15*grit+.29*gutter+.07*track-.43)/.39);
    const double dust=(1.-water)*gutter;
    const double value=(.87+.21*wide+.11*grit)*(1.-.235*wear-.315*water+.12*dust);
    auto byte=[](double level){return std::uint8_t(limit(level+.5,0.,255.));};
    // M_Roadbed adds 34% of the scanned roughness to vertex alpha.
    return {u,v,byte((17.5+1.4*dust)*value),byte((18.3+.7*dust)*value),
            byte(19.3*value),byte(153.+11.*grit-34.*wear-81.*water)};
}
}

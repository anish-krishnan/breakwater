#pragma once
#include "OnFoot.h"

// Editor replay. Feed angular drag deltas to the ordinary orbit rig.
// The simulation decides where we land, how far we travel and whether
// we are near enough to return through the driver's door.
namespace bw::walkthrough {
constexpr Pose start={36.,2.5,0.};
constexpr int warmup=34, frames=348, end=warmup+frames;
inline double curve(double x){
    x=limit(x,0.,1.);
    return x*x*(3.-2.*x);
}
inline double panCar(int frame){
    const int i=frame-warmup;
    return 2.56*(curve((i-6.)/55.)-curve((i-7.)/55.));
}
inline FootInput controls(int frame,bool& toggle){
    const int i=frame-warmup;
    toggle=i==73 || i==324;
    const double delta=curve((i-170.)/59.)-curve((i-171.)/59.);
    const bool walk=(i>=82 && i<160) || (i>=235 && i<313);
    const bool run=(i>=115 && i<145) || (i>=245 && i<275);
    return {walk?1.:0.,0.,-pi*delta,0.,run};
}
}

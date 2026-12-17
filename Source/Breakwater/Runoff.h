#pragma once
#include "RoadDetail.h"

namespace bw::runoff {
constexpr int count=128;
constexpr double spacing=length/count;
constexpr double repeat=length/16.;

using circuit::station;
using circuit::unwrap;

// A periodic height field in road coordinates. Broad depressions, rutting
// and coarse stones have different wavelengths. The shader shifts the water
// level using local drainage and the original, nonperiodic wear survey.
struct Bed { double level,dirt,ripple; };
inline Bed survey(double s,double d){
    auto noise=[&](int periods,double width,double shift){
        const double u=s*periods/repeat;
        const double i=std::floor(u),t=road::smooth(u-i);
        auto cell=[&](int k){
            return road::mottling((k%periods+periods)%periods+shift,d/width+shift);
        };
        return (1-t)*cell(int(i))+t*cell(int(i)+1);
    };
    const double low=noise(13,1.08,11),ridge=noise(43,.38,89),grain=noise(198,.114,231);
    const double grit=noise(611,.043,63);
    const double edge=road::smooth((std::abs(d)-4.52)/1.18);
    const double track=std::abs(std::abs(d)-2.5+.19*(noise(5,4.,74)-.5))-.84;
    const double rut=std::exp(-track*track*17.);
    const double strip=noise(9,.054,255);
    const double polish=rut*(.6+.4*strip);
    const double level=.45*low+.255*ridge+.15*grain+.08*grit+.065*strip+.188*edge+.087*polish;
    const double dirt=.43*ridge+.22*grain+.18*strip+.17*grit+edge*.12-polish*.23;
    return {level,dirt,noise(92,.32,407)};
}
}

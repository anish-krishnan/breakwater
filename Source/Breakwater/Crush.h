#pragma once
#include "Street.h"
namespace bw {
// Rest space in metres. The same continuous field bends the paint, lamps,
// glazing and scars so their seams stay together across material sections.
inline V crush(V p,const double d[4],const PanelDamage* map=nullptr){
    auto ramp=[](double a){a=limit(a,0.,1.);return a*a*(3.-2.*a);};
    auto level=[&](int panel){
        return map?map->sample(panel,panel<2?p.y:p.x,d[panel]):d[panel];
    };
    const double f=ramp((p.x-1.42)/1.05)*level(0);
    const double b=ramp((-p.x-1.38)/.91)*level(1);
    const double door=ramp((std::abs(p.y)-.56)/.39)*ramp((1.67-std::abs(p.x))/1.1)
        *ramp((1.32-p.z)/.44)*ramp((p.z-.12)/.35)*level(p.y<0?2:3);
    if(f+b+door<=0.)return p;
    const double pleat=std::sin(17.*p.z+4.3*p.y-3.7*p.x);
    const double nose=(f+b)*(.82+.16*std::sin(p.y*4.8)+.1*pleat);
    p.x+=(b-f)*(.27+.09*std::sin(p.y*4.8)+.045*pleat);
    p.y+=(p.y<0?1.:-1.)*door*(.167+.037*pleat)+nose*.033;
    p.z+=nose*(.05+.076*std::cos(13.*p.x+2.3*p.y))+.023*door*pleat;
    return p;
}
}

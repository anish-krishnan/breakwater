#pragma once
#include "Walkthrough.h"

// Three independent starts. All movement and action outcomes after each
// cut use the same clock, collision and interaction checks as manual play.
namespace bw::encounterRun {
constexpr int frames=396;
struct Controls {
    bool vehicle=false,talk=false,punch=false;
    Input drive{};
    FootInput foot{};
};
inline bool cut(int frame){return frame==0 || frame==136 || frame==300;}
inline void stage(Drive& d,int frame){
    d.reset();
    d.crowdEnabled=true;
    if(frame==0)d.car={3.98,5.54,pi};
    if(frame==300){
        d.car={36.,5.49,0.};
        d.cars[0].pose={36.,2.5,0.};
        d.cars[0].velocity={};
    }
}
inline Controls controls(int frame){
    Controls c;
    c.vehicle=frame==14 || frame==141 || frame==239 || frame==300 || frame==339;
    c.talk=frame==44;
    c.punch=frame==96;
    auto pan=[frame](int first,int count){
        const double u=double(frame-first)/count;
        return walkthrough::curve(u)-walkthrough::curve(u-1./count);
    };
    c.foot.yawDelta=.35*pan(16,21)-.50*pan(141,6)-.86*pan(213,19)-1.21*pan(301,22);
    c.foot.pitchDelta=-.17*pan(52,30)-.21*pan(210,20)-.16*pan(306,22);
    if(frame>=147 && frame<213)c.foot.forward=1.,c.foot.sprint=true;
    if((frame>=249 && frame<300) || frame>=349)c.drive.pedal=1.;
    return c;
}
}

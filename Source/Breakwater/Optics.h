#pragma once
#include "SolarVisibility.h"

namespace bw {
// Exposure responds to the part of the solar disc visible through the
// static skyline. A separate time constant keeps brief palm shadows from
// forcing a visible step in exposure. Blur is expressed in 30 Hz shutters.
struct Optics {
    V previous, direction;
    float sun=0, speed=0, bloom=.26f, shutter=0, compensation=0;
    bool ready=false;
    static float ease(float a){
        const float t=std::clamp(a,0.f,1.f);
        return t*t*(3.f-2.f*t);
    }
    bool step(V eye,V forward,float fov,float velocity,bool driving,float visible,float dt,bool cut,bool sf=false){
        const auto delta=eye-previous;
        cut|=!ready || SolarVisibility::project(delta,delta)>36.f ||
            SolarVisibility::project(direction,forward)<.68f;
        ready=true;
        previous=eye;
        direction=forward;
        const float alignment=SolarVisibility::project(forward,SolarVisibility::axis(sf));
        const float edge=std::cos(std::clamp(fov,30.f,110.f)*float(pi/360.));
        const float glow=visible*ease((alignment-edge+.05f)/(.99f-edge+.05f));
        auto approach=[&](float& a,float target,float response){
            a+=(target-a)*(cut?1.f:1.f-std::exp(-std::clamp(dt,0.f,.10f)/response));
        };
        approach(sun,glow,glow>sun?.24f:.095f);
        approach(speed,driving?ease((std::abs(velocity)-4.f)/24.f):0.f,.17f);
        bloom=.255f+.155f*sun;
        compensation=-.18f*sun;
        shutter=driving && !cut?.285f*speed:0;
        return cut;
    }
};
}

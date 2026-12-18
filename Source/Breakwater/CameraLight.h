#pragma once
#include "AzurePlan.h"
#include <algorithm>

namespace bw {
// Meter the indirect field at the camera and along its viewing direction.
// Fixed bias outdoors keeps the sun and reflections from pumping exposure.
// A smooth threshold inside the hotel gives the dark adaptation a head start.
struct CameraLight {
    float bias=-.24f;
    static float smooth(float x){
        x=std::clamp(x,0.f,1.f);
        return x*x*(3.f-2.f*x);
    }
    float step(double x,double y,float eye,float ahead,bool portrait,float dt,bool cut=false,bool wharf=false){
        const float indoor=wharf?0.f:smooth(float((3.7-std::abs(x-azure::x))/1.25))*
                           smooth(float((-y-9.)/4.))*smooth(float((y+20.)/2.));
        const float shade=smooth((.84f-(.4f*eye+.6f*ahead))/.4f);
        // The Wharf only exposes public outdoor viewpoints. Keep the
        // Harbor lobby at these same coordinates out of its light meter.
        const float target=(portrait?.19f:wharf?-.21f:-.24f)+(wharf?.245f:.18f)*shade+.58f*indoor;
        // Recover faster when stepping into the sun.
        const float tau=target>bias?.52f:.21f;
        const float weight=cut?1.f:1.f-std::exp(-std::clamp(dt,0.f,.1f)/tau);
        bias=cut?target:bias+weight*(target-bias);
        return bias;
    }
};
}

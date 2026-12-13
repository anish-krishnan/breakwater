#pragma once
#include "Drive.h"

namespace bw {
// One rear-brake pulse per firm brake application. An extended stop falls
// back onto both axles. Re-arm only after the driver lifts the brake.
struct CornerBrake {
    double elapsed=0.,steerSign=0.;
    bool armed=true;
    static constexpr double minSpeed=9.,minSteer=.43,minBrake=.62;
    bool ready(double speed,double steer)const{
        return armed && speed>=minSpeed && std::abs(steer)>=minSteer;
    }
    Input apply(Input raw,double speed,double dt){
        const double brake=-raw.pedal;
        if(armed && brake>=minBrake){
            armed=false;
            if(speed>=minSpeed && std::abs(raw.steer)>=minSteer){
                elapsed=0.;
                steerSign=std::copysign(1.,raw.steer);
            }
        }
        if(speed<5.5 || raw.steer*steerSign<.16 || elapsed>=.48 ||
           (elapsed>=.22 && brake<.28))steerSign=0.;
        if(steerSign){
            // Preserve front lateral grip during turn-in. The vehicle model
            // handles rear lockup, weight transfer and recovery at 120 Hz.
            const double amount=limit((.48-elapsed)/.12,0.,1.);
            raw.handbrake=std::max(raw.handbrake,amount);
            if(brake>0.)raw.pedal*=1.-.56*amount;
            elapsed+=limit(dt,0.,.25);
        }else if(brake<.24)armed=true;
        return raw;
    }
};

// A drag is an angular displacement, not a rate. Keep the parked view and
// softly restore chase framing once the car has been moving for a moment.
struct CarLook {
    double yaw=0., pitch=-.12, hold=0.;
    bool active=false;
    void update(double dx,double dy,bool held,double speed,double dt){
        if(!std::isfinite(dx+dy+dt))return;
        dt=limit(dt,0.,.25);
        if(dx!=0. || dy!=0.){
            active=true;
            yaw=std::remainder(yaw+dx,2.*pi);
            pitch=limit(pitch+dy,-.92,.085);
            hold=.85;
        }else if(active && !held && std::abs(speed)>1.){
            hold=std::max(0.,hold-dt);
            if(!hold){
                const double decay=std::exp(-4.9*dt);
                yaw*=decay;pitch=(pitch+.12)*decay-.12;
                if(std::abs(yaw)+std::abs(pitch+.12)<.003)*this={};
            }
        }
    }
};
}

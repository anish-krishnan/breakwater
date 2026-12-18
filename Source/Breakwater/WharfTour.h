#pragma once
#include "OnFoot.h"
#include "DrivingControls.h"

namespace bw::wharfTour {
// Deterministic editor acceptance route. No direct writes to transforms,
// steering physics, traffic, camera pose or collision. Use 30 Hz inputs
// against the same fixed 60 Hz steps as the phone.
struct Controls { Input drive{}; FootInput foot{}; bool vehicle=false; };
constexpr int rate=30, frames=rate*42;
constexpr int circuitFrames=121*rate;
inline Controls loop(const Drive& d){
    const auto p=d.car;
    const double s=wharfStation(p.x,p.y);
    const double room=std::max(0.,wharfApproach(s)-4.);
    double target=std::min(10.8,std::sqrt(25.+6.*room));
    const auto stop=wharfSignals::distanceToStop(s,2.36,d.speed,d.time);
    target=std::min(target,std::sqrt(6.*std::max(0.,stop-1.49)));
    for(int i=0;i<d.activeTraffic();i++){
        if(i==5 || wharfSignals::inbound(i))continue;
        const auto q=d.trafficPose(i);
        const double gap=wharfPath::wrap(wharfStation(q.x,q.y)-s,wharfLength);
        if(gap>33.)continue;
        target=std::min(target,std::max(0.,d.trafficSpeed(i)+.59*(gap-8.-.52*d.speed)));
    }
    const double look=limit(d.speed*.51,3.8,6.9);
    auto aim=wharfRoute(s+look,1.39);
    aim.x+=wharfPath::tramShift(aim);
    aim.y-=beachPath::shift(aim);
    const double err=std::remainder(std::atan2(aim.y-p.y,aim.x-p.x)-p.yaw,2*pi);
    const double steer=std::atan2(2.*d.wheelbase*std::sin(err),look)/(.034+.54/(1.+d.speed*d.speed*.01));
    Input in{limit(steer*1.15,-1.,1.),limit((target-d.speed)*.67,-.633,.69)};
    if(target<.12 && std::abs(d.speed)<.45)in={0,0,1};
    return {in,{},false};
}
inline Controls sample(int frame,const Drive& d,const OnFoot& player){
    Controls key;
    if(frame<rate)return key;
    if(!player.active){
        double room=std::max(0.,d.car.x-26.);
        const double target=std::min({11.75,std::sqrt(9.0*room),room*2.1});
        key.drive.pedal=limit((target-d.speed)*.48,-.64,.71);
        if(room<.38){
            key.drive={0,0,1};
            key.vehicle=frame>rate*10 && player.canExit(d);
        }
        return key;
    }
    const auto& p=player.pose;
    const double t=double(frame)/rate;
    const double x=p.x,y=p.y;
    double yaw=pi,pitch=-.045;
    if(t<12.30)yaw=pi;
    else if(x>22.8)key.foot.forward=1.;
    else if(y> -7.72){
        yaw=std::atan2(-8.08-y,22.76-x);
        key.foot.forward=1.;
    }else if(x>-7.58){
        yaw=x>2.?std::atan2(-7.91-y,-11.7-x):std::atan2(-8.405-y,-7.88-x);
        pitch=.023+.16*limit((14.-x)/9.,0.,1.);
        key.foot.forward=1.;
    }else{
        yaw=std::atan2(wharfHelm::center.y-y,wharfHelm::center.x-x)-.035;
        pitch=.281;
    }
    key.foot.yawDelta=limit(std::remainder(yaw-p.yaw,2.*pi)*.134,-.050,.050);
    key.foot.pitchDelta=limit((pitch-player.pitch)*.102,-.016,.016);
    return key;
}
}

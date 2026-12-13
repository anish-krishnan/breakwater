#pragma once
#include "Life.h"
#include "BindPose.h"

namespace bw {
// Customers stay at their own markers. Nearby impacts interrupt conversations
// and each witness orients to the incident rather than mirroring the driver.
struct Witness {
    double amount=0,bearing=0,noticed=-100;
    double previous=-1,turn=0,flinch=0;
    bool turning=false;
    void observe(const Drive& drive,Pose anchor,int style,double facing=0.){
        if(drive.demo || drive.time<previous){ *this={}; return; }
        const double elapsed=previous<0?step:drive.time-previous;
        previous=drive.time;
        const double hold=.72+.16*(style%5);
        const double release=limit(drive.time-noticed-hold,0.,elapsed);
        if(release>0.)amount*=std::exp(-3.45*release);
        if(amount<.001)amount=0.;
        const auto origin=physics::at(anchor);
        auto look=[&](physics::XY point,double range,double urgency){
            const auto d=point-origin;
            const double distance=d.magnitude();
            if(distance>range || distance<.01)return;
            const double strength=urgency*(1.-life::smooth((distance/range-.42)/.58));
            if(strength<=0. || strength<amount*.65)return;
            const double angle=std::remainder(std::atan2(d.y,d.x)-anchor.yaw,2.*pi);
            bearing=limit(angle*life::degrees,-85.,85.);
            amount=std::max(amount,strength);
            noticed=drive.time;
        };
        if(drive.time-drive.incidentTime<.24)look(drive.incident,10.,1.);
        if(style-16==drive.greetedGuest && drive.parked && drive.time-drive.greetingTime<1.55)
            look(physics::at(drive.driver),4.,.76);
        const double speed=std::abs(drive.speed);
        if(speed>3.)look(physics::at(drive.car),6.7,limit((speed-3.)*.06,0.,.76));
        if(drive.impact>0.)look(physics::at(drive.impactPoint),19.,limit(drive.impactSpeed*.14,0.,1.));
        for(const auto& p:drive.people)if(p.contact>.02)look(physics::at(p.pose),17.,1.);
        // Integrate the look separately from lower-rate mesh updates.
        // Faster onset than release, with a physical angular velocity cap.
        const double dt=std::min(.10,elapsed);
        const double target=amount*(bearing-facing);
        const double change=target-turn;
        turning=std::abs(change)>2. || std::abs(amount-flinch)>.06;
        if(!amount && !turning){turn=flinch=0.;return;}
        const double blend=1.-std::exp(-dt*(amount>flinch?12.:7.));
        turn+=limit(change*blend,-dt*250.,dt*250.);
        flinch+=(amount-flinch)*blend;
    }
};

inline Gait personGait(const Drive& drive,int i){
    const auto& p=drive.people[i];
    if(!p.active)return gait(i,drive.time);
    if(i>=16)return gait(i-14,p.strideTime,&p,drive.personGround(i));
    if(!p.standing && !p.conversation && !p.recoil && p.strideTime==p.pathTime && p.brace==0 && p.attention==0 && p.fall==0 &&
       (physics::at(p.pose)-physics::at(stroll(i,p.pathTime))).magnitude()<.001)
        return gait(i,p.pathTime);
    return gait(i,p.strideTime,&p,drive.personGround(i));
}

inline V plantedPalm(const Gait& g){
    const int arm=g.plant>0.?8:7;
    V hand=Wrist(g.plant).point({.005,g.plant>0.?.191:-.191,.816})-bindPoint(arm);
    for(int k=arm;k>=0;k=parentBone(k)){
        const auto& b=g.bones[k];
        const auto rotation=life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*life::roll(b.roll/life::degrees);
        hand=b.offset+rotation.apply(hand);
    }
    return V{g.root.x,g.root.y,g.ground}+life::yaw(g.root.yaw).apply(hand);
}

// World-space sole centre, including braced, seated and returning poses.
inline V personFoot(const Gait& g,int leg){
    V sole{.045,0,-.073};
    for(int k=9+leg;k>=0;k=parentBone(k)){
        const auto& b=g.bones[k];
        const auto rotation=life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*life::roll(b.roll/life::degrees);
        sole=b.offset+rotation.apply(sole);
    }
    return V{g.root.x,g.root.y,g.ground}+life::yaw(g.root.yaw).apply(sole);
}
}

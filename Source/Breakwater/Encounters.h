#pragma once
#include "Orbit.h"

namespace bw {
// Walkers and customers share one target selector. Customer indices start
// after the entire motorist pool so a car swap cannot change a target's ID.
struct Encounters {
    using XY=physics::XY;
    static constexpr int guestBase=Drive::maxPeople;
    static constexpr double greetDuration=1.45;
    enum class Event { None, Hello, Busy, NoListener, Theft, Protest };
    Event event=Event::None;
    double greet=-1.,aim=0.;
    int target=-1,previous=-1,reply=0;

    static XY location(const Drive& d,int who){
        return who>=guestBase?d.guests[who-guestBase]:physics::at(d.personPose(who));
    }
    static int select(const Drive& d,Pose here){
        if(!d.parked || d.demo)return -1;
        const XY origin=physics::at(here),forward=physics::heading(here);
        int best=-1;
        double cost=100.;
        auto consider=[&](int who){
            const XY delta=location(d,who)-origin;
            const double range=delta.magnitude();
            if(range<.01 || range>3.15)return;
            const double dot=delta.dot(forward)/range;
            if(dot<.31)return;
            const double score=range+(1.-dot)*1.45;
            if(score>=cost || !Orbit::clearPath(d,origin,origin+delta))return;
            best=who;
            cost=score;
        };
        for(int i=0;i<d.peopleCount();i++){
            const auto& p=d.people[i];
            if(p.fall>.08 || p.down>0.)continue;
            consider(i);
        }
        for(int i=0;i<int(d.guests.size());i++)consider(guestBase+i);
        return best;
    }
    void vehicle(Drive& d,Pose door,bool theft,bool occupied){
        *this={};
        if(!theft)return;
        d.disturbance(physics::at(door));
        if(occupied)d.leaveVehicle(door);
        event=occupied?Event::Protest:Event::Theft;
    }
    void start(Drive& d,const OnFoot& foot,bool talk){
        event=Event::None;
        if(!foot.active || !d.parked || d.demo || !talk || greet>=0.)return;
        target=select(d,foot.pose);
        aim=foot.pose.yaw;
        if(target>=0){
            const XY v=location(d,target)-physics::at(foot.pose);
            aim=std::atan2(v.y,v.x);
        }
        if(target<0){event=Event::NoListener;return;}
        greet=0.;
        const bool guest=target>=guestBase;
        const bool upset=guest?(d.time-d.incidentTime<4. && (location(d,target)-d.incident).magnitude()<5.):
            (d.people[target].shaken>0. || d.people[target].alarm>.3 || d.people[target].dodge>0.);
        event=upset?Event::Busy:Event::Hello;
        reply=previous==target?(reply+1)%6:target%6;
        previous=target;
        d.greetingTime=d.time;
        d.greetedGuest=guest?target-guestBase:-1;
        if(!guest && !upset)d.people[target].conversation=2.45;
    }
    // Integrate motion and the greeting on the same 60 Hz clock as the crowd.
    // Do not quantize the camera drag or discard taps between steps.
    void tick(Drive& d,OnFoot& foot,Clock& timer,FootInput input,bool talk,double seconds){
        foot.update(d,{0.,0.,input.yawDelta,input.pitchDelta},0.);
        input.yawDelta=input.pitchDelta=0.;
        start(d,foot,talk);
        timer.pending+=limit(seconds,0.,.25);
        bool heel=false;
        while(timer.pending+1.e-10>=step){
            d.update({});
            foot.update(d,input,step);
            heel|=foot.stepped;
            if(greet>=0.){
                greet+=step/greetDuration;
                if(greet>=1.)greet=-1.;
            }
            timer.pending-=step;
        }
        foot.stepped=heel;
    }
};
}

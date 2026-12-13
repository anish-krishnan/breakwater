#pragma once
#include "Orbit.h"

namespace bw {
// Walkers and customers share one target selector. Customer indices start
// after the entire motorist pool so a car swap cannot change a target's ID.
struct Encounters {
    using XY=physics::XY;
    static constexpr int guestBase=Drive::maxPeople;
    static constexpr double punchDuration=.55,greetDuration=1.45;
    enum class Event { None, Swing, Hit, Hello, Busy, NoListener, Theft, Protest };
    Event event=Event::None;
    double punch=-1.,greet=-1.,aim=0.;
    int target=-1,previous=-1,reply=0,contacts=0;
    bool fired=false;

    static XY location(const Drive& d,int who){
        return who>=guestBase?d.guests[who-guestBase]:physics::at(d.personPose(who));
    }
    static int select(const Drive& d,Pose here,bool talk){
        if(!d.parked || d.demo)return -1;
        const XY origin=physics::at(here),forward=physics::heading(here);
        int best=-1;
        double cost=100.;
        auto consider=[&](int who){
            const XY delta=location(d,who)-origin;
            const double range=delta.magnitude();
            if(range<.01 || range>(talk?3.15:1.10))return;
            const double dot=delta.dot(forward)/range;
            if(dot<(talk?.31:.68))return;
            const double score=range+(1.-dot)*(talk?1.45:1.);
            if(score>=cost || !Orbit::clearPath(d,origin,origin+delta))return;
            best=who;
            cost=score;
        };
        for(int i=0;i<d.peopleCount();i++){
            const auto& p=d.people[i];
            if(p.fall>.08 || p.down>0. || p.recoil>0.)continue;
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
    void start(Drive& d,const OnFoot& foot,bool swing,bool talk){
        event=Event::None;
        if(!foot.active || !d.parked || d.demo || (!swing && !talk) || punch>=0.)return;
        if(!swing && greet>=0.)return;
        target=select(d,foot.pose,!swing);
        aim=foot.pose.yaw;
        if(target>=0){
            const XY v=location(d,target)-physics::at(foot.pose);
            aim=std::atan2(v.y,v.x);
        }
        if(swing){
            punch=0.;greet=-1.;fired=false;
            event=Event::Swing;
            return;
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
    // Trigger on crossing the contact pose once, including on a slow
    // frame. A passerby can leave reach during wind-up. Never transfer
    // a committed swing to another person who steps into the picture.
    void advance(Drive& d,const OnFoot& foot,double elapsed){
        if(!foot.active || !d.parked || d.demo){*this={};return;}
        if(greet>=0.){
            greet+=elapsed/greetDuration;
            if(greet>=1.)greet=-1.;
        }
        if(punch<0.)return;
        punch+=elapsed/punchDuration;
        if(!fired && punch>=.40){
            fired=true;
            Pose look=foot.pose;look.yaw=aim;
            if(target>=0 && select(d,look,false)==target){
                const XY point=location(d,target),offset=point-physics::at(look);
                if(offset.dot(physics::heading(look))>.86*offset.magnitude()){
                    ++contacts;
                    event=Event::Hit;
                    d.disturbance(point,target>=guestBase?target-guestBase:-1);
                    if(target<guestBase){
                        auto& p=d.people[target];
                        p.focus=physics::at(look);
                        p.watch=2.;p.alarm=1.;p.recoil=.34;p.conversation=0.;
                        p.evade=offset*(1./offset.magnitude());
                        p.velocity=p.evade*1.9;
                        p.dodge=.23;
                        if(p.shaken>2.){p.down=.84;p.lastBody=-1;}
                        p.shaken=4.;
                    }
                }
            }
        }
        if(punch>=1.)punch=-1.;
    }
    // Integrate motion and strikes on the same 60 Hz clock as the crowd.
    // Do not quantize the camera drag or discard taps between steps.
    void tick(Drive& d,OnFoot& foot,Clock& timer,FootInput input,bool swing,bool talk,double seconds){
        foot.update(d,{0.,0.,input.yawDelta,input.pitchDelta},0.);
        input.yawDelta=input.pitchDelta=0.;
        start(d,foot,swing,talk);
        timer.pending+=limit(seconds,0.,.25);
        bool heel=false;
        while(timer.pending+1.e-10>=step){
            auto move=input;
            if(punch>=0.){move.sprint=false;move.forward*=.35;move.right*=.35;}
            d.update({});
            foot.update(d,move,step);
            heel|=foot.stepped;
            advance(d,foot,step);
            timer.pending-=step;
        }
        foot.stepped=heel;
    }
};
}

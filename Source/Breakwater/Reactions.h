#pragma once
#include "Life.h"
#include "WharfVisitors.h"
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

namespace life {
// Standing patrons use the normal guest registry. The player can address
// them and both the orbit camera and walker respect their footprints.
// Space the pairs around the accessible paths, clear of the table ends,
// shop thresholds, pedestrian tracks and the crossing into the plaza.
inline void wharfPatrons(){
    for(const auto& site:visitors::places)
        addPatron(site.x,site.y,wharfGround(site.x,site.y),site.yaw,site.look);
}

// Conversational gestures are applied only above the hips. Keep the IK
// solution intact, including while a walker turns at the end of a path.
inline void reply(Gait& g,int style,double side,double weight,double beat){
    // Clasped hands and pockets belong to the torso on five of the scans.
    // Let their head and shoulders carry the emphasis. Only the right arm
    // on the articulated scan is completely isolated from its garment.
    g.bones[11].roll-=side*2.2*weight;
    g.bones[11].pitch-=weight*(3.1+1.7*beat);
    g.lookPitch+=weight*(1.5-2.*beat);
    if(walkerLook(style)!=3)return;
    constexpr int arm=1;
    auto& shoulder=g.bones[3+arm];
    auto& elbow=g.bones[7+arm];
    shoulder.pitch+=weight*(14.+11.*beat-shoulder.pitch);
    shoulder.roll+=weight*(-(14.+4.*beat)-shoulder.roll);
    elbow.pitch+=weight*(79.+12.*beat-elbow.pitch);
    elbow.yaw-=13.*weight;
}

inline double pulse(double t,double start,double in,double out,double end){
    return smooth((t-start)/(in-start))*smooth((end-t)/(end-out));
}
inline void companions(Gait& g,const Drive& d,int i){
    const auto& p=d.people[i];
    const int partner=Drive::companion(i);
    if(!d.crowdEnabled || partner<0 || partner>=d.peopleCount())return;
    const auto& other=d.people[partner];
    auto available=[](const Drive::Pedestrian& walker){
        return 1.-smooth(std::max({walker.brace*2.,walker.attention,walker.standing,walker.fall}));
    };
    const auto delta=physics::at(d.personPose(partner))-physics::at(g.root);
    const double side=physics::heading(g.root).cross(delta);
    const double engaged=available(p)*available(other)*smooth((1.78-delta.magnitude())/.62)
                        *smooth((std::abs(side)-.36)/.4);
    if(engaged<=0.)return;
    // Both walkers use the same clock and take turns. A listener answers
    // with two small nods before becoming the next speaker.
    const int leader=std::min(i,partner);
    const double period=leader==4?9.3:leader==5?11.2:8.9+.37*(leader%9);
    const double phase=leader==4?.54:leader==5?3.42:leader*2.399963;
    const double t=std::fmod(d.time+phase+(i>partner?period*.5:0.),period);
    const double speaking=engaged*pulse(t,.08,.52,1.52,2.18);
    const double listen=t-period*.5;
    const double listening=engaged*pulse(listen,.29,.74,1.93,2.64);
    const double glance=speaking+listening;
    const double sign=side>0.?1.:-1.;
    g.attention=std::max(g.attention,glance);
    g.lookYaw+=sign*(34.*speaking+42.*listening);
    g.bones[11].yaw+=sign*9.*glance;
    g.lookPitch-=listening*(8.*pulse(listen,.72,.91,.93,1.16)+4.*pulse(listen,1.19,1.33,1.37,1.58));
    g.speaking=speaking;
    g.socialSmile=.38*speaking+.78*listening;
    const double beat=std::sin(7.9*t+.34*i);
    reply(g,i,sign,speaking*(.78+.13*beat),beat);
}

inline void socialize(Gait& g,const Drive& d,int i){
    companions(g,d,i);
    const auto& p=d.people[i];
    if(p.conversation>0.){
        // The gaze leads the hand. Let the smile linger as the arm falls.
        const double t=2.45-p.conversation;
        const double free=p.standing*(1.-smooth(p.brace*2.))*(1.-p.fall);
        const double response=free*pulse(t,.23,.64,.99,1.47);
        reply(g,Drive::personStyle(i),i%2?1.:-1.,response,std::sin((t-.56)*9.2));
        g.speaking=std::max(g.speaking,response);
        g.socialSmile=std::max(g.socialSmile,free*pulse(t,.08,.53,1.45,2.35));
        g.lookPitch+=3.*free*pulse(t,.49,.72,.85,1.16);
    }
}

// Keep the measured stride and shoe contacts. Some walkers lean into
// their pace or swing one arm less than the other. At a pause, let the
// shoulders settle independently of the now stationary stride clock.
inline void carriage(Gait& g,const Drive::Pedestrian& walker,int id,double time){
    if(id<8 || id>=Drive::walkerTotal || g.plant!=0.)return;
    const double weight=1.-smooth(std::max({walker.fall,2.*walker.brace,g.attention,
                                           walker.conversation*2.,g.socialSmile*2.}));
    if(weight<=0.)return;
    const double quiet=smooth(walker.standing);
    const double ease=std::sin((.59+.04*(id%7))*time+id*2.399963);
    const double emphasis=((id*5)%11-5)*.2;
    const double tilt=weight*(-.73+2.35*emphasis+.52*ease-quiet*.87);
    auto& chest=g.bones[11];
    chest.pitch+=tilt;
    chest.roll+=weight*(.34*((id*7)%9-4)+(.34+quiet*1.65)*ease);
    g.lookPitch+=weight*(.91*((id*5)%7-3)+1.03*ease)-tilt*.73;
    for(int side=0;side<2;side++){
        const double handedness=(side?1.:-1.)*(id%3==1?-1.:1.);
        const double scale=.095*emphasis+.076*handedness-.048;
        auto& arm=g.bones[3+side];
        arm.pitch+=weight*(scale*(arm.pitch+9.)+1.22*handedness)-tilt*.64;
        g.bones[7+side].pitch+=weight*(2.15*handedness-4.16*emphasis+quiet*ease*2.);
    }
}

// The counter separates the two people by 2.37 m. Both look up from
// the till to acknowledge one another before the server answers. The
// lower body stays on the foot targets of the approach and departure.
inline Gait serve(int i,double time){
    const auto visit=Drive::counterVisit(i,time);
    Drive::Pedestrian p;
    p.pose=visit.pose;
    p.standing=p.attention=visit.standing;
    Gait g=gait(i,visit.strideTime,&p,.115);
    const bool server=i%2;
    const double t=visit.phase;
    const double order=pulse(t,.12,.48,1.13,1.67);
    const double answer=pulse(t,1.43,1.89,2.81,3.59);
    const double speak=server?answer:order,listen=server?order:answer;
    const double nod=server?pulse(t,.86,1.13,1.21,1.49):pulse(t,2.61,2.83,2.95,3.27);
    const double idle=smooth(visit.standing);
    const double glance=idle*(1.-speak-.85*listen);
    const double beat=std::sin(7.1*t+.77*i);
    g.lookYaw+=5.*(speak+listen)+(server?-14.:18.)*glance;
    g.lookPitch+=(server?-15.:10.)*glance-7.*nod;
    g.bones[11].pitch-=idle*(1.6+.83*beat)+3.8*nod;
    g.bones[11].roll+=idle*1.7*std::sin(time*1.83+i);
    g.speaking=speak;
    g.socialSmile=.47*speak+.68*listen;
    reply(g,i,server?-1.:1.,speak,beat);
    return g;
}
}

inline Gait personGait(const Drive& drive,int i){
    if(!drive.wharf && Drive::atCounter(i))return life::serve(i,drive.time);
    const auto& p=drive.people[i];
    if(i>=Drive::walkerTotal){
        Gait result=gait(Drive::personStyle(i),p.strideTime,&p,drive.personGround(i));
        life::socialize(result,drive,i);
        return result;
    }
    // Sample the same district and the same personal clock as the simulation.
    // A Wharf walker on the authored track can plant each foot in world space
    // through a turn. During a detour use the reactive local-space IK instead.
    if(drive.wharf){
        const auto path=drive.personRoute(i,p.pathTime);
        const auto offset=physics::at(path)-physics::at(p.pose);
        const bool track=p.strideTime==p.pathTime && !p.standing && !p.brace && !p.fall
            && offset.dot(offset)<1.e-8 && std::abs(std::remainder(p.pose.yaw-path.yaw,2.*pi))<.001;
        auto walker=gait(i,p.strideTime,&p,drive.personGround(i),track);
        if(track){
            const double future=drive.personRoute(i,p.pathTime+.115).yaw;
            walker.turnLead=limit(std::remainder(future-p.pose.yaw,2.*pi)*life::degrees,-15.,15.);
        }
        life::socialize(walker,drive,i);
        life::carriage(walker,p,i,drive.time);
        return walker;
    }
    const bool strolling=!p.active || (!p.standing && !p.conversation &&
        p.strideTime==p.pathTime && p.brace==0 && p.attention==0 && p.fall==0 &&
        (physics::at(p.pose)-physics::at(stroll(i,p.pathTime))).magnitude()<.001);
    Gait g=strolling?gait(i,p.active?p.pathTime:drive.time):gait(i,p.strideTime,&p,drive.personGround(i));
    const double future=drive.personRoute(i,(p.active?p.pathTime:drive.time)+.115).yaw;
    g.turnLead=limit(std::remainder(future-g.root.yaw,2.*pi)*life::degrees,-15.,15.);
    life::socialize(g,drive,i);
    return g;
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

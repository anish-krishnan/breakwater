#pragma once
#include "Drive.h"
#include "AzurePlan.h"

namespace bw {
// Look deltas are radians per frame. Movement is normalized in view space.
struct FootInput {
    double forward=0,right=0,yawDelta=0,pitchDelta=0;
    bool sprint=false;
};

struct OnFoot {
    using XY=physics::XY;
    bool active=false,stepped=false,atWharf=false;
    Pose pose{};
    double eyeZ=1.64,pitch=-.075,roll=0,speed=0;
    XY velocity{};
    double phase=0,floorZ=0,weight=0;
    static constexpr double reach=.30;

    // Closest point on the union of the sidewalk loop, marked passage,
    // timber pier, two dropped curbs and fenced freight yard. Leave a shoulder
    // of clearance on both sides of the rail between the gate openings.
    static XY surface(XY p){
        const double edge=lateral(p.x,p.y);
        XY best=p+physics::normal(p)*(limit(edge,-8.67,8.58)-edge);
        auto box=[&](double x0,double x1,double y0,double y1){
            const XY q{limit(p.x,x0,x1),limit(p.y,y0,y1)};
            if((q-p).dot(q-p)<(best-p).dot(best-p))best=q;
        };
        if(azure::near(p.x,p.y))
            for(auto area:{azure::passage(reach),azure::lobby(reach)})
                box(area.left,area.right,area.back,area.front);
        if(p.y>7.)box(56.23,67.77,7.,37.12);
        if(p.y<-7. && p.y>-93.)box(60.39,64.71,-93.,-7.);
        if(p.y<-107.){
            box(25.32,94.68,-129.67,-109.49);
            for(double x:{40.,80.})box(x-7.51,x+7.51,-110.,-107.);
        }
        return best;
    }
    static double floorAt(XY p,bool wharf=false){
        if(wharf)return wharfGround(p.x,p.y);
        if(p.y<azure::street+.06 && azure::inside(p.x,p.y,0.))return azure::floor;
        if(p.y>9.14)return .075;
        if(p.y<-9.14 && p.y>-90.86 && p.x>60. && p.x<65.)return .114;
        return groundHeight(p.x,p.y);
    }

    // Slide a standing capsule over the nearest face of each oriented
    // vehicle, handling rounded corners without catching on a bumper.
    static XY slide(XY p,const Drive& d,double predict=0.){
        auto circle=[&](XY center,double size){
            XY delta=p-center;
            const double r=size+reach,d2=delta.dot(delta);
            if(d2>=r*r)return;
            p=center+(d2>1.e-12?delta*(r/std::sqrt(d2)):XY{r,0});
        };
        auto vehicle=[&](XY center,Pose car,double l,double w){
            const XY a=p-center;
            if(a.dot(a)>12.)return;
            const XY f=physics::heading(car),r=f.right();
            const double x=a.dot(f),y=a.dot(r);
            constexpr double bevel=.17;
            l-=bevel;w-=bevel;
            if(std::abs(x)<=l && std::abs(y)<=w){
                const double dx=l-std::abs(x),dy=w-std::abs(y);
                const XY n=dx<dy?f*(x<0?-1.:1.):r*(y<0?-1.:1.);
                p=p+n*(std::min(dx,dy)+reach+bevel);
            }else circle(center+f*limit(x,-l,l)+r*limit(y,-w,w),bevel);
        };
        for(int slot=0;slot<=d.activeTraffic();++slot){
            const auto* c=slot?&d.cars[slot-1]:nullptr;
            const auto car=c?c->pose:d.car;
            const XY center=physics::at(car)+(c?c->velocity*predict:XY{});
            // Coupe mirrors and nose overhang its physical contact hull.
            if(!d.vehicleId(slot))vehicle(center+physics::heading(car)*.11,car,2.39,1.16);
            else vehicle(center,car,c?c->lengthRadius:2.30,c?c->widthRadius:1.01);
        }
        for(int i=0;i<d.peopleCount();i++){
            const Pose other=d.personPose(i);
            if(std::abs(p.x-other.x)<1.8 && std::abs(p.y-other.y)<1.8)
                circle(physics::at(other)+d.personVelocity(i)*predict,.275+.22*d.people[i].fall);
        }
        for(int i=0;i<d.propCount;i++){
            const auto& o=d.props[i];
            if(!predict && (std::abs(p.x-o.pose.x)>o.radius+1. || std::abs(p.y-o.pose.y)>o.radius+1.))continue;
            circle(physics::at(o.pose)+XY{o.vx,o.vy}*predict,o.clearance());
        }
        for(const XY guest:d.guests)circle(guest,.31);
        if(d.wharf)return wharfSurface(p);
        circle({-5.5,6.54},.16);
        for(double x:{58.15,65.85})for(double y:{-6.6,6.6})circle({x,y},.18);
        return surface(p);
    }

    // An exit or entry must never take the player through a fence, even
    // when both end points are walkable and close enough to the same door.
    static bool connected(XY a,XY b,bool wharf=false){
        if(!wharf && std::min(a.y,b.y)>-108. && !azure::near(a.x,a.y) && !azure::near(b.x,b.y))return true;
        for(int i=1;i<9;i++){
            const XY p=a+(b-a)*(i/9.);
            const XY delta=(wharf?wharfSurface(p):surface(p))-p;
            if(delta.dot(delta)>1.e-8)return false;
        }
        return true;
    }
    // A door needs a clear landing, including the next half second of
    // traffic. Try the driver's door first, then the passenger's side.
    static bool exitPoint(const Drive& d,Pose& landing){
        if(d.demo || d.parked || std::hypot(d.speed,d.sideways)>=.2 || std::abs(d.yawRate)>.15)return false;
        const XY f=physics::heading(d.car);
        for(double sign:{-1.,1.})for(double offset:{0.,-.64,.64}){
            const XY point=physics::at(d.car)+f.right()*(sign*1.5)+f*offset;
            bool clear=connected(physics::at(d.car),point,d.wharf);
            for(int i=0;i<=6 && clear;i++){
                const XY delta=slide(point,d,i/12.)-point;
                clear=delta.dot(delta)<1.e-9;
            }
            if(clear){
                landing={point.x,point.y,d.car.yaw};
                return true;
            }
        }
        return false;
    }
    bool canExit(const Drive& d)const{
        Pose landing;
        return !active && exitPoint(d,landing);
    }
    int entrySlot(const Drive& d)const{
        if(!active || !d.parked)return -1;
        int best=-1;
        double score=100.;
        for(int slot=0;slot<=d.activeTraffic();++slot){
            if(!d.readyToEnter(slot))continue;
            const Pose car=slot?d.cars[slot-1].pose:d.car;
            const XY offset=physics::at(pose)-physics::at(car),f=physics::heading(car);
            const double x=offset.dot(f),flank=offset.dot(f.right()),y=std::abs(flank);
            if(std::abs(x)>1.6 || y<.95 || y>2.45 || !connected(physics::at(car),physics::at(pose),d.wharf))continue;
            // Prefer the nearest door, breaking close ties by view angle.
            const XY reachDoor=f.right()*std::copysign(1.,flank)-offset;
            const double cost=reachDoor.dot(reachDoor)-.28*reachDoor.dot(physics::heading(pose));
            if(cost>=score)continue;
            bool blocked=false;
            for(int j=0;j<d.propCount;++j){
                const auto& o=d.props[j];
                const XY toProp=physics::at(o.pose)-physics::at(pose);
                const double t=limit(toProp.dot(reachDoor)/std::max(.001,reachDoor.dot(reachDoor)),0.,1.);
                if((toProp-reachDoor*t).magnitude()<o.clearance()+.14){blocked=true;break;}
            }
            if(!blocked){score=cost;best=slot;}
        }
        return best;
    }
    bool canEnter(const Drive& d)const{return entrySlot(d)>=0;}
    bool toggle(Drive& d){
        if(active){
            const int slot=entrySlot(d);
            if(slot<0)return false;
            if(slot)d.exchangeVehicle(slot);
            active=d.parked=false;
            d.driverVelocity={};
            return true;
        }
        Pose landing;
        if(!exitPoint(d,landing))return false;
        *this=OnFoot{};
        active=d.parked=true;
        atWharf=d.wharf;
        pose=d.driver=landing;
        d.driverVelocity={};
        floorZ=floorAt(physics::at(pose),d.wharf);
        eyeZ+=floorZ;
        d.speed=d.sideways=d.yawRate=d.slip=d.acceleration=d.handbrake=d.shift=0.;
        d.rpm=900.;
        return true;
    }
    void update(Drive& d,FootInput in,double seconds){
        stepped=false;
        if(!active)return;
        atWharf=d.wharf;
        if(!d.parked){*this=OnFoot{};return;}
        if(std::isfinite(in.yawDelta))pose.yaw=std::remainder(pose.yaw+in.yawDelta,2*pi);
        if(std::isfinite(in.pitchDelta))pitch=limit(pitch+in.pitchDelta,-1.29,1.21);
        const XY f=physics::heading(pose);
        const auto stick=Drive::bounded({limit(in.forward,-1.,1.),limit(in.right,-1.,1.)},1.);
        const auto target=f*(stick.x*(stick.x<0?1.52:in.sprint?4.35:1.72))+
                          f.right()*(stick.y*(in.sprint?2.90:1.62));
        // The camera follows render ticks, even when the car's fixed-step
        // clock has not advanced. Slice hitches to avoid skipping a post.
        double remaining=limit(seconds,0.,.25);
        while(remaining>1.e-9){
            const double dt=std::min(step,remaining);
            remaining-=dt;
            velocity=velocity+Drive::bounded(target-velocity,(in.sprint?13.:10.)*dt);
            const XY start=physics::at(pose);
            XY p=start+velocity*dt;
            for(int i=0;i<4;i++){
                const XY q=slide(p,d);
                if((q-p).dot(q-p)<1.e-13)break;
                p=q;
            }
            pose.x=p.x;pose.y=p.y;
            // Moving obstacles can push us. Don't feed the correction
            // back into the next step as extra player speed.
            const auto actual=(p-start)*(1./dt);
            velocity=velocity.dot(actual)>0.?Drive::bounded(actual,velocity.magnitude()):XY{};
            speed=velocity.magnitude();
            floorZ+=(floorAt(p,d.wharf)-floorZ)*(1.-std::exp(-17.*dt));
            const double run=limit((speed-1.72)/2.63,0.,1.);
            // Each trough in head height coincides with one footfall.
            // Remember crossings across all substeps for the audio mixer.
            const double next=phase+2*pi*speed*dt/(1.53+1.23*run);
            if((phase<0. && next>=0.) || next>=pi)stepped=true;
            phase=next>=pi?next-2*pi:next;
            weight+=(limit(speed/1.72,0.,1.)+.5*run-weight)*(1.-std::exp(-11.*dt));
            eyeZ=floorZ+1.64-.017*weight*std::cos(2.*phase);
            roll=.004*weight*std::sin(phase);
        }
        d.driver=pose;
        d.driverVelocity=velocity;
    }
};
}

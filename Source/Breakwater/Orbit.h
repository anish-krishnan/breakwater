#pragma once
#include "OnFoot.h"
#include "Street.h"

namespace bw {

// All distances in metres. Positive pitch looks up. A drag specifies the
// world-facing direction of the camera, independent of the actor's facing.
struct OrbitShot {
    V eye;
    double yaw=0.,pitch=0.,fov=75.,arm=0.,shoulder=0.;
    bool showPlayer=false;
};

struct Orbit {
    using XY=physics::XY;

    // The port meshes have no Unreal collision. Trace against their authored
    // envelopes, including the passage, the two freight gates and the pier.
    // This margin also keeps the near plane clear of the handrails.
    static bool open(XY p){
        const double edge=lateral(p.x,p.y);
        if(edge>=-9.04 && edge<=8.82)return true;
        if(azure::near(p.x,p.y) && azure::inside(p.x,p.y,.145))return true;
        if(p.y>8.)return p.x>56.01 && p.x<67.99 && p.y<37.28;
        if(p.y<-108.){
            if(p.y<-109.32)return p.y>-129.79 && p.x>25.21 && p.x<94.79;
            return std::abs(p.x-40.)<7.73 || std::abs(p.x-80.)<7.73;
        }
        return p.x>60.19 && p.x<64.91 && p.y>-92. && p.y<-8.;
    }

private:
    // Sweep the complete pivot-to-lens segment. Clipping only the endpoint
    // lets the camera tunnel through lampposts and narrow shop corners.
    struct Sweep {
        XY origin,delta;
        double z,dz;
        double stop=1.;
        bool wharf=false,tram=false;

        bool clear(double t)const{
            const auto p=origin+delta*t;
            // Check the exact single-precision position ultimately stored in OrbitShot.
            if(wharf)return wharfClear(float(p.x),float(p.y),tram);
            if(!open(p))return false;
            // Clear the entrance lintel, pendant and chandelier at steep pitch.
            if(!azure::near(p.x,p.y))return true;
            const double top=p.y<azure::throat-.12?2.31:p.y<-9.12?1.992:2.75;
            return z+dz*t<top;
        }
        void architecture(){
            const int n=std::max(1,int(std::ceil(delta.magnitude()/.095)));
            for(int i=1;i<=n;++i){
                double b=double(i)/n;
                if(clear(b))continue;
                double a=double(i-1)/n;
                for(int j=0;j<6;++j){
                    const double mid=(a+b)*.5;
                    if(clear(mid))a=mid;
                    else b=mid;
                }
                stop=a;
                return;
            }
        }
        void hit(double a,double b,double top){
            if(a>=stop || b<0.)return;
            a=std::max(0.,a);
            if(z+dz*a>top){
                if(dz>=0.)return;
                a=(top-z)/dz;
            }
            if(a<=b)stop=std::min(stop,a);
        }
        void column(XY p,double r,double top){
            const XY v=origin-p;
            const double rr=r*r,dd=delta.dot(delta);
            const double along=v.dot(delta);
            if(std::abs(v.x)>std::abs(delta.x)*stop+r || std::abs(v.y)>std::abs(delta.y)*stop+r)return;
            if(dd<1.e-10){
                if(v.dot(v)<=rr)hit(0.,stop,top);
                return;
            }
            const double discr=along*along-dd*(v.dot(v)-rr);
            if(discr<0.)return;
            const double root=std::sqrt(discr);
            hit((-along-root)/dd,(-along+root)/dd,top);
        }
        void vehicle(Pose p,double l,double w,double height){
            const XY center=physics::at(p),f=physics::heading(p);
            const XY v=origin-center;
            const double maxRange=delta.magnitude()+l+w;
            if(v.dot(v)>maxRange*maxRange)return;
            double begin=0.,end=stop;
            auto cut=[&](XY axis,double extent){
                const double d=delta.dot(axis),u=v.dot(axis);
                if(std::abs(d)<1.e-8)return std::abs(u)<=extent;
                const double a=(-extent-u)/d,b=(extent-u)/d;
                begin=std::max(begin,std::min(a,b));
                end=std::min(end,std::max(a,b));
                return begin<=end;
            };
            if(cut(f,l) && cut(f.right(),w))hit(begin,end,height);
        }
        double cast(const Drive& world,bool walking){
            wharf=world.wharf;
            tram=!world.demo && !world.race.active;
            architecture();
            // The sports car is low. A shorter upper box lets the camera
            // see over its hood and wing when walking alongside the door.
            if(walking){
                Pose shell=world.car;
                physics::translate(shell,physics::heading(shell)*.11);
                vehicle(shell,2.55,1.27,world.elevation+1.26);
                vehicle(shell,1.36,1.04,world.elevation+(world.tallCar(0)?1.97:world.vehicleId(0)?1.72:1.51));
            }
            for(int i=0;i<world.activeTraffic();++i){
                const auto& c=world.cars[i];
                const Pose p=world.trafficPose(i);
                vehicle(p,c.lengthRadius+.21,c.widthRadius+.17,(wharf?wharfGround(p.x,p.y):groundHeight(p.x,p.y))+1.91);
            }
            for(int i=0;i<world.propCount;++i){
                const auto& o=world.props[i];
                // Separate low cones and benches from tall trees and lamps.
                const bool bench=!o.mass && o.radius==.32;
                const bool bollard=!o.mass && o.radius==.095;
                const double top=o.mass>0.?o.elevation+o.lift+(o.mass<=5.?.91:o.mass>=300.?1.95:1.35):
                                 bench || bollard?1.37:7.;
                column(physics::at(o.pose),o.clearance()+.145,top);
            }
            if(!wharf){
                column({-5.5,6.54},.25,6.1);
                for(double x:{58.15,65.85})for(double y:{-6.6,6.6})column({x,y},.34,7.3);
                for(double x:{31.68,48.32,71.68,88.32})column({x,-108.72},.23,2.04);
            }
            for(const XY p:world.guests)column(p,.42,2.04);
            for(int i=0;i<world.peopleCount();++i){
                const auto p=world.personPose(i);
                column(physics::at(p),.40,2.04-1.06*world.people[i].fall);
            }
            return stop;
        }
    };

    double arm=0.,run=0.,eyeFloor=0.;
    int mode=0;
    OrbitShot frame(const Drive& world,Pose anchor,double floor,double pitch,double lengthM,
                    double offset,double fov,double dt,bool walking){
        const XY origin=physics::at(anchor),forward=physics::heading(anchor);
        // The walking pivot clears the coupe's roof on a level orbit,
        // including the first frame after a driver-side exit.
        const double z=floor+(walking?1.59:1.436);
        // A pitched boom sweeps a sphere: never let the lens pass under
        // the asphalt, curb or pier, even at the upper pitch limit.
        pitch=limit(pitch,-1.26,std::asin((z-.39)/lengthM));
        const XY delta=forward*(-lengthM*std::cos(pitch))+forward.right()*offset;
        const double dz=-lengthM*std::sin(pitch);
        Sweep sweep{origin,delta,z,dz};
        const double allowed=lengthM*sweep.cast(world,walking);
        const int next=walking?1:2;
        // Retract immediately on obstruction. Ease outward after clearing it.
        if(next!=mode || arm>allowed)arm=allowed;
        else arm+=(allowed-arm)*(1.-std::exp(-7.5*dt));
        mode=next;
        // A glancing ray can pass through a narrower chord of a bollard's
        // clearance circle than the sweep spacing. Check the final lens
        // after spring extension and retract inside the last clear point.
        if(world.wharf && !sweep.clear(arm/lengthM)){
            double blocked=arm,freeArm=std::max(0.,arm-.10);
            while(freeArm>0. && !sweep.clear(freeArm/lengthM))
                freeArm=std::max(0.,freeArm-.10);
            for(int j=0;j<9;++j){
                const double mid=(freeArm+blocked)*.5;
                if(sweep.clear(mid/lengthM))freeArm=mid;
                else blocked=mid;
            }
            arm=freeArm;
        }
        const double scale=arm/lengthM,range=arm*std::cos(pitch);
        const XY eye=origin+delta*scale;
        const double shoulder=offset*scale;
        double height=z+dz*scale;
        const bool visible=walking && arm>.49;
        double focus=z;
        if(walking){
            // Frame the torso with room under the feet. As the boom retracts
            // toward the head, transition to a tight shoulder view.
            const double wide=limit((arm-.5)/2.35,0.,1.);
            focus-=.504*wide;
        }else{
            // When pinned against a storefront, look over the roof instead
            // of pushing the camera through the back window.
            const double tight=limit((4.5-arm)/2.4,0.,1.);
            height=std::max(height,floor+.35+2.34*tight);
            focus-=.59*tight;
        }
        const double tilt=visible || !walking ? std::atan2(focus-height,std::max(.06,range)):pitch;
        return {{eye.x,eye.y,height},anchor.yaw,limit(tilt,-1.49,1.25),fov,arm,shoulder,visible};
    }

public:
    // Same spatial bounds as the lens, with a narrower radius and the
    // endpoint person excluded. Ground clutter cannot block a greeting.
    static bool clearPath(const Drive& d,XY origin,XY end){
        Sweep ray{origin,end-origin,1.32,0.};
        ray.wharf=d.wharf;
        ray.tram=!d.demo && !d.race.active;
        ray.architecture();
        for(int i=0;i<=d.activeTraffic();i++){
            const Pose car=i?d.cars[i-1].pose:d.car;
            ray.vehicle(car,d.vehicleId(i)?2.3:2.39,1.04,2.);
        }
        for(int i=0;i<d.propCount;i++){
            const auto& obj=d.props[i];
            if(!obj.mass || obj.halfHeight>.56)ray.column(physics::at(obj.pose),obj.radius+.055,2.);
        }
        if(!d.wharf){
            for(double x:{58.15,65.85})for(double y:{-6.6,6.6})ray.column({x,y},.21,2.);
            ray.column({-5.5,6.54},.21,2.);
        }
        return ray.stop>=.999;
    }
    bool trackingCar()const{return mode==2;}
    // Handheld viewpoint at the walking capsule. Only filter changes in
    // ground height. Head rotation stays one-to-one with the look gesture.
    OrbitShot eyes(const OnFoot& actor,double seconds,double aspect){
        const double dt=limit(seconds,0.,.25);
        if(mode!=3 || std::abs(eyeFloor-actor.floorZ)>.4)eyeFloor=actor.floorZ;
        else eyeFloor+=(actor.floorZ-eyeFloor)*(1.-std::exp(-dt/.089));
        mode=3;
        const auto lateral=physics::heading(actor.pose).right();
        const double sway=.012*actor.weight*std::sin(actor.phase);
        auto at=physics::at(actor.pose)+lateral*sway;
        if(actor.atWharf && !wharfClear(at.x,at.y))at=physics::at(actor.pose);
        const double eye=eyeFloor+1.64+.69*(actor.eyeZ-actor.floorZ-1.64);
        const double fov=73.+6.*limit((aspect-1.62)/.55,0.,1.);
        return {{at.x,at.y,eye},actor.pose.yaw,actor.pitch,fov,0.,0.,false};
    }
    OrbitShot walk(const Drive& d,const OnFoot& actor,double seconds,double aspect=2.18){
        const double dt=limit(seconds,0.,.25);
        const double target=limit((actor.speed-1.72)/2.63,0.,1.);
        if(mode!=1)run=target;
        else run+=(target-run)*(1.-std::exp(-5.3*dt));
        const double distance=3.65+.92*limit(aspect-1.78,0.,.85)+.30*run;
        return frame(d,actor.pose,actor.floorZ,actor.pitch-.023,distance,.55,75.+3.*run,dt,true);
    }
    OrbitShot car(const Drive& d,double yawOffset,double pitch,double seconds){
        Pose anchor=d.car;
        anchor.yaw=std::remainder(anchor.yaw+yawOffset,2.*pi);
        return frame(d,anchor,d.elevation,pitch,7.303,0.,74.+std::min(11.,std::abs(d.speed)*.4),
                     limit(seconds,0.,.25),false);
    }
};
}

#pragma once
#include "RoadTrace.h"
#include "Runoff.h"

namespace bw {
// Coarse CPU estimate of the film used by M_Runoff. Omit the last few
// centimetres of stone grain and sample along the path swept by each tire.
struct TireSpray {
    using XY=physics::XY;
    using Puff=RoadTrace::Puff;
    static constexpr int capacity=72;
    Puff drops[capacity]{};
    struct Contact { XY last; double volume=0; bool valid=false; };
    Contact wheels[Drive::vehicleCount][4]{};
    int emitted=0;
    double clock=-1.;
    std::uint32_t seed=0x3518f4d1;
    double random(){
        seed=seed*1664525u+1013904223u;
        return (seed>>8)/16777216.;
    }
    static double depth(XY point,bool wharf=false){
        if(wharf){
            if(wharfCurb(point.x,point.y)>-.1)return 0.;
            const auto ref=wharfPath::reflection({point.x,point.y,0.});
            const double level=runoff::survey(ref.index*runoff::repeat/7.,ref.across).level;
            return road::smooth((level-.534)/.114);
        }
        const double d=lateral(point.x,point.y);
        if(std::abs(d)>=5.91)return 0;
        const double s=runoff::station(point.x,point.y);
        const auto sample=road::sample(s,d,{point.x,point.y});
        const double wear=sample.roughness/255.+.34*.54;
        return road::smooth((runoff::survey(s,d).level+(.611-wear)*.65-.548)/.114);
    }
    void roll(int slot,Pose pose,double dt,bool wharf=false){
        for(int i=0;i<4;++i){
            auto& w=wheels[slot][i];
            const auto p=Drive::tirePatch(pose,i,wharf).center;
            const auto delta=p-w.last;
            const double distance=delta.magnitude();
            const double speed=dt>0?distance/dt:0.;
            if(!w.valid || speed<4.5 || speed>65 || distance>5.){
                w={p,0,true};
                continue;
            }
            const auto dir=delta*(1./distance);
            const auto sideAxis=physics::heading(pose).right()*(i%2?1.:-1.);
            const int steps=int(std::ceil(distance/.17));
            const double force=limit((speed-4.5)/12.,0.,1.);
            for(int j=0;j<steps;++j){
                const XY at=w.last+delta*((j+.5)/steps);
                const double wet=depth(at,wharf);
                if(wet<.04){w.volume=0;continue;}
                w.volume+=distance/steps*wet*(.9+2.6*force);
                if(w.volume<1.)continue;
                w.volume-=1.;
                // A low mist plume and a smaller, brighter fleck. Both shed
                // momentum in air. The larger droplets follow a falling arc.
                for(int k=0;k<2;++k){
                    auto& a=drops[emitted++%capacity];
                    const XY drift=sideAxis*(.42+random()*(.76+force))+dir*(speed*.12*random());
                    const double size=(k?.014:.255)*(1.+.5*random())*(.65+.61*force);
                    const double strength=(k?.46:.147)*(.4+.6*wet)*(.38+.62*force);
                    a={{at+sideAxis*.117-dir*.094,drift,.064+(wharf?wharfGrade(at.x,at.y):0.),.66+random()*(.41+force),
                        size,random()-.5,pi*random(),0,.24+.18*random(),k?0xe8f1ffu:0x879badU},strength};
                }
            }
            w.last=p;
        }
    }
    void update(const Drive& drive){
        if(clock>drive.time || drive.time-clock>.3)*this=TireSpray{};
        const double dt=clock<0?0.:drive.time-clock;
        if(clock==drive.time)return;
        clock=drive.time;
        for(auto& a:drops)if(a.alive()){
            a.age+=dt;
            a.at=a.at+a.velocity*dt;
            a.velocity=a.velocity*std::exp(-3.1*dt);
            const double g=a.radius<.05?9.81:4.2;
            a.z+=dt*(a.vz-.5*g*dt);
            a.vz-=g*dt;
            if(a.z<(drive.wharf?wharfGround(a.at.x,a.at.y):groundHeight(a.at.x,a.at.y)))a.life=0.;
        }
        roll(0,drive.car,dt,drive.wharf);
        for(int i=0;i<drive.activeTraffic();++i){
            const auto pose=drive.trafficPose(i);
            const auto delta=physics::at(pose)-physics::at(drive.car);
            if(delta.dot(delta)<32*32)roll(i+1,pose,dt,drive.wharf);
            else for(auto& w:wheels[i+1])w={};
        }
    }
};
}

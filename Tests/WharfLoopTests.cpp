#include "WharfTour.h"
#include "Orbit.h"
#include "DrivingControls.h"
#include <cassert>
#include <cstdio>
using namespace bw;

// Free Drive only. The driver can steer and use the pedals. Keep the
// same traffic, damage, signals and constraints as an ordinary session.
int main(){
    Drive d;
    d.wharf=true;d.reset();
    CornerBrake brake;
    Clock timer;
    double total=0.;
    int crossed=0;
    for(int n=0;n<wharfTour::circuitFrames;++n){
        const auto p=d.car;
        const double s=wharfStation(p.x,p.y);
        constexpr double dt=1.f/wharfTour::rate;
        timer.advance(d,brake.apply(wharfTour::loop(d).drive,d.speed,dt),dt);
        const double ds=std::remainder(wharfStation(d.car.x,d.car.y)-s,wharfLength);
        total+=ds;
        for(auto line:wharfSignals::lines){
            double to=std::remainder(line.station-(s+2.36),wharfLength);
            if(to>=0. && to<ds){
                assert(wharfSignals::aspect(d.time,line.across)!=wharfSignals::Stop);
                ++crossed;
            }
        }
        assert(!d.demo && !d.race.active && !d.hits && !d.personHits);
    }
    assert(total>=wharfLength && total<wharfLength+16. && crossed==6);
    std::printf("Wharf free drive completed %.1fm in %.2fs with %d crossings and no impacts\n",total,d.time,crossed);
}

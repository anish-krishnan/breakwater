#include "ReplayStill.h"
#include <cassert>
#include <cstdio>

int main(){
    double previous=21.5,closest=100.;
    for(int stage=11;stage<=18;stage++){
        const auto shot=bw::stills::camera(stage);
        assert(shot.time-previous>.75);
        previous=shot.time;
        // Include the recent temporal history and a late screenshot tick.
        for(int tick=-15;tick<=7;tick++)for(int car=0;car<bw::Drive::trafficCount;car++){
            const auto p=bw::traffic(car,shot.time+tick*bw::step);
            const double gap=std::hypot(shot.car.x-p.x,shot.car.y-p.y);
            assert(gap>5.);
            closest=std::min(closest,gap);
        }
    }
    std::printf("Eight fixed car views with full traffic, minimum centre spacing %.2f m.\n",closest);
}

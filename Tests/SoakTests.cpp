// Deterministic mixed-input play. Keep the scenery registered for the full
// drive so each scenario includes earlier collisions and displaced props.
#include "InteractionRun.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>
#include <cstdint>

using namespace bw;
int main(){
    Drive d;
    registerStreet(d);
    uint32_t state=287495u;
    auto random=[&](){
        state=state*1664525u+1013904223u;
        return state/4294967296.;
    };
    int crashes=0,contacts=0,moved=0,offroad=0;
    double maxSpeed=0.,maxMove=0.,maxWalk=0.;
    constexpr int seconds=100;
    for(int scene=inspection::first;scene<=inspection::last;++scene){
        inspection::start(d,scene);
        Input input{};
        for(int tick=0;tick<60*seconds;tick++){
            if(tick<inspection::duration[scene-inspection::first])
                input=inspection::controls(scene,tick);
            else if(tick%60==0)
                input={2.*random()-1.,random()<.25?-1.:1.,random()<.16?1.:0.};
            else if(std::abs(d.speed)<.02 && tick%45==0)input.pedal=input.pedal<0.?1.:-1.;
            auto old=d.car;
            Pose walkers[Drive::maxPeople];
            for(int i=0;i<d.peopleCount();i++)walkers[i]=d.personPose(i);
            d.update(input);
            assert(std::isfinite(d.car.x+d.car.y+d.car.yaw+d.speed+d.sideways+d.yawRate+d.elevation));
            maxMove=std::max(maxMove,(physics::at(d.car)-physics::at(old)).magnitude());
            maxSpeed=std::max(maxSpeed,std::abs(d.speed));
            if(std::abs(lateral(d.car.x,d.car.y))>6)++offroad;
            for(int i=0;i<d.peopleCount();i++){
                const auto& p=d.people[i];
                assert(std::isfinite(p.pose.x+p.pose.y+p.pose.yaw+p.velocity.x+p.velocity.y));
                assert(p.fall>=0. && p.fall<=1.);
                maxWalk=std::max(maxWalk,(physics::at(p.pose)-physics::at(walkers[i])).magnitude());
            }
            for(const auto& c:d.cars)assert(std::isfinite(c.pose.x+c.pose.y+c.pose.yaw+c.velocity.x+c.velocity.y+c.spin));
            for(int i=0;i<d.propCount;i++){
                const auto& o=d.props[i];
                assert(std::isfinite(o.pose.x+o.pose.y+o.pose.yaw+o.vx+o.vy+o.lift+o.spin));
                if(!o.mass)assert(o.home.x==o.pose.x && o.home.y==o.pose.y);
                assert(o.lift>=0. && o.tilt>=0. && o.tilt<=turn);
            }
            for(const auto& panel:d.damage)for(double dent:panel)assert(dent>=0. && dent<=1.);
        }
        crashes+=d.hits;contacts+=d.personHits;
        for(int i=0;i<d.propCount;i++)
            if((physics::at(d.props[i].pose)-physics::at(d.props[i].home)).magnitude()>.1)++moved;
    }
    std::printf("Mixed play: %d impacts, %d pedestrian contacts, %d displaced objects, %.1f s off road, %.2f m/s peak, %.3f/%.3f m max vehicle/walker step.\n",
        crashes,contacts,moved,offroad*step,maxSpeed,maxMove,maxWalk);
    // Flag multi-metre teleports or energy gain under this fixed input sequence.
    assert(maxSpeed<40. && maxMove<.75 && maxWalk<.6);
    assert(crashes>0 && moved>=8 && offroad>100 && contacts>=1);
}

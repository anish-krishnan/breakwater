#include "WharfTour.h"
#include "Reactions.h"
#include "Encounters.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace bw;

// Start with the film's drive and exit. Continue on foot through the
// plaza or around the two blocks, then drive the same car away. Leave
// traffic and pedestrians active throughout both routes.
static int travel(bool perimeter,bool running){
    Drive d;
    d.wharf=true;d.reset();
    // Mirror the district setup, including customers on benches and
    // at the seafood counter. The Drive owns these collision anchors.
    life::wharfPatrons();
    for(const auto& guest:patrons())d.addGuest(guest.pose);
    patrons().clear();
    assert(d.guests.size()==visitors::count);
    Clock timer;
    CornerBrake brake;
    OnFoot foot;
    Encounters actions;
    Orbit orbit;
    constexpr double dt=1.f/wharfTour::rate;
    int exits=0;
    for(int n=0;n<wharfTour::frames;n++){
        auto c=wharfTour::sample(n,d,foot);
        if(c.vehicle){
            assert(std::abs(d.speed)<.2);
            assert(foot.toggle(d));
            c.foot={};c.drive={};
            ++exits;
        }
        if(foot.active)actions.tick(d,foot,timer,c.foot,false,dt);
        else timer.advance(d,brake.apply(c.drive,d.speed,dt),dt);
        // During the filmed exit an oncoming car passes close to the
        // driver. Keep the walker's collision circle outside each rounded
        // traffic hull, including the front and rear corner bevels.
        if(foot.active){
            // The companion pair at the Jefferson platform formerly
            // occupied the same spot while yielding to the driver.
            const auto a=physics::at(d.personPose(3)),b=physics::at(d.personPose(19));
            if(n>=410 && n<612){
                for(int i=0;i<d.peopleCount();i++)
                    assert((physics::at(d.personPose(i))-physics::at(foot.pose)).magnitude()>1.6);
            }
            if((a-physics::at(foot.pose)).magnitude()<6.)assert((a-b).magnitude()>.60);
            for(int j=0;j<d.activeTraffic();++j){
                const auto p=d.trafficPose(j);
                const auto delta=physics::at(foot.pose)-physics::at(p);
                const auto f=physics::heading(p);
                const double along=std::abs(f.dot(delta))-d.cars[j].lengthRadius+.17;
                const double across=std::abs(f.right().dot(delta))-d.cars[j].widthRadius+.17;
                const double gap=std::hypot(std::max(0.,along),std::max(0.,across))-.17-OnFoot::reach;
                assert(gap>=-.0001);
            }
        }
    }
    assert(!d.hits && !d.personHits);
    assert(exits==1 && d.parked && foot.active);
    assert(std::abs(d.car.x-26.)<.55 && std::abs(foot.pose.x+7.58)<.5 && std::abs(foot.pose.y+8.405)<.37);
    using physics::XY;
    const std::vector<XY> goals=perimeter?std::vector<XY>{
        // Cross at Jones, follow the inner sidewalk to Beach, pass
        // the tree, turn onto Mason and walk Taylor in both directions.
        {-137.,-7.17},{-138.58,-7.17},{-138.58,5.53},{-138.58,96.755},
        {93.81,96.755},{96.8,96.633},{99.2,96.633},{103.,96.755},{138.66,96.755},
        {138.66,5.51},{-6.96,5.51},{-6.96,96.755},{-6.96,5.51},
        {7.45,5.51},{7.45,-7.136},{26.,-7.136},{d.car.x,d.car.y-1.83}
    }:std::vector<XY>{
        {0.,-7.136},{0.,-33.32},{-27.9,-33.49},{-28.3,-34.99},{-30.51,-34.99},
        {-27.9,-33.49},{0.,-33.32},{0.,-7.136},{-135.,-7.136},
        {46.,-7.136},{50.,-6.734},{64.,-6.734},{121.,-6.884},{64.,-6.734},{50.,-6.734},{26.,-7.136},{d.car.x,d.car.y-1.83}
    };
    const int hz=running?60:30;
    const double tickSeconds=1.f/hz;
    double walked=0.;
    for(auto goal:goals){
        // The crosswalk at Jones also crosses the curved turn. Wait
        // for a gap in turning traffic before walking off the curb.
        if(perimeter && goal.x==-138.58 && goal.y>0. && foot.pose.y<0.){
            const double wait=d.time;
            for(;;){
                bool turnClear=true;
                for(int j=0;j<d.activeTraffic();++j){
                    const auto p=d.trafficPose(j);
                    if(p.x<-131. && p.y<26.)turnClear=false;
                }
                if(turnClear)break;
                assert(d.time<wait+80.);
                actions.tick(d,foot,timer,{},false,tickSeconds);
            }
        }
        const double distance=(goal-physics::at(foot.pose)).magnitude();
        const int budget=int((distance/1.58+9.)/tickSeconds);
        int n=0;
        for(;n<budget;n++){
            const auto start=physics::at(foot.pose);
            const auto delta=goal-start;
            if(delta.magnitude()<.18)break;
            FootInput stick;
            stick.yawDelta=limit(std::remainder(std::atan2(delta.y,delta.x)-foot.pose.yaw,2*pi),-6.6*tickSeconds,6.6*tickSeconds);
            stick.forward=physics::heading(foot.pose).dot(delta)>0.?1.:0.;
            stick.sprint=running && delta.magnitude()>2.;
            actions.tick(d,foot,timer,stick,false,tickSeconds);
            const auto shot=orbit.walk(d,foot,tickSeconds);
            if(!wharfClear(shot.eye.x,shot.eye.y)){
                std::fprintf(stderr,"camera (%.9f %.9f) behind (%.4f %.4f)\n",shot.eye.x,shot.eye.y,foot.pose.x,foot.pose.y);
                return 2;
            }
            assert(wharfClear(foot.pose.x,foot.pose.y));
            assert(foot.active && d.parked);
            const double travelM=(physics::at(foot.pose)-start).magnitude();
            assert(travelM<.32);
            walked+=travelM;
        }
        if(n==budget){
            for(int j=0;j<d.activeTraffic();++j){
                const auto p=d.trafficPose(j);
                if(std::hypot(p.x-foot.pose.x,p.y-foot.pose.y)<10.)std::fprintf(stderr,"vehicle %d %.2f %.2f\n",j,p.x,p.y);
            }
            std::fprintf(stderr,"blocked at %.2f,%.2f en route to %.2f,%.2f\n",foot.pose.x,foot.pose.y,goal.x,goal.y);
            return 1;
        }
    }
    assert(walked>(perimeter?960.:590.));
    assert(foot.entrySlot(d)==0 && foot.toggle(d) && !d.parked);
    for(int i=0;i<30;++i)timer.advance(d,{0,.6},dt);
    assert(d.speed>1.);
    std::printf("Wharf drove to Taylor, covered %.1fm on foot via %s at %d Hz and drove away\n",walked,
                perimeter?"Jones, Beach, Mason and Taylor":"the plaza, Jones and the bakery",hz);
    return 0;
}
int main(){
    for(bool perimeter:{false,true})
        for(bool running:{false,true})
            if(int error=travel(perimeter,running))return error;
}

#include "Orbit.h"
#include "PortObjects.h"
#include "Walkthrough.h"
#include <cassert>
#include <cstdio>

using namespace bw;

static void check(const OrbitShot& shot){
    assert(std::isfinite(shot.eye.x+shot.eye.y+shot.eye.z+shot.fov+shot.pitch+shot.yaw));
    assert(shot.arm>=0. && shot.arm<7.31 && shot.eye.z>=.34f && shot.eye.z<9.);
    assert(shot.pitch>-turn && shot.pitch<turn);
    assert(Orbit::open({shot.eye.x,shot.eye.y}));
}

// Project the animated subject through the actual UE horizontal view angle.
static void composition(const OrbitShot& shot,Pose p,double aspect){
    const auto forward=physics::heading(p);
    const auto span=physics::at(p)-physics::XY{shot.eye.x,shot.eye.y};
    const double near=span.dot(forward);
    const double tangent=std::tan(shot.fov*pi/360.);
    auto y=[&](double height,double advance){
        return .5-.5*aspect*std::tan(std::atan2(height-shot.eye.z,near-advance)-shot.pitch)/tangent;
    };
    const double x=.5+.5*span.dot(forward.right())/(near*tangent);
    assert(x>.38 && x<.44);
    assert(y(0.,.46)<.98 && y(1.88,.25)>.07);
    assert(y(0.,0.)-y(1.88,0.)>.35);
}
static void orbitAfterExit(){
    for(double aspect:{4./3.,16./9.,2.18,2.4}){
        Drive d;
        registerStreet(d);
        d.car=walkthrough::start;
        OnFoot actor;
        assert(actor.toggle(d));
        Orbit rig;
        for(int i=0;i<361;++i){
            actor.pose.yaw=std::remainder(i*pi/180.,2*pi);
            const auto shot=rig.walk(d,actor,step,aspect);
            check(shot);
            composition(shot,actor.pose,aspect);
            // Passing over the parked car must not knock the boom inward.
            assert(shot.showPlayer && shot.arm>3.6);
        }
        actor.pose.yaw=turn;
        actor.pitch=-1.16;
        auto high=rig.walk(d,actor,step,aspect);
        actor.pitch=.29;
        auto low=rig.walk(d,actor,step,aspect);
        assert(high.eye.z>4. && low.eye.z<1.);
        check(high);check(low);
    }
}

static void obstacles(){
    Drive d;
    OnFoot actor;
    actor.pose={10,-8.6,turn};
    Orbit rig;
    auto wall=rig.walk(d,actor,step);
    check(wall);
    assert(!wall.showPlayer && wall.arm<.46);
    actor.pose.y=-4.;
    auto retreat=rig.walk(d,actor,step);
    assert(retreat.arm>wall.arm && retreat.arm<1.5);
    for(int i=0;i<60;++i)retreat=rig.walk(d,actor,step);
    assert(retreat.arm>3.9);
    // Lateral occlusion, gate posts and the marked central passage.
    for(Pose p: {Pose{62.2,37.,-turn},Pose{60.5,-42.,0.},Pose{94.5,-114.,pi},Pose{52.,-109.57,-turn}}){
        actor.pose=p;
        auto clipped=rig.walk(d,actor,step);
        check(clipped);
        assert(clipped.arm<1.);
    }
    for(double x:{40.,80.}){
        actor.pose={x,-109.57,-turn};
        Orbit gate;
        assert(gate.walk(d,actor,step).arm>3.);
    }
    actor.pose={10,0,0};
    Orbit view;
    const auto clear=view.walk(d,actor,step);
    d.addProp({8.,.27,0},.1);
    auto pole=view.walk(d,actor,step);
    assert(pole.arm<1.8 && pole.arm>1.6);
    d.props[0].pose.y=4.;
    auto first=view.walk(d,actor,step);
    assert(first.arm>pole.arm && first.arm<clear.arm);
    d.cars[0].pose={7.6,.35,turn};
    const auto traffic=view.walk(d,actor,step);
    assert(traffic.arm<1.4);
    d.cars[0].pose.y=20.;
    d.addGuest({9.1,.1,0});
    assert(view.walk(d,actor,step).arm<.52);
}
static void carView(){
    Drive d;
    Orbit rig;
    d.car={36,2.5,0};
    auto chase=rig.car(d,0.,-.12,step);
    check(chase);
    assert(std::abs(chase.eye.x-(36.-7.25))<.002);
    assert(chase.eye.y==2.5f && std::abs(chase.eye.z-2.31)<.002);
    assert(chase.fov==74. && std::abs(chase.pitch*180/pi+6.9)<.03);
    d.speed=32.;
    auto reverse=rig.car(d,pi,-.12,step);
    assert(std::abs(reverse.eye.x-(36.+7.25))<.002 && reverse.fov==85.);
    d.car={36,-7.4,0};
    const auto tight=rig.car(d,turn,-.12,step);
    check(tight);
    assert(tight.arm<1.8 && tight.eye.z>2.4);
}
static void routeSweep(){
    Drive d;
    registerStreet(d);
    d.crowdEnabled=true;
    OnFoot actor;
    int count=0;
    for(int i=0;i<300;++i){
        d.time=i*.217;
        d.car=route(i*length/300.,2.5);
        for(double edge:{-8.4,-5.4,0.,5.4,8.4}){
            actor.pose=route(i*length/300.,edge);
            actor.floorZ=groundHeight(actor.pose.x,actor.pose.y);
            Orbit car,foot;
            for(int j=0;j<24;++j){
                double yaw=j*pi/12.;
                actor.pitch=(j%3==0?-1.16:j%3==1?-.075:.29);
                actor.pose.yaw=d.car.yaw+yaw;
                check(foot.walk(d,actor,1./30.));
                check(car.car(d,yaw,actor.pitch,1./30.));
                count+=2;
            }
        }
    }
    std::printf("Checked %d camera positions, vehicle and pedestrian occlusion, 360-degree orbit, framing and wall recovery.\n",count);
}

int main(){
    orbitAfterExit(); obstacles(); carView(); routeSweep();
}

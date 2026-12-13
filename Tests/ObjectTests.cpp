#include "PortObjects.h"
#include "InteractionRun.h"
#include <cassert>
#include <cstdio>

using namespace bw;
int main(){
    Drive d;
    d.addProp({0,0},.22,10.);
    d.addProp({1,0},.22,10.);
    d.addProp({2,0},.22,10.);
    d.props[0].vx=58.;
    for(int k=0;k<3;k++)d.looseObjects();
    assert(d.props[2].vx>9.);
    double kinetic=0;
    for(int i=0;i<3;i++){
        const auto& p=d.props[i];
        kinetic+=p.vx*p.vx+p.vy*p.vy;
        assert(p.pose.x>=i);
    }
    assert(kinetic<58.*58.);
    d.reset();
    d.props[2].mass=0;
    d.props[1].vx=45.;
    d.looseObjects();
    assert(d.props[1].vx<0 && d.props[2].pose.x==2.);
    Drive yard;
    yard.addProp({65,-112},.30,24.);
    yard.props[0].vy=41.;
    for(int j=0;j<600;j++){
        yard.looseObjects();
        auto& p=yard.props[0];
        assert(p.pose.y<=-109.399 && p.pose.y>=-129.701);
    }
    assert(yard.props[0].vy==0.);
    yard.reset();yard.props[0].pose.x=40.;yard.props[0].vy=11.;
    for(int i=0;i<60;i++)yard.looseObjects();
    assert(yard.props[0].pose.y>-106.);
    Drive world;
    registerStreet(world);
    world.car={62.1,-116.,-turn};world.speed=16;
    int count=0;
    for(int n=0;n<90;n++)world.update({});
    for(int i=0;i<world.propCount;i++){
        const auto& p=world.props[i];
        if(p.mass==24 && std::hypot(p.pose.x-p.home.x,p.pose.y-p.home.y)>.5)++count;
    }
    assert(count>=3);
    // A drum can bounce back off the seawall into the car. Include the
    // rim projection as the cylinder tips, even after a reset.
    inspection::start(world,22);
    int flat=0;
    for(int tick=0;tick<64;++tick){
        world.update(inspection::controls(22,tick));
        const auto forward=physics::heading(world.car);
        for(int i=0;i<world.propCount;i++){
            const auto& drum=world.props[i];
            if(drum.mass!=24.)continue;
            assert(drum.halfHeight>.44);
            const auto delta=physics::at(drum.pose)-physics::at(world.car);
            const double x=std::max(0.,std::abs(delta.dot(forward))-2.13);
            const double y=std::max(0.,std::abs(delta.cross(forward))-.96);
            assert(std::hypot(x,y)>=drum.clearance()-.002);
            if(drum.tilt>1.5){
                assert(drum.clearance()>.53);
                ++flat;
            }
        }
    }
    assert(flat>0);
    std::printf("Prop collisions, stationary fixtures, yard walls and open gates passed, %d cargo drums displaced.\n",count);
}

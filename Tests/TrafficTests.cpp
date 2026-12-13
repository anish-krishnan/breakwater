#include "Commuter.h"
#include <cassert>
#include <cstdio>
#include <random>

using namespace bw;
using physics::Body;
using physics::XY;

static double energy(const Body& a){
    return .5*(Drive::mass*a.velocity.dot(a.velocity)+Drive::inertia*a.spin*a.spin);
}

static void impacts(){
    XY n,point;
    double depth;
    Body a{},b{};
    // The sharp-corner box would collide here. Bumper fillets just clear.
    b.pose={4.23,1.89,0};
    assert(!physics::overlap(a,b,n,point,depth));
    b.pose={4.09,1.75,0};
    assert(physics::overlap(a,b,n,point,depth) && n.x>.6 && n.y>.6);
    b.pose={4.24,0,0};
    assert(physics::overlap(a,b,n,point,depth) && std::abs(point.y)<1.e-6);
    // Vary both headings, position, speed and spin. Check the actual solver
    // preserves summed linear momentum and never creates kinetic energy.
    std::minstd_rand rng(1213);
    auto unit=[&](){return double(rng())/rng.max()*2.-1.;};
    Drive d;
    int samples=0;
    for(int k=0;k<16000;++k){
        a.pose={0.,0.,unit()*pi};
        b.pose={unit()*4.,unit()*4.,unit()*pi};
        if(!physics::overlap(a,b,n,point,depth))continue;
        a.velocity={32.*unit(),32.*unit()};
        b.velocity={15.*unit(),15.*unit()};
        a.spin=unit()*2.;
        b.spin=unit()*2.;
        d.cars[0]=b;
        const XY before=a.velocity+b.velocity;
        const double e=energy(a)+energy(b);
        d.collide(0,a,n,point,depth,1);
        const auto& after=d.cars[0];
        assert((before-a.velocity-after.velocity).magnitude()<1.e-8);
        assert(energy(a)+energy(after)<=e+1.e-6);
        assert(!physics::overlap(a,after,n,point,depth));
        ++samples;
    }
    assert(samples>5000);
    std::printf("Traffic: %d randomized momentum, energy and separation checks passed.\n",samples);
}

static void pileup(){
    Drive d;
    d.car={0,2.5,0};
    d.speed=24.;
    d.cars[0].pose={4.4,2.5,0};
    d.cars[2].pose={8.98,2.5,0};
    d.cars[0].velocity=d.cars[2].velocity={};
    d.update({});
    // The third car must receive the impulse on the same tick.
    assert(d.trafficSpeed(2)>5.);
    assert(d.hits==1 && d.damage[0][0]>.3 && d.damage[1][1]>.3);
    assert(d.damage[1][0]>.08 && d.damage[3][1]>.08);
    assert(d.trafficHazard(0) && d.trafficBrake(0) && d.trafficBrake(2));
    assert(d.cars[0].pose.x-d.car.x>=4.399);
    assert(d.cars[2].pose.x-d.cars[0].pose.x>=4.569);
    d.car={-25.,-2.5,0};
    d.speed=0.;
    for(int k=0;k<26;++k)d.update({});
    assert(!d.trafficHazard(0) && d.trafficBrake(0));
    for(int k=0;k<20;++k)d.update({});
    assert(d.trafficHazard(0));
    d.reset();
    assert(!d.trafficHazard(0) && !d.trafficBrake(0) && d.cars[0].hitSpeed==0.);
}

static void drivers(){
    // Crosswise vehicle fully obstructs lane. Wait with brake lights on,
    // then accelerate smoothly as it clears.
    Drive d;
    d.car={0,2.5,turn};
    d.cars[0].pose={-19,2.5,0};
    for(int k=0;k<270;k++)d.update({});
    assert(d.trafficBrake(0) && d.trafficSpeed(0)<.02);
    assert(d.hits==0 && d.cars[0].pose.x<-4.);
    d.car={-12.,-2.5,0};
    for(int k=0;k<180;k++)d.update({});
    assert(!d.trafficBrake(0) && d.trafficSpeed(0)>8.);
    // A pedestrian entering the lane should trigger braking before
    // bumper contact. Keep the test marker static by advancing only AI.
    d.reset();
    d.cars[0].pose={-13.,2.5,0};
    d.walkerCount=1;
    d.walkers[0]={0.,2.5,turn};
    for(int k=0;k<180;k++)d.follow(0);
    assert(d.trafficBrake(0) && d.trafficSpeed(0)<.1);
    assert(d.cars[0].pose.x<-2.8);
    // A parked player leaves space to pass on this road. Check both lane
    // directions and curvature transitions, then verify the rejoin.
    for(int sample=0;sample<60;sample++){
        d.reset();
        const int i=sample%2;
        const double dir=i?-1.:1.,s=sample*length/60.;
        d.car=route(s,dir*2.5);
        auto& driver=d.cars[i];
        driver.pose=route(s-dir*22.,dir*2.5);
        if(i){d.car.yaw+=pi;driver.pose.yaw+=pi;}
        driver.velocity=physics::heading(driver.pose)*(i?12.:10.);
        for(int k=0;k<6;k++)if(k!=i){
            Body& other=d.cars[k];
            other.pose=route(s+40.*(k+1),k%2?-2.5:2.5);
            if(k%2)other.pose.yaw+=pi;
            other.velocity=physics::heading(other.pose)*(k%2?12.:10.);
        }
        for(int k=0;k<390;k++)d.update({});
        assert(d.hits==0 && driver.lastHitTime<0.);
        assert((physics::at(driver.pose)-physics::at(d.car)).magnitude()>8.);
        assert(std::abs(lateral(driver.pose.x,driver.pose.y)-dir*2.5)<.5);
    }
}

static void lampGroups(){
    for(int style=0;style<2;++style){
        Mesh shell,windows,lights;
        commuter(style,0x488ba9,shell,windows,lights);
        int signals[4]={},stops=0;
        for(const auto& v:lights.data){
            const double running=motorcoach::intensity(v.rgb,false,false);
            const double braking=motorcoach::intensity(v.rgb,true,false);
            const double warning=motorcoach::intensity(v.rgb,false,true);
            if(warning>running){
                assert(warning>10. && running<.1 && braking==running);
                ++signals[2*(v.pos.x>0)+(v.pos.y>0)];
            }
            if(braking>running){
                assert(v.pos.x<0. && warning==running && braking>6.*running);
                ++stops;
            }
        }
        for(int count:signals)assert(count>24);
        assert(stops>120);
    }
}

int main(){
    impacts();
    pileup();
    drivers();
    lampGroups();
    std::puts("Passed pile-up impulse propagation, predictive braking, 60 bypasses, brake lamps and hazards.");
}

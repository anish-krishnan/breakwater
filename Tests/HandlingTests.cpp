#include "Drive.h"
#include <cassert>
#include <cstdio>
using namespace bw;

static void stepMany(Drive& d,int n,Input input) {
    for(int i=0;i<n;++i) d.update(input);
}

// Exercise the drivetrain separately from traffic and the short waterfront roads.
static void dynamometer(){
    Drive d;
    const double dt=step*.5;
    double sixty=0;
    int shifts=0;
    for(int i=0;i<120*60;i++){
        const int gear=d.gear;
        const double speed=d.speed;
        d.dynamics({0,1},dt);
        if(d.gear!=gear){
            assert(d.gear==gear+1 && d.shift>0);
            assert(d.speed<=speed); // The clutch interrupts torque.
            ++shifts;
        }
        if(!sixty && d.speed>=26.8224) sixty=dt*(i+1);
        assert(d.rpm>=900 && d.rpm<=Drive::redline);
        assert(d.sideways==0 && d.yawRate==0);
    }
    assert(sixty>3.5 && sixty<5.0 && shifts==5 && d.gear==6);
    int down=0;
    for(int i=0;i<120*10;i++){
        const int gear=d.gear;
        d.dynamics({0,-1},dt);
        if(d.gear!=gear && d.gear>0) ++down;
        assert(d.speed>=-5. && (d.gear>0 || d.speed<.1));
    }
    assert(d.gear==-1 && down==5 && d.speed==-5.);
    std::printf("Drivetrain: 0-60 mph %.2fs, %d upshifts, %d downshifts, reverse\n",sixty,shifts,down);
}

static void oversteer(){
    Drive slide;
    stepMany(slide,180,{0,1});
    Drive grip=slide;
    stepMany(slide,36,{-.6,.9,1});
    stepMany(grip,36,{-.6,.9,0});
    assert(slide.slip>.20 && std::abs(grip.slip)<.06);
    assert(slide.yawRate<grip.yawRate && slide.speed<grip.speed);
    const double slipAtRelease=slide.slip;
    stepMany(slide,60,{});
    assert(slide.steerAngle==0 && slide.handbrake==0);
    assert(std::abs(slide.slip)<.02 && std::abs(slide.yawRate)<.08);
    assert(slide.hits==0 && std::abs(lateral(slide.car.x,slide.car.y))<4.);
    std::printf("Corner: %.1f degrees slip with handbrake vs %.1f without, %.2f after recovery\n",
                slipAtRelease*180/pi,grip.slip*180/pi,slide.slip*180/pi);
}

static void lowSpeed(){
    Drive d;
    stepMany(d,120,{1,0});
    assert(d.speed==0 && d.car.yaw==0 && d.sideways==0 && d.car.x==-30.);
    stepMany(d,60,{1,-1});
    assert(d.gear==-1 && d.car.yaw<0 && d.car.x<-30.);
    stepMany(d,120,{0,0,1});
    assert(std::abs(d.speed)<.01 && std::abs(d.sideways)<.01);
    d.reset();
    stepMany(d,90,{0,.5});
    Drive full; stepMany(full,90,{0,1});
    assert(d.speed>1. && d.speed<full.speed);
    stepMany(d,60,{}); stepMany(full,60,{0,-1});
    assert(d.speed>full.speed);
}

static void timingAndContacts(){
    Drive a,b;
    Clock slow,fast;
    for(int i=0;i<60*120;i++){
        const Input in{std::sin(.025*i),i%370<290?1.:-.65,i%250<35?.84:0.};
        slow.advance(a,in,1./30);
        for(int j=0;j<4;j++) fast.advance(b,in,1./120);
        assert(std::abs(a.car.x-b.car.x)<1e-8 && std::abs(a.car.y-b.car.y)<1e-8);
        assert(std::abs(a.speed-b.speed)<1e-8 && a.gear==b.gear && a.slip==b.slip);
        assert((std::abs(lateral(a.car.x,a.car.y))<9.11 || gravel(a.car.x,a.car.y)));
        assert(std::isfinite(a.car.yaw+a.sideways+a.rpm));
    }
    a.reset(); a.car={0.,4.88,turn}; a.speed=12;
    stepMany(a,6,{});
    assert(a.car.y>5.9 && a.elevation>.04 && a.speed>11.);
    stepMany(a,6,{});
    assert(a.car.y<=6.971 && a.speed<0 && a.damage[0][0]>.4);
    a.reset(); a.car={0.,8.07,.08}; a.speed=17;
    a.update({});
    assert(a.car.y<8.14 && a.speed>16.);
    a.reset();
    assert(a.gear==1 && a.rpm==900 && a.shift==0 && a.slip==0 && a.hits==0);
}

static void contactScenarios(){
    Drive direct;
    direct.car={50.74,2.5,0};direct.speed=22;
    direct.update({});
    assert(direct.hits==1 && direct.impact>0 && direct.impactSpeed>6.);
    assert(direct.speed>0 && direct.speed<16 && direct.trafficSpeed(0)>16);
    assert(std::abs(direct.speed+direct.trafficSpeed(0)-32.)<.1);
    assert(direct.damage[0][0]>.2 && direct.damage[1][1]>.2 && direct.damage[0][1]==0.);
    assert(direct.trafficWheel(0)>0);
    Drive offset;
    offset.car={50.74,3.25,0};offset.speed=22;
    offset.update({});
    assert(std::abs(offset.yawRate)>1. && std::abs(offset.cars[0].spin)>1.);
    assert(offset.damage[0][0]<direct.damage[0][0]);
    // Leave the NPC a clear lane, then verify recovery under its steering controller.
    offset.car={-20.,-2.5,0};offset.speed=offset.yawRate=offset.sideways=0;
    stepMany(offset,600,{});
    const auto p=offset.trafficPose(0);
    assert(std::abs(lateral(p.x,p.y)-2.5)<.5 && offset.trafficSpeed(0)>8.);
    direct.reset();
    assert(direct.damage[0][0]==0 && direct.damage[1][1]==0 && direct.hits==0);
    Drive light;light.car={50.74,2.5,0};light.speed=13;light.update({});
    assert(light.damage[0][0]>0. && light.damage[0][0]<.1);
    // Direct panel contacts on opposite sides should leave separate scars.
    Drive sideImpact;
    for(int sign:{-1,1}){
        Drive::Body testCar;
        testCar.pose={0,0,0};
        testCar.velocity={0,9.*sign};
        sideImpact.collide(0,testCar,{0.,double(sign)},{0.,.96*sign},.01);
        assert(sideImpact.damage[0][sign<0?2:3]>.5);
        assert(sideImpact.damage[0][0]==0 && sideImpact.damage[0][1]==0);
    }
    Drive barrier;
    barrier.car={0,2.5,0};barrier.speed=15;
    barrier.addProp({2.6,2.5,0},.4);
    barrier.update({});
    assert(barrier.speed<0 && barrier.damage[0][0]>.9 && barrier.props[0].pose.x==2.6);
    Drive bin;
    bin.car={0,2.5,0};bin.speed=15;
    bin.addProp({2.6,2.5,0},.4,50.);
    bin.update({});
    assert(bin.props[0].vx>5 && bin.props[0].tumble>5 && bin.speed>13.);
    for(int i=0;i<6;i++)bin.update({});
    assert(bin.props[0].lift>.05 && bin.props[0].tilt>.5);
    for(int i=0;i<180;i++)bin.update({});
    assert(bin.props[0].lift==0 && bin.props[0].tilt==turn);
    bin.reset();
    assert(bin.propCount==1 && bin.props[0].pose.x==2.6 && bin.props[0].tilt==0.);
    bin.walkerCount=1;bin.walkers[0]={-26.7,2.5,0};bin.speed=15;
    bin.update({});
    // A walker one metre beyond the nose must not teleport the car to rest.
    assert(bin.car.x>-30 && bin.speed>14 && bin.hits==0);
    std::puts("Passed rigid impact, momentum, damage, AI recovery, prop and pedestrian scenarios");
}
static void surfaces(){
    for(double x:{40.,80.}){
        Drive d; d.car={x,-104.,-turn}; d.speed=10;
        stepMany(d,120,{});
        assert(gravel(d.car.x,d.car.y) && d.elevation==.12 && d.hits==0);
        stepMany(d,120,{});
        assert(d.car.y>=-127.871 && d.hits>0);
        d.car={x,-113.,turn};d.speed=9;
        stepMany(d,60,{});
        assert(d.car.y>-106. && !gravel(d.car.x,d.car.y));
    }
    Drive rail;rail.car={60.,-104.,-turn};rail.speed=10;
    stepMany(rail,60,{});
    assert(rail.car.y>-107 && rail.damage[0][0]>.4);
    Drive fast;
    fast.car={60.,-106.90,-turn};fast.speed=70;
    fast.update({});
    assert(fast.car.y>=-106.971 && fast.speed<0.);
    Drive road,dirt;
    dirt.car={30.,-119.,0};
    stepMany(road,60,{0,1});
    stepMany(dirt,60,{0,1});
    assert(dirt.speed<road.speed*.75);
    road.speed=dirt.speed=10;
    stepMany(road,60,{});
    stepMany(dirt,60,{});
    assert(dirt.speed<road.speed-.7);
    assert(groundHeight(40,-106.5)>.04 && groundHeight(40,-106.5)<.09);
    std::puts("Passed curb traversal, dropped driveways, gravel drag/grip and rail boundaries");
}
// Follow the real course using only stick and pedal requests. The scripted
// replay places the car directly on the road and cannot test cornering.
static void lap(){
    Drive d;
    double progress=0,maxError=0;
    for(int frame=0;frame<60*75 && progress<length;++frame){
        double best=100.,last=progress;
        for(int j=-10;j<=14;j++){
            const auto p=route(last+j*.05,2.5);
            const double distance=std::hypot(p.x-d.car.x,p.y-d.car.y);
            if(distance<best){ best=distance; progress=last+j*.05; }
        }
        maxError=std::max(best,maxError);
        const auto target=route(progress+8.,2.5);
        const double angle=std::atan2(target.y-d.car.y,target.x-d.car.x)-d.car.yaw;
        const double steering=std::atan(2*Drive::wheelbase*std::sin(angle)/8.)/.25;
        d.update({steering,(10.-d.speed)*.72+.12});
    }
    std::printf("Closed-loop driving: %.1f m, %.2f s, %.2f m maximum lane error, %d contacts\n",
                progress,d.time,maxError,d.hits);
    assert(progress>=length && maxError<1. && d.hits==0 && !d.demo);
}
int main(){
    dynamometer();
    oversteer();
    lowSpeed();
    timingAndContacts();
    contactScenarios();
    surfaces();
    lap();
    std::puts("Passed low-speed, analog input, frame-rate invariance, curb and traffic contacts");
}

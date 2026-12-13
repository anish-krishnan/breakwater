#include "Drive.h"
#include <cassert>
#include <cstdio>
using namespace bw;

static void tireContacts(){
    // A tire at the raised lip rolls onto it before the hub passes over it.
    auto tireAt=[](double x,double y){
        return Drive::tirePatch({x-Drive::mountFront,y-Drive::halfTrack,0},1);
    };
    const auto face=tireAt(0.,5.9);
    assert(tireAt(0.,5.7).height==0. && face.height>.1 && face.height<.135);
    assert(std::abs(tireAt(0.,6.).height-.135)<1e-6);
    assert(tireAt(0.,6.5).height==.12 && tireAt(0.,6.5).paving==1.);
    assert(tireAt(40.,-106.).height<.01 && tireAt(60.,-106.).height>.13);
    assert(std::abs(tireAt(40.,-109.1).loose-.5)<1.e-6);
    assert(tireAt(40.,-109.3).loose==1. && tireAt(40.,-108.9).loose==0.);
    assert(tireAt(60.,-119.83).grip>tireAt(60.,-119.).grip);
    assert(tireAt(60.,-129.).grip<tireAt(60.,-119.).grip);
    // The aft axle must sample the same surface after advancing one wheelbase.
    const auto front=Drive::tirePatch({40.,-114.,0},0);
    const auto back=Drive::tirePatch({40.+Drive::mountFront+Drive::mountRear,-114.,0},2);
    assert(std::abs(front.ripple-back.ripple)<1.e-9);
}

static void splitGrip(){
    auto brake=[](double y,double pedal){
        Drive d;
        d.car={0.,y,0.};d.speed=15.;
        for(int i=0;i<12;++i)d.dynamics({0,pedal},step*.5);
        return d.yawRate;
    };
    const double onRight=brake(5.8,-1.),onLeft=brake(-5.8,-1.);
    assert(brake(0.,-1.)==0.);
    // Hard braking pulls toward asphalt while coasting pulls toward the
    // rougher surface. The centerline is still on asphalt in both cases.
    assert(onRight<-.02 && std::abs(onLeft+onRight)<1.e-8);
    assert(brake(5.8,0)>0. && brake(-5.8,0)<0.);
    auto stop=[](double y){
        Drive d;
        d.car={40.,y,0.};d.speed=15.;
        double distance=0.;
        for(int i=0;i<600 && d.speed>.1;++i){
            distance+=d.speed*step*.5;
            d.dynamics({0,-1},step*.5);
        }
        assert(d.speed<=.1);
        return distance;
    };
    const double road=stop(0.),mixed=stop(5.8),paving=stop(7.4),yard=stop(-119.);
    assert(road<mixed && mixed<paving && paving<yard && yard>road*1.35);
    std::printf("15 m/s braking distances, asphalt %.2f m, split %.2f m, paving %.2f m, gravel %.2f m\n",
                road,mixed,paving,yard);
}

static void curbAndRamp(){
    Drive curb,ramp;
    curb.car={20.,-103.,-turn};ramp.car={40.,-103.,-turn};
    curb.speed=ramp.speed=10.;
    double strike=0.,pitch=0.,dip=0.;
    for(int i=0;i<20;++i){
        curb.update({});ramp.update({});
        const auto& ride=curb.ride;
        strike=std::max(strike,ride.bump);
        pitch=std::max(pitch,ride.pitch);
        dip=std::min(dip,ride.heave);
        assert(std::abs(ride.roll)<1.e-6 && ramp.ride.bump==0.);
        for(int k=0;k<4;k++){
            const auto tire=Drive::tirePatch(curb.car,k);
            assert(std::abs(ride.wheelZ[k]+curb.elevation-tire.height)<1.e-7);
        }
    }
    assert(strike>.65 && pitch>2.5 && pitch<4. && dip<-.02);
    assert(curb.speed<ramp.speed-.2 && curb.hits==0);
    // Entering the gravel by a dropped driveway produces no sharp impulse.
    bool split=false;
    for(int i=0;i<60;++i){
        ramp.update({});
        assert(ramp.ride.bump==0.);
        if(ramp.ride.loose[0]==1. && ramp.ride.loose[2]==0.)split=true;
    }
    assert(split && ramp.ride.roughness>.25 && ramp.ride.loose[3]==1.);
    ramp.speed=ramp.sideways=ramp.yawRate=0.;
    for(int i=0;i<180;++i)ramp.settleSuspension();
    assert(ramp.ride.roughness<1.e-7 && ramp.ride.bump==0.);
    for(auto& c:ramp.ride.corners)assert(std::abs(c.sprung-c.height)<1.e-7);
    ramp.reset(true);
    assert(ramp.ride.pitch==0. && ramp.ride.roll==0. && ramp.ride.wheelZ[0]==0.);
    std::printf("10 m/s curb response, %.2f degrees peak pitch, %.1f mm compression, %.2f bump vs zero on ramp\n",
                pitch,-dip*1000.,strike);
}

static void crossSlope(){
    for(int sign:{-1,1}){
        Drive d;
        d.car={0.,4.5,0.};
        d.settleSuspension();
        d.car.y=sign*5.7;
        for(int i=0;i<120;++i)d.settleSuspension();
        assert(d.ride.roll*sign<-3.5 && d.ride.roll*sign>-4.);
        assert(std::abs(d.ride.pitch)<1.e-7 && std::abs(d.ride.heave)<1.e-6);
        assert(d.ride.bump==0. && d.speed==0. && d.yawRate==0.);
    }
}

static void trafficGrounding(){
    double tilt=0.,residual=0.;
    for(int i=0;i<1500;++i){
        Pose p=route(length*i/1500.,(i%2?1.:-1.)*(4.+.041*(i%100)));
        p.yaw+=i*.051;
        const auto plane=Drive::trafficPlane(p);
        const double pitch=plane.pitch*pi/180.,roll=plane.roll*pi/180.;
        tilt=std::max(tilt,std::abs(plane.roll));
        for(int k=0;k<4;++k){
            const auto patch=Drive::tirePatch(p,k);
            const double x=k<2?Drive::mountFront:-Drive::mountRear;
            const double y=k%2?Drive::halfTrack:-Drive::halfTrack;
            const double z=plane.height+x*std::sin(pitch)+std::cos(pitch)*
                           (plane.wheelZ[k]*std::cos(roll)-y*std::sin(roll));
            assert(std::abs(patch.height+patch.ripple-z)<1.e-8);
            residual=std::max(residual,std::abs(plane.wheelZ[k]));
        }
    }
    assert(tilt>3.5 && tilt<4.5 && residual>.025 && residual<.045);
    std::printf("Traffic: 6,000 wheel contacts, %.2f degrees maximum roll, %.1f mm peak travel\n",
                tilt,1000.*residual);
}

int main(){
    tireContacts();
    splitGrip();
    curbAndRamp();
    crossSlope();
    trafficGrounding();
}

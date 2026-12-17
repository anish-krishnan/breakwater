#include "RaceMarkings.h"
#include "PortObjects.h"
#include "DrivingControls.h"
#include "TouchDrive.h"
#include <cassert>
#include <cstdio>

using namespace bw;
using Race=Drive::Race;

static void grid(){
    Drive d;
    registerStreet(d);
    const int props=d.propCount;
    d.startRace();
    assert(d.activeTraffic()==3 && d.race.position()==4 && d.race.lap()==1);
    for(int i=0;i<180;i++){
        assert(d.race.countdown()==3-i/60);
        d.update({1,1});
        assert(d.speed==0 && d.time==0 && d.trafficSpeed(0)==0);
    }
    assert(!d.race.countdown());
    d.update({0,1});
    assert(d.time>0 && d.speed>0 && d.trafficSpeed(0)>0);
    d.startRace();
    assert(d.time==0 && d.race.countdown()==3 && d.propCount==props);
    d.reset();
    assert(!d.race.active && !d.race.finished() && d.activeTraffic()==baseTraffic);
    assert(d.car.x==route(0).x && d.propCount==props);
    d.reset(true);
    assert(d.demo && !d.race.active);
    for(auto vertex:raceMarkings().data)assert(vertex.n.z>.99);
}

static void scoring(){
    Race race;
    for(int i=0;i<=1000;i++){
        const double s=i*length/1000.;
        race.score(0,route(Race::line+s,(i%3-1)*4.),i*step);
        assert(std::abs(race.distance[0]-s)<1e-6 && !race.finished());
    }
    assert(race.lap()==2);
    for(int i=0;i<20;i++){
        race.score(0,route(Race::line-5),20.);
        assert(race.backwards>3 && race.lap()==1);
        race.score(0,route(Race::line+2),21.);
        assert(!race.finished() && race.backwards==0);
    }
    // Earlier and later crossings in one physics step, regardless of slot order.
    for(auto& distance:race.distance)distance=Race::finish-.10;
    race.score(0,route(Race::line+.10),80.);
    race.score(1,route(Race::line+.15),80.);
    race.score(2,route(Race::line+.04),80.);
    assert(race.finished() && race.position()==2 && std::abs(race.stamp[0]-(80.-step*.5))<1e-7);
}

static void controls(){
    for(double aspect:{4./3.,16./9.,2.17,2.5}){
        TouchDrive touch;
        MenuLayout menu(aspect);
        assert(menu.width<menu.race-menu.street && menu.width<menu.exit-menu.race);
        Finger fingers[5]={{menu.race,menu.y,true}};
        auto read=[&](bool visible){return touch.update(fingers,aspect,false,false,true,true,true,visible);};
        auto start=read(true);
        assert(start.race && !start.vehicle && !start.portrait && !start.panning);
        assert(!read(true).race);
        fingers[0].down=false;
        read(false);
        fingers[0].down=true;
        assert(read(false).panning && !read(true).race);
    }
}

// A test driver using only the real steering and pedal inputs. Keep the
// outer line through the launch, then steer toward a point on the road.
static void driveRace(double corner,int expected){
    Drive d;
    registerStreet(d);
    d.startRace();
    d.crowdEnabled=true;
    CornerBrake brake;
    for(int n=0;n<60*110 && !d.race.finished();n++){
        const double s=circuit::station(d.car.x,d.car.y);
        const double room=std::max(0.,Race::approach(s)-3.);
        const double target=std::min(31.,std::sqrt(corner*corner+15.*room));
        const double look=limit(d.speed*.48,5.,11.);
        const auto aim=route(s+look,d.race.distance[0]<115?4.1:0.);
        const double err=std::remainder(std::atan2(aim.y-d.car.y,aim.x-d.car.x)-d.car.yaw,2*pi);
        const double steer=std::atan2(2.*d.wheelbase*std::sin(err),look)/(.034+.54/(1+d.speed*d.speed*.01));
        Input in{limit(steer*1.15,-1.,1.),limit((target-d.speed)*.8,-1.,1.)};
        d.update(brake.apply(in,d.speed,step));
    }
    assert(d.race.finished() && d.race.position()==expected);
    const double finish=d.time;
    d.update({0,1});
    assert(d.time==finish && d.race.position()==expected);
    std::printf("Harbor Circuit: place %d in %.2fs\n",expected,d.race.stamp[0]);
}

int main(){
    grid();
    scoring();
    controls();
    driveRace(12.,1);
    driveRace(11.,3);
    driveRace(9.,4);
    Drive d;
    registerStreet(d);
    d.startRace();
    d.crowdEnabled=true;
    for(int i=0;i<60*100;i++)d.update({});
    assert(!d.race.finished() && d.race.position()==4);
    for(int i=1;i<=Race::rivals;i++){
        assert(d.race.stamp[i]>0. && !d.tallCar(i));
        assert(d.cars[i-1].lastHitTime<0.);
        std::printf("Rival %d in %.2fs\n",i,d.race.stamp[i]);
    }
    assert(d.race.stamp[2]<70. && d.race.stamp[2]>66.);
    assert(d.race.stamp[3]<73. && d.race.stamp[3]>d.race.stamp[2]);
    assert(d.race.stamp[1]>75. && d.race.stamp[1]<80.);
    d.reset();
    assert(d.tallCar(1));
}

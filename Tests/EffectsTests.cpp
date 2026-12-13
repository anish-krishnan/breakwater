#include "RoadTrace.h"
#include <cassert>
#include <cstdio>

using namespace bw;

template<class T> int live(const T& particles){
    int count=0;
    for(auto& p:particles)if(p.alive()){
        assert(std::isfinite(p.at.x+p.at.y+p.z+p.angle));
        assert(p.z>=groundHeight(p.at.x,p.at.y)-.02);
        ++count;
    }
    return count;
}
static RoadTrace crossYard(int fps,double y){
    RoadTrace trace;
    Drive drive;
    drive.speed=12;
    for(int i=0;i<=fps*2;++i){
        drive.time=double(i)/fps;
        drive.car={32+12*drive.time,y,0};
        trace.update(drive);
    }
    return trace;
}
int main(){
    auto asphalt=crossYard(60,2.5);
    assert(!asphalt.count && !asphalt.nextChip && !asphalt.nextPuff);
    auto gravel=crossYard(60,-116),slow=crossYard(20,-116);
    assert(gravel.count>110 && live(gravel.chips)>20 && live(gravel.puffs)>15);
    assert(std::abs(gravel.nextChip-slow.nextChip)<=4);
    assert(std::abs(gravel.nextPuff-slow.nextPuff)<=4);
    auto split=crossYard(30,-109);
    assert(split.count>40 && split.count<gravel.count);
    for(int i=0;i<split.count;++i)assert(split.strips[i].to.at.y<-109);
    auto dry=crossYard(30,-105);
    assert(!dry.count && !dry.nextChip && !dry.nextPuff);
    Drive exit;
    exit.speed=10.;
    RoadTrace residue;
    for(int i=0;i<=120;++i){
        exit.time=i*step;
        exit.car={40.,-116.+10.*exit.time,turn};
        residue.update(exit);
    }
    int stained=0;
    for(int i=0;i<residue.count;++i){
        const auto& row=residue.strips[i].to;
        if(row.at.y>-109. && row.soil>.5)++stained;
        assert(row.at.y<-104.);
    }
    assert(stained>12);

    Drive car;
    car.car={0,2.5,0};
    car.speed=15;
    car.handbrake=1.;
    RoadTrace tires;
    for(int i=0;i<66;i++){
        car.car.x=15*car.time;
        tires.update(car);
        car.time+=step;
    }
    assert(tires.count>=48 && !tires.nextChip && live(tires.puffs)>5);
    for(int i=0;i<tires.count;i++){
        auto& s=tires.strips[i];
        assert(std::abs(std::abs(s.to.at.y-2.5)-.91)<.001);
        assert(s.to.opacity>.36 && s.to.opacity<.5);
        assert((s.to.at-s.from.at).magnitude()<=.68);
    }
    // Projection across a reset or teleport mustn't stripe the whole district.
    const int before=tires.count;
    car.car.x=99;
    tires.update(car);
    assert(tires.count==before && !tires.changed);
    car.handbrake=0.;
    car.speed=0.;
    for(int i=0;i<100;++i){car.time+=step;tires.update(car);}
    assert(tires.count==before && !live(tires.puffs));

    RoadTrace crash;
    Drive d;
    d.car={88,-116,0};
    d.speed=18;
    for(int i=0;i<45 && !d.hits;i++){d.update({});crash.update(d);}
    assert(d.hits==1 && d.impactSpeed>8);
    assert(live(crash.chips)>=18);
    const int afterHit=crash.nextChip;
    crash.update(d);
    assert(afterHit==crash.nextChip);
    for(int i=0;i<200;++i){crash.age(step);live(crash.chips);}
    assert(!live(crash.chips) && !live(crash.puffs));
    // Both sides remember a traffic collision. Only one burst is emitted.
    Drive fleet;
    RoadTrace debris;
    fleet.time=1;
    for(int i=0;i<2;i++){
        auto& vehicle=fleet.cars[i];
        vehicle.pose={-10.+4*i,2.5,0};
        vehicle.lastHitTime=1;
        vehicle.hitPoint={-8,2.5,0};
        vehicle.hitSpeed=17;
    }
    debris.update(fleet);
    assert(live(debris.chips)==24);
    for(int i=0;i<3000;++i){
        d.time+=step;
        d.speed=17.;
        d.handbrake=.78;
        d.car={40+std::fmod(17*d.time,40.),-116,0};
        crash.update(d);
    }
    assert(crash.count==RoadTrace::maxStrips);
    for(auto& s:crash.strips)assert((s.to.at-s.from.at).magnitude()<=.681);
    std::printf("Tire effects: %d gravel strips, %d grit chips, %d dust puffs, %d rear skids. Impact and lifetime checks passed.\n",
                gravel.count,live(gravel.chips),live(gravel.puffs),before);
}

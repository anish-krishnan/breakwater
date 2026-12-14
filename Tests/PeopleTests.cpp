#include "Reactions.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace bw;
Drive approach(double separation,double speed,double y=2.5){
    Drive d;
    d.walkerCount=1;
    d.walkers[0]={-12.+separation,y,0};
    d.car={-12,2.5,0};
    d.speed=speed;
    return d;
}
void nearMiss(){
    Drive d=approach(12.,12.);
    double moved=0,brace=0,look=0;
    for(int j=0;j<180;j++){
        d.update({});
        const auto& p=d.people[2];
        moved=std::max(moved,std::abs(p.pose.y-2.5));
        brace=std::max(brace,p.brace);
        look=std::max(look,std::abs(p.turnHead));
        assert(!d.personHits && !p.fall);
    }
    assert(moved>1.3 && moved<3 && brace>.6 && look>.4);
    assert(std::abs(d.personPose(2).y-2.5)<.01);
    Drive clear=approach(3.3,15,5.8);
    for(int j=0;j<32;++j)clear.update({});
    assert(!clear.personHits && clear.speed>14. && !clear.people[2].brace);
    std::printf("Avoided bumper by stepping %.2f m, peak glance %.1f degrees\n",moved,look*life::degrees);
}
void witnessTiming(){
    // One frame of impact, then silence. A brief event should register even
    // between idle poses. Measure the response across multiple render rates.
    for(int rate:{15,30,60}){
        Drive d;
        Witness w;
        d.impact=1.;d.impactSpeed=12.;d.impactPoint={0.,-3.,0.};
        for(int frame=0;frame<rate*4;frame++){
            d.time=double(frame)/rate;
            const double before=w.turn;
            w.observe(d,{},20);
            assert(std::abs(w.turn-before)<=250./rate+.001);
            if(!frame)assert(w.turn<0 && w.turn>-5.);
            if(frame==rate/2)assert(w.turn<-75 && w.flinch>.95);
            d.impact=0;
        }
        assert(!w.turn && !w.flinch && !w.turning);
    }
    std::puts("Single-frame incident and bounded witness turns passed at 15, 30 and 60 Hz.");
}
void bumperContact(){
    auto slow=approach(2.40,2.);
    slow.update({});
    assert(slow.personHits==1 && slow.speed>1.5 && !slow.people[2].down);
    auto sustained=approach(2.39,4.,2.55);
    for(int j=0;j<120;j++)sustained.update({});
    assert(sustained.personHits==1);
    auto reverse=approach(-2.43,-4.);
    reverse.update({0,-1});
    assert(reverse.personHits==1 && reverse.people[2].velocity.x<0.);
    auto fast=approach(3.3,15.);
    fast.update({});
    assert(!fast.personHits && fast.speed>14.9);
    for(int i=0;i<3;i++)fast.update({});
    assert(fast.personHits==1 && fast.personImpact>.9 && fast.speed>13. && fast.speed<14.8);
    assert(fast.people[2].velocity.x>3 && fast.people[2].down>1.);
    Witness close,far;
    close.observe(fast,{-8.,7.4},24);
    far.observe(fast,{45.,7.4},27);
    assert(close.amount>.9 && close.bearing<0 && !far.amount);
    double maxStep=0,minimumHip=1.;
    for(int i=0;i<550;++i){
        const auto old=fast.personPose(2);
        fast.update({});
        const auto& p=fast.people[2];
        const auto g=personGait(fast,2);
        maxStep=std::max(maxStep,(physics::at(p.pose)-physics::at(old)).magnitude());
        assert(std::isfinite(g.root.x+g.root.y+g.root.yaw));
        assert(std::abs(std::remainder(g.root.yaw-old.yaw,2.*pi))<.16);
        minimumHip=std::min(minimumHip,double(g.bones[0].offset.z));
        for(int k=0;k<2;k++){
            const auto sole=personFoot(g,k);
            assert(sole.z>=g.ground-.002 && sole.z<=g.ground+.20);
            assert(g.bones[5+k].pitch<0 && g.bones[5+k].pitch>-159);
        }
        if(i%13==0)close.observe(fast,{-8.,7.4},24);
        assert(fast.personHits==1);
    }
    assert(maxStep<.31 && minimumHip<.09 && minimumHip>.06);
    assert(!fast.people[2].fall && !fast.personImpact && close.amount<.01);
    assert((physics::at(fast.personPose(2))-physics::at(fast.walkers[0])).magnitude()<.1);
    fast.reset();
    assert(!fast.personHits && !fast.people[2].active);
    std::printf("Forward, reverse, low-speed and fall recovery passed, peak displacement %.2f m/step\n",maxStep);
}
void shoeClearance(){
    // Brake beside a walker. A hip-only collision test can leave their
    // knees and shoes inside the nose long after the driver has stopped.
    Drive d;registerStreet(d);d.crowdEnabled=true;
    d.car={59.65,.30,0};d.speed=11.;
    for(int j=0;j<90;j++){
        d.update({0,-1});
        const auto g=personGait(d,1);
        const auto f=physics::heading(d.car);
        if(j>6)for(int k=0;k<2;k++){
            const auto sole=personFoot(g,k);
            const physics::XY from{sole.x-d.car.x,sole.y-d.car.y};
            const double x=std::abs(f.dot(from))-2.13;
            const double y=std::abs(f.cross(from))-.96;
            assert(std::max(x,y)>.085);
        }
        if(j==38){
            static_assert(walkerLook(1)==3 && seatedHeight(1)==.151);
            assert(d.personHits==1 && std::abs(g.bones[0].offset.z-seatedHeight(1))<.002);
        }
    }
}
void district(){
    Drive d;
    d.crowdEnabled=true;
    registerStreet(d);
    assert(d.peopleCount()==Drive::walkerTotal && d.activeTraffic()==Drive::trafficCount);
    int watching[Drive::walkerTotal]={},speaking[Drive::walkerTotal]={};
    double distance[Drive::trafficCount]={};
    for(int j=0;j<60*70;++j){
        d.update({});
        for(int i=0;i<d.activeTraffic();i++){
            distance[i]+=d.trafficSpeed(i)*step;
            assert(d.cars[i].lastHitTime<0.);
        }
        for(int i=0;i<d.peopleCount();i++){
            const auto& p=d.people[i];
            const auto pose=d.personPose(i);
            assert(std::isfinite(pose.x+pose.y+pose.yaw));
            assert((physics::at(p.pose)-physics::at(stroll(i,p.pathTime))).magnitude()<4.);
            assert(!p.down);
            if(i>=16){
                if(p.standing>.98 && p.attention>.98 && p.velocity.magnitude()<.01)++watching[i];
                if(personGait(d,i).socialSmile>.25)++speaking[i];
            }
        }
    }
    for(int i=16;i<Drive::walkerTotal;++i){
        if(Drive::companion(i)<0)assert(watching[i]>60);
        else assert(speaking[i]>60);
    }
    for(int i=0;i<d.activeTraffic();++i)
        assert(d.hasDriver(i+1)?distance[i]>length:distance[i]==0.);
    d.reset(true);d.crowdEnabled=true;
    assert(d.activeTraffic()==12 && d.peopleCount()==32);
    for(int i=0;i<600;i++)d.update({});
    for(int i=0;i<d.peopleCount();i++){
        assert(!d.people[i].active);
        assert(d.personPose(i).x==stroll(i,d.time).x);
    }
    d.showcase=true;
    assert(d.activeTraffic()==Drive::trafficCount && d.peopleCount()==Drive::walkerTotal);
    for(int i=0;i<d.activeTraffic();++i){
        const auto a=physics::at(d.trafficPose(i));
        for(int j=0;j<i;++j)assert((a-physics::at(d.trafficPose(j))).magnitude()>4.8);
    }
}
void crossingClearance(){
    // A yielding driver can leave a pedestrian on the opposite side of
    // the crossing. The walker with the clear route makes room and returns.
    Drive d;
    d.people[1].active=true;
    d.people[1].pose={61.22,-2.72,-turn};
    const physics::Body car{d.car,{}};
    const Pose path={61.,-2.72,turn};
    const auto room=d.passingOffset(0,path,car);
    assert(std::abs(path.x+room.x-d.people[1].pose.x)>.8);
    d.people[1].pose.y-=3.;
    assert(!d.passingOffset(0,path,car).magnitude());
}
void parkedCar(){
    // Traverse in both directions with the parked player blocking the
    // sidewalk. The pedestrian must not oscillate at the same waypoint.
    Drive d;registerStreet(d);d.crowdEnabled=true;
    d.car={4.8,7.32,0};
    double farthest=0;
    for(int j=0;j<20*60;j++){
        d.update({});
        const auto& p=d.people[2];
        const double u=std::max(0.,std::abs(p.pose.x-d.car.x)-2.13);
        const double v=std::max(0.,std::abs(p.pose.y-d.car.y)-.96);
        assert(std::hypot(u,v)>.19);
        farthest=std::max(farthest,p.pose.x);
        assert(!d.personHits && !p.down);
    }
    assert(farthest>9. && d.personPose(2).x<1.);
}
void fixedStep(){
    auto a=approach(3.35,18.),b=a;
    Clock full,half;
    for(int i=0;i<150;++i){
        full.advance(a,{},1./30);
        for(int j=0;j<4;++j)half.advance(b,{},1./120);
        assert(a.people[2].pose.x==b.people[2].pose.x && a.people[2].pose.y==b.people[2].pose.y);
        assert(a.people[2].fall==b.people[2].fall && a.speed==b.speed);
    }
    assert(a.personHits==1 && b.personHits==1);
}
}
int main(){
    nearMiss();witnessTiming();bumperContact();shoeClearance();district();crossingClearance();parkedCar();fixedStep();
    std::puts("Passed pedestrian contacts, avoidance, gaze, witnesses, animation, replay and fixed-step checks");
}

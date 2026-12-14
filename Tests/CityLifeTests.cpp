#include "Marina.h"
#include "Reactions.h"
#include <cassert>
#include <cstdio>

using namespace bw;

static void counters(){
    Mesh quay,lights,glasswork;
    marina(quay,lights,glasswork);
    Drive d;
    d.reset(true);
    d.crowdEnabled=true;
    constexpr int first=Drive::firstCounter;
    static_assert(Drive::replayWalkers>=first+Drive::counterCount);
    for(int i=first;i<first+Drive::counterCount;i++){
        const bool server=i%2;
        auto previous=personGait(d,i);
        double moved=0.,gesture=0.;
        int serving=0,resting=0;
        for(int k=1;k<60*32;++k){
            d.time=k*step;
            const auto visit=Drive::counterVisit(i,d.time);
            const auto g=personGait(d,i);
            assert(g.root.x==d.personPose(i).x && g.ground==d.personGround(i));
            assert(server?g.root.y>17.18 && g.root.y<17.84:g.root.y>14.65 && g.root.y<15.29);
            for(const auto& guest:patrons())
                assert((physics::at(guest.pose)-physics::at(g.root)).magnitude()>.73);
            const double dx=g.root.x-previous.root.x;
            assert(std::abs(dx)<1.34*step && std::abs(g.root.yaw-previous.root.yaw)<.08);
            assert(std::abs(dx/step-visit.velocity.x)<.024);
            moved+=std::abs(dx);
            if(visit.phase>.6 && visit.phase<3.4){
                const auto other=physics::at(d.personPose(i^1));
                const auto delta=other-physics::at(g.root);
                assert(delta.dot(physics::heading(g.root))>2.3 && dx==0.);
                if(g.socialSmile>.3)++serving;
                gesture=std::max(gesture,g.bones[8].pitch);
                for(int leg:{0,1}){
                    const V drift=personFoot(g,leg)-personFoot(previous,leg);
                    assert(std::hypot(drift.x,drift.y,drift.z)<.0001);
                }
            }
            if(visit.standing==1.)++resting;
            previous=g;
        }
        assert(moved>9. && serving>180 && resting>600);
        if(walkerLook(i)==3)assert(gesture>72.);
        d.time=0.;
    }
}

static void routeBudget(){
    Drive d;
    d.reset(true);
    d.crowdEnabled=true;
    for(int i=0;i<Drive::walkerTotal;++i){
        const int partner=Drive::companion(i);
        if(partner<0)continue;
        assert(Drive::companion(partner)==i);
        assert(walkerLook(i)!=walkerLook(partner));
    }
    int baseline=0,scheduled=0;
    for(int frame=1;frame<=1950;frame++){
        d.update({});d.update({});
        const auto forward=physics::heading(d.car);
        const auto eye=physics::at(d.car)-forward*7.25;
        for(int i=16;i<d.peopleCount();i++){
            const auto delta=physics::at(d.personPose(i))-eye;
            const double range=delta.dot(delta),depth=forward.dot(delta);
            const bool update=updateStride(frame,i,range,depth);
            if(frame==1 || range<900.)assert(update);
            if(frame==1 || range<900. || (frame+i)%(range>5625.?4:2)==0)++baseline;
            scheduled+=update;
        }
        for(int i=0;i<d.activeTraffic();i++){
            const auto car=physics::at(d.trafficPose(i));
            assert((car-physics::at(d.car)).magnitude()>4.8);
            for(int j=0;j<i;j++)assert((car-physics::at(d.trafficPose(j))).magnitude()>4.8);
        }
    }
    assert(scheduled<.75*baseline);
    std::printf("Extended cast used %d/%d pose updates during a 65 second replay.\n",scheduled,baseline);
}

int main(){
    counters();
    routeBudget();
    std::puts("Market routines, guest clearance, planted feet, replay spacing and pose scheduling passed.");
}

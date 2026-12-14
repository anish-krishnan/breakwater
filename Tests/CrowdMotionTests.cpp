#include "Reactions.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace bw;
void cycles(){
    for(int take=0;take<3;++take){
        const double h=1.e-5;
        const auto left=capture::sample(take,-h);
        const auto seam=capture::sample(take,0.);
        const auto right=capture::sample(take,h);
        const auto end=capture::sample(take,2.*pi);
        for(int j=0;j<capture::ChannelCount;++j){
            assert(std::abs(end.value[j]-seam.value[j])<1.e-9);
            assert(std::abs((left.value[j]+right.value[j]-2.*seam.value[j])/h)<.01);
        }
        double excursion[capture::ChannelCount]{};
        for(int k=0;k<240;++k){
            const auto frame=capture::sample(take,2.*pi*k/240.);
            for(double v:frame.value)assert(std::isfinite(v) && std::abs(v)<45.);
            for(int j=0;j<capture::ChannelCount;++j)
                excursion[j]=std::max(excursion[j],std::abs(frame.value[j]));
        }
        assert(excursion[capture::LeftArm]>9.);
        assert(excursion[capture::LeftLiftCm]>8. && excursion[capture::RightLiftCm]>8.);
        assert(excursion[capture::HipYaw]>4. && excursion[capture::HipRoll]>1.);
        for(double value:excursion)assert(value>.45);
    }
}
void companions(){
    Drive d;
    d.crowdEnabled=true;
    registerStreet(d);
    double maxRange=0.,minRange=100.,peak=0.,biggestTurn=0.;
    int responses[2]{};
    for(int frame=0;frame<3600;frame++){
        d.update({});
        for(int i:{4,5}){
            const int j=Drive::companion(i);
            const auto a=personGait(d,i),b=personGait(d,j);
            const auto delta=physics::at(b.root)-physics::at(a.root);
            const double separation=delta.magnitude();
            minRange=std::min(minRange,separation);
            maxRange=std::max(maxRange,separation);
            if(a.socialSmile>.1 && b.socialSmile>.1){
                assert(physics::heading(a.root).cross(delta)*a.lookYaw>0.);
                assert(physics::heading(b.root).cross(delta)*b.lookYaw<0.);
                if(walkerLook(j)==3)peak=std::max(peak,b.bones[8].pitch);
                if(a.socialSmile>.6)++responses[i-4];
            }
            biggestTurn=std::max(biggestTurn,std::abs(a.lookYaw));
            const auto base=gait(i,d.people[i].pathTime);
            for(int leg=0;leg<2;++leg){
                V drift=personFoot(a,leg)-personFoot(base,leg);
                assert(std::hypot(drift.x,drift.y)<.0001);
            }
        }
    }
    std::printf("Companion spacing %.2f to %.2f m, glance %.1f degrees, reply %.1f degrees.\n",
                minRange,maxRange,biggestTurn,peak);
    assert(minRange>.8 && maxRange<1.05 && responses[0]>50 && responses[1]>50);
    assert(biggestTurn>=41. && biggestTurn<45. && peak>70.);
}
void interruption(){
    Drive d;
    d.crowdEnabled=true;
    registerStreet(d);
    d.update({});
    assert(personGait(d,4).socialSmile>.3);
    d.parked=true;
    d.driver=d.personPose(4);
    d.driver.x-=1.;
    d.people[4].conversation=2.45;
    double smile=0.,gesture=0.,lag=0.;
    for(int i=0;i<60*18;i++){
        d.update({});
        const auto g=personGait(d,4);
        if(i<110){
            smile=std::max(smile,g.socialSmile);
            gesture=std::max(gesture,-g.bones[11].pitch);
        }
        lag=std::max(lag,std::abs(d.people[4].pathTime-d.people[15].pathTime));
        if(i==60)assert(!personGait(d,15).socialSmile);
    }
    assert(smile>.95 && gesture>6. && lag>1.5);
    assert(std::abs(d.people[4].pathTime-d.people[15].pathTime)<.04);
    d.disturbance(physics::at(d.personPose(4)));
    for(int i=0;i<20;++i)d.update({});
    assert(!personGait(d,4).socialSmile && !personGait(d,15).socialSmile);
}
}
int main(){
    cycles();
    companions();
    interruption();
    std::puts("Captured walk/jog cycles, reciprocal gestures, greeting interruption and regrouping passed.");
}

#include "WetStreet.h"
#include <cassert>
#include <cstdio>

using namespace bw;

int main(){
    static_assert(sizeof(wet::paints)/sizeof(wet::paints[0])==Drive::trafficCount);
    Drive d;
    d.car={8.,0.,0.};
    for(auto& car:d.cars)car.pose={90.,0.,0.};
    d.cars[0].pose={12.,2.,pi};
    d.cars[0].brakeHold=.2;
    d.cars[1].pose={-4.,0.,0.};
    PhoneQuality q;
    OnFoot foot;
    PlayerGait motion;
    const V eye{0.,0.,2.},ahead{1.,0.,0.};
    auto scene=[&](){return wet::select(d,eye,ahead,q,foot,motion,false);};
    auto initial=scene();
    assert(initial.cars[0].slot==0 && initial.cars[1].slot==1);
    assert(initial.cars[0].paint==0xff531c && !initial.cars[0].brake);
    assert(initial.cars[1].paint==wet::paints[0] && initial.cars[1].brake);
    assert(initial.cars[1].roof>initial.cars[0].roof && initial.cars[1].axis.x<-.99);
    assert(!initial.walker.weight);
    d.race.active=true;
    auto rival=scene().cars[1];
    assert(rival.paint==Drive::Race::lineup[0].tint && rival.roof==Drive::Race::lineup[0].roof);
    d.race.active=false;
    std::swap(d.vehicleIds[0],d.vehicleIds[1]);
    auto swapped=scene();
    assert(swapped.cars[0].paint==initial.cars[1].paint);
    assert(swapped.cars[1].paint==initial.cars[0].paint);
    assert(swapped.cars[0].roof==initial.cars[1].roof);
    assert(swapped.cars[1].brake && !swapped.cars[0].brake);
    auto back=wet::select(d,eye,{-1.,0.,0.},q,foot,motion,false);
    assert(back.cars[0].slot==2 && !back.cars[1].weight);
    // The mirrored torso of an actor on the curb is inside the wet road.
    d.people[0].active=true;
    d.people[0].pose={6.,7.55,0.};
    const auto person=scene().walker;
    assert(!person.driver && person.index==0 && person.weight>.95);
    assert(person.ground>.1 && person.hip>.75 && person.hip<1.);
    assert(std::abs(person.lateral[0]-person.lateral[1])>.01);
    d.people[0].fall=1.;
    assert(scene().walker.hip<person.hip*.25);
    d.people[0].pose.y=15.;
    assert(!scene().walker.weight);
    foot.active=motion.ready=true;
    foot.pose={3.,0.,0.};
    motion.soles[0].anchor={3.,-.125};
    motion.soles[1].anchor={3., .125};
    motion.soles[1].lift=.14;
    const auto player=scene().walker;
    assert(player.driver && player.weight==1.);
    assert(player.lateral[0]==-.125 && player.lateral[1]==.125);
    assert(std::abs(player.height[1]-.14)<1.e-5);
    q.toggle();
    assert(scene().cars[0].weight && !scene().cars[1].weight && scene().walker.driver);
    q.scale=65;
    assert(!scene().cars[0].weight && !scene().walker.weight);
    q.toggle();
    d.car={22.5,0.,0.};
    d.cars[0].pose={40.,0.,0.};
    assert(scene().cars[0].weight>0 && scene().cars[0].weight<.05);
    d.car.x=24.;
    assert(!scene().cars[0].weight);
    // Check the road-space camera subtraction through a complete replay.
    d.reset(true);
    d.crowdEnabled=true;
    int people=0,traffic=0;
    for(int frame=0;frame<3600;++frame){
        d.time=frame/60.;
        d.car=route(10.*d.time,2.5);
        const auto axis=physics::heading(d.car);
        const V camera{d.car.x-7*axis.x,d.car.y-7*axis.y,2.2};
        const auto cast=wet::select(d,camera,{axis.x,axis.y,-.16},q,{},{},false);
        assert(cast.cars[0].weight>0.);
        if(cast.walker.weight){
            assert(std::isfinite(cast.walker.height[0]+cast.walker.lateral[1]));
            ++people;
        }
        if(cast.cars[1].weight){
            assert(cast.cars[1].slot!=cast.cars[0].slot);
            ++traffic;
        }
    }
    assert(traffic>30 && people>30);
    std::printf("Wet road: 3600 frames, %d with two cars, %d with a walker. Identity and quality passed.\n",traffic,people);
}

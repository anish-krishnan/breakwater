#include "OnFoot.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>

using namespace bw;

static void walk(Drive& world,OnFoot& player,int ticks,FootInput input={}){
    for(int i=0;i<ticks;i++){
        world.update({});
        player.update(world,input,step);
    }
}

static void curbside(){
    Drive world;
    registerStreet(world);
    world.crowdEnabled=true;
    OnFoot player;
    const Pose original=world.car;
    assert(player.toggle(world) && player.entrySlot(world)==0);
    // Reach the parked sedan from the real spawn with a single stick move.
    player.update(world,{0,0,-.5},step);
    walk(world,player,132,{1,0,0,0,true});
    walk(world,player,20);
    const int slot=player.entrySlot(world);
    assert(slot==6 && world.isTheft(slot) && !world.hasDriver(slot));
    world.damage[0][0]=.42;
    world.dents[0].stamp(0,-.45,.42);
    world.damage[slot][1]=.27;
    world.dents[slot].stamp(1,.6,.27);
    world.wheel=2.4;
    assert(player.toggle(world) && !player.active && !world.parked);
    assert(world.vehicleId(0)==6 && world.vehicleId(slot)==0);
    assert(world.damage[0][1]==.27 && world.dents[0].location[1]==.6);
    assert(world.damage[slot][0]==.42 && world.dents[slot].location[0]==-.45);
    assert(world.trafficWheel(slot-1)==2.4 && world.wheel==0.);
    for(int i=0;i<60;i++)world.update({0,1});
    assert(world.speed>2. && world.car.x<-23.);
    for(int i=0;i<120;i++)world.update({0,0,1});
    const auto parked=world.trafficPose(slot-1);
    assert(parked.x==original.x && parked.y==original.y && world.trafficSpeed(slot-1)==0.);
    assert(player.toggle(world));
    player.pose={original.x,original.y-1.5,0};
    assert(player.entrySlot(world)==slot && !world.isTheft(slot) && !world.hasDriver(slot));
    assert(player.toggle(world) && world.vehicleId(0)==0 && !world.isTheft(slot));
    assert(world.damage[0][0]==.42 && world.dents[0].location[0]==-.45);
    world.reset(true);
    assert(world.demo && !player.toggle(world));
    for(int i=0;i<6;i++)assert(world.trafficPose(i).x==traffic(i,0).x);
    world.reset();
    for(int i=0;i<=6;i++)assert(world.vehicleId(i)==i && world.damage[i][0]==0.);
    assert(world.isTheft(6) && world.hasDriver(1));
}

static void occupied(){
    Drive world;
    OnFoot player;
    world.car={10.,5.,0};
    assert(player.toggle(world));
    world.cars[0].pose={-10.,2.5,0};
    player.pose={10.,2.5,-turn};
    walk(world,player,240);
    assert(world.trafficBrake(0) && world.readyToEnter(1));
    assert(player.entrySlot(world)!=1); // Still in front of the car.
    walk(world,player,60,{1});
    walk(world,player,120,{0,-1});
    walk(world,player,220);
    assert(world.trafficBrake(0) && player.entrySlot(world)==1 && world.hasDriver(1));
    const Pose waiting=world.trafficPose(0);
    assert(player.toggle(world) && world.car.x==waiting.x && world.vehicleId(0)==1);
    assert(!world.hasDriver(1) && world.hasDriver(0) && world.trafficSpeed(0)==0.);
    for(int i=0;i<90;++i)world.update({0,1});
    assert(world.speed>4. && world.car.x>waiting.x+3.);
}

static void restrictions(){
    Drive world;
    OnFoot player;
    assert(player.toggle(world));
    auto& car=world.cars[0];
    car.pose={2.,2.5,0};
    player.pose={2.,.5,turn};
    assert(!player.toggle(world) && player.active); // Moving.
    car.velocity={};car.spin=1.;
    assert(!player.toggle(world));
    car.spin=0.;car.recovery=.2;
    assert(!player.toggle(world));
    car.recovery=0.;
    assert(player.entrySlot(world)==1);
    world.addProp({2.,1.25},.18);
    assert(!player.toggle(world)); // Obstructed door.
    car.pose={60.,-108.1,0};
    player.pose={60.,-109.7,turn};
    assert(!player.toggle(world)); // Rail between the player and the car.
}

static void wholeFleet(){
    Drive world;
    world.crowdEnabled=true;
    constexpr int count=Drive::trafficCount;
    OnFoot player;
    for(int i=0;i<count;i++){
        world.cars[i].pose={10.*i,2.5,0};
        world.cars[i].velocity={};
    }
    // Take each vehicle, then reverse the sequence to reclaim every car.
    for(int i=0;i<2*count;i++){
        const int slot=i<count?i+1:2*count-i;
        const Pose target=world.trafficPose(slot-1);
        assert(player.toggle(world));
        player.pose={target.x,target.y-1.5,turn};
        assert(player.entrySlot(world)==slot && world.isTheft(slot)==(i<count));
        assert(player.toggle(world) && world.vehicleId(0)==(i<count?slot:slot-1));
        unsigned ids=0;
        for(int j=0;j<=count;j++)ids|=1u<<world.vehicleId(j);
        assert(ids==(1u<<Drive::vehicleCount)-1);
    }
    for(int i=0;i<300;i++)world.update({});
    for(int slot=1;slot<=count;slot++){
        assert(!world.hasDriver(slot) && !world.isTheft(slot));
        assert(world.trafficPose(slot-1).x==10.*(slot-1));
    }
}

int main(){
    curbside();
    occupied();
    restrictions();
    wholeFleet();
    std::puts("Vehicle theft, yielding, door checks, driving, parking, reclaim and reset passed.");
}

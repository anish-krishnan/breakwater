#include "Encounters.h"
#include "EncounterRun.h"
#include "Reactions.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>

using namespace bw;

static void review(){
    Drive d;
    registerStreet(d);
    Encounters actions;
    OnFoot foot;
    Clock timer;
    int exits=0,entries=0;
    for(int i=0;i<encounterRun::frames;i++){
        if(encounterRun::cut(i)){
            encounterRun::stage(d,i);
            foot={};actions={};timer={};
        }
        auto c=encounterRun::controls(i);
        if(c.vehicle){
            const int slot=foot.entrySlot(d);
            const auto door=foot.pose;
            const bool occupied=d.isTheft(slot) && d.hasDriver(slot);
            const bool stolen=d.isTheft(slot);
            assert(foot.toggle(d));
            actions.vehicle(d,door,stolen,occupied);
            if(foot.active)++exits;
            else {++entries;assert(stolen);}
        }
        if(foot.active)actions.tick(d,foot,timer,c.foot,c.talk,1./30.);
        else timer.advance(d,c.drive,1./30.);
        if(i==44)assert(actions.event==Encounters::Event::Hello && actions.target==2);
        if(i==80)assert(d.people[2].standing>.99 && d.people[2].velocity.magnitude()<.01);
        if(i==102)assert(actions.greet<0. && d.people[2].conversation>0. && !d.people[2].alarm);
        if(i==299)assert(d.vehicleId(0)==6 && d.speed>3. && !d.formerDrivers);
    }
    assert(exits==3 && entries==2 && d.formerDrivers==1 && d.vehicleId(0)==1);
    assert(d.peopleCount()==Drive::walkerTotal+1 && d.people[Drive::walkerTotal].active);
    for(int i=0;i<600;i++){
        d.update({0,.2});
        const auto g=personGait(d,Drive::walkerTotal);
        assert(std::isfinite(g.root.x+g.ground+g.bones[2].pitch));
    }
    assert(std::abs(lateral(d.people[Drive::walkerTotal].pose.x,d.people[Drive::walkerTotal].pose.y))>6.);
    d.reset();assert(!d.formerDrivers && d.incidentTime<0.);
}

static void rates(int hz){
    OnFoot actor;
    Clock timer;
    Drive d;
    Encounters act;
    assert(actor.toggle(d));
    d.walkers[0]={10.92,7.1,pi};
    d.walkers[1]={14.,7.1,pi};
    d.walkerCount=2;
    actor.pose={10.,7.1,0.};
    d.update({});
    for(int i=0;i<hz*2;i++){
        act.tick(d,actor,timer,{},i==0 || i==hz,1./hz);
        if(i==0)assert(act.event==Encounters::Event::Hello && act.target==2);
        if(i==hz)assert(act.event==Encounters::Event::None && act.greet>0.);
    }
    assert(act.greet<0. && d.people[2].conversation>0. && !d.people[2].alarm && !d.personHits);
    const int reply=act.reply;
    act.tick(d,actor,timer,{},true,1./hz);
    assert(act.reply==(reply+1)%6);
    d.addProp({10.46,7.1,0.},.1);
    assert(act.select(d,actor.pose)==-1);
    d.propCount=0;
    assert(act.select(d,{10.,7.1,pi})==-1);
}

static void customers(){
    Drive d;OnFoot actor;Clock timer;Encounters act;
    d.addGuest({4.9,7.1,pi});
    assert(actor.toggle(d));
    actor.pose={4.,7.1,0.};
    act.tick(d,actor,timer,{},true,.05);
    assert(d.greetedGuest==0 && act.event==Encounters::Event::Hello);
    assert(d.incidentTime<0.);
    d.reset();
    assert(d.guests.size()==1 && d.greetedGuest==-1);
    d.car={4.,5.6,0.};
    assert(!Orbit::clearPath(d,{4.,7.1},{4.,4.2}));
    assert(!Orbit::clearPath(d,{60.,-107.9},{60.,-109.6}));
}
int main(){
    review();
    for(int hz:{30,60,120})rates(hz);
    customers();
    puts("Encounters passed: greetings, occlusion, repeat replies, customers, two thefts and the displaced driver.");
}

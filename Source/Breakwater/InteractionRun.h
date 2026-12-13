#pragma once
#include "Drive.h"

// Editor regression scenes have known starting conditions. Every subsequent
// change in position, damage, reaction or particle trail comes from gameplay.
namespace bw::inspection {
struct Shot { Pose start;double initialSpeed;int ticks;Input controls; };
constexpr Shot shots[]={
    {{-25,4.65,0},14,52,{0,.32}},
    {{44.4,3.30,0},21,48,{}},
    {{40,-102.7,-turn},12,56,{0,.35}},
    {{62.1,-113.8,-turn},15,44,{0,.26}},
    {{56.8,-.83,0},11,15,{}},
    {{59.65,.30,0},11,39,{0,-1}}
};
// Optional frame sequences at 30 fps. The last shot includes recovery.
constexpr int duration[]={90,108,102,64,46,240};
constexpr int first=19,last=first+int(sizeof(shots)/sizeof(Shot))-1;
inline Input controls(int stage,int tick){
    // Stop braking at rest so the player does not shift into reverse.
    return stage==24 && tick>=65?Input{}:shots[stage-first].controls;
}
inline void start(Drive& d, int stage){
    const auto& shot=shots[stage-first];
    d.reset();
    d.crowdEnabled=true;
    d.car=shot.start;
    d.speed=shot.initialSpeed;
    d.elevation=groundHeight(d.car.x,d.car.y);
}
}

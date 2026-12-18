#pragma once
#include <cstdint>
#include "WharfAmbience.h"

namespace bw {
// Persistent, game-thread-only oscillator and filter histories, one per car.
struct MotorState {
    static constexpr int rate=48000;
    static_assert(rate==WharfAmbience::rate);
    WharfAmbience ambience{};
    double revs=850.,load=0.,speed=0.,slip=0.,gain=0.,cut=0.,thump=0.;
    double cycle=0.,slow=0.,intake=0.,rumble=0.,hiss=0.,low=0.,band=0.,low2=0.,band2=0.;
    std::uint32_t seed=832421;
    // Independent decay times for body thud, crumpling metal and loose trim.
    double hit=0.,metal=0.,chips=0.,mode=0.,velocity=0.,tick=0.,rattle=0.;
    double rough=0.,scuff=0.,pebble=0.,body=0.,contactLevel=0.;
    double carGain=1.,distanceGain=1.,heel=0.,sole=0.,toe=0.,footLow=0.,footVelocity=0.;
    int startLight=-1,signalSamples=0;
    bool shifting=false;
};
}

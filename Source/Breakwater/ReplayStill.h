#pragma once
#include "Drive.h"

namespace bw::stills {
// Fixed car positions for the editor walkthrough. At the ferry bend the
// showcase traffic occupies the coupe's mark at the old 25.4 second cue.
struct Shot { Pose car; double time; };
inline constexpr Shot shots[]={
    {{79,-116,-2.4},22.8}, {{29,2.5,.41},23.7},
    {{166,-6.,-1.12},24.5}, {{174,-37.,-.71},25.7},
    {{-53,-47.,2.15},28.0}, {{104,-102.5,-3.02},29.3},
    {{9,2.5,.02},30.6}, {{43,2.5,.18},31.9}
};
inline constexpr Shot camera(int stage){return shots[stage-11];}
}

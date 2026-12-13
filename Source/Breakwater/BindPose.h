#pragma once
#include "Street.h"

namespace bw {
// Neutral, straight-limbed world-space joints in metres. The sole sits
// at z=0. 419 mm thigh + 414 mm shin + 77 mm ankle gives a 910 mm hip.
inline V bindPoint(int part) {
    const double sign=part%2?-1.:1.;
    switch(part) {
        case 1: case 2: return {0,.089*sign,.910};
        case 3: case 4: return {.014,.185*sign,1.424};
        case 5: case 6: return {0,.089*sign,.491};
        case 7: case 8: return {.014,.185*sign,1.117};
        case 9: case 10: return {0,.089*sign,.077};
        case 11: return {0,0,1.045};
        default: return {0,0,.910};
    }
}
}

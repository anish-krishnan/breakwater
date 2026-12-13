#pragma once
#include "Street.h"
#include "Boulevard.h"

namespace bw {
// The first slots correspond exactly to streetObjects, in render order.
// Large fixtures use the same anchors as the geometry in street().
inline void registerStreet(Drive& world){
    for(const auto& item:streetObjects())world.addProp(item.pose,item.radius,item.mass,item.kind==8?.446:0.);
    for(double x:{-14.65,26.35,87.35})world.addProp({x,-6.57},.31);
    for(int j=-1;j<7;j++){
        world.addProp({j*21.+8,8.17},.22);
        world.addProp({j*21.+8,-6.95},.1);
    }
    for(double x:{12.,34.,78.,100.,122.})
        for(double dx:{-.8,0.,.8})world.addProp({x+dx,8.56},.32);
    for(int n=0;n<123;n++){
        double d=straight+(length-straight)*n/123.;
        double next=straight+(length-straight)*(n+1)/123.;
        if(n%6==2 && !approach(route(d,8.15)))world.addProp(route(d,8.15),.21);
        if(n%5==2)world.addProp(route(d,-7.2),.12);
        if(n%3==0 && !approach(route(d,8.99)) && !approach(route(next,8.99)))
            world.addProp(route(d,6.62),.095);
    }
}
}

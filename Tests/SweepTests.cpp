#include "Drive.h"
#include <cassert>
#include <cstdio>
using namespace bw;

int main(){
    // Rear-end strikes at eight offsets, alternating flush starts and
    // approaches with a small gap. At the outer offsets the final frame's
    // lateral overlap is smaller than a single tick's longitudinal travel.
    int hits=0,recovered=0;
    for(int j=0;j<128;j++){
        Drive d;
        const double station=j*length/128.;
        auto& a=d.cars[0];
        a.pose=route(station,2.5);
        const auto f=physics::heading(a.pose);
        a.velocity=f*10.;
        const auto start=physics::at(a.pose)-f*(j%16<8?4.4:4.425)+f.right()*((j%8-3.5)*.45);
        d.car={start.x,start.y,a.pose.yaw};
        d.speed=j%3==0?58.:37.;
        for(int i=1;i<6;i++){
            auto& b=d.cars[i];
            b.pose=route(station+40.*(i+1),i%2?-2.5:2.5);
            if(i%2)b.pose.yaw+=pi;
            b.velocity=physics::heading(b.pose)*(i%2?12.:10.);
        }
        d.update({});
        assert(d.hits==1 && d.damage[0][0]>0. && d.damage[1][1]>0.);
        assert(d.trafficSpeed(0)>13.);
        ++hits;
        // Remove the player from the struck vehicle's return path.
        d.car=route(station-70.,-2.5);
        d.speed=d.sideways=d.yawRate=0.;
        for(int k=0;k<720;k++)d.update({});
        assert(std::abs(lateral(a.pose.x,a.pose.y)-2.5)<1.);
        ++recovered;
    }
    // High-speed passing vehicles with lateral clearance should still miss.
    for(double sign:{-1.,1.}){
        Drive d;
        d.car={50.55,2.5+2.05*sign,0};
        d.speed=70.;
        d.update({});
        assert(d.hits==0 && d.speed>69.);
    }
    std::printf("Swept traffic: %d rear impacts, %d in lane after 12 s, two clear high-speed passes.\n",hits,recovered);
}

#include "Drive.h"
#include <cassert>
#include <cstdio>
using namespace bw;

// The six junctions share two axes. Both approaches must be stopped
// during clearance and race traffic must never receive a normal green.
void cycle(){
    using namespace wharfSignals;
    for(int frame=0;frame<42*60;frame++){
        double t=frame*step;
        const auto a=aspect(t,false),b=aspect(t,true);
        assert(a==Stop || b==Stop);
        assert(a==aspect(t+period,false));
        assert(aspect(t,false,true)==Caution || aspect(t,false,true)==Off);
    }
    assert(aspect(23.5,true)==Stop && aspect(23.5,false)==Stop);
    assert(aspect(41.5,true)==Stop && aspect(41.5,false)==Stop);
}

int simulate(double x,double y){
    using namespace wharfSignals;
    Drive d;
    d.wharf=true;d.reset();
    double last[Drive::trafficCount]={},road[Drive::trafficCount]={};
    d.car={x,y,pi};
    int passed=0,inboundCount=0;
    double waiting[Drive::trafficCount]={},longest=0.;
    int stopped[6]={},crossed[6]={};
    for(int j=0;j<int(12*60/step);j++){
        d.update({});
        for(int i=0;i<d.activeTraffic();i++){
            if(i==5)continue; // parked on Beach
            const auto& a=d.cars[i];
            const auto p=d.trafficPose(i);
            const double front=wharfSignals::progress(i,p)+a.lengthRadius;
            const double ds=std::remainder(front-last[i],wharfLength);
            if(j)road[i]+=ds;
            last[i]=front;
            waiting[i]=d.trafficSpeed(i)<.04?waiting[i]+step:0.;
            longest=std::max(longest,waiting[i]);
            if(!j)continue;
            for(int k=0;k<6;k++){
                const auto& line=lines[k];
                const auto state=aspect(d.time,line.across);
                const double beyond=std::remainder(front-line.station,wharfLength);
                if(beyond>=0. && beyond<ds && ds>0.){
                    ++passed;if(inbound(i))++inboundCount;++crossed[k];
                    assert(state!=Stop);
                }
                if(beyond<0. && beyond>-2. && d.trafficSpeed(i)<.04 && state==Stop)stopped[k]++;
            }
        }
    }
    for(int k=0;k<6;k++)assert(crossed[k]>70);
    assert(stopped[1] && stopped[2] && stopped[4] && stopped[5]);
    for(int i=0;i<d.activeTraffic();i++){
        assert(d.cars[i].lastHitTime<0.);
        if(i!=5)assert(road[i]>wharfLength*4.);
    }
    assert(!d.hits && !d.personHits);
    assert(inboundCount>120 && passed-inboundCount>120);
    assert(longest<60.);
    return passed;
}
int main(){
    cycle();
    // Include the streetcar stop, both travel directions and the point
    // where the player gets out to walk in the recorded gameplay route.
    const struct { double x,y; } positions[]={{26,-1.45},{86,-1.45},{19,-1.4},{60,-1.4},{8,-1.45},
                          {-50,-1.5},{-80,-1.6},{-104,-1.46},{86,1.4}};
    int total=0;
    for(auto p:positions)total+=simulate(p.x,p.y);
    std::printf("Wharf signals 9 x 12 simulated minutes, %d crossings, no red entries, no collisions or gridlock\n",total);
}

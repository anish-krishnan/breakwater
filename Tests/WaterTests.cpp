#include "Wash.h"
#include <cassert>
#include <cstdio>

int main(){
    using namespace bw;
    using namespace bw::marine;
    double minGap=1e6;
    for(int i=0;i<sailCount;i++){
        Mesh hull,lights,panes;
        sailboat(i,hull,lights,panes);
        assert(!hull.data.empty() && hull.data.size()/3<4000);
        for(const auto& v:hull.data){
            assert(std::isfinite(v.pos.x+v.pos.y+v.pos.z));
            assert(std::abs(v.n.x*v.n.x+v.n.y*v.n.y+v.n.z*v.n.z-1.)<.012);
        }
    }
    // Cover the loop joins and every turn in the three channels. The
    // bounding circles include the boat's narrow bow and stern overhangs.
    for(int frame=-90;frame<=5400;frame++){
        const double t=frame*.1;
        for(int i=0;i<sailCount;i++){
            const auto a=sail(i,t),b=sail(i,t+.01);
            const auto d=physics::at(b.p)-physics::at(a.p);
            assert(std::abs(a.z-waterline)<.061);
            assert(std::abs(a.roll)<.14 && std::abs(a.pitch)<.013);
            assert(std::abs(std::remainder(a.p.yaw-b.p.yaw,2*pi))<.002);
            if(underway(i)){
                assert(d.dot(physics::heading(a.p))>.015 && d.magnitude()<.021);
                assert(a.p.y<102.);
                // Remain outside the promenade, work yard and observation pier.
                assert(lateral(a.p.x,a.p.y)>19.);
                assert(a.p.x<50 || a.p.x>106 || a.p.y<0 || a.p.y>46);
            }else assert(d.magnitude()<.002);
            for(int j=i+1;j<sailCount+fixedCount;j++){
                const auto other=vessel(j,t);
                const double gap=(physics::at(a.p)-physics::at(other.pose)).magnitude()
                    -6.4*sizeOfBoat(i)-(other.yacht?11.1:6.4)*other.scale;
                minGap=std::min(minGap,gap);
                assert(gap>2.);
            }
        }
    }
    // Projection matches the camera ray to the mirrored object.
    for(double height:{2.9,3.8,5.})for(double z:{.1,1.,3.,7.}){
        const double q=mirrorFactor(height,z);
        assert(std::abs((1.-q)*height/z-q)<1e-8);
    }
    int peak=0,covered=0;
    auto sample=[&](double t,Pose car,bool colored){
        const auto f=physics::heading(car),eye=physics::at(car)-f*7.25;
        int marks=0;
        wash(t,{eye.x,eye.y,2.31},{f.x,f.y,0},[&](Ripple p){
            assert(std::isfinite(p.center.x+p.center.y));
            assert(std::abs(p.along.cross(p.across))>.0001);
            assert(p.alpha>0 && p.alpha<=1);
            ++marks;
        },colored);
        peak=std::max(peak,marks);
        return marks;
    };
    for(int j=0;j<14400;j++){
        auto p=route(j/4.,2.5);
        if(sample(j*.025,p,true)>0)covered++;
        p.yaw+=j*2.408;
        sample(j*.025,p,true);
    }
    const Pose bayView{174,-37.,-.71};
    const int full=sample(26.7,bayView,true),fallback=sample(26.7,bayView,false);
    std::printf("Water: %.2f m minimum hull gap, %d/14400 lap views with wake/contact, peak %d marks, east view %d colored / %d shadow-only.\n",minGap,covered,peak,full,fallback);
    assert(full>100 && fallback>=3 && fallback<full);
    assert(peak<=markCapacity);
}

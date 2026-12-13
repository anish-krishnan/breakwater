#include "Street.h"
#include <cassert>
#include <cstdio>
using namespace bw;
int main(){
    for(int i=-10000;i<20000;i++){
        double s=length*i/10000;
        Pose p=route(s,2.5),q=route(s+length,2.5);
        assert(std::abs(lateral(p.x,p.y)-2.5)<1e-6);
        assert(std::hypot(p.x-q.x,p.y-q.y)<1e-5);
    }
    Drive a,b; Clock ca,cb;
    for(int i=0;i<90;i++)ca.advance(a,{0,1},1./30);
    for(int i=0;i<360;i++)cb.advance(b,{0,1},1./120);
    assert(std::abs(a.car.x-b.car.x)<1e-7 && a.speed>15);
    for(int i=0;i<240;i++)a.update({0,-1});
    assert(a.speed<0 && a.speed>=-5);
    a.reset();for(int i=0;i<1800;i++){
        a.update({std::sin(i*.03),1});
        assert((std::abs(lateral(a.car.x,a.car.y))<9.11 || gravel(a.car.x,a.car.y)));
    }
    a.reset(true);
    for(int i=0;i<72000;i++)a.update({});
    assert(std::abs(a.travel-12000)<.001 && a.demo);
    Timing stats;
    for(int i=0;i<95;i++)stats.add(1./30);
    for(int i=0;i<5;i++)stats.add(.07);
    assert(stats.p95()==33 && stats.slow==5);
    const auto port=street(false,false);
    for(const auto& v:port.data)assert(v.rgb!=pavement && v.rgb!=0x427d8a);
    const auto water=bay();
    assert(water.data.size()==6);
    for(const auto& v:water.data)assert(v.n.z>.999 && v.pos.z< -1.5);
    for(const auto& mesh:{street(),port,skyline(),water,coupe(),pedestrian()}){
        assert(!mesh.data.empty() && mesh.data.size()%3==0);
        for(auto v:mesh.data){
            assert(std::isfinite(v.pos.x+v.pos.y+v.pos.z));
            assert(std::abs(v.n.x*v.n.x+v.n.y*v.n.y+v.n.z*v.n.z-1)<.01);
        }
        std::printf("%zu triangles\n",mesh.data.size()/3);
    }
    std::printf("Passed: %.1fm circuit, input, boundaries, timing, 20 simulated minutes, meshes\n",length);
}

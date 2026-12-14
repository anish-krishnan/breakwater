#include "Optics.h"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace bw;
int main(){
    using S=SolarVisibility;
    S map;
    const auto centre=S::centre();
    std::ifstream file("Content/Lighting/Sunset.bws",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    assert(map.load(bytes.data(),bytes.size()));
    int lit=0,dark=0,partial=0;
    for(int i=0;i<1000;i++){
        auto p=route(length*i/1000.);
        const float v=map.visibility({p.x,p.y,2.3});
        assert(v>=0 && v<=1.00001f);
        lit+=v>.95f;dark+=v<.05f;partial+=v>=.05f&&v<=.95f;
    }
    assert(lit && dark && partial);
    bytes.back()^=1;
    assert(!map.load(bytes.data(),bytes.size()) && map.visibility(centre)==0);
    Optics a,b;
    for(auto* lens:{&a,&b})assert(lens->step(centre,S::axis(),70,0,true,0,0,false));
    for(int i=0;i<60;i++)a.step(centre,S::axis(),70,33,true,1,1.f/60,false);
    for(int i=0;i<30;i++)b.step(centre,S::axis(),70,33,true,1,1.f/30,false);
    assert(a.shutter>.28f && a.sun>.98f && a.bloom>.39f && a.compensation<-.17f);
    assert(std::abs(a.sun-b.sun)<1.e-5 && std::abs(a.speed-b.speed)<1.e-5);
    assert(a.step(centre,S::axis()*-1,70,33,true,1,.03f,false));
    assert(a.sun==0 && a.shutter==0);
    assert(a.step(centre+V(12,0,0),S::axis()*-1,55,0,false,1,.03f,false));
    assert(a.speed==0);
    printf("Sun visibility over 1000 camera positions: %d clear, %d occluded, %d partial. Optics and cuts passed.\n",lit,dark,partial);
}

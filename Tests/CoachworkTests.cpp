#include "Coachwork.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main(){
    using namespace bw;
    auto wheel=coach::wheelFace();
    Mesh lights;
    coach::lamps(lights);
    for(auto* mesh:{&wheel,&lights})for(const Vertex& v:mesh->data){
        const auto n=v.n;
        assert(std::abs(n.x*n.x+n.y*n.y+n.z*n.z-1.)<.001);
    }
    int bevels=0,fasteners=0,diodes=0;
    for(const auto& v:wheel.data){
        const double r=std::hypot(v.pos.x,v.pos.z);
        assert(r<.28 && std::abs(v.pos.y)<.08);
        if(v.rgb==0xb7bbbc && r>.08 && r<.23){
            assert(v.n.y<-.3 && v.n.y>-.9999);
            ++bevels;
        }
        if(v.rgb==0xb7bbbc && r>.033 && r<.055 && v.pos.y<-.048 && v.n.y<-.99)++fasteners;
    }
    for(const auto& v:lights.data){
        assert(v.pos.x< -1.9 && v.pos.x> -2.25 && std::abs(v.pos.y)<.82);
        if(v.rgb==red){
            assert(-v.n.x+std::copysign(1.,v.pos.y)*.46*v.n.y>0.);
            ++diodes;
        }
    }
    assert(bevels && fasteners==5*6*3 && diodes==66*12);
    assert(wheel.data.size()/3<900 && lights.data.size()/3<1500);
    std::printf("Checked %zu wheel and %zu lamp triangles, five hex caps and %d LED lenses.\n",
        wheel.data.size()/3,lights.data.size()/3,diodes/12);
}

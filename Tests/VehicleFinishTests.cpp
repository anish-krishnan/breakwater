#include "VehicleFinish.h"
#include "Coachwork.h"
#include "Crush.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace bw;
void validate(const Mesh& mesh){
    assert(!mesh.data.empty() && mesh.data.size()%3==0);
    for(size_t i=0;i<mesh.data.size();i+=3){
        const V a=mesh.data[i].pos,b=mesh.data[i+1].pos,c=mesh.data[i+2].pos;
        V normal=(b-a).cross(c-a);
        double area=std::hypot(normal.x,normal.y,normal.z);
        assert(area>1e-7);
        for(size_t j=i;j<i+3;++j){
            V n=mesh.data[j].n;
            assert(std::abs(std::hypot(n.x,n.y,n.z)-1)<.0002);
        }
    }
}
}

int main(){
    using namespace bw;
    Mesh mirrors,rotors,led;
    finish::mirrors(mirrors);
    finish::rotors(rotors);
    finish::runningLights(led);
    validate(mirrors);validate(rotors);validate(led);
    assert(mirrors.data.size()/3<1500 && rotors.data.size()/3<1400 && led.data.size()/3<500);
    int boots=0,faces=0,amber=0;
    for(const auto& v:mirrors.data){
        const double y=std::abs(v.pos.y);
        assert(v.pos.x>.32 && v.pos.x<.57 && v.pos.z>.80 && v.pos.z<1.07 && y<1.19);
        if(y<.85 && v.pos.z<.855)++boots;
        if(v.rgb==0x12576771){
            assert(v.n.x<-.88);
            ++faces;
        }
        if(v.rgb==0x45e98e38)++amber;
        const double damage[]={.32,.0,.74,.43};
        const auto q=crush(v.pos,damage);
        assert(std::isfinite(q.x+q.y+q.z));
    }
    assert(boots && faces && amber);
    int cells=0;
    for(const auto& v:led.data){
        assert(v.pos.x>1.90 && v.pos.x<2.19);
        assert(std::abs(v.pos.y)>.74 && std::abs(v.pos.y)<.96);
        assert(v.pos.z>.52 && v.pos.z<.57);
        if(v.rgb==0xfff5da){
            assert(v.n.x>0 && v.pos.y*v.n.y>0);
            ++cells;
        }
    }
    assert(cells==44*6);
    for(const auto& v:rotors.data){
        const auto p=v.pos;
        const double radius=std::hypot(p.x,p.z);
        assert(radius>.066 && radius<.202);
        assert(p.y>-.018 && p.y<.034);
    }
    auto base=coach::wheelFace();
    const size_t before=base.data.size();
    finish::rotors(base);
    assert(base.data.size()==before+rotors.data.size());
    printf("Vehicle trim: %zu mirror, %zu running light, %zu rotor triangles per corner, %d optical cells.\n",
        mirrors.data.size()/3,led.data.size()/3,rotors.data.size()/3,cells/6);
}

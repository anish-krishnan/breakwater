#include "Crush.h"
#include "Bodywork.h"
#include <cassert>
#include <cstdio>
using namespace bw;
int main(){
    Drive d;
    Drive::Body a;
    a.pose={5.,1.,turn};
    d.dent(0,a,{0,1},{5.72,3.15},9.);
    auto& m=d.dents[0];
    auto* level=d.damage[0];
    assert(std::abs(m.location[0]+.72)<1e-6);
    assert(m.sample(0,-.72,level[0])>8*m.sample(0,.72,level[0]));
    auto bend=[&](double y){return 2.42-crush({2.42,y,.54},level,&m).x;};
    assert(bend(-.72)>bend(.72)*5.);
    const auto depth=bend(-.72);
    d.dent(0,a,{0,1},{4.28,3.15},9.);
    assert(bend(-.72)>=depth && bend(.72)>bend(0));
    for(int i=-2000;i<2000;i++){
        const auto x=i*.001;
        assert(std::abs(bend(x)-bend(x+.001))<.002);
    }
    assert(!wreckage(level,&m).data.empty());
    d.reset();
    assert(d.dents[0].revision==0 && std::abs(bend(-.72))<1e-5);
    std::puts("Verified localized bumper response, multiple impact sites, continuity and repairs.");
}

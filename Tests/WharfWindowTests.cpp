#include "WharfWindow.h"
#include <cassert>
#include <cstdio>
using namespace bw;
int main(){
    using namespace window;
    for(int i=-800;i<800;i++)assert(frame(i/8.)==1+((i+800)%8));
    Nearby sample{{0.,0.,1.55}};
    sample.offer({3,0,0},.17,5,2,.95);
    sample.offer({-1,0,0},.14,8,0,1.);
    sample.offer({0,-2,0},0,4,1,1.);
    sample.offer({-.5,0,0},.3,9,8,.97);
    assert(sample.selected(0,slots).tile==9*96+64);
    assert(sample.selected(1,slots).tile==8*96);
    assert(sample.selected(2,slots).tile==4*96+8);
    assert(sample.selected(1,1).weight==0.);
    assert(sample.selected(2,slots).weight==1.);
    sample.offer({0,2.05,0},0,2,1,1.);
    assert(sample.selected(2,slots).weight<.03);
    Nearby high{{0.,0.,28.}};
    high.offer({0,0,0},0,0,0,1.);
    assert(high.selected(0,slots).weight==0.);
    Drive d;d.wharf=true;d.reset();
    OnFoot foot;PlayerGait gait;
    int checked=0;
    for(int i=0;i<d.peopleCount();i++){
        const auto p=d.personPose(i);
        Nearby eye{{p.x,p.y,1.61+d.personGround(i)}};
        eye.moving(d,foot,gait);
        const auto closest=eye.selected(0,slots);
        assert(closest.range<.1 && closest.weight>0);
        const auto look=wardrobe::districtLook(i,walkerLook(i),true);
        assert(closest.tile/96==look && closest.tile%8==0 && closest.tile+7<1024);
        ++checked;
    }
    foot.active=true;foot.pose={75.,-9.,.5};gait.ready=true;
    Nearby fp{{75.,-9.,1.7}};
    fp.moving(d,foot,gait);
    assert(fp.selected(0,slots).tile==3*96);
    std::printf("Wharf windows: %d nearest walkers, first person, phase wrap, height and distance fading passed\n",checked);
}

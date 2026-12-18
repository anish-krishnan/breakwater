#include "WharfReel.h"
#include "WharfTour.h"
#include <cassert>
#include <cstdio>
using namespace bw;
int main(){
    int changed=0;
    wharfReel::View prev{};
    for(int i=0;i<wharfTour::frames+5;i++){
        auto shot=wharfReel::sample(i);
        if(shot.cut)changed++;
        else{
            V delta=shot.eye-prev.eye;
            assert(std::hypot(delta.x,delta.y,delta.z)<.062);
            V d=(shot.target-shot.eye).unit()-(prev.target-prev.eye).unit();
            assert(std::hypot(d.x,d.y,d.z)<.028);
        }
        const V d=shot.target-shot.eye;
        assert(std::hypot(d.x,d.y,d.z)>.64 && shot.fov>45 && shot.fov<=78);
        assert(shot.eye.z>.66 && shot.eye.z<2.51);
        prev=shot;
    }
    assert(changed==15);
    assert(wharfReel::cuts[changed-1].end==wharfTour::frames);
    std::printf("Camera continuity verified on %d detail tracks.\n",changed);
}

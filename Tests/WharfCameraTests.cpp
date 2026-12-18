#include "Orbit.h"
#include "TouchDrive.h"
#include <cassert>
#include <cstdio>
using namespace bw;
int main(){
    for(double aspect:{1.55,1.78,2.174,2.38}){
        TouchDrive touch;
        Finger f[5]{};
        f[0]={MenuLayout::street,MenuLayout::y,true};
        auto tap=[&](bool show){return touch.update(f,aspect,true,false,false,false,true,false,show);};
        auto input=tap(true);
        assert(input.eyes && !input.portrait && !input.vehicle && !input.panning);
        assert(!tap(true).eyes);
        f[0].down=false;tap(true);
        f[0].down=true;assert(!tap(false).eyes);
        f[0].down=false;tap(true);
        f[0].down=true;
        assert(!touch.update(f,aspect,true,true,false,false,true,false,true).eyes);
        OnFoot walker;
        walker.pose={77.,2.932,1.16};
        walker.pitch=-.115;
        walker.atWharf=walker.active=true;
        walker.weight=.89;
        Orbit camera;
        auto low=camera.eyes(walker,1./30.,aspect);
        assert(!low.showPlayer && low.arm==0 && low.fov>=73 && low.fov<=79.);
        assert(low.yaw==walker.pose.yaw && low.pitch==walker.pitch);
        assert(std::abs(low.eye.z-1.64)<.0001);
        walker.floorZ=.14;walker.eyeZ=1.78;
        double z=low.eye.z;
        for(int i=0;i<30;++i){
            auto raised=camera.eyes(walker,1./30.,aspect);
            assert(raised.eye.z>=z && raised.eye.z-z<.05);
            z=raised.eye.z;
        }
        assert(std::abs(z-1.78)<.0001);
        for(int i=0;i<240;i++){
            walker.phase=i*pi/30.;
            walker.eyeZ=1.78-.017*std::cos(2.*walker.phase);
            auto bob=camera.eyes(walker,1./60.,aspect);
            assert(wharfClear(bob.eye.x,bob.eye.y));
            assert(std::hypot(bob.eye.x-walker.pose.x,bob.eye.y-walker.pose.y)<.013);
            assert(std::abs(bob.eye.z-1.78)<.012);
        }
    }
    puts("Wharf first person touch ownership, 4 aspect ratios, curb damping and walking sway passed");
}

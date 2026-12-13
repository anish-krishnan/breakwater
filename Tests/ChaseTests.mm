#include "../Preview/Chase.h"
#include <cassert>
#include <cstdio>

int main() {
    @autoreleasepool {
        SCNNode *camera=[SCNNode node];
        for(int frame=0;frame<72000;frame++) {
            @autoreleasepool {
                auto car=bw::route(frame*bw::step*10,2.5);
                aimChaseCamera(camera,car);
                auto right=camera.simdWorldRight;
                auto up=camera.simdWorldUp;
                auto front=camera.simdWorldFront;
                assert(std::abs(right.y)<1e-5 && up.y>.97);
                assert(front.x*std::cos(car.yaw)+front.z*std::sin(car.yaw)>.97);
            }
        }
        std::puts("Passed: chase camera level and forward for 72,000 replay frames");
    }
}

#pragma once
#import <SceneKit/SceneKit.h>
#include "../Source/Breakwater/Drive.h"

inline void aimChaseCamera(SCNNode *camera, bw::Pose p) {
    const double x=std::cos(p.yaw), z=std::sin(p.yaw);
    camera.position=SCNVector3Make(p.x-7.7*x,3.15,p.y-7.7*z);
    // Using the previous camera up accumulates roll through successive corners.
    const simd_quatf heading=simd_quaternion(float(-bw::turn-p.yaw),simd_make_float3(0,1,0));
    const simd_quatf pitch=simd_quaternion(float(-std::atan2(3.15-.28,7.7+6)),simd_make_float3(1,0,0));
    camera.simdOrientation=simd_mul(heading,pitch);
}

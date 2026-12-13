#pragma once
#include "Seaway.h"

namespace bw::marine {
using physics::XY;

// A small, feathered mark in the water plane. RGB channels are linear
// radiances for M_Dust, not the sRGB albedo of the hull mesh.
struct Ripple {
    XY center,along,across;
    RGB tint;
    double alpha;
};
constexpr int markCapacity=600;
struct Vessel {
    Pose pose;
    double scale;
    RGB finish;
    bool yacht;
};
constexpr int fixedCount=5;
inline Vessel vessel(int i,double seconds){
    if(i<sailCount)return {course(i,seconds),sizeOfBoat(i),finishes[i%5],false};
    // Marina.h's moored motor yachts and work launches.
    constexpr Vessel fixed[]={
        {{6,16,0},1.035,0x115563,true},{{37,25.7,0},.94,0xf5edda,true},
        {{125,27,0},1.26,0x172734,true},{{188.77,-59.4,turn},1.,0x235e65,false},
        {{-68.77,-37.7,-turn},1.,0xc76438,false}};
    static_assert(sizeof(fixed)/sizeof(fixed[0])==fixedCount);
    return fixed[i-sailCount];
}

// Reflect a point above the sea by intersecting the sightline to its
// virtual image with the mean water surface.
inline double mirrorFactor(double eyeHeight,double height){
    return eyeHeight/(eyeHeight+height);
}

// Emit the contact layer only within the nearby water visible from this
// camera. All primitives are drawn in a single batch. No scene capture.
template<class Emit>
inline void wash(double seconds,V eye,V forward,Emit emit,bool color=true){
    const XY camera{eye.x,eye.y},view{forward.x,forward.y};
    const double height=std::max(.2,eye.z-waterline);
    for(int i=0;i<sailCount+fixedCount;i++){
        const Vessel boat=vessel(i,seconds);
        const auto p=boat.pose;
        const XY c=physics::at(p),delta=c-camera;
        const double range=delta.magnitude();
        if(range<.1 || range>108.)continue;
        double visible=limit((108.-range)/31.,0.,1.)*
            limit((delta.dot(view)-range*.53+19.)/9.,0.,1.);
        if(!visible)continue;
        const auto f=physics::heading(p),r=f.right(),toward=delta*(1./range),cross=toward.right();
        const double s=boat.scale,a=s*(boat.yacht?10.65:5.76),b=s*(boat.yacht?2.38:1.21);
        const bool moving=i<sailCount && underway(i);
        auto dab=[&](XY center,XY along,XY across,RGB tint,double alpha){
            if(alpha*visible>.005)emit(Ripple{center,along,across,tint,alpha*visible});
        };
        // The water is darkest immediately under the chines. Slight
        // overlap of three lobes avoids a hard lengthwise seam.
        for(int j=-1;j<=1;j++)
            dab(c+f*(j*a*.54),f*(a*.86),r*(b*2.34),0x010407,.72);
        // Fade small structure before it becomes subpixel. Keep the
        // broad contact lobes on the far side of the channel.
        visible*=limit((79.-range)/18.,0.,1.);
        if(!color || !visible)continue;
        const double phase=seconds*2.12+i*5.441;
        const double hullHalfWidth=std::hypot(cross.dot(f)*a,cross.dot(r)*b);
        const double hullHeight=(boat.yacht?1.75:1.09)*s;
        const RGB darkHull=boat.finish==0x8f3524||boat.finish==0xc76438?0x311412:
            (boat.finish&0xff0000)>0xa00000?0x383c40:0x081620;
        // Sample the vertical profile, then fragment its mirror image
        // along the wave crests. Color and width change with the actual
        // vessel, bearing, apparent height and distance from the camera.
        for(int k=0;k<20;k++){
            const double t=k/19.;
            const double u=std::sin(phase+k*2.15),v=std::cos(phase*.63+k*4.43);
            const double z=hullHeight*(t+.019*u)*2.2+.026;
            const double q=mirrorFactor(height,z);
            const double halfWidth=hullHalfWidth*q*(z>hullHeight?.59:.87);
            const XY center=camera+delta*q+cross*((.11*u+.14*v)*halfWidth);
            const double span=range*q*q*hullHeight*.098/height;
            dab(center,cross*(halfWidth*(.84+.31*v)),toward*(span*(1.+.45*u)),
                z<hullHeight?darkHull:0x142027,(.5+.21*v)*(1.-.7*t));
        }
        // A broken, extended patch of reflected canvas. Avoid projecting
        // remote masts all the way across the foreground water.
        if(moving)for(int k=0;k<11;k++){
            const double z=(2.3+k*.414)*s;
            const double q=mirrorFactor(height,z);
            const double u=std::sin(k*6.78+phase),v=std::cos(k*1.82+phase);
            const double w=(.95+3.45*std::abs(cross.dot(f)))*s*q;
            dab(camera+delta*q+cross*(v*w*.69),cross*(w*(1.+.44*u)),
                toward*(.119+.0032*range),0x556070,(.128+.067*v)*(1.-k/12.));
        }
        // Small, intermittently illuminated wavelets form a waterline
        // even on anchored hulls. Ripples travel aft relative to the boat.
        for(int j=0;j<11;j++){
            const double x=(j-5.)/5.5;
            const double ripple=std::cos(j*1.56+phase);
            const double beam=b*(1.1-.61*std::pow(std::max(0.,x),3.2));
            for(int k:{-1,1}){
                const double alpha=(moving?.245:.112)*(1.+k*ripple*.73);
                const auto edge=c+f*(x*a)+r*(k*(beam+.14+.068*ripple));
                dab(edge,f*(a*(.12+.035*ripple)),r*(.12+.06*k*ripple),0x8cabae,alpha);
            }
        }
        if(!moving)continue;
        // Follow the vessel's history instead of rotating a painted V at
        // each turn. The bow splits the surface and the stern leaves a
        // broader, fainter train. Foam dissipates as the wake expands.
        for(int j=0;j<14;j++){
            const double age=j*.60;
            const auto old=course(i,seconds-age);
            const auto h=physics::heading(old),side=h.right();
            const double u=std::sin(phase*.79+j*1.37),v=std::cos(j*1.82+phase);
            const double falloff=(1.-j/14.)*(1.-j/14.);
            const XY stern=physics::at(old)-h*a;
            dab(stern+side*(v*.29),side*(b+.19*age),h*(.87+.18*u),0x609492,
                (.24+.127*v)*falloff);
            for(int k:{-1,1}){
                const XY crest=physics::at(old)+h*(a*.93)-side*(k*(.24+.54*age+.081*u));
                const auto tangent=h+side*(k*.30);
                dab(crest,tangent*(1.16+.17*v),tangent.right()*(.21+.049*age),0xb1c8c9,
                    (.384+.14*k*u)*falloff);
                dab(stern+side*(k*(b+.48*age+.15*v)),h-side*(k*.19),side*(.32+.12*u),0x759c9b,
                    (.305+.085*v)*falloff);
            }
        }
    }
}
}

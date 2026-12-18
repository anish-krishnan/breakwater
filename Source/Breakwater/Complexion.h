#pragma once
#include "Expression.h"

// Bind-space masks stay on the skin through changes of gaze and head rotation.
// All coordinates below are in metres, referenced to each scan's own features.
namespace bw::face {
// Critically damped response of loose hair to turning and crosswind.
// Integrate the spring analytically to keep the same time constants when
// distant pedestrians are updated less frequently than the player.
struct HairMotion {
    double stamp=-1.,heading=0.,offset=0.,velocity=0.;
    double update(double clock,double facing,double wind){
        const double dt=clock-stamp;
        if(stamp<0. || dt<0. || dt>.25){
            velocity=0.;
            offset=wind;
        }else if(dt>0.){
            constexpr double omega=16.;
            const double turn=std::remainder(facing-heading,2.*pi)/dt;
            const double target=wind-limit(.0033*turn,-.016,.016);
            const double distance=offset-target;
            const double impulse=velocity+omega*distance;
            const double decay=std::exp(-omega*dt);
            offset=target+(distance+impulse*dt)*decay;
            velocity=(velocity-omega*impulse*dt)*decay;
        }
        heading=facing;
        stamp=clock;
        return offset;
    }
};
// Three soft masks ride in the unused vertex tint above the collar on
// street scans. Anchor the eye bags, lower lip and cheek to that scan's
// own landmarks. The mobile material only needs filtered vertex values.
struct Pigment {double socket,flush,oil;};
inline Pigment pigment(V p,int id){
    const auto& f=cast[id];
    const double y=1000.*p.y,z=1000.*p.z;
    const double side=std::abs(y-.5*(f.left+f.right));
    const double front=life::smooth((p.x-.032)/.049);
    const double dy=std::abs(y-(y<0?f.left:f.right));
    const double dz=z-(y<0?f.zLeft:f.zRight);
    auto patch=[](double a,double b){return 1.-life::smooth(a*a+b*b);};
    const double orbit=patch(dy/28.,(dz+5.)/20.);
    const double fold=patch((side-19.)/11.,(dz+50.)/24.);
    const double chin=patch((y-f.mouthY)/23.,(z-f.mouthZ+12.)/11.);
    const double shadow=front*std::max({.71*orbit,.45*fold,.83*chin});
    const double lips=patch((y-f.mouthY)/32.,(z-f.mouthZ)/11.);
    const double cheek=patch((side-39.)/39.,(dz+29.)/29.);
    const double ear=patch((side-84.)/23.,(dz+19.)/51.);
    const double nose=patch(side/21.,(dz+20.)/38.);
    const double brow=patch(side/53.,(dz-42.)/36.);
    const double blush=std::max(.73*ear,front*std::max({lips,.51*cheek,.38*nose}));
    const double shine=front*std::max({nose,.71*brow,.77*lips});
    return {shadow,blush,limit(.36+.64*shine-.24*ear-.18*cheek,0.,1.)};
}
// Low-frequency facial relief in bind space. The mobile scans have
// large triangles on the cheeks, so place the broad anatomical folds
// in the normals and cavity channel before packing the vertex stream.
// No cheek geometry moves and the registered eyelid seam stays fixed.
struct Relief { V slope; double shade=1.; };
inline Relief relief(V p,int id){
    if(p.x<.044f || p.z<1.50f || p.z>1.76f)return {};
    const auto& f=cast[id];
    const double y=1000.*p.y,z=1000.*p.z;
    const double sign=y<0.?-1.:1.;
    const double side=std::abs(y-f.mouthY);
    const double eye=sign*(y-(y<0.?f.left:f.right));
    const double dz=z-(y<0.?f.zLeft:f.zRight);
    const double mouth=z-f.mouthZ;
    const double front=life::smooth((p.x-.044)/.038)*(1.-life::smooth((side-58.)/17.));
    const double crease=(id==6 || id==9)?1.23:(id==2 || id==8)?.96:.73;
    auto band=[](double x){return 1.-life::smooth(x*x);};
    const double lid=(dz+11.4-.021*eye*eye)/6.7;
    const double trough=band(lid)*band(eye/25.);
    const double brow=(dz-15.+.012*eye*eye-.11*eye)/9.;
    const double ridge=band(brow)*band(eye/33.);
    const double nose=(side-13.+.39*(dz+30.))/7.;
    const double fold=band(nose)*band((dz+47.)/28.);
    const double ala=band((side-10.)/8.)*band((dz+35.)/5.6);
    const double lip=band((side-1.)/26.)*band((mouth+2.5)/8.);
    const double dimple=band((side-23.)/7.)*band(mouth/8.);
    const double chin=band((mouth+11.)/5.1)*band(side/20.);
    const double shadow=front*(crease*(.145*trough+.164*fold+.11*dimple)+
                              .24*ala+.108*chin+.048*lip);
    const double horizontal=sign*(.32*crease*nose*fold+.073*dimple+.063*ala);
    const double vertical=.35*brow*ridge-.36*crease*lid*trough-.121*ala+
                          .036*lip*(mouth+2.5)-.082*chin;
    return {V(0.,horizontal,vertical)*front,1.-limit(shadow,0.,.32)};
}

struct Finish {
    double oil, hair, u, v;
    V across;
};
inline Finish finish(V p,int id){
    const auto& f=cast[id];
    const double x=p.x,y=p.y,z=p.z;
    const double eye=.0005*(f.zLeft+f.zRight);
    const double side=std::abs(y-.0005*(f.left+f.right));
    const double front=life::smooth((x-.042)/.046);
    auto patch=[&](double dy,double dz,double width,double height){
        const double a=dy/width,b=dz/height;
        return 1.-life::smooth(a*a+b*b);
    };
    // Blue above the dye mask encodes a continuum from flushed cheeks/ears
    // through neutral skin to the shinier forehead, nose and lower lip.
    const double cheeks=patch(side-.048,z-eye+.026,.038,.035);
    const double ears=patch(side-.086,z-eye+.012,.024,.061);
    const double shine=std::max({patch(side,z-eye+.016,.024,.045),
        patch(side,z-eye-.038,.057,.034),
        patch(y-.001*f.mouthY,z-.001*f.mouthZ+.004,.028,.012)});
    const double oil=limit(.5+front*(.5*shine-.46*cheeks)-.38*ears,0.,1.);

    // Exclude brows, beanie and neck. Extend the two loose styles down over
    // the shoulders. The material additionally checks the actual atlas colour.
    const bool loose=id==0 || id==3;
    const double crown=life::smooth((z-eye-.029)/.036);
    const double flank=life::smooth((1.42*side-x+.024)/.069);
    const double scalp=life::smooth((z-eye+.072)/.062)*std::max(crown,flank);
    const double ends=loose?life::smooth((z-1.208)/.112)*
        std::max(life::smooth((side-.059)/.044),life::smooth((-x-.025)/.058))*
        (1.-life::smooth((side-.156)/.045)):0.;
    const double beard=id==2?front*(1.-life::smooth((z-eye+.052)/.025)):0.;
    const double hair=id==4?0.:std::max({scalp,ends,beard*life::smooth((z-1.528)/.042)});

    // Continuous projection across UV cuts. Vary the sweep in the short
    // haircuts. A fan around the part carries the long locks down the sides.
    const double spread=loose?6.4:3.1;
    const double bias=loose?.12:(id==2?-.52:.38);
    const double wave=loose?.006:.002;
    const double phase=(z-1.6)*34.+id;
    const double u=y*(1.+spread*x)+bias*x+wave*std::sin(phase);
    return {oil,hair,u*5.,(z-1.5+.31*x)*5.,
            {bias+spread*y,1.+spread*x,34.*wave*std::cos(phase)}};
}
}

namespace bw::face {
// Tapered groups of stray hairs grow from the scan itself. All seven points
// inherit the root's atlas texel, rig indices and weights. No masked material
// or extra mesh section is needed for the small change to the silhouette.
struct Lock {
    V points[7];
    static constexpr int triangles[15]={0,1,2,2,1,3,2,3,4,4,3,5,4,5,6};
};
inline bool flyaway(Lock& lock,V p,V n,int id,uint32_t seed){
    if(id==4)return false;
    const double height=p.z-.0005*(cast[id].zLeft+cast[id].zRight);
    const bool longHair=id==0 || id==3 || id==7 || id==9;
    const bool side=longHair && height>-.10 && std::abs(p.y)>.094 && p.x<.073;
    if(!side && (height<.038 || (height<.076 && p.x>.045)))return false;
    if(height<.024 && n.z<-.24)return false;
    // Keep the centre part clear of detached wisps over the forehead and
    // exclude the inward-facing seam between the tied bun and the crown.
    if(longHair && p.x>.061 && std::abs(p.y)<.046 && n.z<.75)return false;
    if(id==5 && (n.z<-.18 || (height<.093 && p.x<-.008)))return false;
    auto rand01=[&](){
        seed=1664525u*seed+1013904223u;
        return double(seed>>8)/16777216.;
    };
    seed*=0x9e3779b9u;
    if(rand01()>.39)return false;
    const double sign=p.y<0?-1.:1.;
    const double sway=rand01()-.5;
    const V growth=longHair ? V(-.31+sway,.64*sign,-1.):
                   id==5 ? V(-1.,-.3*p.y,.56+sway):
                   V(-.93,.38+sway,-.24);
    const V across=n.cross(growth);
    if(across.x*across.x+across.y*across.y+across.z*across.z<.04)return false;
    const V tangent=across.unit().cross(n).unit(),binormal=across.unit();
    const double length=(longHair?.035:id==1?.014:id==5?.017:.022)*(.53+.71*rand01());
    const double lift=(.0018+.005*rand01())*(id==1?.63:1.);
    const double width=(.00027+.00059*rand01())*(id==5?.68:1.);
    const V cross=(binormal+n*(rand01()*1.2-.6)).unit()*width;
    auto curve=[&](double t){
        return p+tangent*(t*length)+binormal*(sway*t*t*length*.26)
            +n*(-.0006+lift*t*(2.75-2.3*t)-length*length*3.9*t*t);
    };
    for(int j=0;j<3;j++){
        const double t=j*.344;
        lock.points[j*2]=curve(t)+cross*(1.-.74*t);
        lock.points[j*2+1]=curve(t)-cross*(1.-.74*t);
    }
    lock.points[6]=curve(1.);
    return true;
}
}

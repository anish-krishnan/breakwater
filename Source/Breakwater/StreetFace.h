#pragma once
#include "Expression.h"

namespace bw::face {
// A few of the street scans have little depth between the bridge and
// upper lip. Register the alae and lip seam to each scan's colour map.
// Positions are offsets in mm from the mouth landmark. Never applied to
// the separately authored portrait meshes.
struct MidFace {
    double offset,height,width,depth;
};
constexpr MidFace midface[]={
    {1.5,21.,9.2,1.8},{3.,23.5,11.8,.64},{-.1,23.5,10.4,.46},{-.6,24.,9.,.78},
    {3.,21.,9.1,6.2},{-.4,22.,8.4,6.7},{.3,21.2,10.6,.65},{0.,21.8,10.9,1.3},
    {-.3,24.8,10.5,.35},{1.5,22.,8.3,4.3}
};
inline double midfaceSpacing(V p,int id){
    if(p.x<.071 || p.z<1.55f)return 0.;
    const auto& f=cast[id];
    const double dy=1000.*p.y-f.mouthY,dz=1000.*p.z-f.mouthZ;
    const auto& nose=midface[id];
    const double lateral=std::abs(dy-nose.offset);
    if(lateral<18. && std::abs(dz-nose.height-1.)<8.)return .00545;
    if(nose.depth>3. && std::abs(dy-nose.offset)<13. && dz>10. && dz<49.)return .0062;
    if(std::abs(dy)<22. && std::abs(dz)<10.5)return .0062;
    return 0.;
}
// Keep the nose tip, the wings, the cupid's bow and the crease below
// the lip in one continuous field, including across texture cuts.
struct Modelling {double depth,cavity;};
inline Modelling model(double y,double z,int id){
    const auto& nose=midface[id];
    const double d=y-nose.offset,side=std::abs(d);
    const double h=z-nose.height-.072*d;
    const double a=side-nose.width;
    auto bell=[](double x,double v){return std::exp(-x*x-v*v);};
    const double tip=bell(d/9.8,(h-7.2)/8.);
    const double bridge=bell(d/9.,(h-18.)/15.);
    const double wing=bell((a-3.4)/4.9,(h-3.9)/5.);
    const double nostril=bell(a/4.6,(h-.08*a)/2.7);
    const double root=bell((a-7.)/3.6,(h-4.)/6.);
    const double channel=bell(y/3.9,(z-12.8)/5.6);
    const double swell=bell((std::abs(y)-4.8)/2.7,(z-12.)/5.5);
    const double arch=z-(id==7?.003*y*y:-.0015*y*y);
    const double bow=4.8+1.36*bell((std::abs(y)-6.4)/4.1,0.);
    const double seam=bell(y/23.,arch/2.);
    const double corners=bell((std::abs(y)-21.)/5.,arch/4.8);
    const double lower=bell(y/17.6,(arch+5.2)/3.6);
    const double upper=bell(y/17.1,(arch-bow)/3.2);
    const double chin=bell(y/16.,(arch+11.7)/3.4);
    const double bulb=nose.depth*(tip+.58*bridge);
    const double contour=bulb+(1.31+.28*nose.depth)*wing-.53*nostril-.51*root;
    const double lip=(id==2?.51:1.)*(1.31*lower+1.07*upper-.54*seam-.57*corners-.37*chin);
    const double cavity=.59*nostril+.126*root+.20*seam+.14*corners+.10*chin;
    return {contour+lip+.39*swell-.34*channel,limit(cavity,0.,.72)};
}
// Apply the gradient of the displacement to the shading normal and
// retain a little ambient occlusion in the nostrils and mouth corners.
// Runs once per shared bind mesh. Nothing is sampled during animation.
inline double sculptStreet(V& p,V& n,int id){
    if(p.x<.061f || p.z<1.55f || p.z>1.67f || std::abs(p.y)>.044f)return 1.;
    const auto& f=cast[id];
    const double y=1000.*p.y-f.mouthY,z=1000.*p.z-f.mouthZ;
    if(z<-21. || z>54.)return 1.;
    const double w=life::smooth((p.x-.061)/.033);
    const auto form=model(y,z,id);
    const double dy=model(y+.5,z,id).depth-model(y-.5,z,id).depth;
    const double dz=model(y,z+.5,id).depth-model(y,z-.5,id).depth;
    n=(n-V(0.,dy,dz)*(w*n.x)).unit();
    p.x+=float(.001*w*form.depth);
    return 1.-w*form.cavity;
}
}

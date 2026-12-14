#pragma once
#include "Expression.h"

namespace bw::face {
// The driver's source scan has centimetre-wide triangles across the lips
// and chin. Spend the smallest edges at the vermilion border and nose.
// Refine the moving lip line of the rest of the cast in their own frames.
inline double portraitSpacing(V p,int id){
    const double eye=eyeSpacing(p,id);
    if(eye>0.)return eye;
    if(id!=3){
        const auto& f=cast[id];
        if(p.x>.055 && std::abs(p.y-.001*f.mouthY)<.033 &&
           std::abs(p.z-.001*f.mouthZ)<.015)return .00315;
        return 0.;
    }
    if(p.z<1.545 || p.x<.012 || std::abs(p.y)>.118)return 0.;
    if(p.x>.079 && p.z>1.599 && p.z<1.658){
        if(std::abs(p.y+.001)<.032 && p.z<1.632)return .0028;
        if(std::abs(p.y+.002)<.022)return .00315;
    }
    if(p.z<1.712 && std::abs(p.y)<.081)return .0086;
    return .016;
}

inline double inner(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}

// Average the projections onto the two endpoint tangent planes. Keep a
// fraction of the linear midpoint and fade out at sharp creases. Welded
// normals guarantee identical results on duplicated texture boundaries.
inline V rounded(V a,V b,V na,V nb){
    const auto p=(a+b)*.5;
    const double amount=.245*life::smooth((inner(na,nb)-.48)/.47);
    return p+(na*inner(na,a-p)+nb*inner(nb,b-p))*amount;
}

// Fine relief in millimetres on the anterior surface of Walker3. Restrict
// the displacement to the face so the hair behind it stays untouched.
inline double relief(double y,double z){
    auto bell=[](double a,double b){return std::exp(-a*a-b*b);};
    const double side=std::abs(y+1.5);
    const double line=1616.3-.40*std::cos(side*.36)-.0021*side*side;
    const double h=z-line;
    const double bow=4.5+1.3*bell((side-6.)/3.6,0.);
    const double lips=1.38*bell(side/19.,(h+4.8)/3.5)
        +1.03*bell(side/19.,(h-bow)/3.1)-.81*bell(side/22.,h/1.95)
        -.7*bell((side-25.)/4.6,h/4.);
    const double nose=1.32*bell((side-12.6)/4.1,(z-1645.)/4.9)
        -1.06*bell((side-8.7)/3.4,(z-1641.)/2.25)
        -.72*bell((side-16.5)/3.1,(z-1646.)/5.5)
        +.95*bell(side/7.7,(z-1648.)/6.);
    const double philtrum=.42*bell((side-4.6)/2.3,(z-1629.)/6.4)
        -.47*bell(side/3.7,(z-1629.)/6.2);
    return lips+nose+philtrum;
}
inline void sculpt(V& p,V& normal){
    if(p.x<.075 || p.z<1.585 || p.z>1.669 || std::abs(p.y)>.053)return;
    const double y=1000.*p.y,z=1000.*p.z;
    const double w=life::smooth((p.x-.075)/.014);
    const double dy=w*(relief(y+.5,z)-relief(y-.5,z));
    const double dz=w*(relief(y,z+.5)-relief(y,z-.5));
    normal=(normal-V(0.,dy,dz)*normal.x).unit();
    p.x+=float(.001*w*relief(y,z));
}
}

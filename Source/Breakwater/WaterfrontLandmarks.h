#pragma once
#include "Street.h"

namespace bw {
namespace waterfront {

// Base is the centre of the terminal's sandstone stair core. Only the
// three faces visible from the island need dials and belfry openings.
inline void clockHouse(Mesh& stone,Mesh& glow,Mesh& glasswork,V base,double yaw){
    const V along(std::cos(yaw),std::sin(yaw),0),across(-along.y,along.x,0),up(0,0,1);
    constexpr RGB trim=0xe2d1b1, wall=0xb79879, shadow=0x514c41, copper=0x537e70;
    auto block=[&](double z,double w,double h,RGB color){
        stone.box(base+up*z,w,w,h,color,yaw);
    };
    block(15.,11.6,24.8,wall);
    block(14.86,13.74,1.19,trim);
    block(26.69,12.48,.78,shadow);
    block(27.18,13.19,.46,trim);
    block(32.29,10.85,9.84,trim);
    block(36.4,11.74,.41,shadow);
    block(36.83,12.71,.67,trim);
    block(40.5,9.64,6.68,wall);
    block(43.94,11.23,.63,trim);
    for(int side=-1;side<=1;side++){
        const V u=side?across*side:along,v=side?along*(-side):across;
        auto panel=[&](Mesh& mesh,double x,double y,double z,double w,double h,RGB tint){
            V p=base+u*(x-w*.5)+v*y+up*z,q=p+u*w;
            mesh.quad(q,p,p+up*h,q+up*h,tint);
        };
        for(int k=-1;k<=1;k++){
            panel(glasswork,2.69*k,5.92,16.01,1.73,9.13,0x2a3940);
            panel(stone,2.69*k,5.98,16.01,.22,9.13,trim);
            panel(stone,2.38*k,4.92,37.46,1.87,5.71,shadow);
            for(int l=0;l<6;++l)panel(stone,2.38*k,4.97,37.77+l*.82,1.86,.31,copper);
        }
        for(int k:{-1,1}){
            panel(stone,k*5.21,5.93,15.4,1.05,10.98,trim);
            panel(stone,k*4.72,5.57,27.48,.72,8.67,wall);
        }
        // Cast ring and opal enamel face. Raise hands and markers so their
        // separation survives depth quantisation on the opposite shore.
        V center=base+v*5.59+up*31.87;
        auto dial=[&](double hour,double r,double offset){
            double a=pi*hour/6.;
            return center+(u*std::sin(a)+up*std::cos(a))*r+v*offset;
        };
        for(int k=0;k<24;k++){
            double h=k*.5;
            glow.tri(center,dial(h,3.41,0),dial(h+.5,3.41,0),0xd5ae73);
            stone.quad(dial(h,3.41,0),dial(h,3.93,.09),dial(h+.5,3.93,.09),dial(h+.5,3.41,0),shadow);
            if(k%2==0)stone.quad(dial(h-.096,2.49,.146),dial(h-.096,3.14,.146),
                dial(h+.096,3.14,.146),dial(h+.096,2.49,.146),shadow);
        }
        for(double h:{5.85,10.}){
            V a=dial(h,-.57,.24),b=dial(h,h<6?2.17:2.98,.24);
            V edge=(b-a).cross(v).unit()*.186;
            stone.quad(a+edge,b+edge,b-edge,a-edge,0x202c32);
        }
    }
    // An eight-sided copper cap with a concave skirt, raised seams and
    // an illuminated lookout. The lower ring encloses all four corners.
    struct Ring {double z,r; RGB finish;};
    constexpr Ring rings[]={{44.21,8.12,0x395546},{44.84,7.41,copper},{46.12,5.03,copper},
        {49.86,2.69,shadow},{50.32,2.98,0xcb9855},{52.32,2.36,copper},{53.07,2.86,copper},
        {54.79,1.62,copper},{56.76,.38,shadow}};
    auto point=[&](int j,int k,double extra=0.){
        double a=k*pi/4;
        return base+(along*std::cos(a)+across*std::sin(a))*(rings[j].r+extra)+up*rings[j].z;
    };
    for(int k=0;k<8;k++)for(int j=0;j<8;j++){
        (j==4?glow:stone).quad(point(j,k),point(j,k+1),point(j+1,k+1),point(j+1,k),rings[j].finish);
        if(j>0 && j<6)stone.quad(point(j,k),point(j,k,.29),point(j+1,k,.29),point(j+1,k),shadow);
    }
    stone.pole(base+up*56.67,base+up*60.42,.23,shadow,6);
    glow.box(base+up*60.42,.74,.74,.85,0xf78842);
}

// One north-shore hotel between the two inland rows. Its crescent-shaped
// terraces pivot around fixed cores. The uppermost floor is a viewing deck.
inline void terraces(Mesh& solid,Mesh& glow,Mesh& panes,V center,double yaw){
    const V axis(std::cos(yaw),std::sin(yaw),0),front(-axis.y,axis.x,0),up(0,0,1);
    constexpr int floors=23,segments=16;
    constexpr double pitch=3.69,roof=floors*pitch+2;
    constexpr RGB stone=0xdacfb6,bronze=0x775e4d;
    auto point=[&](int k,double height,double lip,double rotate){
        double a=pi*(k-8)/12.,r=1.+lip+.074*std::cos(3.*a+rotate);
        return center+axis*(18.6*r*std::sin(a))+front*(13.*r*std::cos(a))+up*height;
    };
    solid.box(center+up*(roof*.5),20.4,9.,roof,bronze,yaw);
    for(int k=0;k<segments;k++){
        V a=point(k,1.,0.,0.),b=point(k+1,1.,0.,0.);
        panes.quad(b,a,a+up*roof,b+up*roof,k%3?0x41616a:0x4e6878);
        for(int f=0;f<=floors;f++){
            double h=2+f*pitch;
            V p=point(k,h,.173,.341*f),q=point(k+1,h,.173,.341*f);
            V lip=up*(f==floors?1.24:.57);
            solid.quad(q,p,p+lip,q+lip,f%7?stone:0xb78861);
            solid.quad(a+up*(h-1),p,q,b+up*(h-1),0x463e39);
            if(f==floors)continue;
            V rail=up*1.32;
            panes.quad(q+lip,p+lip,p+rail,q+rail,0x597578);
            if((k*17+f*11)%19<3){
                V delta=front*.146+up*(h+.37),u=a+delta,v=b+delta;
                glow.quad(v,u,u+up*1.68,v+up*1.68,k%2?0xa57c57:0xccab74);
            }
        }
    }
    panes.box(center+up*(roof+3.22),22.,13.,6.46,0x394c5b,yaw);
    solid.box(center+up*(roof+6.39),24.,15.,.82,stone,yaw);
    for(int k=-4;k<=4;k++){
        V base=center+axis*(k*2.61)+front*6.92+up*(roof+1.12);
        solid.quad(base,base+up*5.,base+up*5.+axis*.36,base+axis*.36,bronze);
    }
    V rim=center-axis*11.7+front*7.53+up*(roof+6.23);
    glow.quad(rim,rim+up*.26,rim+up*.26+axis*23.4,rim+axis*23.4,0xf7bb77);
}
} // namespace waterfront
} // namespace bw

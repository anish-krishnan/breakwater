#pragma once
#include "Street.h"

namespace bw::coach {
// The template rim's local -Y side faces outwards on both axles.
// One opaque section per player wheel, attached to the existing wheel
// transform so braking, reverse and steering all use the same rotation.
inline Mesh wheelFace(){
    Mesh face;
    constexpr RGB gunmetal=0x494e54,edge=0xb7bbbc,rotor=0x626465,blackout=0x151719;
    auto point=[](double a,double r,double y){return V(r*std::cos(a),y,r*std::sin(a));};
    auto band=[&](double r0,double y0,double r1,double y1,RGB tint,int n){
        for(int i=0;i<n;i++){
            const double a=2*pi*i/n,b=2*pi*(i+1)/n;
            face.quad(point(a,r0,y0),point(a,r1,y1),point(b,r1,y1),point(b,r0,y0),tint);
        }
    };
    band(.046,.041,.202,.041,rotor,40);
    band(.202,.041,.243,.041,blackout,40);
    band(.243,.041,.256,-.046,gunmetal,40);
    band(.256,-.046,.264,-.052,edge,40);
    band(.264,-.052,.273,-.045,gunmetal,40);
    band(.019,-.043,.066,-.031,gunmetal,25);
    band(.066,-.031,.080,.042,blackout,25);
    // A rolled centre cap meets the shallow cone of the hub. Its bright
    // shoulder sits just proud of the five spoke roots.
    band(.017,-.051,.021,-.042,edge,20);
    for(int i=0;i<20;i++)
        face.tri({0,-.052,0},point(i*pi/10.,.017,-.051),point((i+1)*pi/10.,.017,-.051),blackout);
    // The shallow Y sections have a narrow machined ridge and dark bevels.
    auto spoke=[&](V a,V b,double wa,double wb){
        const auto u=V(0,-1,0).cross(b-a).unit();
        const auto nearEdge=u*wa,farEdge=u*wb,bevel=V(0,.013,0);
        face.quad(a-nearEdge*.78,b-farEdge*.78,b+farEdge*.78,a+nearEdge*.78,gunmetal);
        for(double s:{-1.,1.}){
            // Drop the outer edges off the face. Keep both chamfers
            // facing out so the highlight travels as the spoke rotates.
            const V p=a+nearEdge*s+bevel*.22,q=b+farEdge*s+bevel*.22;
            const V r=a+nearEdge*(s*.78),t=b+farEdge*(s*.78);
            if(s>0){
                face.quad(p,q,q+bevel,p+bevel,blackout);
                face.quad(r,t,q,p,edge);
            }else{
                face.quad(q,p,p+bevel,q+bevel,blackout);
                face.quad(t,r,p,q,edge);
            }
        }
    };
    for(int i=0;i<5;++i){
        const double a=i*2*pi/5.;
        const auto start=point(a,.045,-.042),fork=point(a+.07,.13,-.055);
        spoke(start,fork,.029,.018);
        for(int s:{-1,1})spoke(fork,point(a+.09+s*.26,.261,-.051),.015,.009);
        const V lug=point(a+pi/5,.044,-.049);
        face.pole(lug,lug+V(0,.017,0),.0085,edge,6);
        for(int j=0;j<6;++j){
            const double t=a+j*2*pi/30.;
            auto p=point(t,.177,.039);
            face.tri(p+V(.004,0,0),p+V(-.003,0,.004),p+V(-.003,0,-.004),blackout);
        }
    }
    return face;
}

// Contoured stop-light guides, recessed lens and separate optical elements.
// Keep them in the plate section so all details follow the same damage field.
inline void lamps(Mesh& m){
    constexpr RGB bezel=0x491d171b, lens=0x239b1423;
    for(int s:{-1,1}){
        const double y=s;
        const V a(-2.167,.435*y,.701),b(-2.114,.58*y,.711),
                c(-2.052,.687*y,.739),d(-1.955,.782*y,.765),
                e(-2.11,.517*y,.776),f(-2.04,.681*y,.773);
        auto bar=[&](V from,V to,int count,double radius){
            m.pole(from,to,radius*1.36,bezel,8);
            V lift(-.013,.006*y,0);
            m.pole(from+lift,to+lift,radius*.78,lens,6);
            // A dark gasket and rolled red polycarbonate rim frame the
            // light guide. One bevel per edge avoids a flat printed strip.
            const V across=(to-from).cross(lift).unit();
            for(int side:{-1,1}){
                const V inner=lift*1.49+across*(radius*.67*side);
                const V lip=lift*1.23+across*(radius*1.14*side);
                const V foot=lift*.41+across*(radius*1.48*side);
                auto rim=[&](V u,V v,RGB color){
                    if(side>0)std::swap(u,v);
                    m.quad(from+u,to+u,to+v,from+v,color);
                };
                rim(inner,lip,0x2491292b);
                rim(lip,foot,0x571b1d20);
            }
            for(int i=0;i<count;i++){
                const V x=from+lift*1.56+(to-from)*((i+.07)/count);
                const V z=from+lift*1.56+(to-from)*((i+.93)/count);
                // Two sides meeting at the glowing ridge, with gaps
                // exposing the continuous red diffuser between cells.
                const V w=across*(radius*.57);
                const V ridge=lift*.23;
                m.quad(x+ridge,z+ridge,z-w,x-w,red);
                m.quad(x+w,z+w,z+ridge,x+ridge,red);
            }
        };
        bar(a,b,8,.014);bar(b,c,6,.014);bar(c,d,6,.014);
        bar(a,e,5,.012);bar(e,f,8,.012);
    }
}
}

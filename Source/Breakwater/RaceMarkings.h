#pragma once
#include "Street.h"

namespace bw {
// Single switchable mesh for the start stripe and corner markers. Keep the
// turn arrows in the road plane so they can't obstruct the chase camera.
inline Mesh raceMarkings(){
    Mesh m;
    constexpr RGB white=0xfff7e8,orange=0xff8127;
    const double x=route(Drive::Race::line).x;
    for(int i=0;i<3;i++)for(int j=0;j<30;j++){
        const double a=x-.6+.4*i,b=-6.+.4*j;
        m.quad({a,b,.018},{a+.4,b,.018},{a+.4,b+.4,.018},{a,b+.4,.018},
               (i+j)%2?dark:white);
    }
    for(double start:{straight,straight+arc+side,length*.5+straight,length-arc}){
        for(double lead:{-12.,-6.,0.,6.,12.,18.,24.}){
            for(double edge:{-4.95,4.95}){
                auto point=[&](double s,double d){
                    const auto p=route(start+lead+s,edge+d);
                    return V{p.x,p.y,.021};
                };
                for(double sign:{-1.,1.}){
                    const auto a=point(.35,0.),b=point(-.85,sign*.58);
                    const auto c=point(-.16,sign*.58),d=point(1.04,0.);
                    if(sign>0)m.quad(d,c,b,a,orange);
                    else m.quad(a,b,c,d,orange);
                }
            }
        }
    }
    return m;
}
}

namespace bw {
inline Mesh wharfRaceMarkings(){
    Mesh m;
    auto at=[](double distance,double lane){
        const auto p=wharfRoute(distance,lane);
        return V(p.x,p.y,.026);
    };
    for(int i=0;i<3;i++)for(int j=0;j<18;j++){
        const double s=.4*(i-1.5),d=.4*(j-9.);
        m.quad(at(s,d),at(s+.4,d),at(s+.4,d+.4),at(s,d+.4),(i+j)%2?dark:0xfff7e8);
    }
    for(double half:{0.,wharfPath::halfLap})
    for(double start:{wharfPath::wide-wharfPath::shift,wharfPath::halfLap-wharfPath::arc-wharfPath::shift}){
        for(double lead:{-12.,-6.,0.,6.,12.,18.}){
            const double s=half+start+lead;
            for(double d:{-2.89,2.89})for(double edgeSign:{-1.,1.}){
                const auto a=at(s+.35,d),b=at(s-.85,d+edgeSign*.54);
                const auto c=at(s-.16,d+edgeSign*.54),e=at(s+1.04,d);
                if(edgeSign>0)m.quad(e,c,b,a,0xff8127);else m.quad(a,b,c,e,0xff8127);
            }
        }
    }
    return m;
}
}

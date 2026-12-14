#pragma once
#include "Life.h"
#include "Commuter.h"

namespace bw::touring {
// The four separate UV islands of the template's tintable body. Verify
// position as well as UV and check the area before cutting any openings.
// Coordinates are cm before the 13 cm suspension mount. FBX V points up.
enum Pane { Metal,Windshield,Side,Rear };
inline Pane pane(double u,double v,double x,double y,double z){
    if(z<75. || z>115.)return Metal;
    if(u>.093 && u<.217 && v>.907 && v<.992 && x>18 && x<106 && std::abs(y)<63)return Windshield;
    if(((u>.057 && u<.087)||(u>.016 && u<.050)) && v>.846 && v<.990 &&
       x>-71 && x<68 && std::abs(y)>55 && std::abs(y)<80)return Side;
    if(u>.233 && u<.311 && v>.918 && v<.975 && x<-91 && x>-154 && std::abs(y)<41)return Rear;
    return Metal;
}
// The coupe uses a full-resolution CPU mesh. Reject a decimated or
// differently packed fallback, even if the number of faces happens to
// match. Validate physical area and triangle counts on each pane.
struct Coverage {
    double front=0.,left=0.,right=0.,rear=0.;
    int windshieldCount=0,leftCount=0,rightCount=0,rearCount=0;
    void add(Pane paneId,double y,double cm2){
        if(paneId==Windshield){front+=cm2;++windshieldCount;}
        if(paneId==Rear){rear+=cm2;++rearCount;}
        if(paneId==Side && y<0.){left+=cm2;++leftCount;}
        if(paneId==Side && y>=0.){right+=cm2;++rightCount;}
    }
    bool complete()const{
        auto close=[](double area,double ideal){return area>.98*ideal && area<1.02*ideal;};
        return windshieldCount==112 && leftCount==53 && rightCount==53 && rearCount==106 &&
            close(front,7817.) && close(left,3199.) && close(right,3199.) && close(rear,4058.);
    }
};

// In the reflected view keep the two closest bodies. All positions are
// relative to the coupe to retain sub-metre precision on a phone GPU.
struct Return {
    double distance2=18.*18.;
    int id=0;
    Pose relative{};
    bool tall=false;
};
struct Neighbours {
    Return contact[2];
    void add(int id,Pose car,Pose origin,bool tall){
        car.x-=origin.x;car.y-=origin.y;
        const double d=car.x*car.x+car.y*car.y;
        if(!id || d>=contact[1].distance2)return;
        const int index=d<contact[0].distance2?0:1;
        if(!index)contact[1]=contact[0];
        contact[index]={d,id,car,tall};
    }
};

inline V axle(){return {.312,-.341,.849};}
inline life::Basis column(double turn){
    return life::pitch(-.347)*life::roll(-turn);
}
inline V grip(double turn,double sign){
    return axle()+column(turn).apply({0,.164*sign,.037});
}
inline Mesh steering(){
    Mesh m;
    constexpr RGB hide=0x89232629,stitch=0x8b973c31,alloy=0x457d8284;
    motorcoach::skin(m,36,8,1,hide,[](double u,double v){
        const double a=u*2*pi,t=v*2*pi;
        const double r=.168+.016*std::cos(t);
        return V(.019*std::sin(t),r*std::cos(a),r*std::sin(a));
    });
    for(int i:{-1,1}){
        m.pole({0,0,0},{0,.158*i,.032},.018,alloy);
        m.pole({-.005,0,0},{-.007,.15*i,.03},.012,hide);
        m.pole({0,0,0},{0,.024*i,-.163},.01,alloy);
    }
    m.pole({0,0,0},{.125,0,0},.039,hide,12);
    m.pole({.021,0,0},{-.022,0,0},.064,hide,16);
    m.pole({-.022,0,0},{-.025,0,0},.019,alloy,10);
    m.pole({0,-.008,.168},{0,.008,.168},.020,stitch);
    return m;
}

// Solve both arms against the actual steering rim, then express their
// rotations in the scan's chest and upper-arm frames. The seat origin
// locates the hips, not the soles of the standing character.
inline Gait seated(double turn,double time){
    Gait g{};
    g.bones[0].offset={-.103,-.341,.347};
    const auto back=life::pitch(.152+.004*std::sin(time*1.9));
    g.bones[11]=back.local({0,0,.135});
    g.lookPitch=-8.6;
    g.lookYaw=turn*18.;
    g.attention=.6;
    for(int i=0;i<2;i++){
        const double sign=i?1.:-1.;
        g.bones[1+i]={{0,.089*sign,0},114.,sign*2.,0};
        g.bones[5+i]={{0,0,-.419},-68.,0,0};
        g.bones[9+i]={{0,0,-.414},-32.,0,0};
        const V shoulder(.014,.185*sign,.379);
        const V target=grip(turn,sign)-g.bones[0].offset-g.bones[11].offset-back.apply(shoulder);
        constexpr double upper=.307,fore=.275;
        const double elbow=std::acos(limit((target.x*target.x+target.y*target.y+target.z*target.z
                                            -upper*upper-fore*fore)/(2*upper*fore),-1.,1.));
        const double lift=std::atan2(std::hypot(target.x,target.y),-target.z)
                         -std::atan2(fore*std::sin(elbow),upper+fore*std::cos(elbow));
        const auto arm=life::yaw(std::atan2(target.y,target.x))*life::pitch(lift);
        g.bones[3+i]=(back.inverse()*arm).local(shoulder);
        g.bones[7+i]={{0,0,-upper},elbow*life::degrees,0,0};
    }
    return g;
}

inline Mesh cabin(){
    Mesh m;
    constexpr RGB leather=0x88262a2c,trim=0x61202327,satin=0x465b6267,
                  suede=0xb9373431,welting=0x966d392c,carbon=0xad191b1e;
    // Floor, rear parcel shelf, bulkhead and a shallow dash following
    // the contours of the lower screen. Keep the view through both doors.
    m.box({-.05,0,.225},1.99,1.47,.055,carbon);
    m.box({-.825,0,.578},.092,1.43,.722,carbon);
    m.box({-1.127,0,.913},.84,1.03,.057,suede);
    m.box({.707,0,.617},.328,1.36,.483,carbon);
    motorcoach::skin(m,14,6,1,trim,[](double u,double v){
        const double y=(2.*v-1.)*.71;
        return V(.465+(.554-.5*y*y)*u,y,.875-.049*y*y-.094*std::pow(1.-u,5.));
    });
    m.box({.448,0,.761},.065,1.23,.115,leather);
    m.box({.408,0,.797},.007,1.21,.008,satin);
    m.box({.396,0,.806},.028,.24,.12,carbon);
    m.box({.379,0,.807},.008,.216,.103,0x1e284351);
    motorcoach::cushion(m,{.46,-.341,.852},{.144,.201,.086},trim,16);
    m.box({.072,0,.386},.933,.177,.287,trim);
    m.pole({.22,0,.51},{.201,0,.618},.016,satin);
    motorcoach::cushion(m,{.2,0,.62},{.041,.034,.035},leather);
    // A suspended interior mirror and tapered, bolstered bucket seats.
    m.pole({.323,0,1.244},{.24,0,1.149},.013,carbon);
    m.box({.241,0,1.149},.039,.212,.064,trim,.10);
    m.box({.22,-.002,1.149},.005,.196,.052,0x29414b50,.10);
    for(int sign:{-1,1}){
        m.box({-.036,.748*sign,.609},1.472,.057,.56,trim);
        m.box({-.02,.718*sign,.874},1.29,.016,.012,satin);
        const V middle(0,.341*sign,0);
        motorcoach::cushion(m,middle+V(.015,0,.288),{.32,.249,.070},leather,14);
        auto seat=[&](double u,double v){
            const double a=2.*pi*u;
            const double width=.184+.055*std::sin(pi*v);
            return middle+V(-.257-.145*v+.071*std::cos(a),width*std::sin(a),.317+.647*v);
        };
        motorcoach::skin(m,16,8,1,suede,seat);
        motorcoach::cushion(m,middle+V(-.402,0,.954),{.072,.184,.038},suede,14);
        for(int flank:{-1,1}){
            const V base=middle+V(-.201,.212*flank,.334);
            const V crown=middle+V(-.337,.15*flank,.938);
            m.pole(base,crown,.055,leather,10);
            const V seam(.038,.039*flank,0);
            m.pole(base+seam,crown+seam,.004,welting,5);
            m.pole(middle+V(-.383,.061*flank,.923),middle+V(-.4,.061*flank,1.063),.008,satin);
        }
        motorcoach::cushion(m,middle+V(-.403,0,1.074),{.078,.141,.098},leather,16);
        motorcoach::cushion(m,middle+V(-.371,0,1.073),{.052,.128,.087},suede,14);
    }
    return m;
}
}

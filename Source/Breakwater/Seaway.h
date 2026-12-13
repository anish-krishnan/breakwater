#pragma once
#include "Street.h"
namespace bw {
namespace marine {
constexpr RGB enamel=0xebe8d8,aluminium=0xa5b0af,chain=0x374248,bronze=0x726352;
const V up(0,0,1);
// Uncapped circular section for cable, rail, and standing rigging.
inline void tube(Mesh& m,V a,V b,double r,RGB color,int sides=4){
    V n=(b-a).unit(),u=n.cross(std::abs(n.z)<.92?up:V(1,0,0)).unit()*r,v=n.cross(u),last=u;
    for(int i=1;i<=sides;i++){
        double t=i*2*pi/sides;
        V p=u*std::cos(t)+v*std::sin(t);
        m.quad(a+last,a+p,b+p,b+last,color);
        last=p;
    }
}
}

inline void seaway(Mesh& m,Mesh& glow,Mesh& panes){
    using namespace marine;
    constexpr RGB steel=0xad482e,sunEdge=0xc4623c,shade=0x6d3127,concrete=0x958f83,
                  light=0xffd293,beacon=0xff4327;
    // Six hundred metres from abutment to abutment. Both suspension planes
    // meet the anchorages above concrete approach spans.
    m.box({54,123,9.78},612,13.8,.55,0x42464b);
    for(int k:{-1,1}){
        double y=123+k*6.47;
        m.box({54,y,9.47},612,.62,.81,steel);
        m.box({54,y,10.23},612,.33,.44,concrete);
        m.box({54,y,11.06},612,.16,.13,aluminium);
        m.box({54,y,10.73},612,.12,.095,chain);
        m.box({54,y-k*1.05,9.08},612,.66,1.04,shade);
        for(int x=-251;x<=359;x+=5)m.box({double(x),y,10.68},.105,.15,.76,chain);
        for(int i=0;i<68;i++){
            double x=-101+i*4.95;
            m.box({x,y,8.78},.19,.29,1.64,steel);
            tube(m,{x,y,8.07},{x+2.475,y,9.59},.136,sunEdge,3);
            tube(m,{x+2.475,y,9.59},{x+4.95,y,8.07},.136,sunEdge,3);
        }
        m.box({67.3,y,8.06},337,.38,.34,shade);
        for(int i=0;i<20;i++){
            double x=-240.+30*i+6*k;
            V foot(x,y,10.24),elbow(x,y,15.11),lens(x,y-k*1.78,15.64);
            tube(m,foot,elbow,.094,chain);
            tube(m,elbow,lens,.075,chain);
            m.box(lens,.48,1.16,.24,chain);
            glow.box(lens-up*.14,.414,1.05,.075,light);
        }
    }
    for(int sign:{-1,1}){
        double x=67.+sign*81.;
        m.box({x,123,-.17},9.8,25.6,3.45,concrete);
        m.box({x,123,1.49},10.3,26,.64,0x746b60);
        for(int k:{-1,1}){
            double y=123+k*8.37;
            V base(x,y,0);
            m.box(base+up*3.7,5.3,4.9,4.28,concrete);
            m.box(base+up*5.89,5.68,5.22,.66,shade);
            // Recessed web, flange plates and stepped pedestal on each tower.
            for(int segment=0;segment<3;segment++){
                double z=5.95+segment*13.55,w=3.51-.41*segment,d=2.72-.27*segment;
                m.box(base+up*(z+6.78),w,d,13.61,steel);
                for(int a:{-1,1})for(int b:{-1,1})
                    m.box(base+V(a*w*.46,b*d*.49,z+6.78),.53,.51,13.74,sunEdge);
                m.box(base+up*(z+13.52),w+.63,d+.6,.49,shade);
                for(int f=1;f<5;f++)
                    m.box(base+up*(z+2.7*f),w+.16,d+.16,.155,shade);
            }
            m.box(base+up*47.22,2.77,2.23,1.22,sunEdge);
            glow.pole(base+up*47.84,base+up*48.29,.27,beacon,6);
            for(int q:{-1,1}){
                m.box(base+V(4.94*q,0,0),.48,4,2.24,chain);
                glow.box(base+V(2.85*q,0,6.35),.34,.35,.39,k>0?0x49ef97:beacon);
            }
        }
        for(double h:{7.32,20.,32.5,44.8}){
            m.box({x,123,h},2.3,16.74,1.49,steel);
            for(int k:{-1,1}){
                m.box({x,123,h+k*.79},2.69,16.8,.19,shade);
                for(int j=0;j<8;j++)m.box({x+k*1.17,116.+2*j,h},.11,.15,1.49,sunEdge);
                if(h>10)tube(m,{x,123+k*7.4,h-4.24},{x,123+k*3.65,h-.57},.49,steel);
            }
        }
        for(int i=0;i<5;i++){
            double u=x+sign*(85+i*30);
            if(u < -249 || u>353)continue;
            m.box({u,123,.38},i?5.2:11.,17,4.58,concrete);
            for(int k:{-1,1}){
                m.box({u,123+k*4.6,5.36},i?2.61:8.,i?2.86:6.6,6.59,concrete);
                tube(m,{u,123+k*4.6,5.1},{u,123+k*6.5,8.59},.9,concrete);
            }
            m.box({u,123,8.6},i?3.47:10.,15.1,1.41,concrete);
        }
    }
    for(int k:{-1,1}){
        double y=123+k*7.97;
        auto strand=[&](int i){
            double x=67+i*4.5,t=std::abs(x-67);
            double h=t<=81?14.81+31.49*(t*t/(81.*81.)):46.3-(t-81)*.43;
            return V(x,y,h);
        };
        for(int i=-37;i<37;i++){
            V a=strand(i),b=strand(i+1);
            tube(m,a,b,.248,sunEdge,6);
            tube(m,a-up*.19,b-up*.19,.158,shade);
            if(i==-37||std::abs(i)==18)continue;
            V shoe(a.x,y,9.51);
            tube(m,a,shoe,.098,shade);
            m.box(shoe,.44,3.24,.39,steel);
            m.box(a,.51,.66,.78,shade);
            if(i%2==0)glow.box(a+up*.47,.28,.3,.32,light);
        }
    }
    // Vehicles on both carriageways, including regional coaches.
    for(int i=0;i<27;i++){
        int k=i%2?1:-1;
        double x=-235.+i*21.1+std::sin(89.*i)*8,y=123.+k*3.12;
        bool bus=i%7==0;
        double l=bus?11.6:4.7;
        RGB colors[]={0xb14d36,0xc0c8cd,0xe2bc7c,0x4e636a,0x213740};
        m.box({x,y,10.73},l,2.17,.95,colors[i%5]);
        panes.box({x,y,11.22+(bus?.71:.29)},bus?11.24:2.82,2.04,bus?1.62:.69,0x314956);
        m.box({x,y,bus?12.82:11.88},bus?11.66:2.4,2.09,.158,colors[i%5]);
        for(int j:{-1,1})glow.box({x+j*l*.5,y-.74,10.95},.17,.33,.24,k==j?light:beacon);
    }
}

constexpr int sailCount=17;
namespace marine {
constexpr double waterline=-1.525;
constexpr RGB finishes[]={0x0d3b4c,0xedebe2,0x8f3524,0xd9d6c6,0x355267};
constexpr double sizeOfBoat(int i){return .77+.095*((i*7)%6);}
constexpr bool underway(int i){return i%3!=1;}
// Each channel has two reaches and two equal-radius turns. Maintain a
// constant arc speed across the joins. Wake samples can predate t=0.
inline Pose course(int i,double seconds){
    if(!underway(i)){
        constexpr Pose moorings[]={{-33,33,.49},{24,70,2.91},{95,71,-.48},
                                   {171,30,-.28},{193,-113,.18},{-135,-104,1.63}};
        Pose p=moorings[i/3];
        const double swing=.081*std::sin(.176*seconds+2.31*i);
        p.yaw+=swing;
        // Swing around the bow line rather than rotating in place.
        physics::translate(p,physics::heading(p).right()*(-6.*swing));
        return p;
    }
    const bool east=i==11||i==12,west=i>=14;
    // Keep the full keel clear of the pier head, bridge, work launches
    // and opposite shore. Boats sharing a reach keep their spacing.
    const Pose origin=east?Pose{205.5,0,-turn}:west?Pose{-84.5,-102,turn}:Pose{-37,51.5,0};
    const double r=east?22.:west?16.5:20.;
    const double reach=east?96.:west?107.:195.;
    const double circumference=2*(reach+pi*r);
    constexpr double start[]={.96,0,.84,.061,0,.63,.226,0,.344,.495,0,.02,.44,0,.083,.574,0};
    double distance=std::fmod(start[i]*circumference+(east?1.83:west?1.57:2.06)*seconds,circumference);
    if(distance<0)distance+=circumference;
    const bool returning=distance>circumference*.5;
    if(returning)distance-=circumference*.5;
    const double a=std::max(0.,distance-reach)/r;
    const double x=std::min(reach,distance)+r*std::sin(a),y=r*(1.-std::cos(a));
    const auto f=physics::heading(origin);
    const auto p=physics::at(origin)+f*(returning?reach-x:x)+f.right()*(returning?2.*r-y:y);
    return {p.x,p.y,origin.yaw+(returning?pi:0.)+a};
}
struct Sailing {Pose p;double z,pitch,roll;};
inline Sailing sail(int i,double seconds){
    const auto p=course(i,seconds);
    const double phase=seconds*(.77+.056*(i%5))+2.41*i;
    const double heel=underway(i)?.067+.031*std::sin(p.yaw-.4):0.;
    return {p,waterline+.046*std::sin(phase)+.014*std::sin(phase*2.71),
            .012*std::sin(phase*.69),heel+.031*std::cos(phase*.83)};
}

// Seated at the helm. The crew's proportions are in metres, independent
// of the size of the vessel. Hands land on the scaled wheel rim.
inline void skipper(Mesh& m,int i,double scale){
    const RGB jacket=i%2?0x324657:0xc2c5bb,vest=i%3?0xe57c39:0xc0a03e;
    const RGB complexion=i%3==2?0x945e43:0xbc8865;
    const V seat=V(-5.54,0,1.57)*scale;
    auto ring=[&](double h,double x,double width,double depth,int j){
        const double a=2.*pi*j/8.;
        return seat+V(x+depth*std::cos(a),width*std::sin(a),h);
    };
    auto band=[&](double h,double x,double w,double d,double h2,double x2,double w2,double d2,RGB tint){
        for(int j=0;j<8;j++)
            m.quad(ring(h,x,w,d,j),ring(h,x,w,d,j+1),ring(h2,x2,w2,d2,j+1),ring(h2,x2,w2,d2,j),tint);
    };
    // Windbreaker, flotation vest, cap and visor.
    band(-.02,0,.158,.12,.25,.019,.154,.13,jacket);
    band(.18,.01,.169,.15,.47,.052,.215,.148,vest);
    band(.47,.052,.215,.148,.535,.06,.087,.092,vest);
    band(.535,.06,.064,.075,.613,.087,.065,.066,complexion);
    band(.58,.109,.061,.078,.663,.091,.09,.12,complexion);
    band(.663,.091,.09,.12,.69,.091,.09,.12,chain);
    band(.69,.091,.09,.12,.749,.081,.095,.116,complexion);
    band(.749,.081,.099,.128,.834,.08,.077,.089,jacket);
    band(.834,.08,.077,.089,.852,.08,.007,.009,jacket);
    m.box(seat+V(.209,0,.749),.121,.17,.012,jacket);
    for(int k:{-1,1}){
        const V knee=seat+V(.362,k*.161,-.034),elbow=seat+V(.089,k*.252,.218);
        const V grip=V(-5.11,k*.356,2.169)*scale;
        tube(m,seat+V(.02,k*.085,.04),knee,.087,chain,6);
        tube(m,knee,V(-5.04,k*.15,1.171)*scale,.064,chain,6);
        tube(m,seat+V(.045,k*.178,.457),elbow,.073,jacket,6);
        tube(m,elbow,grip,.049,jacket,6);
        m.pole(grip-up*.045,grip+up*.046,.052,complexion,5);
        tube(m,seat+V(.139,k*.137,.427),seat+V(.151,k*.06,.44),.021,enamel);
    }
}
}
inline Pose berth(int i){return marine::course(i,0);}

// Sea-level origin, bow local +X. Both sails use a bowed chord and taper
// aloft. Vary mast rake, freeboard, canvas, rig tuning and finish per berth.
inline void sailboat(int i,Mesh& m,Mesh& glow,Mesh& panes){
    using namespace marine;
    constexpr RGB canvas[]={0x455e66,0x9e4638,0x27425b,0x486873,0xb39164};
    RGB hull=finishes[i%5],cloth=canvas[(i+2)%5];
    const double scale=sizeOfBoat(i);
    auto pt=[&](double x,double y,double h){return V(x,y,h)*scale;};
    auto spar=[&](V a,V b,double r,RGB col){tube(m,a,b,r*scale,col,4);};
    auto block=[&](Mesh& mesh,double x,double y,double h,double w,double d,double height,RGB col){
        mesh.box(pt(x,y,h),w*scale,d*scale,height*scale,col);
    };
    auto section=[&](double t,int k,double u){
        double w=1.62*(1-.34*std::pow(1-t,6)-.993*std::pow(t,3.45));
        double deck=1.02+.17*std::pow(1-t,4)+.46*std::pow(t,4);
        return pt(-5.86+12.2*t+.74*(u-1)*t,k*w*(.58+.53*u-.11*u*u),-.43+(deck+.43)*u);
    };
    const bool close=i>=11 || i==1 || i==3 || i==8;
    for(int k:{-1,1}){
        for(int j=0;j<12;j++){
            double a=j/12.,b=(j+1)/12.;
            auto band=[&](double lo,double hi,RGB c){
                V l=section(a,k,lo),r=section(b,k,lo),s=section(b,k,hi),t=section(a,k,hi);
                if(k>0)m.quad(l,t,s,r,c);else m.quad(l,r,s,t,c);
            };
            band(0,.36,chain);band(.36,.406,enamel);band(.406,.904,hull);band(.904,1,enamel);
            V left=section(a,k,1),right=section(b,k,1),u=pt(0,0,.67);
            if(k>0)m.quad(section(a,0,1),section(b,0,1),right,left,0xb9956a);
            else m.quad(left,right,section(b,0,1),section(a,0,1),0xb9956a);
            spar(left+u,right+u,.021,aluminium);
            if(j%2==0)spar(left,left+u,.028,aluminium);
            if(close){
                spar(left+u*.52,right+u*.52,.014,chain);
                // Recessed cove and capped gunwale, following the hull flare.
                spar(section(a,k,.862),section(b,k,.862),.024,bronze);
                spar(left,right,.037,aluminium);
            }
        }
        if(close)for(double a:{.19,.31,.43,.55}){
            const V port=section(a,k,.697)+pt(0,k*.018,0);
            const V span=(section(a+.01,k,.697)-section(a-.01,k,.697)).unit()*scale;
            for(int layer:{0,1}){
                const double h=layer?.069:.092,w=layer?.16:.169;
                const V centre=port+pt(0,k*layer*.012,0);
                auto edge=[&](int q){
                    const double t=pi*q*.25;
                    return centre+span*(w*std::cos(t))+pt(0,0,h*std::sin(t));
                };
                for(int j=0;j<8;j++)
                    m.tri(centre,edge(j+(k>0)),edge(j+(k<0)),layer?0x17272c:aluminium);
            }
        }
        for(int j=0;j<4;j++)block(panes,-1.63+j*.83,k*1.016,1.42,.69,.042,.29,chain);
    }
    m.quad(section(0,1,0),section(0,-1,0),section(0,-1,1),section(0,1,1),hull);
    block(m,0,0,1.33,4.41,2.01,.55,enamel);
    block(m,0,0,1.62,4.37,2.11,.12,aluminium);
    block(m,-3.89,0,1.14,2.63,1.91,.18,bronze);
    for(int k:{-1,1})block(m,-3.91,k*.92,1.29,2.82,.32,.36,enamel);
    // Cockpit spray hood, sheet winches and furled canvas. The side profile
    // is especially visible from the ends of the island, below the sails.
    const double peakHeight=2.34+.08*(i%3);
    if(close){
        for(int k:{-1,1}){
            V aft=pt(-3.38,k*1.04,peakHeight),fore=pt(-2.45,k*.86,peakHeight-.025);
            V sill=pt(-2.,k*.98,1.67),back=pt(-2.95,k*1.1,1.37);
            m.quad(aft,fore,sill,back,cloth);
            spar(back,aft,.044,aluminium);
            spar(sill,fore,.031,enamel);
            spar(aft,fore,.041,cloth);
            V skylight=pt(-2.44,0,peakHeight+.093);
            panes.quad(sill,fore,skylight,pt(-2.,0,1.67),0x395461);
            m.quad(aft,fore,skylight,pt(-3.39,0,peakHeight+.14),cloth);
            spar(pt(-4.37,k*1.06,1.42),pt(-4.37,k*1.06,1.68),.114,chain);
            spar(pt(-4.37,k*1.06,1.62),pt(-4.37,k*1.06,1.71),.13,aluminium);
            spar(pt(-4.94,k*1.03,1.03),pt(-5.73,k*1.14,2.96),.042,aluminium);
            block(m,-3.97,k*.94,1.496,1.98,.335,.067,cloth);
            spar(pt(4.7,k*.501,1.79),pt(6.34,k*.057,2.18),.041,enamel);
            spar(pt(6.22,k*.061,1.38),pt(6.34,k*.057,2.18),.039,aluminium);
            glow.tri(pt(5.54,k*.4,1.95),pt(5.92,k*.28,1.974),pt(5.55,k*.4,2.11),k>0?0x73bba5:0xd86549);
        }
        spar(pt(-2.,0,1.67),pt(-2.44,0,peakHeight+.093),.044,enamel);
        spar(pt(-5.73,-1.14,2.96),pt(-5.73,1.14,2.96),.043,aluminium);
        block(m,-5.72,0,3.02,.63,2.36,.079,0x293e4e);
        for(int u=-1;u<=1;u++)block(m,-5.72,u*.622,3.074,.63,.03,.028,aluminium);
        block(m,1.36,0,1.72,.74,.95,.08,0x364c51);
        spar(pt(-5.11,0,1.02),pt(-5.11,0,1.96),.083,enamel);
        for(int j=0;j<10;j++){
            auto grip=[&](int l){return pt(-5.11,.44*std::cos(l*pi/5.),1.91+.44*std::sin(l*pi/5.));};
            spar(grip(j),grip(j+1),.032,chain);
            if(!(j%2))spar(pt(-5.11,0,1.91),grip(j),.016,aluminium);
        }
    }
    if(underway(i)){
        block(m,-5.56,0,1.33,.41,.56,.32,enamel);
        block(m,-5.56,0,1.53,.45,.61,.093,cloth);
        skipper(m,i,scale);
    }
    const double height=13.6+(i%3)*.84;
    V peak=pt(.45-.07*(i%3),0,height),bow=pt(5.89,0,1.42),goose=pt(.74,0,2.64);
    spar(pt(.8,0,1.49),peak,.101,enamel);
    spar(peak,bow,.027,aluminium);
    const V split=pt(-4.37,0,4.68);
    spar(peak,split,.022,chain);
    for(int k:{-1,1})spar(split,pt(-5.66,k*.91,1.19),.022,chain);
    spar(goose,pt(-4.39,.16,2.72),.091,aluminium);
    glow.pole(peak,peak+up*.15,.072,0xffe3ac,5);
    for(int k:{-1,1}){
        V lower=pt(.64,k*1.42,6.31),upper=pt(.56,k*.99,9.96);
        spar(lower,pt(.64,0,6.31),.041,enamel);
        spar(upper,pt(.56,0,9.96),.038,enamel);
        spar(peak,upper,.016,chain);spar(upper,lower,.018,chain);spar(lower,pt(-.12,k*1.53,1.02),.022,chain);
    }
    m.tri(peak-up*.18,peak-pt(1.28,.17,.47),peak-up*.75,0xdc523b);
    if(!underway(i)){
        spar(goose+up*.16,pt(-4.22,.16,2.94),.188,cloth);
        for(int j=1;j<6;j++)spar(pt(.77-j*.81,.11,2.63),pt(.77-j*.81,.11,3.09),.055,enamel);
        return;
    }
    for(int k:{1,-1}){
        auto chord=[&](double a,double h){
            V root=k>0?goose:bow,clew=k>0?pt(-4.29,.16,2.87):pt(1.43,.23,2.26);
            V leading=root+(peak-root)*h,leech=clew+(peak-clew)*h;
            // Tension is higher at the luff. Preserve a finite headboard
            // width at the peak and put the deepest draft forward of centre.
            const double reach=std::sin(a*pi)*(1.-.3*a);
            double camber=(.78+.08*(i%4))*reach*std::pow(1-h,.88);
            double roach=k>0?.42*std::sin(h*pi):.015;
            return leading+(leech-leading)*a+pt(-a*(.18*h+roach),camber,.083*reach*(1-h));
        };
        // Continuous shading over the sailcloth. Deliberately retain distinct
        // cross-cut panels at sewn seams without faceted checkerboard shading.
        auto normal=[&](double a,double h){
            auto diffA=chord(std::min(a+.015,1.),h)-chord(std::max(a-.015,0.),h);
            auto diffH=chord(a,std::min(h+.015,1.))-chord(a,std::max(h-.015,0.));
            return diffA.cross(diffH).unit();
        };
        for(int j=0;j<12;j++)for(int l=0;l<6;l++){
            double t=j/12.,u=(j+1)/12.,a=l/6.,b=(l+1)/6.;
            RGB sail=(j%3==0)?0xe1dccc:(j%3==1)?0xebe9de:0xe7e3d6;
            if(k>0 && (i%3==0 ? j==8 : j>=9))sail=cloth;
            if(k<0 && i%4==3 && l==5)sail=cloth;
            auto vert=[&](double x,double h){m.data.push_back({chord(x,h),normal(x,h),sail});};
            vert(a,t);vert(b,t);vert(b,u);vert(a,t);vert(b,u);vert(a,u);
        }
        auto tape=[&](double a,double b,double h,double width,RGB tint){
            V v=pt(0,.013,0);
            for(int j=0;j<4;j++){
                double l=a+(b-a)*j/4.,r=a+(b-a)*(j+1)/4.;
                for(int sideSign:{-1,1}){
                    auto at=[&](double t,double z){return chord(t,z)+v*sideSign;};
                    m.quad(at(l,h),at(r,h),at(r,h+width),at(l,h+width),tint);
                }
            }
        };
        if(close){
            for(int j=1;j<10;j++)tape(0,1,j/12.,.0031,0xb1b3ac);
            for(int j=0;j<12;j++)spar(chord(1,j/12.),chord(1,(j+1)/12.),.019,bronze);
            tape(0,1,0,.012,cloth);
            if(k>0)for(int j=1;j<=3;j++)tape(.57,1,.185*j,.0073,0xa2a49c);
        }
        if(k>0)for(int j=2;j<11;j+=3)spar(chord(.78,j/12.),chord(1,j/12.),.023,bronze);
    }
}
}

#pragma once
#include "Street.h"
namespace bw::wharf::star {
// SkyStar at the east end of the Triangle Lot. The 150 ft height and
// number of enclosed cabins are published. Pose and speed are estimates.
constexpr int count=36;
constexpr double yaw=-.682, radius=20.83;
inline V hub(){return {213.,-34.,24.09};}
inline double phase(double t){return 2.*pi*std::fmod(t,171.)/171.;}
inline V world(V p){
    return hub()+V(p.x*std::cos(yaw)-p.y*std::sin(yaw),p.x*std::sin(yaw)+p.y*std::cos(yaw),p.z);
}
inline V pivot(int i,double t=0.){
    double a=2.*pi*i/count+phase(t);
    return {0,radius*std::cos(a),radius*std::sin(a)};
}
constexpr RGB pearl=0xcdd4d2,metal=0x96a3ab,deck=0x536677;
// Underside of cabin is 1.023 m at the bottom of the arc. Keep all
// boarding structures inside the cabin sweep below it. Dimensions are
// estimated from the operator's observation wheel drawings. The ramp,
// entry and rail layout here interpret the current waterfront site.
constexpr double platformTop=.96, cabinWidth=2.638, cabinDrop=2.237;
inline void supports(Mesh& m){
    auto at=[](double x,double y,double z){return world({x,y,z-hub().z});};
    auto link=[&](V a,V b,double r,RGB color){m.pole(a,b,r,color,5);};
    for(int sign:{-1,1}){
        for(int end:{-1,1}){
            const auto p=at(6.67*sign,end*9.2,.81);
            m.pole(p,world({sign*3.79,0,0}),.483,pearl,10);
            m.box(p,2.19,2.86,1.41,deck,yaw);
            for(int i=0;i<3;i++)m.box(at(6.67*sign,end*9.2,.289+.34*i),2.24,2.89,.052,metal,yaw);
            const auto q=world({sign*3.79,0,0});
            for(double t:{.18,.39,.61,.81})
                m.pole(p+(q-p)*t,p+(q-p)*(t+.006),.518,metal,8);
        }
        m.pole(world({sign*5.49,5.46,-14.}),world({sign*5.49,-5.46,-14.}),.258,metal,7);
        m.pole(world({sign*4.4,0,0}),world({sign*4.65,0,0}),1.663,metal,18);
        m.pole(world({sign*4.6,0,0}),world({sign*4.73,0,0}),1.455,0xf0eeea,18);
    }
    m.pole(world({-4.51,0,0}),world({4.51,0,0}),1.266,pearl,12);
    m.box(at(0,0,.481),11.39,21.46,.91,deck,yaw);
    m.box(at(0,0,platformTop-.048),11.61,21.59,.096,metal,yaw);
    // Foreshortened boarding stair and separate sloped walkway.
    for(int i=0;i<6;i++)
        m.box(at(-7.62+i*.34,-2.54,.079*(i+1)),.347,3.56,.158*(i+1),metal,yaw);
    for(int s:{-1,1}){
        double y=-2.54+s*1.81;
        link(at(-7.7,y,.19),at(-7.7,y,1.16),.047,metal);
        link(at(-5.8,y,.89),at(-5.8,y,1.98),.047,metal);
        link(at(-7.77,y,1.12),at(-5.8,y,1.98),.041,pearl);
        // Horizontal rails at two heights and contrasting queue belts.
        for(double x:{-5.76,5.76}){
            for(int j=0;j<=12;j++){
                double t=-10.68+1.78*j;
                if(x<0 && t> -4.44 && t< -.68)continue;
                if(s==1)link(at(x,t,.914),at(x,t,2.071),.041,pearl);
                if(j<12 && !(x<0 && t> -5.4 && t< -.68))
                    link(at(x,t,1.772+s*.267),at(x,t+1.78,1.772+s*.267),.037,pearl);
            }
        }
        double xx=-6.79+1.02*s;
        for(int n=0;n<=5;n++){
            double rampY=.64+n*2.047,z=.955-.155*n;
            link(at(xx,rampY,z-.13),at(xx,rampY,z+1.03),.041,metal);
        }
        link(at(xx,.64,1.985),at(xx,10.875,1.21),.042,pearl);
    }
    V a=at(-7.81,.64,.955),b=at(-5.77,.64,.955),c=at(-5.77,10.875,.18),d=at(-7.81,10.875,.18);
    m.quad(a,b,c,d,deck);
    for(double x:{-7.81,-5.77}){
        V f=at(x,.64,.955),g=at(x,10.875,.18);
        m.quad(f,g,g-V(0,0,.156),f-V(0,0,.156),metal);
    }
    for(int i=0;i<12;i++){
        const auto u=at(-10.92,-10.8+1.94*i,.04);
        link(u,u+V(0,0,1.13),.049,deck);
        if(i==4 || i==5 || i==11)continue;
        for(double z:{.49,1.024})
            link(u+V(0,0,z),at(-10.92,-10.8+1.94*(i+1),z+.04),.037,metal);
    }
}
inline void rim(Mesh& m){
    for(int i=0;i<count;i++){
        const auto a=pivot(i),b=pivot(i+1);
        for(int j:{-1,1}){
            const V out(j*1.49,0,0),base(j*3.277,0,0);
            m.pole(base,a+out,.099,pearl,4);
            m.pole(base+((i%2)?a:b)*.094,((i%2)?b:a)+out,.061,metal,4);
            m.pole(a+out,b+out,.175,pearl,5);
            m.pole(a*.928+out,b*.928+out,.112,pearl,5);
            m.pole(a*.928+out,b+out,.081,metal,4);
        }
        m.pole(a-V(1.6,0,0),a+V(1.6,0,0),.164,metal,5);
    }
}
inline void cabin(Mesh& m,int n){
    m.box({0,0,-1.2},2.45,1.92,1.895,n==0?0x363c44:0x44596b);
    m.box({0,0,-.207},cabinWidth,2.029,.237,pearl);
    m.box({0,0,-1.986},2.501,1.913,2.*(cabinDrop-1.986),pearl);
    for(int sign:{-1,1}){
        m.box({1.236*sign,0,-1.059},.04,.078,1.486,metal);
        m.box({1.247*sign,0,-1.832},.051,1.88,.111,deck);
    }
    for(int s:{-1,1})for(int j:{-1,1})
        m.box({1.208*s,.936*j,-1.127},.117,.119,1.97,pearl);
}
}

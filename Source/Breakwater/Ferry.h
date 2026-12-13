#pragma once
#include "Frontages.h"
namespace bw {
inline void ferryHalls(Mesh& m,Mesh& glow,Mesh& panes){
    constexpr RGB zinc=0x355154,lintel=0xd2c4ae,metal=0x4e514e;
    for(int k:{-1,1}){
        const double x=60+k*94.;
        // Both end walls face an approach bend. Recess ticket kiosks beneath
        // a folded canopy with a louvred transom and enamel route sign.
        for(int sign:{-1,1}){
            const double y=-50.+sign*25.;
            auto at=[&](double u,double v,double z){return V(x-u*sign,y+v*sign,z);};
            auto box=[&](double u,double v,double z,double w,double d,double h,RGB tint){
                m.box(at(u,v,z),w,d,h,tint);
            };
            box(0,.05,.48,14,.14,.77,0x857c70);
            box(0,.48,4.16,14.12,1.04,.23,zinc);
            box(0,.09,7.88,14,.21,.27,lintel);
            for(int i=-3;i<=3;i++){
                double u=i*1.93;
                box(u,.11,2.36,1.87,.19,3.17,metal);
                panes.box(at(u,.216,2.38),1.64,.048,2.85,glass);
                box(u,.249,3.22,1.74,.034,.075,lintel);
                box(u,.26,1.3,1.73,.027,.04,0xd9a960);
                box(u,.36,4.36,.09,.85,.13,zinc);
                glow.box(at(u,.88,4.07),1.38,.08,.098,0xffd79b);
                box(u,.08,6.38,1.81,.13,1.74,zinc);
                for(int j=0;j<7;j++)box(u,.205,5.67+.218*j,1.81,.18,.06,0x60716e);
                if(i==0 || i==1){
                    box(u,.233,1.83,1.61,.08,3.42,0x29404a);
                    panes.box(at(u,.29,1.94),1.46,.038,2.93,glass);
                    box(u+(i?.59:-.59),.359,1.35,.046,.071,.62,lintel);
                }else{
                    box(u,.39,.914,1.78,.54,.09,lintel);
                    box(u,.35,1.91,.58,.07,.91,i%2?0x36645e:0xa45337);
                    for(int j=0;j<6;j++)box(u-.03,.398,2.21-j*.086,.31+.051*(j%3),.03,.022,cream);
                }
            }
            const char* name=k>0?"EAST FERRIES":"WEST FERRIES";
            box(0,.116,4.97,12.7,.29,1.31,0x19373c);
            for(int j=0;j<12;j++)
                port_arch::letter(glow,at((5.5-j)*.872,.286,4.97),V(sign,0,0),.866,name[j],0xffe1b5);
            for(int i:{-1,1}){
                box(i*6.87,.166,4.16,.18,.38,8.15,lintel);
                box(i*6.53,.31,4.16,.091,.11,8.13,zinc);
            }
        }
        for(int bay=0;bay<12;bay++){
            double y=-72.+4.*bay;
            auto at=[&](double d,double u,double z){return V(x+k*d,y+k*u,z);};
            for(int j:{-1,1}){
                panes.box(at(7.174,j*.949,3.86),.05,1.806,6.35,glass);
                m.box(at(7.24,j*.96,3.6),.13,1.95,.1,metal);
            }
            m.box(at(7.23,0,3.8),.15,.084,6.81,zinc);
            m.box(at(7.344,0,.48),.31,3.67,.72,0x92745e);
            m.box(at(7.305,0,4.92),.16,3.66,.995,zinc);
            glow.box(at(8.41,0,7.08),.23,2.94,.064,0xffd79b);
            const char* label=bay%3==1?"BOARD":"FERRY";
            for(int j=0;j<5;j++)
                port_arch::letter(glow,at(7.401,(2-j)*.506,4.92),V(0,-k,0),.48,label[j],0xebcca2);
            if(bay%3==1)for(int sideSign:{-1,1}){
                m.box(at(7.35,.78*sideSign,1.83),.17,1.53,3.39,metal);
                panes.box(at(7.45,.78*sideSign,1.78),.072,1.41,3.19,glass);
                m.box(at(7.54,.24*sideSign,1.33),.06,.05,.76,cream);
            }
        }
    }
}
}

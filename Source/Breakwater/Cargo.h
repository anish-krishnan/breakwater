#pragma once
#include "Street.h"

namespace bw {
// Cargo pivots sit on the apron. Paint chips and stamp plates travel
// with their shell, including when a drum is on its side.
inline void cargo(Mesh& m,int kind,int index){
    constexpr RGB zinc=0x918d81,iron=0x383d40;
    if(kind==8){
        constexpr RGB colors[]={0x1e5862,0x993d27,0xd9a143,0x31535d,0x386578};
        const auto paint=colors[index%5];
        auto rim=[](int i,double z,double r){
            const double a=i*pi/9.;
            return V(r*std::cos(a),r*std::sin(a),z);
        };
        const double z[]={0,.017,.034,.254,.269,.283,.390,.546,.601,.62,.641,.845,.866,.88};
        const double r[]={.283,.30,.289,.289,.302,.289,.289,.289,.289,.302,.289,.289,.30,.283};
        for(int i=0;i<18;i++){
            for(int j=0;j<13;j++){
                RGB tint=j==6?0xd3c8aa:j==0||j==12?iron:((j==3||j==8)&&((i+index)%4==1))?zinc:paint;
                m.quad(rim(i,z[j],r[j]),rim(i+1,z[j],r[j]),rim(i+1,z[j+1],r[j+1]),rim(i,z[j+1],r[j+1]),tint);
            }
            m.tri({0,0,.868},rim(i,.88,.283),rim(i+1,.88,.283),paint);
            m.tri({0,0,0},rim(i+1,0,.283),rim(i,0,.283),iron);
        }
        for(double dx:{-.192,.192})m.pole({dx,0,.872},{dx,0,.892},dx>0?.038:.021,zinc,8);
        m.box({.29,0,.471},.005,.136,.112,iron);
        for(int i=0;i<3;i++)m.box({.295,-.012,.497-.022*i},.004,i==0?.09:.057,.009,0xd0bf9c);
    }else{
        constexpr RGB wood[]={0x9f714c,0xbe925e,0xa77e54,0xc39968,0xaf8357};
        m.box({0,0,.495},1.025,.90,.77,0x553c2c);
        for(int j=-1;j<2;j++)m.box({.413*j,0,.064},.131,.94,.128,wood[0]);
        for(int i=0;i<8;i++){
            m.box({0,(i-3.5)*.113,.90},1.045,.109,.04,wood[(i+index)%5]);
            for(int s:{-1,1}){
                m.box({.522*s,(i-3.5)*.113,.507},.032,.109,.767,wood[(i+2*index)%5]);
                m.box({(i-3.5)*.134,.459*s,.507},.131,.032,.767,wood[(i+index)%5]);
            }
        }
        for(int s:{-1,1}){
            for(double h:{.154,.858}){
                m.box({.558*s,0,h},.045,.97,.132,wood[1]);
                m.box({0,.491*s,h},1.08,.044,.132,wood[0]);
            }
            m.box({s*.353,0,.923},.027,1.016,.009,iron);
            for(int t:{-1,1})m.box({s*.353,t*.513,.516},.027,.01,.82,iron);
            m.box({0,s*.48,.59},.258,.015,.19,0xe1d6ba);
            for(int j=0;j<12;j++)m.box({(j-5.5)*.016,s*.491,.59},j%3?.006:.012,.008,.088,iron);
        }
    }
}
}

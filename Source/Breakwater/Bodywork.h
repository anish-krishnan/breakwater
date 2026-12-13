#pragma once
#include "Street.h"

namespace bw {
// Coordinates are relative to the undamaged chassis pivot, with the 13 cm
// mounting lift included. Apply the shell's deformation to these vertices too.
inline Mesh wreckage(const double damage[4],const PanelDamage* map=nullptr){
    Mesh m;
    constexpr RGB rubber=0x191b1c,primer=0x716d67,alloy=0xb6b8b3,flake=0xdedcd2;
    auto strip=[&](V a,V b,V w,double taper,RGB color){
        m.quad(a-w,a+w,b+w*taper,b-w*taper,color);
    };
    for(int panel=0;panel<4;++panel){
        const bool flank=panel>=2,rear=panel==1;
        const double level=limit(damage[panel],0.,1.);
        if(level<=.001)continue;
        const double sign=panel==2?-1.:1.;
        // Hold the injury pattern stable while individual scars widen.
        std::uint32_t seed=0x7c251e49u+std::uint32_t(panel)*0x63e69u;
        auto rand01=[&](){seed=1664525u*seed+1013904223u;return double(seed>>8)/16777216.;};
        auto noise=[&](){return rand01()*2.-1.;};
        const double site=map?map->location[panel]:0.;
        const double corner=site<0 || (site==0 && damage[2]>damage[3])?-1.:1.;
        // Local approximations to the door shoulder, rear wing and front
        // painted nose. The projected ribbons follow the curvature.
        auto paint=[&](double u,double v){
            if(flank)return V(u,sign*(1.018-.027*u-.19*(v-.62)),v);
            if(rear)return V(-1.986+.071*std::abs(u),u,v);
            return V(2.468-.53*u*u-1.26*(v-.46),u,v);
        };
        const V across=flank?V(0,sign,0):V(rear?-1.:1.,0,0);
        const V vertical=flank?V(0,-.19*sign,1):V(rear?0.:-1.26,0,1);
        // Scoring runs parallel to the metal's travel. Adjacent narrow bright
        // edges, dark cuts and broken paint transfer vary in length and pitch.
        for(int r=0;r<3+int(level*9);++r){
            const double len=(flank?.97:rear?.78:.55)*(.35+.65*level)*(.44+.56*rand01());
            const double mid=flank?limit(site,-.57,.57)+.18*noise():limit(.6*site,-.35,.35)+.115*noise();
            const double h=flank?.657+.048*noise():rear?1.194+.003*noise():.488+.02*noise();
            const double rise=(flank?.082:rear?.004:.019)*noise();
            const double w=(.003+.012*level)*(.35+.65*rand01());
            V a=paint(mid-len*.5,h-rise*.5)+across*(r*.0008);
            const RGB paintChip=r%4==0?rubber:r%4==1?primer:r%4==2?alloy:flake;
            for(int k=1;k<=4;++k){
                const double t=k*.25;
                const V b=paint(mid+len*(t-.5),h+rise*(t-.5)+.003*noise())+across*(r*.0008);
                strip(a,b,vertical*(w*(k==1?.34:1.)),k==4?.07:.86,paintChip);
                a=b;
            }
        }
        // Split belt trim on the lower sill; the loose end sags as fasteners fail.
        if(flank&&level>.24){
            V last;
            for(int i=0;i<=8;++i){
                const double f=i/8.;
                const V p(-.72+1.35*f,sign*(1.09-.038*f+.103*level*f*f),
                          .303-.159*level*f*f+.018*noise()*level);
                if(i){
                    strip(last,p,{0,0,.031},1.,rubber);
                    strip(last+V(0,.003*sign,.022),p+V(0,.003*sign,.022),{0,0,.006},.82,alloy);
                }
                last=p;
            }
        }
        if(!flank){
            for(int sideSign:{-1,1}){
                const double y=sideSign;
                const double severity=map?map->sample(panel,.62*y,level):level*(corner==sideSign?1.:.74);
                if(severity<.12)continue;
                // Missing lens sections reveal the recess, scattered tinted
                // shards and a few exposed reflector facets.
                auto lens=[&](double t,double z){
                    double span=.45+.33*t;
                    if(rear)return V(-2.196+.131*t+.085*t*t,y*span,.709+.067*t*t+z);
                    return V(2.249-.171*t-.037*t*t,y*(span+.09),.635-.016*t+z);
                };
                for(int i=0;i<2+int(severity*7);++i){
                    const double t=.08+.084*i;
                    const double h=.016+severity*(.026+rand01()*.03);
                    V a=lens(t,-h),b=lens(t+.1,-h*.82);
                    V c=lens(t+.106,h*.88),d=lens(t,h);
                    m.quad(a,b,c,d,i%3?0x201e21:0x383336);
                    V lift=across*.009;
                    m.tri(a+lift,b+lift,lens(t+.035,h*.41)+lift,
                          i%3==1?0x8a8e85:rear?0x982c22:0x759aab);
                    m.tri(c+lift,d+lift,lens(t+.067,-.38*h)+lift,
                          i%4==1?flake:rear?0x561919:0x384852);
                }
                if(severity>.28){
                    // Wrinkled splitter: joined at the centre, progressively
                    // detached on the affected corner, torn at the edge.
                    V last;
                    for(int i=0;i<=9;++i){
                        const double t=i/9.;
                        const double pull=severity*t*t;
                        const double sidePos=.26+.661*t;
                        const double fold=(i%2?.024:-.016)*severity;
                        V p(rear?-2.125+.18*t*t-.135*pull-fold:2.36-.294*t*t+.11*pull+fold,
                            y*sidePos,.286-.164*pull+fold);
                        if(i){
                            const V inner=across*(-.137)+V(0,0,.023);
                            m.quad(last,last+inner,p+inner,p,0x373738);
                            strip(last,p,{0,0,.03},.95,0x222427);
                            strip(last+across*.005,p+across*.005,{0,0,.007},.84,i%3?primer:alloy);
                        }
                        last=p;
                    }
                }
            }
        }
        if(level<.39)continue;
        // A localized impact star on the laminated glass. Fractures fork
        // from a crushed bullseye, with incomplete rings between branches.
        auto pane=[&](double u,double v){
            if(flank)return V(u,sign*(.696-.631*v-.056*u*u),1.05+v);
            if(rear)return V(-1.33+v,u,1.099+.277*v+.033*u*u);
            return V(.631+v,u,1.118-.487*v-.221*u*u);
        };
        const double center=flank?limit(site,-.37,.34):corner*.196;
        const double radiusU=(flank?.32:.293)*level,radiusV=(flank?.085:rear?.161:.22)*level;
        const V hub=pane(center,0.);
        V previous;
        for(int i=0;i<11;++i){
            const double angle=2.*pi*(i+.22*noise())/11.;
            const double extent=.68+.32*rand01();
            const double u=std::cos(angle)*radiusU*extent,v=std::sin(angle)*radiusV*extent;
            V width=(pane(center-.009*std::sin(angle),.009*std::cos(angle))-hub);
            V a=hub;
            for(int k=1;k<=4;++k){
                const double f=k/4.;
                const V b=pane(center+u*f+.013*noise(),v*f+.009*noise());
                strip(a,b,width*(k==1?.64:.31),k==4?.11:.63,k==1?0xe3f3ef:0xabc2c7);
                if(k==1){
                    if(i>0&&i%3)m.tri(hub,b,previous,i%2?0x44545d:0x819194);
                    previous=b;
                }
                if(k==2&&i%2)strip(b,pane(center+u*.775+.043*noise(),v*.8+.021*noise()),
                                     width*.22,.08,0xbac9c8);
                a=b;
            }
        }
    }
    // Hairline splits fall below the shared mesh normal epsilon. Rescale
    // their tangents for normalization and omit collapsed chip tips.
    std::size_t next=0;
    for(std::size_t k=0;k<m.data.size();k+=3){
        V a=m.data[k].pos;
        V normal=((m.data[k+1].pos-a)*100.).cross((m.data[k+2].pos-a)*100.).unit();
        if(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z<.9999)continue;
        for(int i=0;i<3;++i){
            Vertex v=m.data[k+i];
            v.n=normal;
            m.data[next++]=v;
        }
    }
    m.data.resize(next);
    return m;
}
}

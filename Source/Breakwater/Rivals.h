#pragma once
#include "Commuter.h"

namespace bw::racing {
// Share the wheel openings and the damageable lower body with the sedan.
// The glazing, door cuts, aero, lighting and livery belong to this grid only.
inline void build(int i,Mesh& shell,Mesh& glasswork,Mesh& lamps,Mesh& driver){
    using namespace motorcoach;
    const auto& spec=Drive::Race::lineup[i];
    const bool gt=i==0,track=i==1;
    const RGB paint=spec.tint,accent=gt?0xf4f2dc:track?0x19202b:0xffb856;
    constexpr RGB carbon=0x161920,vent=0x090d13;
    Coach c{false,paint,shell,glasswork,lamps};
    c.body(true);
    c.cabin(true);
    driver=occupant(false,false);
    // A single curved canopy. Pin the lower frame to the deck and vary
    // the rake, cab position and backlight separately for each silhouette.
    const double rear=gt?-1.58:track?-1.73:-2.02;
    const double front=gt?.91:track?1.33:1.08;
    const double roofRear=gt?-.91:track?-.56:-.69;
    const double roofFront=gt?.17:track?.46:.28;
    auto canopy=[&](double u,double t,double v){
        const double x=blend(blend(rear,front,u),blend(roofRear,roofFront,u),v)
                       +(2*u-1)*(.11-.072*v)*(1-t*t);
        const double y=t*(blend(.824,track?.59:.651,v)+.04*std::sin(pi*v));
        const double base=c.belt(x)+.055*(1.-sq(y/(c.width(x)*.922)));
        return V(x,y,blend(base-.007,1.411-.041*t*t,v)+.041*std::sin(pi*u)*v);
    };
    skin(shell,12,14,1,track?carbon:paint,[&](double u,double t){return canopy(u,2*t-1,1);});
    for(int k:{-1,1}){
        auto frame=[&](bool side,double a,double b,double lo,double hi,bool window){
            skin(window?glasswork:shell,12,5,side?-k:k,window?glass:paint,[&](double u,double v){
                const double q=blend(a,b,u),h=blend(lo,hi,v);
                return side?canopy(q,k,h):canopy(k>0?1.:0.,2*q-1,h);
            });
        };
        for(bool side:{false,true}){
            const double start=side?(gt?.24:track?.33:.29):.048;
            frame(side,0,1,0,.095,false);
            frame(side,0,1,.925,1.,false);
            frame(side,0,start,.095,.925,false);
            frame(side,start,.952,.095,.925,true);
            frame(side,.952,1.,.095,.925,false);
        }
        c.shell.pole(canopy(.82,k,.13),{.603,1.007*k,1.052},.022,carbon,7);
        cushion(shell,{.608,k*1.066,1.071},{.117,.131,.056},carbon,10);
        cushion(shell,{.551,k*1.066,1.071},{.066,.104,.044},satin,8);
        shell.box({.026,k*.997,.134},1.76,.113,.058,carbon);
        shell.box({.026,k*1.056,.145},1.72,.008,.014,accent);
        // Blades at the sides of the diffuser and twin exhaust outlets.
        for(int j=0;j<3;j++)
            shell.box({-2.096,k*(.13+j*.154),.152},.5,.025,.132,carbon);
        const double y=k*(track?.23:.672),z=track?.467:.32;
        const auto tip=c.endPoint(-1,y,z,.092);
        shell.pole(tip+V(.14,0,0),tip,.084,alloy,16);
        shell.pole(tip,tip-V(.006,0,0),.065,vent,16);
        // Stripes follow the compound curvature of both decks and the roof.
        if(gt){
            skin(shell,12,2,1,accent,[&](double u,double v){
                return canopy(u,k*(.055+.215*(k>0?v:1.-v)),1)+V(0,0,.005);
            });
            for(int end:{-1,1})skin(shell,16,3,1,accent,[&](double u,double v){
                const double x=end>0?blend(front,c.nose(),u):blend(c.back(),rear,u);
                return c.deck(x,k*(.038+.154*(k>0?v:1.-v)),.009);
            });
        }else{
            for(int j=0;j<5;j++)skin(shell,2,4,k,carbon,[&](double u,double v){
                return c.deck(1.45+.104*j+.044*u,k*(.316+.329*v),.014);
            });
        }
        // A tapered black side duct behind each door.
        skin(shell,6,4,-k,carbon,[&](double u,double v){
            return c.sidePoint( blend(-.87,-.46+.21*v,u),.277+.343*v-.115*u,k,.025);
        });
        skin(shell,8,1,-k,accent,[&](double u,double v){
            return c.sidePoint(-.84+1.64*u,.278+.15*sq(1-u)+.034*v,k,.031);
        });
    }
    // Recessed front intakes, rear valance, active lamps and indicators.
    auto band=[&](Mesh& m,int end,double a,double b,double z,double h,double depth,RGB col,double lift=0.){
        skin(m,24,2,end,col,[&](double u,double v){
            const double t=blend(a,b,u);
            return c.endPoint(end,t,z+h*v+lift*t*t,depth);
        });
    };
    band(shell,1,-.92,.92,.236,.248,.023,vent);
    band(shell,1,-.97,.97,.131,.063,.059,carbon);
    band(shell,-1,-.91,.91,.19,.218,.029,carbon);
    band(shell,-1,-.972,.972,.64,.242,.022,vent,.031);
    band(lamps,-1,-.16,.16,.555,.027,.036,stop);
    for(int k:{-1,1}){
        auto strip=[&](Mesh& m,int end,double a,double b,double z,double h,RGB color,double rise){
            band(m,end,k<0?-b:a,k<0?-a:b,z,h,.043,color,rise);
        };
        strip(shell,1,.37,.966,.53,.111,carbon,.047);
        strip(lamps,1,.406,.936,.567,.029,ice,.047);
        strip(lamps,-1,.883,.948,.656,.021,indicator,.04);
        strip(lamps,1,.865,.938,.531,.018,indicator,.05);
        if(gt){
            for(double t:{.45,.743})skin(lamps,24,2,-1,red,[&](double u,double v){
                const double a=2*pi*u,r=.092-.026*v;
                return c.endPoint(-1,k*t+r*std::cos(a),.774+r*std::sin(a),.046);
            });
        }else if(track){
            strip(lamps,-1,0.,.94,.744,.029,red,.061);
            strip(lamps,-1,.62,.92,.69,.019,red,.061);
            for(int j=0;j<6;j++)
                strip(shell,-1,.352,.858,.425+.03*j,.013,carbon,-.033);
        }else{
            for(int j=0;j<3;j++)skin(lamps,3,4,-k,red,[&](double u,double v){
                return c.endPoint(-1,k*(.415+.172*j+.082*u+.094*v),.691+.16*v,.048);
            });
        }
    }
    // Raised airfoil with swept endplates on the track car, short deck
    // lip on the GT and integrated ducktail on the fastback.
    if(track){
        for(int k:{-1,1}){
            shell.pole({-1.904,k*.559,.96},{-2.126,k*.559,1.355},.038,carbon,8);
            shell.box({-2.141,k*.995,1.349},.408,.036,.19,carbon);
            shell.box({-2.141,k*1.015,1.397},.37,.007,.037,paint);
        }
        for(int face:{-1,1})skin(shell,10,12,face,carbon,[&](double u,double v){
            return V(-2.331+.36*u,(2*v-1)*.994,1.385-.056*u+.02*face*std::sin(pi*u));
        });
    }else{
        const double rise=gt?.063:.164;
        for(int face:{-1,1})skin(shell,6,16,-face,face>0?paint:carbon,[&](double u,double v){
            const double t=(2*v-1)*.948;
            return c.deck(-2.11-(.203+face*.075)*u,t,-.024+rise*u*(1.-.44*t*t));
        });
        skin(shell,2,16,1,gt?carbon:accent,[&](double u,double v){
            const double t=(2*v-1)*.948;
            return c.deck(-2.388+.15*u,t,-.024+rise*(1.-.44*t*t));
        });
    }
    c.shade();
    // Lower the glass, cockpit and driver together. Keep the axle returns
    // circular and transform the smooth normals by the inverse transpose.
    const double scale=(spec.roof-.76)/(1.452-.76);
    for(auto* mesh:{&shell,&glasswork,&driver,&lamps})for(auto& vertex:mesh->data){
        if(vertex.pos.z>.76){
            vertex.pos.z=float(.76+(vertex.pos.z-.76)*scale);
            vertex.n.z/=float(scale);
            vertex.n=vertex.n.unit();
        }
    }
}
}

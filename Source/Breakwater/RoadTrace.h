#pragma once
#include "Drive.h"

namespace bw {
// All distances in metres. These are visual consequences of contact only.
// Physics owns the contact, never reads this buffer and can run headless.
struct RoadTrace {
    using XY=physics::XY;
    struct Print {
        XY at,side;
        double opacity=0,soil=0;
    };
    struct Strip { Print from,to; };
    struct Wheel {
        Print end;
        double dust=0,grit=0,pickup=0;
        bool writing=false;
    };
    struct Particle {
        XY at,velocity;
        double z=0,vz=0,radius=0,spin=0,angle=0;
        double age=0,life=0;
        std::uint32_t color=0;
        bool alive()const{return age<life;}
    };
    struct Puff : Particle {
        double opacity=0;
    };
    // Fit ~35 m of four tire tracks or ~70 m of rear-axle skidding.
    static constexpr int maxStrips=288,maxChips=88,maxPuffs=52;
    Strip strips[maxStrips]{};
    Particle chips[maxChips]{};
    Puff puffs[maxPuffs]{};
    Wheel wheels[Drive::vehicleCount][4]{};
    int tail=0,count=0,nextChip=0,nextPuff=0;
    bool changed=false,wharf=false;
    double surface(double x,double y)const{return wharf?wharfGround(x,y):groundHeight(x,y);}
    double lastTime=-1,lastHit[Drive::trafficCount]={};
    int hits=0;
    std::uint32_t seed=0x8a781c25u;

    double random(){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return double(seed)*(1./4294967296.);
    }
    double signedRandom(){return 2*random()-1;}
    void imprint(Wheel& w,Print next){
        if(!w.writing){
            w.writing=true;
            w.end=next;
            w.end.opacity=0;
            return;
        }
        const XY delta=next.at-w.end.at;
        const double distance=delta.magnitude();
        if(distance<.47)return;
        if(distance>6.){ // teleports or long stalls must never connect unrelated tracks
            w.end=next;w.end.opacity=0;return;
        }
        const int parts=int(std::ceil(distance/.68));
        const auto start=w.end;
        for(int i=1;i<=parts;i++){
            const double f=double(i)/parts;
            Print to{start.at+delta*f,start.side*(1-f)+next.side*f,
                     ((1-f)*start.opacity+f*next.opacity)*(.87+.13*random()),
                     start.soil*(1-f)+next.soil*f};
            strips[tail]={w.end,to};
            tail=(tail+1)%maxStrips;
            count=std::min(maxStrips,count+1);
            w.end=to;changed=true;
        }
    }
    void chip(XY p,double height,XY speed,double lift,double size,std::uint32_t tint,double life){
        auto& a=chips[nextChip];
        nextChip=(nextChip+1)%maxChips;
        a={p,speed,height,lift,size,10+25*random(),turn*4*random(),0,life,tint};
    }
    void mist(XY p,double height,XY speed,double size,double opacity,bool earth){
        auto& a=puffs[nextPuff];
        nextPuff=(nextPuff+1)%maxPuffs;
        static constexpr std::uint32_t soil[]={0x755236,0x614432,0x886244};
        static constexpr std::uint32_t rubber[]={0x3c4046,0x4a4b4d,0x414347};
        // Unlit colour in linear space. Advect the plume in the vehicle's
        // wake, with a small common onshore drift as momentum dies away.
        a={{p,speed,height,.35+.45*random(),size,signedRandom()*1.4,
            pi*random(),0,.66+.52*random(),(earth?soil:rubber)[int(random()*3)]},opacity};
    }
    void impact(Pose point,double strength){
        if(strength<2.8)return;
        const double energy=limit((strength-2.8)/13.,0.,1.);
        const XY normal=physics::heading(point),tangent=normal.right(),p=physics::at(point);
        const double floor=surface(p.x,p.y);
        static constexpr std::uint32_t finish[]={0x090a0b,0x22252a,0x393937,0x6d8185,0x140f0e};
        // Larger hits break trim and expose small bright facets. Launch
        // mainly along the seam rather than through the other vehicle.
        for(int i=0;i<3+int(energy*21);i++){
            const XY velocity=(tangent*signedRandom()-normal*(.15+.6*random()))*(1.5+energy*5.5);
            const XY where=p+tangent*(.36*signedRandom())-normal*.085;
            chip(where,floor+.27+.39*random(),velocity,.45+random()*(1.3+energy*3.3),
                 (.012+.031*random())*(.72+.7*energy),finish[int(random()*5)],1.5+1.35*random());
        }
        for(int i=0;i<int(energy*5);i++)
            mist(p,floor+.16+.2*random(),tangent*(signedRandom()*2.7)-normal*.67,
                 .33+.54*random(),.12*energy,false);
    }
    void roll(int carIndex,Pose car,double speed,double across,double yawSpeed,
              double steer,double brake,double dt){
        const double pace=std::hypot(speed,across);
        const XY forward=physics::heading(car);
        for(int i=0;i<4;i++){
            auto& w=wheels[carIndex][i];
            if(pace<1.4){w.writing=false;continue;}
            const auto patch=Drive::tirePatch(car,i,wharf);
            const XY p=patch.center;
            const XY velocity=forward*speed+forward.right()*across+
                              (p-physics::at(car)).right()*yawSpeed;
            const double v=velocity.magnitude();
            if(v<1.){w.writing=false;continue;}
            const XY axis=physics::heading({0,0,car.yaw+(i<2?steer:0.)});
            const XY dir=velocity*(1./v);
            const double crossSlip=std::abs(axis.cross(dir));
            const double skid=limit((v-3.)*.24,0.,1.)*
                std::max(limit((crossSlip-.135)*5.6,0.,1.),i<2?0.:limit((brake-.25)*1.65,0.,1.));
            const double loose=patch.loose;
            // Gravel trapped in the tread rubs off over the next couple
            // of revolutions, including on a slow exit from either gate.
            const double distance=std::min(v,28.)*dt;
            w.pickup=limit(w.pickup+distance*(.76*loose-.22*(1.-loose)),0.,1.);
            const double carry=w.pickup*(1.-loose)*(1.-skid);
            const double opacity=(1.-loose)*skid*.48+loose*((i<2?.086:.153)+.13*skid)+carry*.125;
            if(opacity<.018){w.writing=false;w.grit=0.;w.dust=0.;continue;}
            XY width=dir.right()*((dir.dot(axis)<0?-1.:1.)*(.121+.022*skid+.014*loose));
            if(w.writing && width.dot(w.end.side)<0)width=width*(-1.);
            imprint(w,{p,width,opacity,carry*.125/opacity});
            // Travel and slip determine emission, not the number of rendered frames.
            const double force=limit((v-2.)*.09,0.,1.);
            const double activity=force*(i<2?.46:1.);
            w.grit+=(loose*(1.65+skid)+carry*.86)*distance*activity;
            w.dust+=distance*activity*((.94+.44*skid)*loose+.58*(1.-loose)*skid*skid);
            const double z=surface(p.x,p.y);
            while(w.grit>=1.){
                w.grit-=1.;
                const XY drift=dir.right()*signedRandom();
                const XY scatter=drift*(.9+force*1.6)-dir*(.6+random()*3.3);
                static constexpr std::uint32_t stones[]={0x271e19,0x453528,0x1b1816,0x756554};
                chip(p+drift*.13,z+.041,scatter,.52+random()*(.52+1.53*force),
                     .008+.011*random(),stones[int(random()*4)],.57+.36*random());
            }
            while(w.dust>=1.){
                w.dust-=1.;
                const bool grit=loose>.4;
                const XY drift=dir.right()*signedRandom();
                mist(p+drift*.16,z+.105,dir*(.4+1.4*random())+drift*1.3,
                     (.48+.56*random())*(.68+.32*force),activity*(grit?.26:.135),
                     grit);
            }
        }
    }
    void age(double dt){
        for(auto& a:chips)if(a.alive()){
            a.age+=dt;
            a.at=a.at+a.velocity*dt;
            a.angle+=dt*a.spin;
            a.z+=(a.vz-4.905*dt)*dt;
            a.vz-=9.81*dt;
            const double floor=surface(a.at.x,a.at.y)+a.radius*.52;
            if(a.z<=floor){
                a.z=floor;
                a.vz=a.vz<-.64?-a.vz*.31:0.;
                a.velocity=a.velocity*(a.vz>0?.56:.61);
                a.spin*=a.vz>0?.64:.54;
            }
        }
        for(auto& a:puffs)if(a.alive()){
            a.age+=dt;
            a.at=a.at+(a.velocity+XY{.42,-.19})*dt;
            a.velocity=a.velocity*std::exp(-dt*2.);
            a.z+=a.vz*dt;
            a.angle+=a.spin*dt;
        }
    }
    void update(const Drive& drive){
        wharf=drive.wharf;
        changed=false;
        if(drive.demo)return;
        const double dt=lastTime<0?0:limit(drive.time-lastTime,0.,.25);
        lastTime=drive.time;
        for(double remaining=dt;remaining>1.e-9;remaining-=step)age(std::min(step,remaining));
        roll(0,drive.car,drive.speed,drive.sideways,drive.yawRate,drive.steerAngle,drive.handbrake,dt);
        if(hits!=drive.hits){
            hits=drive.hits;
            if(drive.impact>0.)impact(drive.impactPoint,drive.impactSpeed);
        }
        for(int i=0;i<drive.activeTraffic();i++){
            const auto& body=drive.cars[i];
            const XY offset=physics::at(body.pose)-physics::at(drive.car);
            if(offset.dot(offset)>40*40){
                for(auto& w:wheels[i+1])w={};
                continue;
            }
            const XY forward=physics::heading(body.pose);
            roll(i+1,body.pose,forward.dot(body.velocity),forward.cross(body.velocity),
                 body.spin,body.steering,0,dt);
            if(lastHit[i]==body.lastHitTime || drive.time-body.lastHitTime>.26)continue;
            lastHit[i]=body.lastHitTime;
            // Both participants record the same contact. Shed fragments once.
            auto same=[&](Pose p){return (physics::at(p)-physics::at(body.hitPoint)).magnitude()<.1;};
            bool seen=drive.impact>0 && same(drive.impactPoint);
            for(int j=0;j<i;j++)
                seen|=body.lastHitTime==drive.cars[j].lastHitTime && same(drive.cars[j].hitPoint);
            if(!seen)impact(body.hitPoint,body.hitSpeed);
        }
    }
};
}

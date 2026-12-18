#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <utility>
#include "PanelDamage.h"

namespace bw {
constexpr double pi=3.141592653589793, turn=pi/2;
constexpr double radius=22, straight=180, side=56, arc=radius*turn;
constexpr double length=2*(straight+side)+4*arc;
constexpr double step=1./60;
struct Pose { double x=0,y=0,yaw=0; };
struct Input { double steer=0, pedal=0, handbrake=0; };
inline double limit(double x,double a,double b){return std::max(a,std::min(b,x));}

// Counterclockwise waterfront loop. Units are metres and radians. +Y points right.
inline Pose route(double dist,double offset=0){
    double s=std::fmod(dist,length);
    if(s<0) s+=length;
    Pose p{-30,0,0};
    for(int i=0;i<4;i++){
        double d=std::min(s,(i%2?side:straight));
        p.x+=d*std::cos(p.yaw); p.y+=d*std::sin(p.yaw);
        s-=d;
        double a=std::min(s,arc)/radius;
        p.x+=radius*(std::sin(p.yaw)-std::sin(p.yaw-a));
        p.y+=radius*(std::cos(p.yaw-a)-std::cos(p.yaw));
        p.yaw-=a; s=std::max(0.,s-a*radius);
    }
    p.x-=std::sin(p.yaw)*offset; p.y+=std::cos(p.yaw)*offset;
    return p;
}
namespace circuit {
// Inverse of route for both racing and the road surface shaders.
inline double station(double x,double y){
    const double a=straight+arc,b=a+side+arc,c=b+straight+arc;
    if(x>=-30 && x<=150)return y>-50?x+30:b+150-x;
    if(y>=-78 && y<=-22)return x>60?a-22-y:c+78+y;
    if(x>150)return y>-22?straight+radius*std::atan2(x-150,y+22)
                           :a+side+radius*std::atan2(-78-y,x-150);
    return y<-78?b+straight+radius*std::atan2(-30-x,-78-y)
                 :c+side+radius*std::atan2(y+22,-30-x);
}
inline double unwrap(double s,double origin){
    return origin+std::remainder(s-origin,length);
}

} // namespace circuit

// Signed distance from the centreline of the rounded rectangle.
inline double lateral(double x,double y) {
    double a=std::abs(x-60)-90,b=std::abs(y+50)-28;
    return std::hypot(std::max(a,0.),std::max(b,0.))+std::min(0.,std::max(a,b))-radius;
}
// Replay cars travel at a common speed on each lane so spacing is stable
// across laps. Live drivers have their own cruise and following preferences.
constexpr int baseTraffic=6,replayTraffic=12;
constexpr double extraStations[]={109.,48.,194.,79.,398.,459.,332.,237.,552.,511.};
inline Pose traffic(int i,double time){
    int dir=i%2?-1:1;
    const double station=i<baseTraffic?(i/2)*length/3+(dir==1?85:143):extraStations[i-baseTraffic];
    Pose p=route(station+dir*time*(dir==1?10:12),dir*2.5);
    if(dir<0) p.yaw+=pi;
    return p;
}
inline Pose walker(int i,double time){
    double t=std::fmod(time*1.45+i*17.,52.);
    return {61.+i*2., -17.+std::min(t,52.-t), t<26?turn:-turn};
}
// Height of the drivable promenade and the two dropped-curb driveways.
inline bool gravel(double x,double y){return x>=25 && x<=95 && y<=-109.1 && y>=-130;}
inline bool driveway(double x){return (x>=32 && x<=48)||(x>=72 && x<=88);}
inline double groundHeight(double x,double y){
    if(y<-105 && driveway(x))return .12*limit((-y-105.9)/1.3,0.,1.);
    return .12*limit((std::abs(lateral(x,y))-5.95)/.14,0.,1.);
}
struct Prop {
    Pose pose,home;
    double radius=0,mass=0,vx=0,vy=0,spin=0,tilt=0,elevation=0;
    double lift=0,vertical=0,tumble=0,fallAxis=0;
    // Round cargo uses a centre pivot. Its horizontal envelope grows
    // until the far rim reaches the widest projected diagonal.
    double halfHeight=0;
    double clearance()const{
        if(!halfHeight || !tilt)return radius;
        const double angle=std::min(tilt,std::atan2(halfHeight,radius));
        return radius*std::cos(angle)+halfHeight*std::sin(angle);
    }
};

namespace physics {
struct XY {
    double x=0,y=0;
    XY operator+(XY v)const{return {x+v.x,y+v.y};}
    XY operator-(XY v)const{return {x-v.x,y-v.y};}
    XY operator*(double a)const{return {x*a,y*a};}
    double dot(XY v)const{return x*v.x+y*v.y;}
    double cross(XY v)const{return x*v.y-y*v.x;}
    XY right()const{return {-y,x};}
    double magnitude()const{return std::sqrt(dot(*this));}
};
inline XY at(Pose p){return {p.x,p.y};}
inline XY heading(Pose p){return {std::cos(p.yaw),std::sin(p.yaw)};}
inline void translate(Pose& p,XY v){p.x+=v.x;p.y+=v.y;}
struct Body {
    Pose pose;
    XY velocity;
    double spin=0,rolling=0,steering=0,recovery=0;
    double lengthRadius=2.13,widthRadius=.96;
    double brakeHold=0, hazardUntil=0, passOffset=0, passHold=0, brakeForce=0;
    double lastHitTime=-100,hitSpeed=0;
    Pose hitPoint{};
    double yieldUntil=0;
    void advance(double tireRadius){
        translate(pose,velocity*step);
        pose.yaw+=spin*step;
        rolling+=velocity.dot(heading(pose))*step/tireRadius;
    }
};
// Outward normal from the spine of the rounded rectangle.
inline XY normal(XY p){
    XY v{p.x-limit(p.x,-30.,150.),p.y-limit(p.y,-78.,-22.)};
    const double d=v.magnitude();
    return d>1.e-6?v*(1./d):XY{0,1};
}
constexpr double halfLength=2.13,halfWidth=.96;
inline double extent(XY forward,XY axis){
    return halfLength*std::abs(forward.dot(axis))+halfWidth*std::abs(forward.cross(axis));
}
// The bumpers have rounded corners. Project the inset rectangular cores,
// then test the axis between the closest corners for diagonal near-misses.
inline bool overlap(const Body& a,const Body& b,XY& axis,XY& point,double& depth){
    const XY d=at(b.pose)-at(a.pose);
    if(d.dot(d)>26.)return false;
    const XY f=heading(a.pose),g=heading(b.pose);
    constexpr double rounding=.19;
    const XY ax=f*(a.lengthRadius-rounding),ay=f.right()*(a.widthRadius-rounding);
    const XY bx=g*(b.lengthRadius-rounding),by=g.right()*(b.widthRadius-rounding);
    auto reach=[](XY x,XY y,XY n){return std::abs(x.dot(n))+std::abs(y.dot(n))+rounding;};
    depth=100.;
    auto test=[&](XY n){
        const double h=reach(ax,ay,n)+reach(bx,by,n)-std::abs(d.dot(n));
        if(h<=0)return false;
        if(h<depth){depth=h;axis=n*(d.dot(n)<0?-1.:1.);}
        return true;
    };
    for(XY n:{f,f.right(),g,g.right()})if(!test(n))return false;
    if(depth<2*rounding){
        XY shortest{};
        double best=100.;
        for(XY u:{ax+ay,ax-ay,ay-ax,(ax+ay)*-1.})
            for(XY v:{bx+by,bx-by,by-bx,(bx+by)*-1.}){
                const XY gap=d+v-u;
                if(gap.dot(gap)<best){best=gap.dot(gap);shortest=gap;}
            }
        if(best>1e-10 && !test(shortest*(1./std::sqrt(best))))return false;
    }
    // Clip both incident edges to the penetration slab. A glancing corner
    // strike acts near that corner even when the full projections overlap.
    const XY t=axis.right();
    double low=-100.,high=100.;
    auto clip=[&](XY x,XY y,XY n,double center){
        double lo=center,hi=center;
        for(XY e:{x,y}){
            if(e.dot(n)<0)e=e*-1.;
            const double nearSide=e.dot(t);
            const double farSide=nearSide*(1.-std::min(2.,depth/std::max(1e-9,e.dot(n))));
            lo+=std::min(nearSide,farSide);
            hi+=std::max(nearSide,farSide);
        }
        low=std::max(low,lo);
        high=std::min(high,hi);
    };
    clip(ax,ay,axis,0.);
    clip(bx,by,axis*-1.,d.dot(t));
    point=at(a.pose)+axis*(reach(ax,ay,axis)-depth*.5)+t*((low+high)*.5);
    return true;
}
} // namespace physics

#include "WharfRoutes.inl"
#include "WharfSignals.inl"

struct Drive {
    bool wharf=false;
    #include "Race.inl"
    Pose car=route(0,2.5);
    double speed=0,steer=0,time=0,travel=0,wheel=0,impact=0;
    // Body frame +X forward, +Y right. Angles in radians, times in seconds.
    double sideways=0,slip=0,yawRate=0,steerAngle=0;
    double rpm=900,shift=0,acceleration=0,handbrake=0;
    int gear=1;
    bool demo=false,showcase=false;
    // While the player walks, the original car remains in the contact
    // solver as a fixed obstacle and traffic continues around both of them.
    bool parked=false;
    Pose driver{};
    physics::XY driverVelocity{};
    // Stationary patrons are baked into the same district as the fixed
    // props. Keep these positions across reset after placement data expires.
    std::vector<physics::XY> guests;
    void addGuest(Pose p){guests.push_back(physics::at(p));}
    int hits=0;
    static constexpr double wheelRadius=.353, mass=1440, front=1.42, rear=1.22;
    static constexpr double wheelbase=front+rear, redline=7200;
    using XY=physics::XY;
    using Body=physics::Body;
    double elevation=0, impactSpeed=0;
    Pose impactPoint;
    static constexpr int trafficCount=baseTraffic+sizeof(extraStations)/sizeof(extraStations[0]);
    static_assert(replayTraffic<=trafficCount);
    static constexpr int vehicleCount=trafficCount+1;
    static_assert(vehicleCount<=32,"Vehicle identifiers must fit the ownership and solver masks");
    bool fullDistrict()const{return crowdEnabled && (!demo || showcase);}
    int activeTraffic()const{
        if(race.active)return Race::rivals;
        return !crowdEnabled?baseTraffic:fullDistrict()?trafficCount:replayTraffic;
    }
    double damage[vehicleCount][4]={};
    PanelDamage dents[vehicleCount]={};
    Body cars[trafficCount]={};
    // Physics slot 0 is the controlled car, followed by cars[] in order.
    // Identity travels with the body; ownership survives parking it again.
    int vehicleIds[vehicleCount]={};
    unsigned claimed=1;
    int vehicleId(int slot)const{return vehicleIds[slot];}
    bool isTheft(int slot)const{
        return slot>0 && slot<=activeTraffic() && !(claimed & (1u<<vehicleId(slot)));
    }
    bool hasDriver(int slot)const{
        return slot==0?!parked:isTheft(slot) && vehicleId(slot)!=6;
    }
    bool readyToEnter(int slot)const{
        if(!parked || demo || slot<0 || slot>activeTraffic())return false;
        if(!slot)return true;
        const auto& a=cars[slot-1];
        return a.recovery<=0. && std::abs(a.spin)<.25 && a.velocity.dot(a.velocity)<1.25*1.25;
    }
    static constexpr bool tallIdentity(int id){
        return id==1 || id==4 || id==5 || id==8 || id==9 || id==12 || id==13 || id==16;
    }
    bool tallCar(int slot)const{return !race.active && tallIdentity(vehicleId(slot));}
    double tireRadius(int slot)const{return wheelRadius*(vehicleId(slot)?.899:1.);}
    void matchHull(Body& a,int slot)const{
        a.lengthRadius=vehicleId(slot)?(tallCar(slot)?2.27:2.30):physics::halfLength;
        a.widthRadius=vehicleId(slot)?(tallCar(slot)?1.01:.99):physics::halfWidth;
    }
    Prop props[256]={};
    Pose walkers[14]={};
    int propCount=0,walkerCount=0;
    Drive(){
        for(int i=0;i<trafficCount;i++){
            vehicleIds[i+1]=i+1;
            cars[i].pose=traffic(i,0);
            cars[i].velocity=physics::heading(cars[i].pose)*(i%2?12.:10.);
        }
        // Unattended sedan on the opposite curb. The hands-free replay
        // still samples the moving routes through trafficPose.
        cars[5].pose={-22.,-4.85,pi};
        cars[5].velocity={};
    }
    int addProp(Pose p,double r,double kg=0.,double halfHeight=0.){
        if(propCount>=256 || !(r>0) || kg<0)return -1;
        Prop& object=props[propCount];
        object={p,p,r,kg};
        object.halfHeight=halfHeight;
        object.elevation=wharf?wharfGround(p.x,p.y):groundHeight(p.x,p.y);
        return propCount++;
    }
    void reset(bool autoRun=false){
        Drive fresh;
        fresh.wharf=wharf;
        if(wharf){
            fresh.crowdEnabled=true;
            fresh.car=wharfRoute(0.,1.45);
            fresh.elevation=wharfGrade(fresh.car.x,fresh.car.y);
            for(int i=0;i<trafficCount;++i){
                auto& a=fresh.cars[i];
                a.pose=wharfTraffic(i,0.,autoRun);
                if(!autoRun && i!=5){
                    a.pose.x+=wharfPath::tramShift(a.pose);
                    a.pose.y-=beachPath::shift(a.pose);
                }
                a.velocity=physics::heading(a.pose)*(i==5?0.:8.);
            }
            for(int i=0;i<walkerTotal;++i){
                auto& p=fresh.people[i];
                p.pose=fresh.personRoute(i,0.);
                p.velocity=fresh.personVelocity(i);
                p.active=true;
            }
        }
        for(int i=0;i<propCount;i++)fresh.addProp(props[i].home,props[i].radius,props[i].mass,props[i].halfHeight);
        fresh.demo=autoRun;
        fresh.guests.swap(guests);
        *this=std::move(fresh);
    }
    static Pose wharfTraffic(int i,double seconds,bool replay=true){
        if(i==5)return {66.83,beachPath::park,pi}; // north curb, clear of F-line
        const double loop=replay?wharfLength+2.*pi*1.45:wharfLength;
        double d=(i+1.)*loop/(trafficCount+1.);
        if(!replay && wharfSignals::inbound(i)){
            Pose p=wharfRoute(d-10.*seconds,-1.48);
            p.yaw+=pi;
            return p;
        }
        return wharfRoute(d+10.*seconds,1.45,replay);
    }
    Pose trafficPose(int i)const{return !demo?cars[i].pose:wharf?wharfTraffic(i,time):traffic(i,time);}
    double trafficSpeed(int i)const{
        return demo?(wharf?(i==5?0.:10.):i%2?12.:10.):cars[i].velocity.dot(physics::heading(cars[i].pose));
    }
    double trafficWheel(int i)const{return demo?time*trafficSpeed(i)/(wharf?tireRadius(i+1):wheelRadius):cars[i].rolling;}
    double trafficSteer(int i)const{
        if(!demo)return cars[i].steering;
        if(!wharf || i==5)return 0.;
        return std::remainder(wharfTraffic(i,time+wheelbase/10.).yaw-trafficPose(i).yaw,2.*pi);
    }


    #include "People.inl"

    // The old car stays where the player left it, with its wheel phase,
    // paint and dents. Do not transfer the new car's AI timers to it.
    void exchangeVehicle(int slot){
        auto& other=cars[slot-1];
        std::swap(car,other.pose);
        std::swap(wheel,other.rolling);
        std::swap(steerAngle,other.steering);
        std::swap(vehicleIds[0],vehicleIds[slot]);
        std::swap(damage[0],damage[slot]);
        std::swap(dents[0],dents[slot]);
        claimed|=1u<<vehicleId(0);
        for(auto& p:people){
            if(p.lastBody==slot)p.lastBody=0;
            else if(p.lastBody==0)p.lastBody=slot;
        }
        other=Body{other.pose,{},0.,other.rolling,other.steering};
        matchHull(other,slot);
        steer=limit(steerAngle/.574,-1.,1.);
        gear=1;
        impact=impactSpeed=scrape=0.;
        ride={};
        settleSuspension();
    }

    static double ratio(int g){
        constexpr double gears[]={3.20,3.78,2.42,1.72,1.30,1.02,.82};
        return gears[g<0?0:g]*3.91;
    }
    static double engineTorque(double revs){
        // Full-load crank torque in N m, linearly interpolated at each 1000 RPM.
        constexpr double curve[]={208,276,351,417,455,446,409,342,256};
        const double t=limit(revs/1000.,.9,7.2);
        int i=int(t);
        return curve[i]+(curve[i+1]-curve[i])*(t-i);
    }
    double gearbox(double pedal,double dt){
        const double v=std::abs(speed);
        const double shaft=v*30/(pi*tireRadius(0));
        shift=std::max(0.,shift-dt);
        if(v>.08 && gear*speed<0){
            // Impacts can change travel direction without a pedal change.
            gear=speed>0?1:-1;
            shift=0;
        } else if(v<=.08 && std::abs(pedal)>.01){
            gear=pedal>0?1:-1;
            shift=0;
        }
        const double gas=limit(gear<0?-pedal:pedal,0.,1.)*(1-handbrake);
        // Hysteresis keeps the gearbox from hunting at a shift boundary.
        if(gear>0 && !shift && handbrake<.1){
            const double revs=shaft*ratio(gear);
            if(gear<6 && revs>(gas<.08?7000.:3650+3150*gas)){ ++gear; shift=.16; }
            else if(gear>1 && revs<1750+1320*gas){ --gear; shift=.115; }
        }
        const double target=limit(std::max(900.+gas*1350,shaft*ratio(gear)),900.,redline);
        rpm+=(target-rpm)*std::min(1.,dt*(shift>0?18.:28.));
        // Short torque cut followed by progressive clutch take-up.
        const double clutch=limit(1.-shift/.07,0.,1.);
        const double limiter=limit((redline-shaft*ratio(gear))/250.,0.,1.);
        const double power=vehicleId(0)?(tallCar(0)?.43:.57):1.;
        const double force=gas*engineTorque(rpm)*ratio(gear)*.91*clutch*limiter*power/tireRadius(0);
        return gear<0?-std::min(force,3.6*mass):force;
    }
    #include "Terrain.inl"
    void dynamics(Input in,double dt){
        const double v=std::abs(speed);
        const double pedal=limit(in.pedal,-1.,1.);
        handbrake+=limit(limit(in.handbrake,0.,1.)-handbrake,-dt*5.,dt*12.);
        const double aim=limit(in.steer,-1.,1.);
        const double rate=aim*steer<=0?6.8:4.8;
        steer+=limit(aim-steer,-dt*rate,dt*rate);
        steerAngle=steer*(.034+.54/(1+v*v*.01));
        const double thrust=gearbox(pedal,dt);
        const double braking=pedal*speed<0 && v>.08?std::abs(pedal):0.;
        double grip[4],rollingDrag=0.,dragBias=0.;
        for(int i=0;i<4;i++){
            const auto patch=tirePatch(car,i,wharf);
            grip[i]=patch.grip*ride.corners[i].load();
            rollingDrag+=.25*patch.drag(v);
            dragBias+=(i%2?1.:-1.)*.25*patch.drag(v);
        }
        const double drag=mass*(.14+rollingDrag+.016*v+.43*(1.-std::abs(pedal)))+.42*v*v;
        const double brakeForce=mass*(10.6*braking+3.65*handbrake);
        // Clamp passive forces to avoid creeping or reversal when stopping.
        const double resistance=limit(speed*mass/dt,-drag-brakeForce,drag+brakeForce);
        const double fx=thrust-resistance;
        const double transfer=limit(acceleration,-10.,8.)*.48/wheelbase;
        const double frontLoad=mass*(9.81*rear/wheelbase-transfer);
        const double rearLoad=mass*9.81-frontLoad;

        // Slip measured at each axle. Tire force approaches a grip limit smoothly.
        // At walking pace blend into rolling geometry to avoid singularities at rest.
        const double reference=std::max(4.,v);
        const double mix=std::max(limit((speed-3.)/3.,0.,1.),limit(impact*2.-.1,0.,1.));
        const double frontSlip=steerAngle-std::atan2(sideways+front*yawRate,reference);
        const double rearSlip=-std::atan2(sideways-rear*yawRate,reference);
        const double frontLimit=frontLoad*1.10*.5*(grip[0]+grip[1]);
        const double rearLimit=rearLoad*1.13*.5*(grip[2]+grip[3]);
        const double frontBrake=std::copysign(std::min({frontLimit,mass*6.35*braking,std::abs(resistance)*.6}),speed);
        const double frontGrip=std::sqrt(std::max(0.,frontLimit*frontLimit-frontBrake*frontBrake));
        const double fyFront=frontGrip*std::tanh(12.*frontSlip);
        const double fyRear=rearLimit*std::tanh(14.*rearSlip)*(1-.83*handbrake);
        // Rear-wheel drive with traction control: reserve the grip needed for cornering.
        const double available=std::sqrt(std::max(0.,rearLimit*rearLimit-fyRear*fyRear));
        const double longitudinalForce=limit(fx+frontBrake,-available,available)-frontBrake;
        const double straightAccel=longitudinalForce/mass;
        const double ax=straightAccel-mix*fyFront*std::sin(steerAngle)/mass;
        acceleration+=(ax-acceleration)*dt*9.;
        const double fy=fyFront*std::cos(steerAngle);
        const double rolling=speed*std::tan(steerAngle)/wheelbase;
        const double beta=std::atan2(sideways,reference);
        // A yaw assist catches the tail on release. With the handbrake pulled it
        // intervenes only for large angles so a driver can hold and catch a slide.
        const double allowance=.045+.145*handbrake;
        const double correction=beta-limit(beta,-allowance,allowance);
        // Longitudinal forces pull toward the higher-drag side. Under hard
        // braking or acceleration split the axle force by available grip.
        auto splitForce=[&](int i,double force,double capacity){
            const double use=limit(std::abs(force)/capacity,0.,1.);
            return force*use*use*(grip[i]-grip[i+1])/(grip[i]+grip[i+1]);
        };
        const double split=splitForce(0,-frontBrake,frontLimit)+
            splitForce(2,longitudinalForce+frontBrake,rearLimit)+mass*dragBias*limit(speed,-1.,1.);
        const double torque=(front*fy-rear*fyRear+halfTrack*split)/inertia;
        const double dynamicYaw=yawRate+dt*(torque+31.*correction-(1.25-.85*handbrake+6.*std::abs(correction))*yawRate);
        yawRate=rolling+(limit(dynamicYaw,-1.8,1.8)-rolling)*mix;
        const double dy=yawRate*dt;
        // Rotate inertial velocity into the new chassis frame, preserving momentum.
        const double u=speed+dt*ax;
        const double w=sideways+dt*(fy+fyRear)/mass;
        const double longitudinal=u*std::cos(dy)+w*std::sin(dy);
        speed=limit(u+(longitudinal-u)*mix,-5.,75.);
        sideways=rear*rolling*(1.-mix)+(w*std::cos(dy)-u*std::sin(dy))*mix;
    }

    static constexpr double inertia=2280.;
    void dent(int index,Body& a,XY outward,XY point,double severity){
        if(severity<.85)return;
        const auto f=physics::heading(a.pose);
        const double along=f.dot(outward),across=f.cross(outward);
        const int zone=std::abs(along)>std::abs(across)?(along>0?0:1):(across<0?2:3);
        const double dentSize=limit(std::pow((severity-.85)/15.,1.35),0.,1.);
        const auto local=point-physics::at(a.pose);
        dents[index].stamp(zone,zone<2?f.cross(local):f.dot(local),dentSize);
        damage[index][zone]=std::min(1.,damage[index][zone]+dentSize);
        a.recovery=std::max(a.recovery,limit(.13+.033*severity,.2,.68));
        if(index){
            if(time-a.lastHitTime>.15 || severity>=a.hitSpeed){
                a.lastHitTime=time;
                a.hitSpeed=severity;
                a.hitPoint={point.x,point.y,std::atan2(outward.y,outward.x)};
            }
            a.passHold=0.;
            a.brakeHold=std::max(a.brakeHold,.48+a.recovery);
            if(severity>1.8)a.hazardUntil=time+limit(.95+.23*severity,1.7,5.);
        }
        if(index==0){
            if(impact<.4) ++hits;
            if(impact<.4 || severity>=impactSpeed){
                impact=1.;
                impactSpeed=severity;
                impactPoint={point.x,point.y,std::atan2(outward.y,outward.x)};
            }
        }
    }
    // Single rigid contact solver for traffic, hard surfaces and loose objects.
    // The normal points out of A, with zero inverse mass for a fixed obstacle.
    void collide(int index,Body& a,XY n,XY point,double depth,int other=-1,Prop* object=nullptr){
        Body* b=other>0?&cars[other-1]:nullptr;
        const bool movable=object && object->mass>0;
        const double inv=b?1./mass:movable?1./object->mass:0.;
        const double invI=b?1./inertia:movable?1./(object->mass*std::max(.04,.5*object->radius*object->radius)):0.;
        const bool fixed=parked && index==0;
        if(fixed && !b && !movable)return;
        const double invA=fixed?0.:1./mass,invIA=fixed?0.:1./inertia;
        const XY ra=point-physics::at(a.pose);
        const XY rb=b?point-physics::at(b->pose):movable?point-physics::at(object->pose):XY{};
        const double correction=(depth+.0001)/(invA+inv);
        physics::translate(a.pose,n*(-correction*invA));
        if(b)physics::translate(b->pose,n*(correction*inv));
        if(movable)physics::translate(object->pose,n*(correction*inv));
        const XY va=a.velocity+ra.right()*a.spin;
        const XY vb=b?b->velocity+rb.right()*b->spin:movable?
            XY{object->vx,object->vy}+rb.right()*object->spin:XY{};
        const XY rel=va-vb;
        const double closing=rel.dot(n);
        if(closing<=0)return;
        auto resistance=[&](XY u,XY v){
            return (invA+inv)*u.dot(v)+ra.cross(u)*ra.cross(v)*invIA+rb.cross(u)*rb.cross(v)*invI;
        };
        // Solve the coupled normal and tangential impulses. Independent
        // effective masses can inject spin and energy at oblique contacts.
        const XY t=n.right();
        const double nn=resistance(n,n),nt=resistance(n,t),tt=resistance(t,t);
        const double restitution=b?limit(.195-.006*closing,.055,.18):.14;
        const double target=closing*(closing>1.?1.+restitution:1.);
        const double tangent=rel.dot(t);
        // Limit friction to the slip already present on contact. A compliant
        // bumper separates before it can arrest the spin created by the hit.
        const double shear=std::abs(tangent)/tt;
        const double jt=limit((tangent*nn-target*nt)/(nn*tt-nt*nt),-shear,shear);
        double j=(target-nt*jt)/nn,friction=jt;
        constexpr double mu=.27;
        if(std::abs(jt)>mu*j){
            const double frictionRatio=std::copysign(mu,jt);
            j=target/(nn+nt*frictionRatio);
            friction=j*frictionRatio;
        }
        const XY impulse=n*j+t*friction;
        a.velocity=a.velocity-impulse*invA;
        a.spin=limit(a.spin-ra.cross(impulse)*invIA,-3.,3.);
        dent(index,a,n,point,j/mass);
        if(b){
            b->velocity=b->velocity+impulse*inv;
            b->spin=limit(b->spin+rb.cross(impulse)*invI,-3.,3.);
            dent(other,*b,n*(-1.),point,j*inv);
        }
        if(movable){
            knock(*object,impulse*inv);
            object->spin=limit(object->spin+rb.cross(impulse)*invI,-12.,12.);
        }else if(index==0){
            scrape=std::max(scrape,limit(std::abs(rel.dot(n.right()))*.085,0.,1.));
        }
    }
    #include "LooseObjects.inl"
    void scenery(int index,Body& a,Pose before){
        const XY f=physics::heading(a.pose),right=f.right();
        for(int i=0;i<propCount;i++){
            Prop& p=props[i];
            const XY delta=physics::at(p.pose)-physics::at(a.pose);
            const double extent=p.clearance(),range=extent+2.52;
            if(delta.dot(delta)>range*range)continue;
            const double x=delta.dot(f),y=delta.dot(right);
            const double lengthX=a.lengthRadius,widthY=a.widthRadius;
            const XY arm=f*limit(x,-lengthX,lengthX)+right*limit(y,-widthY,widthY);
            const XY contact=delta-arm;
            const double d=contact.magnitude();
            if(d>=extent)continue;
            if(d>.0001){
                collide(index,a,contact*(1./d),physics::at(a.pose)+arm,extent-d,-1,&p);
            }else{
                // A fast car can advance past a cone's centre in one tick.
                // Eject through the nearest face, not an arbitrary side.
                const double dx=lengthX-std::abs(x),dy=widthY-std::abs(y);
                const XY n=dx<dy?f*(x<0?-1.:1.):right*(y<0?-1.:1.);
                collide(index,a,n,physics::at(p.pose)+n*std::min(dx,dy),extent+std::min(dx,dy),-1,&p);
            }
        }
        if(wharf){
            // Use the same impulse and damage response as Harbor Circuit.
            // Two extra quarter points prevent snagging a corner on a slide.
            const double half=a.lengthRadius-a.widthRadius;
            for(double fraction:{-1.,1.,-.5,.5,0.}){
                const XY p=physics::at(a.pose)+f*(half*fraction);
                const XY delta=p-wharfSurface(p,a.widthRadius-.30,race.active);
                const double depth=delta.magnitude();
                if(depth>1.e-6){
                    const XY n=delta*(1./depth);
                    collide(index,a,n,p+n*(a.widthRadius-depth),depth);
                }
            }
            return;
        }
        // Rounded end caps along the chassis allow glancing rail impacts.
        for(double offset:{-1.17,1.17,0.}){
            XY p=physics::at(a.pose)+f*offset;
            const auto previous=physics::at(before)+physics::heading(before)*offset;
            auto wall=[&](XY n,double depth){
                if(depth>0)collide(index,a,n,p+n*(.96-depth),depth);
            };
            if(p.y<-108.1 && p.x>23 && p.x<97){
                // Three fixed rail segments separate the lot from the street.
                // Nearest segment endpoints provide rounded driveway corners.
                const double railX=p.x<40?std::min(32.,p.x):p.x<80?limit(p.x,48.,72.):std::max(88.,p.x);
                const XY rail{railX-p.x,-109.1-p.y};
                const double d=rail.magnitude();
                // At high closing speeds one frame can span more than the
                // cap radius. Resolve crossings on the original side of the rail.
                const bool crossing=(previous.y+109.1)*(p.y+109.1)<0;
                if(crossing && !driveway(p.x))
                    wall({0.,previous.y<-109.1?1.:-1.},.96+std::abs(rail.y));
                else if(d<.96)wall(d>.00001?rail*(1./d):XY{0.,-1.},.96-d);
                if(p.y<-109.1){
                    wall({0,-1},-129.04-p.y);
                    wall({-1,0},25.96-p.x);
                    wall({1,0},p.x-94.04);
                }
            }else{
                const double edge=lateral(p.x,p.y);
                if(std::abs(edge)>8.14)wall(physics::normal(p)*(edge>0?1.:-1.),std::abs(edge)-8.14);
            }
        }
    }
    #include "Traffic.inl"
    void contacts(Pose next){
        const XY f=physics::heading(next);
        Body player{next,f*speed+f.right()*sideways,yawRate};
        matchHull(player,0);
        Pose previous[trafficCount];
        for(int i=0;i<activeTraffic();i++){
            auto old=cars[i].pose;
            previous[i]=old;
            follow(i);
        }
        looseObjects();
        trafficContacts(player,previous);
        updatePeople(player,car,previous);
        car=player.pose;
        speed=player.velocity.dot(f);
        sideways=f.cross(player.velocity);
        yawRate=player.spin;
        settleSuspension();
    }

    void update(Input in){
        if(race.finished())return;
        if(race.lights>0){
            --race.lights;
            return;
        }
        time+=step;
        impact=std::max(0.,impact-3.*step);
        if(demo){
            // Repeatable camera replay, independent of physical contacts.
            speed=10; travel=time*speed;
            car=wharf?wharfRoute(travel,1.45,true):route(travel,2.5);
            wheel=travel/wheelRadius;
            gear=2; rpm=speed*30*ratio(gear)/(pi*wheelRadius);
            const Pose ahead=wharf?wharfRoute(travel+wheelbase,1.45,true):route(travel+wheelbase);
            steerAngle=std::remainder(ahead.yaw-car.yaw,2*pi);
            if(wharf)settleSuspension();
            if(wharf)for(int i=0;i<peopleCount();++i){
                auto& p=people[i];
                const auto next=personRoute(i,time);
                p.velocity=(physics::at(next)-physics::at(p.pose))*(1./step);
                p.pose=next;p.pathTime=p.strideTime=time;
            }
            yawRate=speed*std::tan(steerAngle)/wheelbase;
            return;
        }
        if(parked){
            contacts(car);
            return;
        }
        Pose next=car;
        for(int i=0;i<2;i++){
            dynamics(in,step*.5);
            next.yaw+=yawRate*step*.5;
            next.x+=(speed*std::cos(next.yaw)-sideways*std::sin(next.yaw))*step*.5;
            next.y+=(speed*std::sin(next.yaw)+sideways*std::cos(next.yaw))*step*.5;
        }
        contacts(next);
        if(race.active){
            race.score(0,car,time);
            for(int i=0;i<Race::rivals;i++)race.score(i+1,cars[i].pose,time);
        }
        slip=std::atan2(sideways,std::max(.1,std::abs(speed)));
        travel+=speed*step; wheel+=speed*step/tireRadius(0);
    }
};
struct Clock {
    double pending=0;
    void advance(Drive& d,Input input,double seconds){
        pending+=limit(seconds,0,.25);
        while(pending+1e-10>=step){d.update(input);pending-=step;}
    }
};
struct Timing {
    int bins[251]={},frames=0,slow=0;
    double elapsed=0;
    void add(double dt){
        if(dt<=0) return;
        bins[int(limit(std::round(dt*1000),0,250))]++;
        frames++; elapsed+=dt; if(dt>.050001) slow++;
    }
    int p95()const{
        int sum=0;
        for(int i=0;i<=250;i++){sum+=bins[i]; if(sum*100>=95*frames) return i;}
        return 250;
    }
};
}

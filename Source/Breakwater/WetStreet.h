#pragma once
#include "LightProbes.h"
#include "PhoneQuality.h"
#include "PlayerGait.h"
#include "Reactions.h"

namespace bw::wet {
// Identity, not solver slot. The parked coupe keeps its paint after a swap.
constexpr RGB paints[]={0x348a96,0xe5dec8,0x274154,0xd9a044,0x993a2f,0x86a5ab,
    0xb3af9c,0x634350,0x273d37,0xe7e5da,0x345979,0x524c46,
    0x8d3426,0x557473,0x263142,0xc4b89b};

struct Vehicle {
    int slot=-1;
    physics::XY center{},axis{};
    double ground=0,roof=0,weight=0;
    RGB paint=0;
    bool brake=false;
};
struct Walker {
    int index=-1;
    bool driver=false;
    physics::XY center{};
    double ground=0,hip=0,weight=0;
    double lateral[2]{},height[2]{};
};
struct Cast {
    Vehicle cars[2];
    Walker walker;
};

// Score actors by their *reflections*. The line from the camera to a
// mirrored chest crosses z=0 nearer the camera than the actor. A pedestrian
// on the pavement can still put their head and shoulders into a road puddle.
inline Cast select(const Drive& d,V eye,V forward,const PhoneQuality& quality,
                   const OnFoot& foot,const PlayerGait& motion,bool playerBrake){
    Cast cast;
    if(eye.z<=.025 || (quality.fast && quality.scale<=65))return cast;
    const bool full=!quality.fast && quality.scale>=90;
    const physics::XY origin{eye.x,eye.y};
    auto coverage=[&](physics::XY offset,double z,double radius,double range){
        const double r2=offset.dot(offset);
        if(r2>range*range)return 0.;
        const double distance=std::sqrt(r2);
        const double ahead=offset.x*forward.x+offset.y*forward.y-(eye.z+z)*forward.z;
        const double facing=life::smooth((ahead+radius)/(.43*distance+radius));
        const auto at=origin+offset*(eye.z/(eye.z+z));
        const double curb=life::smooth((6.25+radius-std::abs(bw::lateral(at.x,at.y)))/(.5+radius));
        return facing*curb*life::smooth((range-distance)/(.32*range));
    };
    double ranks[2]={0,0};
    for(int slot=0;slot<=d.activeTraffic();++slot){
        const auto p=slot?d.trafficPose(slot-1):d.car;
        const auto offset=physics::at(p)-origin;
        const double weight=coverage(offset,.82,2.45,full?23.:16.);
        const double rank=weight*(slot?1.:1.8)/(5.+offset.dot(offset));
        const int k=rank>ranks[0]?0:1;
        if((k && !full) || rank<=ranks[k])continue;
        if(!k && full){ranks[1]=ranks[0];cast.cars[1]=cast.cars[0];}
        ranks[k]=rank;
        const int id=d.vehicleId(slot);
        const double ground=slot?Drive::trafficPlane(p,d.wharf).height:d.elevation;
        const auto* racer=d.race.active && slot?&Drive::Race::lineup[slot-1]:nullptr;
        const double roof=racer?racer->roof:d.tallCar(slot)?1.64:id?1.45:1.34;
        const RGB tint=racer?racer->tint:id?paints[id-1]:0xff531cu;
        cast.cars[k]={slot,offset,physics::heading(p),ground,roof,
                      weight,tint,slot?d.trafficBrake(slot-1):playerBrake};
    }
    if(!full && !foot.active)return cast;
    auto& w=cast.walker;
    double best=0.;
    for(int i=foot.active && motion.ready?-1:0;i<d.peopleCount();++i){
        const auto p=i<0?foot.pose:d.personPose(i);
        const auto offset=physics::at(p)-origin;
        if(offset.dot(offset)<.09)continue;
        const double weight=coverage(offset,1.25,.49,full?16.:10.);
        const double rank=weight*(i<0?2.:1.)/(1.+offset.dot(offset));
        if(rank<=best)continue;
        best=rank;
        w.index=i;w.driver=i<0;w.center=offset;w.weight=weight;
    }
    if(!w.weight)return cast;
    // Solve feet only for the chosen walker. The billboard faces the
    // camera in XY, so its sole centres use projected lateral distances.
    const auto sideAxis=w.center.right()*(1./w.center.magnitude());
    auto sole=[&](int i,physics::XY at,double z){
        w.lateral[i]=(at-origin-w.center).dot(sideAxis);
        w.height[i]=z-w.ground;
    };
    if(w.driver){
        w.ground=foot.floorZ;
        w.hip=.895-.048*motion.run;
        for(int k=0;k<2;++k){
            const auto& shoe=motion.soles[k];
            sole(k,shoe.anchor,OnFoot::floorAt(shoe.anchor)+shoe.lift);
        }
    }else{
        const auto g=personGait(d,w.index);
        w.ground=g.ground;
        w.hip=g.bones[0].offset.z;
        for(int k=0;k<2;++k){
            const auto shoe=personFoot(g,k);
            sole(k,{shoe.x,shoe.y},shoe.z);
        }
    }
    return cast;
}
}

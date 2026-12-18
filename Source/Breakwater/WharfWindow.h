#pragma once
#include "Wardrobe.h"
#include "PlayerGait.h"

// The city and trees come from the static street elevations. Only a short
// list of nearby figures needs to be tested against each pane's reflected
// ray. The last candidate is the fade boundary, never a shader input.
namespace bw::window {
constexpr int slots=3;
struct Figure {
    Pose pose{};
    double floor=0.,scale=1.,weight=0.,range=100.;
    int tile=0;
};
inline int frame(double cycle){
    return 1+(int(std::floor((cycle-std::floor(cycle))*8.+.5))%8);
}
struct Nearby {
    V eye;
    Figure nearBy[slots+1]{};
    void offer(Pose p,double ground,int scan,int sample,double scale){
        double r=std::hypot(p.x-eye.x,p.y-eye.y);
        if(r>=13. || r>=nearBy[slots].range || std::abs(ground+.9-eye.z)>5.)return;
        int i=slots;
        while(i && r<nearBy[i-1].range){
            nearBy[i]=nearBy[i-1];--i;
        }
        nearBy[i]={p,ground,scale,life::smooth((13.-r)*.24),r,scan*96+sample*8};
    }
    void moving(const Drive& d,const OnFoot& foot,const PlayerGait& gait){
        if(foot.active && gait.ready)
            offer({foot.pose.x,foot.pose.y,gait.yaw},foot.floorZ,3,
                  gait.strideSpeed>.19?frame(foot.phase/(2.*pi)):0,1.);
        for(int i=0;i<d.peopleCount();i++){
            const auto p=d.personPose(i);
            if(std::abs(eye.x-p.x)>13. || std::abs(eye.y-p.y)>13.)continue;
            const auto& motion=d.people[i];
            if(motion.fall>.2)continue;
            const int style=Drive::personStyle(i);
            const int base=walkerLook(style);
            const int look=i<Drive::walkerTotal?wardrobe::districtLook(i,base,true):base;
            const int outfit=i<Drive::walkerTotal?i:i+64;
            const auto stride=life::cycle(style,motion.active?motion.strideTime:d.time);
            offer(p,d.personGround(i),look,motion.standing>.5?0:frame(stride),wardrobe::fit(look,outfit).height);
        }
    }
    Figure selected(int i,int count)const{
        auto f=nearBy[i];
        if(i>=count)f.weight=0.;
        else f.weight*=life::smooth((nearBy[count].range-f.range)*1.65);
        return f;
    }
};
}

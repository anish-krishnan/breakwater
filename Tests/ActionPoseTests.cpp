// Sample the driver actions against the same fitted scan loaded in Unreal.
#include "PlayerGait.h"
#include "BindPose.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace {
using namespace bw;
struct Skin {V p,n;float u,v;uint8_t link[4];float weight[4];};
static_assert(sizeof(Skin)==52);

V world(const Gait& g,V p,int bone){
    for(int i=bone;i>=0;i=parentBone(i)){
        const auto& b=g.bones[i];
        p=b.offset+(life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*
                    life::roll(b.roll/life::degrees)).apply(p);
    }
    return V(g.root.x,g.root.y,g.ground)+life::yaw(g.root.yaw).apply(p);
}

double norm(V p){return std::hypot(p.x,p.y,p.z);}

void scan(){
    static_assert(walkerLook(1)==3);
    std::ifstream in("Content/Crowd/Walker3.bwc",std::ios::binary);
    uint32_t counts[2]{};
    in.read(reinterpret_cast<char*>(counts),8);
    assert(in && counts[0]>1000 && counts[0]<100000);
    std::vector<Skin> mesh(counts[0]);
    in.read(reinterpret_cast<char*>(mesh.data()),sizeof(Skin)*mesh.size());
    assert(in);
    auto pose=PlayerGait{}.update(OnFoot{},0.,1./60.,.4);
    int handCount=0;
    double reach=0.;
    for(const Skin& v:mesh){
        if(v.p.z>1.10)continue;
        double rightArm=0.;
        for(int j=0;j<4;j++)if(v.link[j]==8 || v.link[j]==4)rightArm+=v.weight[j];
        // Even a small stray weight on the hem drags a spike of cloth
        // out with the hand at full extension.
        assert(rightArm<.001 || rightArm>.999);
        if(v.p.z>.899 || v.link[0]!=8)continue;
        assert(v.weight[0]>.999);
        ++handCount;
        const auto fist=PlayerGait::hand(v.p,pose.handCurl,0.);
        const V point=world(pose,fist.point-bindPoint(8),8);
        assert(point.x>.73 && point.x<.91 && std::abs(point.y)<.09 && point.z>1.27 && point.z<1.48);
        assert(std::abs(norm(fist.rotation.apply(v.n))-1.)<.001);
        reach=std::max(reach,double(point.x));
    }
    assert(handCount>250 && reach>.84 && reach<.88);
    std::printf("Fitted driver: %d hand vertices, reach %.3f m at contact.\n",handCount,reach);
}

void interrupt(){
    PlayerGait state;
    const OnFoot foot;
    const auto wave=state.update(foot,.5,.016,-1.,.35);
    const auto start=state.update(foot,.5,0.,0.);
    const auto contact=state.update(foot,.72,.22,.4);
    assert(norm(world(wave,{0,0,-.3},8)-world(start,{0,0,-.3},8))<.001);
    assert(start.palmTurn==1. && contact.handCurl==1. && contact.palmTurn==0.);
    assert(world(contact,{0,0,-.3},8).x>.81);
}

void action(int fps,bool punch,double facing){
    PlayerGait state;
    OnFoot foot;
    foot.pose.yaw=facing;
    const double duration=punch?.55:1.45;
    const double dt=1./fps;
    auto initial=state.update(foot,0.,dt);
    const auto hand=[](const Gait& g){
        const auto h=PlayerGait::hand({.005,.188,.817},g.handCurl,g.palmTurn);
        return world(g,h.point-bindPoint(8),8);
    };
    const auto first=hand(initial);
    double previousTime=0.;
    double left=1.,right=-1.;
    bool cue=false;
    for(int frame=1;frame<=int(std::ceil(duration*fps));++frame){
        const double time=std::min(duration,frame*dt);
        const double u=time/duration;
        const auto g=state.update(foot,time,time-previousTime,punch?u:-1.,punch?-1.:u,0.);
        const auto p=hand(g);
        assert(std::isfinite(norm(p)));
        for(int shoe:{9,10}){
            auto sole=world(g,{},shoe);
            assert(std::abs(sole.z-life::ankle)<.0001);
            if(facing==0.)assert(norm(sole-world(initial,{},shoe))<.0001);
        }
        if(punch && time>=duration*.4 && previousTime<duration*.4){
            assert(std::abs(g.root.yaw)<.05 && p.x>.81 && std::abs(p.y)<.06 && p.z>1.3);
            assert(g.handCurl==1. && g.palmTurn==0.);
            cue=true;
        }
        if(!punch && u>=.375 && u<=.69){
            assert(std::abs(g.root.yaw)<.05 && g.handCurl==0. && g.palmTurn==1.);
            assert(p.z>1.60 && p.z<1.77 && p.y>.20);
            left=std::min(left,double(p.y));
            right=std::max(right,double(p.y));
        }
        if(time==duration){
            assert(g.handCurl==0. && g.palmTurn==0.);
            if(facing==0.)assert(norm(first-p)<.05);
        }
        previousTime=time;
    }
    if(punch)assert(cue);
    else assert(right-left>.13);
}
}

int main(){
    scan();interrupt();
    for(int fps:{30,60,120})for(double yaw:{0.,-1.35,1.6,-3.13}){
        action(fps,true,yaw);
        action(fps,false,yaw);
    }
    std::puts("Action timing, aim, planted soles and wave range at 30/60/120 Hz passed.");
}

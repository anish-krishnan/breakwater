#include "PlayerGait.h"
#include "BindPose.h"
#include "Walkthrough.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace {
using namespace bw;
struct Joint {
    life::Basis r;
    V p;
    V point(V q)const{return p+r.apply(q);}
};
static Joint joint(const Gait& g,int id){
    if(id<0)return {life::yaw(g.root.yaw),{g.root.x,g.root.y,g.ground}};
    auto parent=joint(g,parentBone(id));
    auto b=g.bones[id];
    const auto r=life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*life::roll(b.roll/life::degrees);
    return {parent.r*r,parent.point(b.offset)};
}
static double distance(V v){return std::sqrt(double(v.x*v.x+v.y*v.y+v.z*v.z));}
struct Skin {V pos,normal;float u,v;uint8_t link[4];float weight[4];};
static_assert(sizeof(Skin)==52);
struct Rig {
    std::vector<Skin> shoes;
    Rig(){
        static_assert(walkerLook(1)==3);
        std::ifstream in("Content/Crowd/Walker3.bwc",std::ios::binary);
        uint32_t count[2]{};
        in.read(reinterpret_cast<char*>(count),8);
        assert(in && count[0] && count[0]<100000);
        std::vector<Skin> points(count[0]);
        in.read(reinterpret_cast<char*>(points.data()),sizeof(Skin)*count[0]);
        assert(in);
        for(auto v:points)if(v.pos.z<.121)shoes.push_back(v);
        assert(shoes.size()>900);
    }
    double minHeight(const Gait& g)const{
        Joint world[12];
        for(int i=0;i<12;i++)world[i]=joint(g,i);
        double low=1.;
        for(auto& shoe:shoes){
            V p;
            for(int j=0;j<4;j++)if(shoe.weight[j]>0.){
                int k=shoe.link[j];
                p=p+world[k].point(shoe.pos-bindPoint(k))*shoe.weight[j];
            }
            low=std::min(low,double(p.z));
        }
        return low;
    }
};
static void steady(const Rig& rig,int fps,double target){
    OnFoot foot;
    PlayerGait state;
    const double dt=1./fps;
    double lock=0.,low=1.,lift=0.,bob=0.,highest=0.,elbow=0.,knee=0.,clearance=0.;
    int plants=0,flight=0;
    double prev=.9;
    for(int n=0;n<fps*7;n++){
        const double s=std::min(11.*n*dt,std::abs(target));
        const double run=limit((s-1.72)/2.63,0.,1.);
        foot.speed=s;
        foot.velocity={std::copysign(s,target),0.};
        foot.pose.x+=foot.velocity.x*dt;
        foot.phase=std::remainder(foot.phase+2.*pi*s*dt/(1.53+1.23*run),2.*pi);
        auto old=state;
        auto g=state.update(foot,n*dt,dt);
        assert(std::abs(g.root.yaw)<.001);
        const auto hips=joint(g,0).p;
        bob=std::max(bob,std::abs(hips.z-prev));prev=hips.z;
        highest=std::max(highest,double(hips.z));
        low=std::min(low,rig.minHeight(g));
        elbow=std::max(elbow,g.bones[7].pitch);
        knee=std::max(knee,-g.bones[5].pitch);
        for(int i=0;i<2;i++){
            const auto shoe=joint(g,9+i);
            const auto& sole=state.soles[i];
            const auto goal=PlayerGait::ankle(sole,physics::at(foot.pose),g.root.yaw);
            assert(distance(shoe.p-joint(g,-1).point(goal.position))<.0001);
            if(n>fps && sole.planted && old.soles[i].planted){
                lock=std::max(lock,(sole.anchor-old.soles[i].anchor).magnitude());
                ++plants;
            }
            lift=std::max(lift,sole.lift);
        }
        if(!state.soles[0].planted && !state.soles[1].planted)++flight;
        clearance=std::max(clearance,distance(joint(g,7).p-joint(g,8).p));
    }
    std::printf("%d Hz %.2f m/s: %d contacts, worst drift %.5f m, shoe z %.4f..%.3f, hip %.3f peak, %.3f/frame, knee %.1f, elbow %.1f, flight %d frames, reach %.3f\n",fps,target,plants,lock,low,lift,highest,bob,knee,elbow,flight,clearance);
    assert(plants>fps && lock<.0001 && low>-.005 && bob<.048 && knee<134.);
    assert(target>2.?flight>fps && elbow>65. && lift>.16:flight==0 && lift>.05);
}
static void idle(){
    OnFoot p;
    PlayerGait state;
    p.pose={-7.,7.5,.38};
    p.floorZ=.12;
    Gait g=state.update(p,0.,1./60.);
    const auto first=joint(g,9).p;
    double gaze=0,breath=0.;
    for(int i=1;i<400;i++){
        p.pose.yaw+=.04;
        g=state.update(p,i/60.,1./60.);
        assert(std::abs(g.root.yaw-.38)<1.e-6);
        assert(distance(joint(g,9).p-first)<.0001);
        gaze=std::max(gaze,std::abs(g.lookYaw));
        breath=std::max(breath,std::abs(g.bones[11].offset.z-.135));
    }
    assert(gaze>9. && gaze<29. && breath>.001);
}
// Follow the same exit, run, half-orbit and return as the Unreal capture.
static void replay(const Rig& rig){
    Drive game;
    registerStreet(game);
    game.crowdEnabled=true;
    game.car=walkthrough::start;
    Clock timer;
    OnFoot player;
    PlayerGait state;
    double hip=.9,low=1.,high=0.,worst=0.,shoeStep=0.;
    V last{};
    for(int i=0;i<walkthrough::end;i++){
        bool action=false;
        const auto input=walkthrough::controls(i,action);
        if(action)assert(player.toggle(game));
        timer.advance(game,{},1.f/30.f);
        player.update(game,input,1.f/30.f);
        if(!player.active)continue;
        const bool first=!state.ready;
        const auto g=state.update(player,i/30.,1./30.);
        const auto ankle=joint(g,9).p;
        if(!first)shoeStep=std::max(shoeStep,distance(ankle-last));
        worst=std::max(worst,std::abs(g.bones[0].offset.z-hip));
        hip=g.bones[0].offset.z;
        low=std::min(low,hip);
        high=std::max(high,hip);
        assert(rig.minHeight(g)>-.005);
        last=ankle;
    }
    assert(!player.active && low>.79 && high<.92 && worst<.065 && shoeStep<.32);
    std::printf("On-foot replay: hip %.3f-%.3f m, maximum change %.3f m/frame, shoe %.3f m/frame.\n",low,high,worst,shoeStep);
}
static void turns(){
    OnFoot p;
    PlayerGait state;
    double old=0.;
    for(int i=0;i<1800;i++){
        p.pose.yaw=std::remainder(i*.012,2.*pi);
        p.speed=1.62;
        p.velocity=physics::heading(p.pose).right()*p.speed;
        p.phase=std::remainder(p.phase+2.*pi*p.speed/60./1.53,2.*pi);
        physics::translate(p.pose,p.velocity*(1./60.));
        const auto g=state.update(p,i/60.,1./60.);
        assert(std::abs(PlayerGait::angle(g.root.yaw-old))<=7./60.+1.e-8 || i==0);
        if(i>60)assert(std::abs(PlayerGait::angle(g.root.yaw-p.pose.yaw-turn))<.14);
        old=g.root.yaw;
    }
}
}
int main(){
    const Rig rig;
    idle();turns();replay(rig);
    for(int hz:{30,60,120})for(double target:{1.72,-1.52,4.35})steady(rig,hz,target);
}

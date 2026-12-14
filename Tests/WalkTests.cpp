#include "Life.h"
#include <cassert>
#include <cstdio>
using namespace bw;

struct Transform {
    life::Basis basis;
    V origin;
    V point(V local)const{return origin+basis.apply(local);}
};
// Compose the same yaw, pitch, roll and local offsets as the runtime.
static Transform world(const Gait& g,int part){
    if(part<0)return {life::yaw(g.root.yaw),{g.root.x,g.root.y,g.ground}};
    Transform parent=world(g,parentBone(part));
    Bone b=g.bones[part];
    const auto r=life::yaw(b.yaw*pi/180.)*life::pitch(b.pitch*pi/180.)*life::roll(b.roll*pi/180.);
    return {parent.basis*r,parent.point(b.offset)};
}
static double norm(V d){return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);}
static void checkStride(){
    // Compare the displacement that is left for temporal reconstruction
    // after factoring out rigid component motion, in walker-local coordinates.
    auto neck=[](Gait g){
        g.root={};g.ground=0;
        return world(g,11).point({.005,0,.445});
    };
    double before=0,after=0;
    for(int i=0;i<16;i++){
        Gait prev=gait(i,0.);
        for(int frame=1;frame<=600;frame++){
            Gait g=gait(i,frame/30.);
            V delta=neck(g)-neck(prev);
            before+=norm(delta);
            after+=norm(delta-(strideOffset(g)-strideOffset(prev)));
            prev=g;
        }
    }
    assert(after<before*.65);
    Drive replay;
    replay.reset(true);
    int original=0,updated=0;
    for(int frame=1;frame<=30*65;frame++){
        replay.update({});replay.update({});
        const auto forward=physics::heading(replay.car);
        const auto eye=physics::at(replay.car)-forward*7.25;
        for(int i=0;i<16;i++){
            auto relative=physics::at(stroll(i,replay.time))-eye;
            double r=relative.magnitude(),depth=relative.dot(forward);
            bool old=frame==1 || r<30. || (frame+i)%(r>75.?4:2)==0;
            bool now=updateStride(frame,i,r*r,depth);
            if(now!=old)assert(old && frame>1 && r>100. && depth< -18.);
            original+=old;
            updated+=now;
        }
    }
    assert(updated<original);
    std::printf("Mean local neck movement %.2f -> %.2f mm/frame, 30 Hz replay pose updates %d -> %d (heading-aligned camera)\n",
                before*1000/9600,after*1000/9600,original,updated);
}
int main(){
    checkStride();
    double worstLock=0,maxBend=0,maxTurn=0,maxLift=0,deltaZ=0,maxHipDelta=0;
    int checks=0;
    for(int style=0;style<Drive::walkerTotal;style++){
        for(int j=0;j<12;j++){
            auto mesh=person(style,j);
            assert(!mesh.data.empty() && mesh.data.size()%3==0);
            for(auto v:mesh.data){
                assert(std::isfinite(v.pos.x+v.pos.y+v.pos.z));
                assert(std::abs(norm(v.n)-1)<.01);
            }
        }
        Gait previous=gait(style,-1./60);
        V contact[2]={};
        for(int frame=0;frame<60*130;frame++){
            double time=frame/60.;
            Gait g=gait(style,time);
            maxTurn=std::max(maxTurn,std::abs(g.root.yaw-previous.root.yaw));
            maxHipDelta=std::max(maxHipDelta,std::abs(g.bones[0].offset.z+g.ground-
                                    previous.bones[0].offset.z-previous.ground));
            if(style<2 && std::abs(g.root.y)<6){
                assert(std::abs(walker(style,time).y-g.root.y)<1.e-6);
            }
            for(int i=0;i<2;i++){
                assert(g.bones[5+i].pitch<0 && g.bones[7+i].pitch>0);
                maxBend=std::max(maxBend,-g.bones[5+i].pitch);
                const auto shoe=world(g,9+i);
                const auto heel=shoe.point({-.076,0,-.077});
                const auto toe=shoe.point({.168,0,-.077});
                V pivot=toe.z<heel.z?toe:heel;
                assert(std::isfinite(norm(pivot)));
                double phase=life::cycle(style,time)+i*.5;
                phase-=std::floor(phase);
                if(phase<=.6){
                    // Infer the fixed sole origin from its active rocker edge.
                    V anchor=pivot;
                    V dir=shoe.basis.x;
                    dir.z=0;
                    anchor=anchor-dir.unit()*(toe.z<heel.z?.168:-.076);
                    if(frame>0 && phase>.022){
                        worstLock=std::max(worstLock,norm(anchor-contact[i]));
                        checks++;
                    }
                    deltaZ=std::max(deltaZ,std::abs(anchor.z-life::surface(style,anchor.y)));
                    contact[i]=anchor;
                }else if(style>=2){
                    maxLift=std::max(maxLift,pivot.z-.12);
                    assert(pivot.z>.1199);
                }
            }
            previous=g;
        }
    }
    std::printf("Checks %d. Max planted drift %.6fm, height error %.6fm, knee flexion %.1f degrees, turn %.3f rad/frame, foot lift %.3fm, hip change %.4fm/frame\n",checks,worstLock,deltaZ,maxBend,maxTurn,maxLift,maxHipDelta);
    assert(worstLock<.0001 && deltaZ<.0001);
    assert(maxBend>45 && maxBend<92 && maxTurn<.10 && maxLift>.035 && maxHipDelta<.023);
}

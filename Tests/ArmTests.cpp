// Read the same fitted rig and inverse bind offsets as FBWPerson. Sample the
// crosswalk fall, seated hold and recovery without a running Unreal editor.
#include "Reactions.h"
#include "BindPose.h"
#include "InteractionRun.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>
#include <fstream>

using namespace bw;
struct Skin { V pos,normal;float u,v;uint8_t link[4];float weight[4]; };
static_assert(sizeof(Skin)==52);

static V deform(const Skin& vertex,const Gait& g){
    V point;
    for(int k=0;k<4;k++)if(vertex.weight[k]>0){
        V rest=vertex.pos;
        if(g.plant && vertex.link[k]==8){
            const Wrist wrist(g.plant);
            rest=rest+(wrist.point(rest)-rest)*Wrist::weight(rest);
        }
        V p=rest-bindPoint(vertex.link[k]);
        for(int i=vertex.link[k];i>=0;i=parentBone(i)){
            const auto b=g.bones[i];
            p=b.offset+(life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*
                        life::roll(b.roll/life::degrees)).apply(p);
        }
        point=point+p*vertex.weight[k];
    }
    return V(g.root.x,g.root.y,g.ground)+life::yaw(g.root.yaw).apply(point);
}
int main(){
    static_assert(walkerLook(1)==3);
    std::ifstream in("Content/Crowd/Walker3.bwc",std::ios::binary);
    uint32_t count[2]{};
    in.read(reinterpret_cast<char*>(count),8);
    assert(in && count[0] && count[0]<100000);
    std::vector<Skin> input(count[0]),hands;
    in.read(reinterpret_cast<char*>(input.data()),sizeof(Skin)*count[0]);
    assert(in);
    for(const auto& v:input)if(v.pos.z<.946f){
        for(int i=0;i<4;i++)if((v.link[i]==7 || v.link[i]==8) && v.weight[i]>.5f){
            hands.push_back(v);
            break;
        }
    }
    assert(hands.size()>500);
    Drive d;registerStreet(d);inspection::start(d,24);
    double low=1,hood=10,seat=10;
    int contact=0,tipCount=0;
    for(int t=1;t<=inspection::duration[24-inspection::first];t++){
        d.update(inspection::controls(24,t-1));
        const auto g=personGait(d,1);
        for(const auto& v:hands){
            const auto p=deform(v,g);
            assert(std::isfinite(p.z) && p.z>0.);
            low=std::min(low,double(p.z));
            // For this straight-on run use a simple rectangular hood volume.
            // Test a horizontal overlap against height, not just bumper XY.
            const double gap=std::max(std::abs(p.x-d.car.x)-2.2,std::abs(p.y-d.car.y)-.98);
            if(gap<0)hood=std::min(hood,double(p.z));
            if(t==39){
                seat=std::min(seat,gap);
                if(v.link[0]==8 && v.pos.z<.8f){
                    // Fingertips must stay on the palm, not follow the thigh.
                    assert(v.weight[0]>.999f && p.z<.061f);
                    ++tipCount;
                }
                if(p.z<.035){
                    ++contact;
                    const auto center=plantedPalm(g);
                    assert(std::hypot(p.x-center.x,p.y-center.y)<.12);
                }
            }
        }
    }
    std::printf("Supporting hand vertices within 35 mm of road at tick 39: %d\n",contact);
    assert(contact>250 && tipCount>100);
    assert(low<.025 && hood>.68 && hood<1.3 && seat>.5);
    std::printf("Crosswalk rig: %zu vertices, minimum hand height %.3f m, hood overlap height %.3f m, seated bumper clearance %.3f m.\n",
                hands.size(),low,hood,seat);
}

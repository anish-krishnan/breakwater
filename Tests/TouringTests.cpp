#include "Touring.h"
#include "BindPose.h"
#include <cassert>
#include <cstdio>
using namespace bw;
using namespace bw::touring;

static double lengthOf(V v){return std::hypot(v.x,v.y,v.z);}
static void check(const Mesh& m){
    assert(m.data.size()%3==0 && !m.data.empty() && m.data.size()<15000);
    for(size_t i=0;i<m.data.size();i+=3){
        const auto a=m.data[i].pos,b=m.data[i+1].pos,c=m.data[i+2].pos;
        assert(lengthOf((b-a).cross(c-a))>1.e-7);
        for(int k=0;k<3;k++)assert(std::abs(lengthOf(m.data[i+k].n)-1.)<1.e-4);
    }
}

int main(){
    const auto m=cabin(),wheel=steering();
    check(m);check(wheel);
    for(auto v:m.data){
        assert(v.pos.x> -1.56 && v.pos.x<1.03 && std::abs(v.pos.y)<.79);
        assert(v.pos.z>.19 && v.pos.z<1.26);
    }
    assert(pane(.120,.971,60,0,91)==Windshield);
    assert(pane(.075,.87,-10,66,92)==Side);
    assert(pane(.038,.87,-10,-66,92)==Side);
    assert(pane(.25,.95,-105,-10,101)==Rear);
    assert(pane(.25,.95,-15,-10,101)==Metal);
    assert(pane(.25,.95,-105,-10,53)==Metal);
    Coverage area;
    for(int i=0;i<112;++i)area.add(Windshield,0.,7817./112.);
    for(int i=0;i<106;++i)area.add(Rear,0.,4058./106.);
    for(int i=0;i<53;++i)area.add(Side,-65.,3199./53.);
    assert(!area.complete());
    for(int i=0;i<53;++i)area.add(Side,65.,3199./53.);
    assert(area.complete());
    auto decimated=area;
    decimated.leftCount=11;
    assert(!decimated.complete());
    area.rear*=1.4;
    assert(!area.complete());

    Neighbours near;
    const Pose o{153.,-18.,.33};
    near.add(0,o,o,false);
    near.add(1,{133.,-18.,0.},o,true);
    assert(!near.contact[0].id);
    near.add(9,{150.,-18.,.11},o,false);
    near.add(6,{157.,-18.,.45},o,true);
    near.add(4,{155.,-18.,.56},o,true);
    assert(near.contact[0].id==4 && near.contact[1].id==9);
    assert(near.contact[0].relative.x==2. && near.contact[0].tall);

    // Forward skinning the inverse kinematics solution should keep both
    // palms locked to the rim for every angle of a full steering sweep.
    double error=0.;
    for(int i=0;i<=168;i++){
        const double turn=-.84+i*.01;
        const auto g=seated(turn,i*.07);
        life::Basis frames[12];
        V joints[12];
        for(int k:{0,11,1,2,3,4,5,6,7,8,9,10}){
            auto b=g.bones[k];
            const int parent=parentBone(k);
            frames[k]=life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*life::roll(b.roll/life::degrees);
            joints[k]=b.offset;
            if(parent>=0){
                joints[k]=joints[parent]+frames[parent].apply(b.offset);
                frames[k]=frames[parent]*frames[k];
            }
        }
        const auto head=joints[11]+frames[11].apply(V(0,0,1.81)-bindPoint(11));
        assert(head.z>1.20 && head.z<1.26 && std::abs(head.y)<.38);
        for(int k:{0,1}){
            const auto palm=joints[7+k]+frames[7+k].apply({0,0,-.275});
            error=std::max(error,lengthOf(palm-grip(turn,k?1.:-1.)));
            assert(joints[9+k].z>.205 && joints[9+k].x>.45);
        }
    }
    std::printf("Touring coupe: %zu cabin + %zu steering triangles, 169 poses, %.4f mm max palm drift.\n",
        m.data.size()/3,wheel.data.size()/3,error*1000.);
    assert(error<.00001);
}

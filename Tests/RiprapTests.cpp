#include "Shipyard.h"
#include <cassert>
#include <cstdio>

using namespace bw;
namespace {
double dot3(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
// Model the 10 explicit fraction bits of the procedural mesh's half UVs.
double halfUV(double u){
    int exponent=0;
    double fraction=std::frexp(u,&exponent);
    return std::ldexp(std::nearbyint(fraction*2048.),exponent-11);
}
void checkBank(const riprap::Bank& bank){
    assert(!bank.points.empty() && bank.points.size()<10000);
    assert(bank.indices.size()%3==0 && bank.indices.size()<=15000*3);
    for(const auto& p:bank.points){
        assert(p.u>0.f && p.u<1.f && p.v>0.f && p.v<1.f);
        assert(p.light>0 && p.light<=1.);
        assert(std::abs(dot3(p.normal,p.normal)-1.)<.0001);
        assert(std::abs(dot3(p.tangent,p.tangent)-1.)<.0001);
        assert(std::abs(dot3(p.normal,p.tangent))<.0001);
        assert(std::isfinite(p.pos.x+p.pos.y+p.pos.z));
    }
    for(size_t i=0;i<bank.indices.size();i+=3){
        const auto& a=bank.points.at(bank.indices[i]);
        const auto& b=bank.points.at(bank.indices[i+1]);
        const auto& c=bank.points.at(bank.indices[i+2]);
        const V area=(b.pos-a.pos).cross(c.pos-a.pos);
        // In the world and scan frame, all faces must be CCW. Only
        // Unreal's final upload reverses the indices.
        assert(area.z>1.e-7);
        const double uvArea=(b.u-a.u)*(c.v-a.v)-(b.v-a.v)*(c.u-a.u);
        assert(uvArea>1.e-8);
        assert((halfUV(b.u)-halfUV(a.u))*(halfUV(c.v)-halfUV(a.v))>
               (halfUV(b.v)-halfUV(a.v))*(halfUV(c.u)-halfUV(a.u)));
        assert(dot3(area,a.normal+b.normal+c.normal)>0.);
    }
}
void islands(){
    for(int i=0;i<8;i++){
        const auto& profile=riprap::profiles[i];
        for(bool small:{false,true}){
            riprap::Bank stone;
            const double size=small?.002:.053;
            const V center(45.,-125.,small?.12+size*16.:-1.68+size*36.);
            const double rotation=1.287*i;
            stone.stone(i,center,rotation,size,small);
            checkBank(stone);
            const auto& top=stone.points[0];
            const V north=top.normal.cross(top.tangent);
            for(const auto& p:stone.points){
                const V d=(p.pos-center)*(1./size);
                // Every summit, rim and skirt must land on its original
                // source texel, even after an arbitrary rotation and scale.
                assert(std::abs(2048*p.u-.5-profile.x-dot3(d,top.tangent))<.01);
                assert(std::abs(2048*p.v-.5-profile.y-dot3(d,north))<.01);
            }
            for(size_t j=stone.points.size()-(small?6:12);j<stone.points.size();j++)
                assert(stone.points[j].pos.z<(small?.12:-1.525));
        }
    }
}
void clearance(){
    auto bank=riprap::shore();
    checkBank(bank);
    auto repeat=riprap::shore();
    assert(bank.indices==repeat.indices && bank.points.size()==repeat.points.size());
    int shoreline=0,windrows=0;
    // The outer boundary of each open-bottom mesh must be wholly buried.
    for(size_t i=0;i<bank.points.size();){
        V top=bank.points[i].pos;
        const bool small=gravel(top.x,top.y);
        const size_t sides=small?6:12;
        i+=1+sides*(small?2:4);
        assert(i<=bank.points.size());
        for(size_t j=i-sides;j<i;j++)assert(bank.points[j].pos.z<(small?.12:-1.525));
    }
    for(size_t i=0;i<bank.points.size();i++){
        const auto& point=bank.points[i];
        V p=point.pos,q=repeat.points[i].pos;
        assert(p.x==q.x && p.y==q.y && p.z==q.z);
        if(gravel(p.x,p.y)){
            assert(p.z<.192);
            assert(p.x<26. || p.x>94. || p.y<-129. || (p.y>-110. && !driveway(p.x)));
            if(p.z>.12)windrows++;
        }else if(p.z>-1.525)shoreline++;
    }
    assert(windrows>500 && shoreline>2000);
    std::printf("Riprap %zu vertices, %zu triangles, aligned UVs and clear gates.\n",
                bank.points.size(),bank.indices.size()/3);
}
void wear(){
    Mesh pads;
    shipyard::loading(pads);
    assert(pads.data.size()>0 && pads.data.size()<600*3);
    for(const auto& v:pads.data){
        assert(v.n.z>.99 && v.pos.z>.12 && v.pos.z<.1425);
        assert(gravel(v.pos.x,v.pos.y));
    }
    auto brightness=[](RGB color){return int(color>>16)+int((color>>8)&255)+int(color&255);};
    assert(brightness(shipyard::grit(59.,-127.))<brightness(shipyard::grit(59.,-122.)));
    assert(brightness(shipyard::grit(60.,-119.81))<brightness(shipyard::grit(60.,-119.)));
}
}

int main(){islands();clearance();wear();}

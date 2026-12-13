#include "HorizonSectors.h"
#include "RoadDetail.h"
#include "PortLight.h"
#include <cassert>
#include <cstdio>

using namespace bw;

// Conservative model of UE component culling: test the left and right
// frustum planes only. No occlusion, GPU timing or extra passes assumed.
struct Bounds {
    V lo{1e6,1e6,1e6},hi{-1e6,-1e6,-1e6};
    size_t triangles=0;
    explicit Bounds(const Mesh& m):triangles(m.data.size()/3){
        for(const auto& v:m.data){
            lo={std::min(lo.x,v.pos.x),std::min(lo.y,v.pos.y),std::min(lo.z,v.pos.z)};
            hi={std::max(hi.x,v.pos.x),std::max(hi.y,v.pos.y),std::max(hi.z,v.pos.z)};
        }
    }
    bool visible(Pose car)const{
        const double c=std::cos(car.yaw),s=std::sin(car.yaw);
        const double pitch=-6.9*pi/180.,halfWidth=std::tan(39*pi/180.);
        const V eye(car.x-7.25*c,car.y-7.25*s,2.31);
        const V forward(c*std::cos(pitch),s*std::cos(pitch),std::sin(pitch));
        for(int side:{-1,1}){
            const V n=forward*halfWidth+V(-s,c,0)*side;
            const V p=V(n.x>0?hi.x:lo.x,n.y>0?hi.y:lo.y,n.z>0?hi.z:lo.z)-eye;
            if(n.x*p.x+n.y*p.y+n.z*p.z<0)return false;
        }
        return true;
    }
};

int main(){
    Mesh mass,lights,glasswork;
    buildHorizon(mass,lights,glasswork);
    // Unique bake values detect a dropped, duplicated, reordered or flipped
    // triangle even when the same positions occur in multiple components.
    for(size_t i=0;i<mass.data.size();++i)mass.data[i].irradiance=RGB(i);
    std::vector<bool> seen(mass.data.size());
    std::vector<Bounds> parts;
    for(const auto& tile:splitHorizon(mass)){
        assert(tile.data.size()%3==0);
        if(tile.data.empty())continue;
        parts.emplace_back(tile);
        for(size_t j=0;j<tile.data.size();++j){
            const auto& v=tile.data[j];
            const size_t k=v.irradiance;
            assert(k<seen.size() && !seen[k] && k%3==j%3);
            if(j%3)assert(k==tile.data[j-1].irradiance+1);
            seen[k]=true;
            const auto& src=mass.data[k];
            auto equal=[](V a,V b){return a.x==b.x && a.y==b.y && a.z==b.z;};
            assert(equal(src.pos,v.pos) && equal(src.n,v.n) && src.rgb==v.rgb);
        }
    }
    assert(std::all_of(seen.begin(),seen.end(),[](bool b){return b;}));
    assert(parts.size()<=9);
    parts.emplace_back(lights);
    parts.emplace_back(glasswork);
    const size_t all=(mass.data.size()+lights.data.size()+glasswork.data.size())/3;
    size_t frames=0,total=0,sections=0,peak=0;
    auto sample=[&](Pose car){
        size_t count=0;
        for(auto& part:parts)if(part.visible(car)){count+=part.triangles;++sections;}
        total+=count;
        peak=std::max(peak,count);
        ++frames;
    };
    // First four capture positions plus the fixed market, terminal, bay and
    // back straight views, at the same 78 degree horizontal field of view.
    for(double t:{2.,6.,10.,14.})sample(route(t*10.,2.5));
    for(Pose p: {Pose{29,2.5,.41},Pose{166,-6,-1.12},Pose{174,-37,-.71},
                 Pose{-53,-47,2.15},Pose{104,-102.5,-3.02}})sample(p);
    std::printf("Horizon, 9 capture poses: %zu -> %.0f candidate triangles, 3 -> %.1f sections on average.\n",
                all,double(total)/frames,double(sections)/frames);
    total=frames=sections=peak=0;
    for(double d=0;d<length;d+=1.)sample(route(d,2.5));
    std::printf("Horizon, full lap: %zu -> %.0f candidates, peak %zu, 3 -> %.1f sections on average.\n",
                all,double(total)/frames,peak,double(sections)/frames);
    assert(total<.65*all*frames && peak<.9*all && sections<8*frames);
    parts.clear();
    for(int start=0;start<road::rows;start+=road::span){
        Mesh ribbon;
        for(int i=start;i<=start+road::span;i++)for(int j=0;j<road::columns;++j){
            const auto p=route(length*i/road::rows,road::offset(j));
            ribbon.data.push_back({V(p.x,p.y,0),V(0,0,1),0});
        }
        parts.emplace_back(ribbon);
        parts.back().triangles=2*road::span*(road::columns-1);
    }
    total=frames=sections=peak=0;
    for(double d=0;d<length;d+=1.)sample(route(d,2.5));
    constexpr int full=2*road::rows*(road::columns-1);
    std::printf("Asphalt, full lap: %d -> %.0f candidates, peak %zu, 1 -> %.1f sections on average.\n",
                full,double(total)/frames,peak,double(sections)/frames);
    assert(total<.70*full*frames && peak<=full && sections>=frames);
}

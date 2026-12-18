#include "WharfHorizon.h"
#include "WharfStar.h"
#include "WharfWheel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>

using namespace bw;
static void check(const Mesh& m){
    assert(m.data.size()%3==0 && !m.data.empty());
    for(const auto& v:m.data){
        assert(std::isfinite(v.pos.x) && std::isfinite(v.pos.y) && std::isfinite(v.pos.z));
        assert(std::abs(v.pos.x)<18000 && std::abs(v.pos.y)<18000 && std::abs(v.pos.z)<1300.);
        assert(std::abs(std::hypot(v.n.x,v.n.y,v.n.z)-1.)<.001);
    }
}
static void wheelContact(){
    Mesh support,light,print;
    const auto pivot=wharfHelm::center;
    wharfWheel(support,light,print,pivot.x,pivot.y,wharfHelm::yaw);
    check(support);check(light);check(print);
    double z0=20.,z1=0.;
    for(const auto& v:support.data){
        const auto p=v.pos;
        // Like Scene::build, apply the local grade before testing contact.
        const double z=p.z+wharfGrade(p.x,p.y)-wharfGround(p.x,p.y);
        z0=std::min(z0,z);z1=std::max(z1,z);
        if(z<2.1)
            assert(std::hypot(p.x-pivot.x,p.y-pivot.y)<wharfHelm::clearance-.225);
    }
    assert(std::abs(z0)<1.e-5 && std::abs(z1-11.87)<.01);
    // Both diffuser loops must remain concentric with the measured shaft.
    const physics::XY tangent{std::cos(.746),std::sin(.746)};
    for(const auto& v:light.data){
        const physics::XY xy{v.pos.x-pivot.x,v.pos.y-pivot.y};
        const double r=std::hypot(tangent.dot(xy),v.pos.z-.14-6.35);
        assert(r>1.90 && r<1.98 && std::abs(std::abs(tangent.cross(xy))-.689)<.005);
    }
}
int main(){
    wheelContact();
    Mesh terrain,homes,star;
    wharf::hills(terrain);wharf::bayLandmarks(terrain);
    wharf::hillsideHomes(homes);
    wharf::star::rim(star);wharf::star::supports(star);
    check(terrain);check(homes);check(star);
    int island=0,marin=0,tower=0;
    for(auto& n:wharf::relief::ridge){
        if(std::abs(n.x+308)<115 && std::abs(n.y+2129)<134 && n.z>260)island++;
        if(n.z>2000 && n.y<-4500 && n.x<0)marin++;
        if(n.x>660 && n.x<846 && std::abs(n.y-774)<90 && n.z>770)tower++;
    }
    assert(island && marin && tower);
    static_assert(wharf::star::count==36);
    Mesh car;
    wharf::star::cabin(car,0);
    check(car);
    // Sweep the actual cabin corners at the lowest point of the arc.
    for(auto& corner:car.data){
        const double z=wharf::star::hub().z-wharf::star::radius+corner.pos.z;
        assert(z>wharf::star::platformTop+.04);
        assert(std::abs(corner.pos.x)<1.45);
    }
    for(int i=0;i<36;i++)for(int t=0;t<=170;++t){
        auto p=wharf::star::world(wharf::star::pivot(i,t));
        assert(p.x>166. && p.y<-11. && p.z-2.24>0. && p.z<46.);
    }
    std::printf("Wharf backdrop %zu terrain and landmark triangles, %zu city triangles, %zu wheel and support triangles\n",
        terrain.data.size()/3,homes.data.size()/3,star.data.size()/3);
    std::ifstream map("Build/Lighting/T_WharfWeather.tga",std::ios::binary);
    // Optional generated textures are rebuilt as part of the iOS workflow.
    if(!map)return 0;
    map.seekg(0,std::ios::end);
    assert(map.tellg()==18+4096*2048*3);
    auto visibility=[&](double x,double y){
        map.seekg(20+3*(int((55+y)*4096/368.)*4096+int((184+x)*4096/368.)));
        const int v=map.get();assert(v>=0);return v;
    };
    assert(visibility(44,wharfPath::overhead(44.))<128);
    assert(visibility(wharfHelm::center.x,wharfHelm::center.y)<128);
    assert(visibility(0,0)>214);
}

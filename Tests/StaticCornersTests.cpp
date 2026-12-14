#include "StaticCorners.h"
#include "PortLight.h"
#include "FacadeDetail.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace bw;

int main(){
    Vertex a{{1,2,3},{0,0,1},0x123456},b=a,c=a,d=a;
    b.n.x=1;c.rgb|=0xff000000;d.irradiance--;
    StaticCorners seams;
    assert(seams.index(a)==0 && seams.index(a)==0);
    assert(seams.index(b)==1 && seams.index(c)==2 && seams.index(d)==3);
    assert(seams.index(a)==0 && seams.index(b)==1 && seams.index(c)==2 && seams.index(d)==3);
    Vertex e=a;e.rgb++;
    assert(seams.index(e)==4 && seams.index(d)==3 && seams.index(a)==5);
    size_t before=0,prior=0,after=0;
    auto measure=[&](Mesh& m,const char* layer){
        std::ifstream f(std::string("Content/Lighting/")+layer+".bwl",std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
        assert(applyLighting(m,bytes.data(),bytes.size()));
        StaticCorners corners;
        // Reproduce the original direct-mapped cache with this same bake.
        const Vertex* previous[128]={};
        std::vector<Vertex> compact;
        for(const auto& v:m.data){
            auto& last=previous[StaticCorners::slot(v)];
            if(!last || std::memcmp(last,&v,sizeof(v))!=0)++prior;
            last=&v;
            size_t i=corners.index(v);
            if(i==compact.size())compact.push_back(v);
            assert(i<compact.size() && std::memcmp(&compact[i],&v,sizeof(v))==0);
        }
        before+=m.data.size();after+=compact.size();
    };
    Mesh stems,leaves,walls,lamps,glass,yard,hardware,coast,points,bays;
    auto ground=street(false,false,&stems,&leaves);
    buildBlock(walls,lamps,glass,yard);
    facadeDetail(hardware,lamps,glass);
    buildHorizon(coast,points,bays);
    measure(ground,"Island");measure(stems,"Stems");measure(leaves,"Leaves");
    measure(walls,"Blocks");measure(glass,"Windows");measure(hardware,"Hardware");
    measure(coast,"Coast");measure(bays,"Bays");
    assert(after<.90*before && after<prior);
    std::printf("Eight baked meshes, before section splitting: %zu -> %zu vertices (%.1f%% saved), exact reconstruction.\n",
        before,after,100.*(before-after)/before);
    std::printf("Same layers with previous cache: %zu vertices, %zu more than current.\n",prior,prior-after);
}

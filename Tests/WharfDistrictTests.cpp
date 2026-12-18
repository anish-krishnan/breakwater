#include "Wharf.h"
#include "WharfPCC.h"
#include "PortLight.h"
#include "LightProbes.h"
#include <cstdio>
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>

using namespace bw;
static std::vector<uint8_t> readBytes(const std::string& path){
    std::ifstream stream("Content/Lighting/Wharf"+path,std::ios::binary);
    assert(stream);
    return {std::istreambuf_iterator<char>(stream),{}};
}
// Check the final meshes after applying the local grade and dressing the
// district. A mismatched light file otherwise shows up as unlit geometry.
static size_t inspect(Mesh& m,const char* name,bool lit=false){
    assert(m.data.size()%3==0 && !m.data.empty());
    const size_t count=m.data.size()/3;
    size_t flat=0,odd=0;
    for(size_t j=0;j<m.data.size();j+=3){
        const V p=m.data[j].pos;
        const V n=(m.data[j+1].pos-p).cross(m.data[j+2].pos-p);
        if(n.x==0.f && n.y==0.f && n.z==0.f)++flat;
        for(int i=0;i<3;i++){
            const auto& v=m.data[j+i];
            assert(std::isfinite(v.pos.x)&&std::isfinite(v.pos.y)&&std::isfinite(v.pos.z));
            const double len=std::hypot(v.n.x,v.n.y,v.n.z);
            assert(std::isfinite(len));
            if(std::abs(len-1.)>.005)++odd;
        }
    }
    if(lit){
        auto bytes=readBytes(std::string(name)+".bwl");
        assert(!applyLighting(m,bytes.data(),bytes.size()-1));
        assert(applyLighting(m,bytes.data(),bytes.size()));
    }
    if(flat || odd)
        std::fprintf(stderr,"%s has %zu collapsed faces and %zu invalid normals\n",name,flat,odd);
    assert(flat==0 && odd==0);
    return count;
}
int main(){
    wharf::Scene scene;
    scene.build();
    // At 145 Jefferson the fascia starts at y=8.88. A double-sided
    // projecting blade occupies x=101.96..102.32 from y=6.42 to 9.10.
    // Check the entire swept foliage envelope with headroom for wind.
    for(const Mesh* trees:{&scene.stems,&scene.leaves}){
        bool east=false,west=false;
        for(const auto& v:trees->data){
            const auto& p=v.pos;
            if(p.x<=100 || p.x>=114 || p.y<=3 || p.y>=12 || p.z<=2.)continue;
            east|=p.x>108;
            west|=p.x<106;
            assert(p.y<8.48 && p.x>102.48);
        }
        assert(east && west);
    }
    size_t body=0;
    body+=inspect(scene.solid,"Solid",true);
    body+=inspect(scene.hardware,"Hardware",true);
    body+=inspect(scene.street,"Street",true);
    body+=inspect(scene.paving,"Paving",true);
    body+=inspect(scene.panes,"Panes",true);
    body+=inspect(scene.printLayer,"Lettering");
    body+=inspect(scene.lamps,"Lamps");
    body+=inspect(scene.prints,"Postcards");
    body+=inspect(scene.warning,"Warning");
    body+=inspect(scene.steam,"Steam");
    body+=inspect(scene.glass,"Glass");
    body+=inspect(scene.leaves,"Leaves");
    body+=inspect(scene.stems,"Stems");
    body+=inspect(scene.fronds,"Fronds");
    body+=inspect(scene.water,"Water");
    // These are counts for the entire district. View culling, level of
    // detail, pass count and screen coverage determine the actual GPU work.
    size_t signals=0;
    for(auto& axis:scene.signalGlow)
        for(auto& lens:axis)signals+=inspect(lens,"Signal");
    size_t transit=0;
    for(bool boston:{false,true}){
        Mesh paint,lights,windows,type,cab;
        wharfPCC(paint,lights,windows,boston,&type,&cab);
        transit+=inspect(cab,"PCC cab");
        transit+=inspect(paint,"Streetcar body");
        transit+=inspect(windows,"Streetcar windows");
        transit+=inspect(lights,"Streetcar lights");
        transit+=inspect(type,"Streetcar signs");
    }
    LightProbes probes;
    probes.wharf=true;
    auto data=readBytes("Actors.bwp");
    assert(!probes.load(data.data(),data.size()-1));
    assert(probes.load(data.data(),data.size()));
    std::printf("Wharf district %zu environment, %zu signal and %zu streetcar triangles. Five baked layers and actor light verified.\n",body,signals,transit);
}

#include "PortLight.h"
#include "FacadeDetail.h"
#include "Commuter.h"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace bw;
static void checkLight(Mesh& m,const char* key){
    std::ifstream f(std::string("Content/Lighting/")+key+".bwl",std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),{});
    assert(!data.empty());
    assert(!applyLighting(m,data.data(),data.size()-1));
    data[3]=1; // old attenuation-only encoding
    assert(!applyLighting(m,data.data(),data.size()));
    data[3]=uint8_t(lightingVersion);
    data[5]^=1;
    assert(!applyLighting(m,data.data(),data.size()));
    data[5]^=1;
    assert(applyLighting(m,data.data(),data.size()));
    double sum=0;
    size_t warm=0,shade=0;
    for(auto& v:m.data){
        assert(v.irradiance&bakedFlag);
        const float multiplier=irradianceScale(v.irradiance);
        const float red=uint8_t(v.irradiance>>16)*multiplier;
        const float blue=uint8_t(v.irradiance)*multiplier;
        assert(blue>0 && red>0);
        sum+=blue;
        if(red>1.04 && red>blue+.12)++warm;
        if(red<.65 && blue<.65)++shade;
    }
    assert(sum>m.data.size()*.25 && sum<m.data.size()*1.05);
    if(std::string(key)=="Blocks"){
        assert(warm>100 && shade>100);
        std::printf("%zu warm, %zu shaded building vertices\n",warm,shade);
    }
}
int main(){
    assert(irradianceScale(0xffffff)*255.f==1.f);
    assert(irradianceScale(bakedFlag)*lightingWhite==1.f);
    Mesh a,b,c,d;
    Mesh island=street(false,false,&a,&b);
    checkLight(island,"Island");
    checkLight(a,"Stems");checkLight(b,"Leaves");
    Mesh hardware,roomGlass;
    a={};b={};buildBlock(a,b,c,d,&roomGlass);
    facadeDetail(hardware,b,c);
    checkLight(a,"Blocks");checkLight(c,"Windows");checkLight(hardware,"Hardware");
    assert(patrons().size()==43);
    a={};b={};c={};buildHorizon(a,b,c);
    checkLight(a,"Coast");checkLight(c,"Bays");
    for(int style:{0,1}){
        Mesh body,panes,lamps;
        commuter(style,0xe0b05d,body,panes,lamps);
        int total=0,painted=0;
        for(auto* mesh:{&body,&panes,&lamps}){
            assert(!mesh->data.empty() && mesh->data.size()%3==0);
            total+=mesh->data.size()/3;
            for(const auto& v:mesh->data){
                assert(std::isfinite(v.pos.x+v.pos.y+v.pos.z));
                assert(std::abs(v.pos.x)<2.7 && std::abs(v.pos.y)<1.4 && v.pos.z>=0 && v.pos.z<2.2);
                assert(std::abs(v.n.x*v.n.x+v.n.y*v.n.y+v.n.z*v.n.z-1.)<.01);
                if(v.rgb==0xe0b05d)painted++;
            }
        }
        assert(total<12000 && painted>500);
        std::printf("Traffic shape %d: %d triangles, %d painted vertices\n",style,total,painted);
    }
    std::puts("All eight lighting layers match. Corrupt and stale layers rejected.");
}

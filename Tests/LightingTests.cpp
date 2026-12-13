#include "PortLight.h"
#include "LightProbes.h"
#include "FacadeDetail.h"
#include "Commuter.h"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace bw;
static void checkProbes(){
    std::ifstream f("Content/Lighting/Actors.bwp",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
    LightProbes probes;
    assert(bytes.size()==8+3*LightProbes::cells);
    assert(!probes.load(bytes.data(),bytes.size()-1));
    bytes[18]^=1;
    assert(!probes.load(bytes.data(),bytes.size()));
    assert(probes.sample({0,-7,.9}).x==1.f);
    bytes[18]^=1;
    assert(probes.load(bytes.data(),bytes.size()));
    assert(probes.sample({-150,0,.9}).x==1.f);
    float dim=2.f,bright=0.f,warm=0.f;
    constexpr int row=LightProbes::width,layer=row*LightProbes::height;
    for(int i=0;i<LightProbes::cells;i+=31){
        V p=LightProbes::center(i),q=probes.sample(p);
        assert(std::abs(q.x*LightProbes::white-bytes[8+3*i])<.02);
        assert(std::abs(q.y*LightProbes::white-bytes[9+3*i])<.02);
        assert(std::abs(q.z*LightProbes::white-bytes[10+3*i])<.02);
        dim=std::min(dim,q.y);
        bright=std::max(bright,q.y);
        warm=std::max(warm,q.x-q.z);
        if(i%row==row-1 || i%layer>=layer-row || i>=2*layer)continue;
        // Between grid nodes all eight corners must contribute.
        V mid=probes.sample((p+LightProbes::center(i+1+row+layer))*.5);
        float red=0;
        for(int k:{0,layer})for(int j:{0,row})for(int a:{0,1})
            red+=bytes[8+3*(i+k+j+a)]/(8*LightProbes::white);
        assert(std::abs(mid.x-red)<.0001);
    }
    assert(dim>.44f && bright<1.55f && bright-dim>.2f && warm>.05f);
    std::printf("%d subject probes, green range %.3f to %.3f, peak warm shift %.3f\n",
                LightProbes::cells,dim,bright,warm);
    std::ifstream sky("Build/Lighting/T_CarSky.tga",std::ios::binary);
    std::vector<uint8_t> atlas((std::istreambuf_iterator<char>(sky)),{});
    assert(atlas.size()==18+2048*1024*3 && atlas[13]==8 && atlas[15]==4 && atlas[16]==24);
    int variation=0;
    for(int y=0;y<128;y++)for(int x=0;x<128;x++){
        int index=18+3*(y*2048+x);
        variation+=std::abs(int(atlas[index])-int(atlas[index+128*3*8]));
    }
    assert(variation>5000);
}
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
    checkProbes();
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

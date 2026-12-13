#include "TireSpray.h"
#include "StreetWear.h"
#include <cassert>
#include <cstdio>
#include <fstream>

int main(){
    using namespace bw;
    static_assert(runoff::count==128);
    double center=0,edge=0;
    for(int i=0;i<=12000;++i){
        const double s=length*i/12000;
        for(double d:{-6.,-4.,-1.65,0.,2.5,5.,6.}){
            const auto p=route(s,d);
            const auto u=runoff::station(p.x,p.y);
            assert(std::abs(runoff::unwrap(u,s)-s)<1.e-7);
            assert(std::abs(lateral(p.x,p.y)-d)<1.e-7);
            const auto a=runoff::survey(s,d),b=runoff::survey(s-length,d);
            assert(std::abs(a.level-b.level)+std::abs(a.ripple-b.ripple)+std::abs(a.dirt-b.dirt)<1.e-8);
            if(d==0)center+=a.level;
            if(d==6)edge+=a.level;
        }
    }
    assert(edge-center>1200);
    assert(!TireSpray::depth({40.,-116.}));
    assert(!TireSpray::depth({40.,7.}));
    auto crossing=[](int hz,double speed,double y){
        TireSpray spray;
        Drive drive;
        for(int i=0;i<=hz*5;++i){
            drive.time=double(i)/hz;
            drive.car={-24.+drive.time*speed,y,0.};
            spray.update(drive);
            for(const auto& a:spray.drops)if(a.alive()){
                assert(a.z>0 && a.z<1. && a.opacity<.5);
                assert(std::isfinite(a.at.x+a.at.y+a.vz));
            }
        }
        const int count=spray.emitted;
        drive.car.x+=75.;
        for(int i=0;i<hz;++i){drive.time+=1./hz;spray.update(drive);}
        assert(count==spray.emitted);
        for(const auto& a:spray.drops)assert(!a.alive());
        drive.time=0.;
        spray.update(drive);
        assert(!spray.emitted);
        return count;
    };
    assert(!crossing(30,3.,4.72) && !crossing(60,14.,-116.));
    const int slow=crossing(30,14.,4.72),fast=crossing(120,14.,4.72);
    std::printf("Spray samples at 30 / 120 Hz: %d / %d\n",slow,fast);
    assert(slow>50 && std::abs(slow-fast)<fast*.25);
    Mesh road,solid;
    streetWear(road,solid);
    for(size_t i=0;i<road.data.size();i+=3){
        const auto start=road.data[i].pos;
        for(int j=1;j<=2;j++){
            const auto p=road.data[i+j].pos;
            const double ref=runoff::station(start.x,start.y);
            const double s=runoff::unwrap(runoff::station(p.x,p.y),ref);
            assert(std::abs(s-ref)<2.);
        }
    }
    for(const auto name:{"T_Depressions","T_StreetSky"}){
        std::ifstream file(std::string("Build/Lighting/")+name+".tga",std::ios::binary);
        unsigned char hdr[18];
        file.read(reinterpret_cast<char*>(hdr),18);
        assert(file && hdr[2]==2 && hdr[16]==24 && hdr[17]==32);
        const int height=std::string(name)=="T_Depressions"?512:1024;
        assert(hdr[13]==8 && hdr[15]*256==height);
        file.seekg(0,std::ios::end);
        assert(file.tellg()==18+2048*height*3);
    }
    std::printf("128 probes. Survey mean centre %.3f, gutter %.3f. Loop and repair seams passed.\n",center/12001,edge/12001);
}

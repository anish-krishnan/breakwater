#include "Wharf.h"
#include "WetStreet.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>

using namespace bw;

namespace {
namespace fleet=wharf::fleet;

size_t validate(const Mesh& mesh){
    assert(!mesh.data.empty() && mesh.data.size()%3==0);
    for(size_t i=0;i<mesh.data.size();i+=3){
        const auto& v=mesh.data[i];
        const V n=(mesh.data[i+1].pos-v.pos).cross(mesh.data[i+2].pos-v.pos);
        assert(std::hypot(n.x,n.y,n.z)>1.e-7);
        assert(n.x*v.n.x+n.y*v.n.y+n.z*v.n.z>0.);
        for(int j=0;j<3;j++){
            const auto& corner=mesh.data[i+j];
            assert(std::abs(std::hypot(corner.n.x,corner.n.y,corner.n.z)-1.)<.001);
            // Traffic components separate paint and trim by vertex color.
            assert(corner.rgb==v.rgb);
        }
    }
    return mesh.data.size()/3;
}

void moving(){
    std::set<motorcoach::Body> profiles;
    size_t count=0;
    for(int id=1;id<Drive::vehicleCount;id++){
        const auto body=fleet::moving(id);
        profiles.insert(body);
        Mesh shell,windows,lighting,driver;
        fleet::assemble(body,id,wet::paints[id-1],shell,windows,lighting,&driver,id==10||id==11,id==8||id==13);
        const auto rim=fleet::rim(body);
        const auto faces=validate(shell)+validate(windows)+validate(lighting)+validate(driver);
        const auto spokes=validate(rim);
        assert(faces<11500 && spokes<700);
        count+=faces+4*spokes;
        for(auto& v:rim.data){
            assert(std::hypot(v.pos.x,v.pos.z)<.28 && std::abs(v.pos.y)<.08);
        }
        // The painted waist and hood roll into the upper bumper
        // without a discontinuous front or rear corner normal.
        motorcoach::Coach shape{fleet::tall(body),wet::paints[id-1],shell,windows,lighting,false,body};
        for(double x:{shape.back(),shape.nose()})for(int sideSign:{-1,1}){
            const V anchor=shape.deck(x,sideSign);
            V expected=shape.coachNormal(x,shape.belt(x),sideSign);
            size_t matches=0;
            for(const auto& v:shell.data){
                if(v.rgb!=shape.paint)continue;
                const V d=v.pos-anchor;
                if(std::hypot(d.x,d.y,d.z)>.0001)continue;
                const V delta=v.n-expected;
                assert(std::hypot(delta.x,delta.y,delta.z)<.001);
                ++matches;
            }
            assert(matches>=3);
        }
        if(body!=motorcoach::Body::Trail){
            size_t lenses=0;
            for(auto& v:windows.data)if(v.pos.x>1.90 && v.pos.z<1.)++lenses;
            assert(lenses>=120);
        }
        // Interactions exchange driver vertices in place. No changes to
        // shell, passenger clearance, seat height ID or light group order.
        assert(fleet::tall(body)==Drive::tallIdentity(id));
        const auto player=fleet::driverPortrait(Drive::tallIdentity(id),id,true);
        assert(driver.data.size()==player.data.size());
        assert(validate(player)<1600);
        for(auto* figure:{&player,static_cast<const Mesh*>(&driver)}){
            size_t face=0;
            double crown=0.;
            for(auto& v:figure->data){
                assert(v.pos.y<-.08 && v.pos.y>-.777);
                assert(v.pos.x<.46 && v.pos.x>-.249);
                crown=std::max(crown,double(v.pos.z));
                if(v.pos.z>1.09 && v.pos.x>.069)++face;
            }
            if(body==motorcoach::Body::Van)assert(crown>1.61 && crown<1.78);
            assert(face>90);
        }
        bool front=false,brake=false,hazard=false,top=false;
        for(auto& v:lighting.data){
            const auto g=v.rgb;
            assert(motorcoach::intensity(g,false,false,false)<.02);
            if(v.pos.x>1.5 && g==motorcoach::ice)front=true;
            if(v.pos.x< -1.5 && g==red)brake=true;
            if(g==motorcoach::indicator)hazard=true;
            if(v.pos.x<-.8 && v.pos.z>1.08 && g==motorcoach::stop)top=true;
        }
        assert(front && brake && hazard && top);
        for(auto& v:shell.data){
            // Mirrors and bumper trim stay inside the clearance envelope.
            assert(std::abs(v.pos.y)<1.20 && std::abs(v.pos.x)<2.46);
            assert(v.pos.z>.03 && v.pos.z<2.065);
        }
    }
    assert(profiles.size()==7 && count<220000);
    std::printf("Wharf traffic %zu profiles, %zu custom body, lighting, driver and rim triangles\n",profiles.size(),count);
}
void parked(){
    std::set<motorcoach::Body> profiles;
    size_t count=0;
    for(auto car:wharfParking){
        profiles.insert(fleet::parked(car.model));
        wharf::Scene local;
        local.forecourtCar(car.x,car.y,car.yaw,car.model,car.paint,true);
        // Apply a separate smoked-glass section only to the fleet.
        assert(!local.panes.data.empty());
        size_t seats=0,tires=0;
        for(auto& p:local.panes.data)assert(p.rgb==fleet::glazing);
        for(auto& p:local.hardware.data){
            if(p.pos.z>1. && std::abs(p.pos.x-car.x)<.75 && std::abs(p.pos.y-car.y)<.75)++seats;
            if(p.pos.z<.004)++tires;
        }
        assert(seats>50 && tires>12);
        size_t faces=0;
        for(const auto* m:{&local.solid,&local.hardware,&local.panes}){
            for(const auto& v:m->data){
                assert(std::abs(std::hypot(v.n.x,v.n.y,v.n.z)-1.)<.001);
                assert(v.pos.z>-.004 && v.pos.z<2.05);
            }
            faces+=m->data.size()/3;
        }
        // Matching deck, shoulder and end-cap profiles are retained up
        // close. Bound the added detail on each full curbside car.
        assert(faces<10800);
        count+=faces;
    }
    assert(profiles.size()==7);
    assert(count<200000);
    std::printf("Wharf parked cars %zu profiles, %zu curbside triangles including wheels\n",profiles.size(),count);
}
}
int main(){moving();parked();}

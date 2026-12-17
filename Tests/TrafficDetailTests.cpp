#include "Rivals.h"
#include <cassert>
#include <cstdio>

using namespace bw;

namespace {
double norm(V a){return std::hypot(a.x,a.y,a.z);}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}

void validate(const Mesh& mesh){
    assert(!mesh.data.empty() && !(mesh.data.size()%3));
    for(size_t i=0;i<mesh.data.size();i+=3){
        const auto& a=mesh.data[i];
        const auto& b=mesh.data[i+1];
        const auto& c=mesh.data[i+2];
        // The renderer partitions each mesh by material using vertex tint.
        assert(a.rgb==b.rgb && a.rgb==c.rgb);
        const V face=(b.pos-a.pos).cross(c.pos-a.pos);
        assert(norm(face)>1e-7 && dot(face,a.n)>0.);
        for(size_t j=i;j<i+3;j++)assert(std::abs(norm(mesh.data[j].n)-1.)<.001);
    }
}

void model(int style,bool taxi=false,bool surf=false){
    Mesh shell,glass,lamps,seat;
    constexpr RGB tint=0x348a96;
    commuter(style,tint,shell,glass,lamps,&seat,taxi,surf);
    if(surf){
        Mesh rack;
        motorcoach::Coach coach{true,tint,rack,glass,lamps};
        coach.surfRack();
        validate(rack);
        double height=0;
        int straps=0;
        for(const auto& v:rack.data){
            assert(std::abs(v.pos.x)<1.9 && std::abs(v.pos.y)<.79 && v.pos.z>1.56);
            height=std::max(height,double(v.pos.z));
            if(v.rgb==0x222632)++straps;
        }
        assert(straps==48 && height>2. && height<2.06);
        assert(rack.data.size()/3<240);
        std::printf("Mounted longboard and racks: %zu triangles.\n",rack.data.size()/3);
    }
    if(taxi){
        int lenses=0,checks=0;
        for(auto v:lamps.data)if(v.pos.z>1.48){
            assert(v.rgb==motorcoach::amber);
            ++lenses;
        }
        for(auto v:shell.data)if(v.rgb==0xf6b335){
            assert(v.pos.z>.4 && v.pos.z<.75 && std::abs(v.pos.y)>.95);
            ++checks;
        }
        assert(lenses==12 && checks==192);
    }
    const auto player=motorcoach::occupant(style==1,true);
    for(const auto* m:{&shell,&glass,&lamps,&seat})validate(*m);
    validate(player);
    // The seated geometry is swapped in-place on theft and re-entry.
    assert(player.data.size()==seat.data.size());
    int shirt=0;
    for(const auto& v:player.data){
        assert(v.pos.y<0 && v.pos.z<(style?1.59:1.396));
        if(v.rgb==0xaa2941)shirt++;
    }
    assert(shirt>100);
    for(const auto& v:seat.data)assert(v.rgb!=0xaa2941);
    const auto triangles=(shell.data.size()+glass.data.size()+lamps.data.size()+seat.data.size())/3;
    assert(triangles<12000);
    int stopCount=0;
    for(const auto& v:lamps.data){
        assert(motorcoach::intensity(v.rgb,false,false,false)<.02);
        if(v.rgb==motorcoach::stop){
            assert(v.pos.x<-1.5 && v.pos.z>1.08 && std::abs(v.pos.y)<.25);
            assert(motorcoach::intensity(v.rgb,false,false)<.05);
            assert(motorcoach::intensity(v.rgb,true,false)>10.);
            stopCount++;
        }
    }
    assert(stopCount>=24);
    double damage[]={.43,.69,.53,.77},repaired[4]={};
    PanelDamage map;
    for(int i=0;i<4;i++)map.stamp(i,.29*i-.47,damage[i]);
    int reflected=0,shaded=0,pristine=0;
    for(auto* mesh:{&shell,&glass})for(const auto& v:mesh->data){
        if(v.rgb==tint){
            if(v.irradiance==0xffffff)pristine++;
            else{
                assert((v.irradiance&255)>70);
                shaded++;
            }
        }else if(mesh==&shell)continue;
        const auto p=crush(v.pos,damage,&map);
        const auto n=motorcoach::bentNormal(v.pos,v.n,p,damage,map);
        assert(std::abs(norm(n)-1.)<.001);
        if(norm(n-v.n)>.02)reflected++;
        const auto reset=crush(v.pos,repaired);
        assert(norm(reset-v.pos)==0.);
        assert(norm(motorcoach::bentNormal(v.pos,v.n,reset,repaired,{})-v.n)==0.);
    }
    assert(reflected>500 && pristine>500 && shaded>500);
    std::printf("Commuter %d: %zu triangles, %d shaded paint vertices, %d normals follow dents.\n",
                style,triangles,shaded,reflected);
}
}

int main(){
    for(int i=0;i<Drive::Race::rivals;i++){
        Mesh shell,glasswork,lights,driver;
        racing::build(i,shell,glasswork,lights,driver);
        const auto& spec=Drive::Race::lineup[i];
        int painted=0,brakes=0;
        double peak=0.;
        for(const auto* m:{&shell,&glasswork,&lights,&driver})validate(*m);
        for(const auto& v:shell.data){
            peak=std::max(peak,double(v.pos.z));
            painted+=v.rgb==spec.tint;
        }
        for(const auto& v:lights.data)
            if(v.pos.x<0 && motorcoach::intensity(v.rgb,true,false)>10.)brakes++;
        // Allow the raised GT pinstripes just above the roof panel.
        assert(painted>2000 && brakes>100 && std::abs(peak-spec.roof)<.006);
        for(const auto& v:driver.data)assert(v.pos.z<spec.roof);
        std::printf("Rival %d: %.3f m high, %zu triangles\n",i,peak,
            (shell.data.size()+glasswork.data.size()+lights.data.size()+driver.data.size())/3);
    }
    model(0);
    model(1);
    model(0,true);
    model(1,false,true);
}

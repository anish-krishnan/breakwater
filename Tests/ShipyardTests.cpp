#include "PortLight.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace bw;

// Horizontal line from one metre in front of the shutters towards the sea.
// Return the first intersection with any opaque triangle, including backfaces.
double depth(const Mesh& walls,V origin){
    double nearest=1.e3;
    auto area=[](V a,V b){return a.x*b.z-b.x*a.z;};
    for(size_t i=0;i<walls.data.size();i+=3){
        V a=walls.data[i].pos-origin,b=walls.data[i+1].pos-origin,c=walls.data[i+2].pos-origin;
        double u=area(b,c),v=area(c,a),w=area(a,b);
        if(std::min({u,v,w})<0 && std::max({u,v,w})>0)continue;
        if(std::abs(u+v+w)<1.e-8)continue;
        double distance=-(u*a.y+v*b.y+w*c.y)/(u+v+w);
        if(distance>0)nearest=std::min(nearest,distance);
    }
    return nearest;
}

struct Parts {
    Mesh walls,lamps,glass;
    size_t triangles()const{
        return (walls.data.size()+lamps.data.size()+glass.data.size())/3;
    }
};
void sameBake(const Parts& a,const Parts& b){
    auto compare=[](const Mesh& first,const Mesh& second){
        assert(!first.data.empty() && first.data.size()%3==0);
        assert(first.data.size()==second.data.size() && topology(first)==topology(second));
        for(size_t i=0;i<first.data.size();i++){
            const auto& x=first.data[i];
            const auto& y=second.data[i];
            assert(x.rgb==y.rgb);
            assert(x.pos.x==y.pos.x && x.pos.y==y.pos.y && x.pos.z==y.pos.z);
            assert(x.n.x==y.n.x && x.n.y==y.n.y && x.n.z==y.n.z);
            assert(std::isfinite(x.pos.x+x.pos.y+x.pos.z));
            assert(std::abs(x.n.x*x.n.x+x.n.y*x.n.y+x.n.z*x.n.z-1)<.001);
        }
    };
    compare(a.walls,b.walls);
    compare(a.glass,b.glass);
    compare(a.lamps,b.lamps);
}

void portals(){
    size_t total=0;
    for(int bayIndex=0;bayIndex<3;bayIndex++){
        Parts parts;
        shipyard::hall(parts.walls,parts.lamps,parts.glass,bayIndex);
        total+=parts.triangles();
        for(auto mesh:{&parts.walls,&parts.lamps,&parts.glass})
            for(const auto& vertex:mesh->data)assert(vertex.pos.y<-130.83);
        auto sightline=[&](double x,double z){
            return depth(parts.walls,{30.5+10.*bayIndex+x,-133.-.38*bayIndex,z});
        };
        if(bayIndex==0){
            assert(sightline(.07,1.49)>.9 && sightline(.07,1.49)<1.);
        }else{
            // An unobstructed aisle beside the hull continues to the far wall.
            for(double x:{-2.,2.})assert(sightline(x,1.49)>16. && sightline(x,1.49)<17.);
            if(bayIndex==1){
                assert(sightline(.017,1.49)>1.5 && sightline(.017,1.49)<2.5);
                assert(sightline(.017,2.84)>16. && sightline(.017,2.84)<17.);
            }else{
                assert(sightline(.017,2.84)>.9 && sightline(.017,2.84)<1.);
            }
        }
        if(bayIndex!=1){
            int outward=0;
            for(const auto& vertex:parts.glass.data)
                if(vertex.n.x*(bayIndex-1)>.99 && vertex.pos.z>3.7)++outward;
            assert(outward>=4*8*6);
        }
    }
    assert(total<13000);
    std::printf("Three repair bays, %zu triangles, open aisles and hull sightlines passed.\n",total);
}

void quays(){
    Parts a,b;
    Mesh gravel;
    apron(a.walls,a.lamps,a.glass,gravel);
    gravel={};
    apron(b.walls,b.lamps,b.glass,gravel);
    sameBake(a,b);
    assert(a.triangles()<21000);
    std::printf("Apron %zu triangles excluding gravel. ",a.triangles());

    a={};b={};
    for(auto parts:{&a,&b}){
        patrons().clear();
        marina(parts->walls,parts->lamps,parts->glass);
    }
    sameBake(a,b);
    size_t fabric=0;
    for(const auto& vertex:a.walls.data)if(port_arch::isTextile(vertex.rgb) && vertex.pos.z>2.)++fabric;
    assert(fabric>5000 && a.triangles()<54000);
    std::printf("Marina %zu triangles. Identical ordered materials, positions and normals.\n",a.triangles());
}
}
int main(){
    portals();
    quays();
}

#include "FacadeDetail.h"
#include <cassert>
#include <cstdio>

// Follow a horizontal sightline through a window in local depth. Catch an
// accidental opaque pane or wall left between the room and its glass.
static double firstSurface(const bw::Mesh& mesh,bw::V eye,double sign){
    double nearest=100.;
    for(size_t j=0;j<mesh.data.size();j+=3){
        auto a=mesh.data[j].pos-eye,b=mesh.data[j+1].pos-eye,c=mesh.data[j+2].pos-eye;
        auto area=[](bw::V p,bw::V q){return p.x*q.z-q.x*p.z;};
        double u=area(b,c),v=area(c,a),w=area(a,b);
        if(std::min({u,v,w})<0 && std::max({u,v,w})>0)continue;
        if(std::abs(u+v+w)<1.e-7)continue;
        double depth=-sign*(u*a.y+v*b.y+w*c.y)/(u+v+w);
        if(depth>=-.001)nearest=std::min(nearest,depth);
    }
    return nearest;
}
static void rooms(){
    bw::Mesh walls,lit,reflections,glass;
    bw::frontages(walls,lit,reflections,&glass);
    const size_t count=glass.data.size()/6;
    assert(count>=48 && count<=72 && glass.data.size()%6==0);
    // Includes the new walkable Azure lobby, cloth folds and lamps.
    auto triangles=(walls.data.size()+lit.data.size()+reflections.data.size())/3;
    std::printf("Furnished frontage budget: %zu triangles\n",triangles);
    assert(triangles<165000);
    // Azure has two linen hoods on the second storey. Track both
    // projections as well as the raked slats of the first shop next door.
    int hoods[2]={},louvers=0;
    double minAngle=1.,maxAngle=0.;
    for(const auto& v:walls.data){
        if(v.rgb==0xe023566bu){
            assert(v.pos.z>8.98 && v.pos.z<9.95);
            assert(v.pos.y> -10. && v.pos.y< -8.77);
            if(v.pos.y> -9.2)++hoods[v.pos.x>bw::azure::x];
        }
        if(v.rgb==0xaf4030 && v.pos.z>4.8 && v.pos.z<6.53 &&
           v.pos.x< -14. && v.n.z>.3 && v.n.z<.5){
            ++louvers;
            minAngle=std::min(minAngle,double(std::abs(v.n.x)));
            maxAngle=std::max(maxAngle,double(std::abs(v.n.x)));
        }
    }
    assert(hoods[0]>40 && hoods[1]>40);
    assert(louvers>200 && maxAngle-minAngle>.22);
    // Verify physical sightlines, including the geometry appended after
    // the bake. A sign, handle or opaque backing must not cap the portal.
    bw::facadeDetail(walls,lit,reflections);
    for(double x:{-.71,0.,.71})for(double z:{.29,1.21,1.81}){
        bw::V eye(bw::azure::x+x,-8.55,z);
        double wall=firstSurface(walls,eye,1.);
        assert(wall>9.1 && wall<12.);
        assert(firstSurface(reflections,eye,1.)>9.);
        assert(firstSurface(lit,eye,1.)>9.);
    }
    int north=0,south=0;
    for(size_t i=0;i<glass.data.size();i+=6){
        const auto& pane=glass.data[i];
        bw::V diagonal=glass.data[i+2].pos-pane.pos;
        bw::V midpoint=pane.pos+diagonal*.5;
        const int sign=midpoint.y>-50?1:-1;
        if(sign>0)++north;else ++south;
        assert(pane.n.y*sign>.999 && midpoint.z>4);
        auto eye=midpoint+bw::V(.17*diagonal.x,0,.071*diagonal.z);
        double depth=firstSurface(walls,eye,sign);
        assert(depth>.45 && depth<2.67);
        assert(firstSurface(reflections,eye,sign)>2.67);
        int lamps=0;
        for(const auto& vertex:lit.data){
            auto delta=vertex.pos-midpoint;
            if(vertex.rgb!=0xffeab4 || std::abs(delta.x)>std::abs(diagonal.x)*.5 ||
               std::abs(delta.z)>diagonal.z*.5 || delta.y*sign>0 || delta.y*sign< -2.6)continue;
            assert(vertex.n.z<-.999);
            ++lamps;
        }
        assert(lamps==(std::abs(diagonal.x)>2.7?48:36));
    }
    assert(north>15 && south>15);
    std::printf("%zu furnished rooms with unobstructed glazing and down-facing lights\n",count);
}

int main(){
    rooms();
    bw::Mesh metal,light,panes;
    bw::facadeDetail(metal,light,panes);
    // The boulevard canopy chains have 7 lights per span, including the
    // lamp over the pole. Lowest facet on each globe must face down.
    int globes=0;
    for(const auto& vertex:light.data){
        if(vertex.rgb==0xffe7b0){
            assert(vertex.n.z<-.85 && vertex.pos.y>10 && vertex.pos.y<11);
            ++globes;
        }
    }
    assert(globes==10*7*8*3);
    size_t total=0;
    for(auto mesh:{&metal,&light,&panes}){
        assert(!mesh->data.empty() && mesh->data.size()%3==0);
        total+=mesh->data.size()/3;
        for(const auto& vertex:mesh->data){
            const auto n=vertex.n,p=vertex.pos;
            assert(std::abs(n.x*n.x+n.y*n.y+n.z*n.z-1)<.001);
            assert(p.x>-30 && p.x<151 && p.y>-13 && p.y<19 && p.z>0 && p.z<13);
            assert(p.y< -8 || p.y>10);
            if(p.y<0)assert(p.x<=61 || p.x>=65); // preserve the through street
        }
    }
    std::printf("%zu facade triangles\n",total);
    assert(total<38000);

    // Keep any pre-lit or baked surfaces untouched when appending details.
    bw::Mesh opaque,glow,windows;
    for(auto mesh:{&opaque,&glow,&windows}){
        mesh->tri({0,0,0},{1,0,0},{0,1,0},0xabcdef);
        mesh->data[0].irradiance=0x111111;
    }
    bw::facadeDetail(opaque,glow,windows);
    for(auto mesh:{&opaque,&glow,&windows}){
        assert(mesh->data[0].rgb==0xabcdef);
        assert(mesh->data[0].irradiance==0x111111);
    }
    assert(opaque.data.size()==metal.data.size()+3);
    assert(glow.data.size()==light.data.size()+3);
    assert(windows.data.size()==panes.data.size()+3);
}

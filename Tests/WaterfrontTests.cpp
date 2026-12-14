#include "FacadeDetail.h"
#include "WaterfrontLandmarks.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <tuple>

namespace {
using namespace bw;
size_t validate(const Mesh& m){
    assert(!m.data.empty() && m.data.size()%3==0);
    for(const auto& v:m.data){
        const V n=v.n,p=v.pos;
        assert(std::isfinite(p.x+p.y+p.z));
        assert(std::abs(n.x*n.x+n.y*n.y+n.z*n.z-1)<.001);
    }
    for(size_t i=0;i<m.data.size();i+=3){
        V a=m.data[i].pos,b=m.data[i+1].pos,c=m.data[i+2].pos;
        V normal=(b-a).cross(c-a);
        assert(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z>1.e-12);
    }
    return m.data.size()/3;
}
void palms(){
    size_t total=0;
    for(int index=-1;index<7;index++){
        Mesh trunk,leaves;
        double x=8.+index*21;
        coconut(trunk,leaves,x,8.17,index);
        total+=validate(trunk)+validate(leaves);
        int bed=0,movingBed=0,anchored=0,tips=0,blooms=0;
        std::map<std::tuple<float,float,float>,RGB> weights;
        for(const auto& v:leaves.data){
            V p=v.pos;
            // Duplicated vertices across a crease must move together.
            // Otherwise a gap appears in the frond when the wind picks up.
            const RGB flex=v.rgb>>24;
            auto [found,added]=weights.emplace(std::make_tuple(p.x,p.y,p.z),flex);
            assert(added || found->second==flex);
            if(p.z<=.17)assert(flex==0);
            if(p.z>=2.){
                if(!flex)++anchored;
                if(flex>190)++tips;
            }
            if(p.z<=.17 || p.z>=2.)continue;
            ++bed;
            if(flex>5)++movingBed;
            if((v.rgb&0xffffff)==0xad3e27){
                assert(flex>15 && p.z>.70);
                ++blooms;
            }
            assert(flex<52);
            assert(std::hypot(p.x-x,p.y-8.17)<1.13);
            assert(p.z<1.45 && p.y>7.1 && p.y<9.3);
            // Keep the foliage clear of the bench backs and seat slats.
            for(int seat=0;seat<6;++seat){
                if(seat==2)continue;
                assert(std::abs(p.x-(12.+seat*22))>1.12 || p.y<8.29 || p.y>8.89);
            }
        }
        assert(anchored>100 && tips>150);
        if(index==5)assert(bed==0 && blooms==0);
        // Three canes per opening, four dark lower bracts per cane.
        else assert(bed>600 && movingBed>100 && blooms==3*4*6);
    }
    assert(total<43000);
    std::printf("8 avenue palms and 7 low plantings, %zu triangles\n",total);
}
void promenadeClearance(){
    Mesh fittings,benches;
    promenade::fittings(fittings);
    int crosses=0,bags=0,papers=0;
    for(const auto& vertex:fittings.data){
        const V p=vertex.pos;
        assert(p.x<54. || p.x>70.); // pier approach
        if(p.y>8.9){
            // A station may extend across the cap rail only on the
            // seaward side of the pedestrian capsule.
            assert(p.y>9.18 && p.z<1.86);
            if(vertex.rgb==0x4cab3926)++crosses;
        }else{
            bool supported=false;
            for(double x:{12.,34.,78.,122.})
                if(std::abs(x-p.x)<.8) supported=true;
            assert(supported && p.z>=.701 && p.z<1.15 && p.y>8.29 && p.y<8.79);
            if(vertex.rgb==0x57b59358)++bags;
            if(vertex.rgb==0x29475b)++papers;
        }
    }
    assert(crosses==4*36 && bags>140 && papers==2*6);
    for(int j=0;j<6;j++)if(j!=2)promenade::bench(benches,12.+22*j,j);
    size_t total=validate(fittings)+validate(benches);
    assert(total<7600);
    std::printf("Fitted promenade, %zu triangles and clear pier approach\n",total);
}
void shorelineLandmarks(){
    Mesh walls,lights,panes;
    waterfront::clockHouse(walls,lights,panes,{350.,-42.,0},pi*.5);
    size_t clock=validate(walls)+validate(lights)+validate(panes);
    int face=0;
    for(const auto& v:lights.data){
        if(v.rgb!=0xd5ae73)continue;
        assert(v.pos.z>28. && v.pos.z<36.);
        if(v.n.x<-.99)++face;
    }
    // One complete dial must face west along the east terminal approach.
    assert(face==24*3 && clock<950);
    walls={};lights={};panes={};
    waterfront::terraces(walls,lights,panes,{92.,429.,0},pi);
    size_t hotel=validate(walls)+validate(lights)+validate(panes);
    assert(hotel<3000);
    int balconies=0;
    for(const auto& v:panes.data)if(v.rgb==0x597578){
        ++balconies;
        assert(v.pos.z>=2. && v.pos.z<87.);
    }
    assert(balconies==16*23*6);
    std::printf("Clock house and north hotel, %zu and %zu triangles\n",clock,hotel);
}
void entrances(){
    Mesh m,lit,panes;
    facadeDetail(m,lit,panes);
    int cove=0;
    for(auto* part:{&m,&lit,&panes})for(const auto& v:part->data){
        V p=v.pos;
        if(v.rgb==0xe6a964){
            assert(v.n.z<0. && p.z>2.3);
            ++cove;
        }
        if(p.y< -8. && p.z<2.55){
            // In particular, the old door pulls and tenant sign must not
            // survive when the lobby is opened for walk-through access.
            assert(std::abs(p.x+6.30)>1.18);
            if(p.y> -10. && p.z<2.30)
                for(double x:{52.5,111.3})assert(std::abs(p.x-x)>1.13);
        }
    }
    assert(cove==2*5*14*6);
}
}

int main(){
    palms();
    promenadeClearance();
    shorelineLandmarks();
    entrances();
}

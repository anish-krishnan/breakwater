#include "StreetWear.h"
#include <cassert>
#include <cstdio>

int main(){
    using namespace bw;
    Mesh roadwork,fixtures;
    streetWear(roadwork,fixtures);
    // Deterministic rebuilding must preserve existing lane paint in the shared batch.
    Mesh paint,duplicate;
    paint.tri({0,0,.012},{1,0,.012},{1,1,.012},0xeeeeee);
    streetWear(paint,duplicate);
    assert(paint.data.size()==roadwork.data.size()+3 && duplicate.data.size()==fixtures.data.size());
    assert(paint.data.front().rgb==0xeeeeee);
    int polished=0,sidewalk=0,centers=0,cracks[2]={};
    for(const auto* m:{&roadwork,&fixtures}){
        assert(!m->data.empty() && m->data.size()%3==0);
        for(size_t i=0;i<m->data.size();i+=3){
            const auto& a=m->data[i];
            const auto& b=m->data[i+1];
            const auto& c=m->data[i+2];
            const auto cross=(b.pos-a.pos).cross(c.pos-a.pos);
            assert(cross.z>1.e-6);
            if(m==&fixtures && (a.rgb&0xffffff)==0x817b6d)++centers;
            for(size_t j=i;j<i+3;++j){
                const auto& vertex=m->data[j];
                const auto& other=m==&fixtures?duplicate.data[j]:paint.data[j+3];
                assert(vertex.rgb==other.rgb && vertex.pos.x==other.pos.x &&
                       vertex.pos.y==other.pos.y && vertex.pos.z==other.pos.z);
                const auto p=vertex.pos,n=vertex.n;
                assert(std::isfinite(p.x+p.y+p.z+n.x+n.y+n.z));
                assert(std::abs(n.x*n.x+n.y*n.y+n.z*n.z-1.)<.001);
                const double d=std::abs(lateral(p.x,p.y));
                assert(d<7.42);
                assert(p.z>.002 && p.z<.157);
                if(p.z>.1){
                    assert(d>6.23 && p.z>.12);
                    ++sidewalk;
                    if(vertex.rgb==weathering::finish(0x514a42,122)){
                        assert(p.z<.122);
                        assert(p.y< -10. || std::abs(p.x-62.)>2.);
                        assert(!approach({p.x,p.y,0}));
                        ++cracks[lateral(p.x,p.y)>0];
                    }
                }else assert(d<6.);
                if(m==&roadwork){
                    assert((vertex.rgb>>24)>0);
                    if((vertex.rgb>>24)<30)++polished;
                }
            }
        }
    }
    assert(polished>500 && sidewalk>500);
    assert(cracks[0]>480 && cracks[1]>480);
    assert(centers==14*4);
    size_t triangles=(roadwork.data.size()+fixtures.data.size())/3;
    assert(triangles<32000);
    std::printf("Street details: %zu road triangles, %zu casting and drift triangles, %d wet vertices and %d sidewalk vertices.\n",
                roadwork.data.size()/3,fixtures.data.size()/3,polished,sidewalk);
}

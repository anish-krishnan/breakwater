#include "FacialDetail.h"
#include "Portrait.h"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace bw;

int main(){
    using Detail=face::FacialDetail;
    const auto tris=Detail::indices();
    for(int id=0;id<6;++id){
        std::ifstream in("Content/Crowd/Walker"+std::to_string(id)+".bwc",std::ios::binary);
        int n,m;
        in.read((char*)&n,4);in.read((char*)&m,4);
        assert(in && n>0 && m>0);
        std::vector<V> p(n),norm(n);
        std::vector<int> ix(m);
        for(int i=0;i<n;i++){
            in.read((char*)&p[i],12);
            in.read((char*)&norm[i],12);
            in.ignore(28);
        }
        in.read((char*)ix.data(),4*m);
        assert(in);
        face::tessellate(p,ix,[=](V v){return face::portraitSpacing(v,id);},
            [&](int a,int b,V v){
                if(id==3)v=face::rounded(p[a],p[b],norm[a],norm[b]);
                norm.push_back((norm[a]+norm[b]).unit());
                return v;
            });
        if(id==3)for(size_t i=0;i<p.size();i++)face::sculpt(p[i],norm[i]);
        Detail detail{};
        face::Eyes eyes{};
        assert(eyes.fit(id,p,ix) && detail.fit(id,p,ix));
        assert(face::articulation(0.,id,0.,0.)==0.);
        const auto f=face::cast[id];
        const auto chin=face::bind({.098,.001*f.mouthY,.001*f.mouthZ-.016},id);
        for(double blink:{0.,.5,1.})for(double jaw:{0.,.42,1.})for(double smile:{-1.,1.15}){
            std::array<V,Detail::count> points{};
            std::array<bool,Detail::count> seen{};
            const face::Motion motion{blink,1.57,0.,smile,.7,jaw};
            detail.pose(eyes,motion,[&](int i,const auto& sample){
                assert(!seen.at(i));
                seen[i]=true;
                assert(std::abs(face::inner(sample.normal,sample.normal)-1.)<.0001);
                points[i]=sample.position;
            });
            for(bool rendered:seen)assert(rendered);
            for(size_t i=0;i<tris.size();i+=3){
                const auto a=points.at(tris[i]),b=points.at(tris[i+1]),c=points.at(tris[i+2]);
                auto area=(b-a).cross(c-a);
                assert(face::inner(area,area)>1.e-22);
                if(tris[i]<Detail::mouth+Detail::rows*Detail::columns)assert(area.x<0.);
            }
            const int center=Detail::mouth+Detail::rows*(Detail::columns/2);
            const double gap=points[center+Detail::rows-1].z-points[center].z;
            assert(std::abs(gap-(.00009+.0051*jaw))<.000001);
            if(jaw==1.)assert(chin.offset(motion).z<-.0049);
        }
        std::printf("Face %d, %zu fitted vertices and %d facial vertices, blink and jaw ok\n",
                    id,p.size(),Detail::count);
    }
}

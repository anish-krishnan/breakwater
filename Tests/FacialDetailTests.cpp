#include "FacialDetail.h"
#include "Portrait.h"
#include "StreetFace.h"
#include "Wardrobe.h"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace bw;

int main(){
    using Detail=face::FacialDetail;
    const auto tris=Detail::indices();
    for(const bool portrait:{true,false})for(int id=0;id<(portrait?wardrobe::portraits:wardrobe::castCount);++id){
        if(id==6 && portrait)continue;
        std::ifstream in("Content/Crowd/Walker"+std::to_string(id)+".bwc",std::ios::binary);
        int n,m;
        in.read((char*)&n,4);in.read((char*)&m,4);
        assert(in && n>0 && m>0);
        std::vector<V> p(n),norm(n);
        std::vector<bool> head(n);
        std::vector<int> ix(m);
        for(int i=0;i<n;i++){
            in.read((char*)&p[i],12);
            in.read((char*)&norm[i],12);
            in.ignore(8);
            unsigned char bones[4];
            float weights[4];
            in.read((char*)bones,4);in.read((char*)weights,16);
            head[i]=bones[0]==11 && weights[0]>.999f;
        }
        in.read((char*)ix.data(),4*m);
        assert(in);
        if(portrait)face::tessellate(p,ix,[=](V v){return face::portraitSpacing(v,id);},
            [&](int a,int b,V v){
                if(id==3)v=face::rounded(p[a],p[b],norm[a],norm[b]);
                norm.push_back((norm[a]+norm[b]).unit());
                return v;
            });
        if(portrait && id==3)for(size_t i=0;i<p.size();i++)face::sculpt(p[i],norm[i]);
        if(!portrait){
            face::tessellate(p,ix,[=](V v){return face::midfaceSpacing(v,id);},
                [&](int a,int b,V v){
                    assert(head[a] && head[b]);
                    head.push_back(true);
                    norm.push_back((norm[a]+norm[b]).unit());
                    return v;
                });
            assert(int(p.size())>n+100 && int(p.size())<n+224);
            auto before=p;
            double tip=0.;
            int indent=0;
            for(size_t i=0;i<p.size();++i){
                const double shade=face::sculptStreet(p[i],norm[i],id);
                assert(shade>=.28-.0001 && shade<=1.);
                if(shade<.92)++indent;
                if(p[i].x!=before[i].x){
                    assert(head[i]);
                    assert(std::abs(face::inner(norm[i],norm[i])-1.)<.0001);
                }
                tip=std::max<double>(tip,p[i].x-before[i].x);
            }
            assert(indent>35 && tip<.010 && tip>(id==4 || id==5?.007:.001));
            for(size_t i=0;i<ix.size();i+=3){
                const int a=ix[i],b=ix[i+1],c=ix[i+2];
                if(before[a].x==p[a].x && before[b].x==p[b].x && before[c].x==p[c].x)continue;
                const auto original=(before[b]-before[a]).cross(before[c]-before[a]);
                const auto area=(p[b]-p[a]).cross(p[c]-p[a]);
                assert(face::inner(original,area)>0.);
                for(double jaw:{0.,1.})for(double smile:{-.65,1.5}){
                    const face::Motion pose{0.,0.,.8,smile,1.,jaw,.4,true,1.};
                    auto move=[&](V v){return v+face::bind(v,id).offset(pose);};
                    const auto q=move(p[a]);
                    assert(face::inner(area,(move(p[b])-q).cross(move(p[c])-q))>0.);
                }
            }
            if(id==6)continue; // Sunglasses omit the eye section only.
        }
        Detail detail{};
        face::Eyes eyes{};
        assert(eyes.fit(id,p,ix) && detail.fit(id,p,ix));
        assert(face::articulation(0.,id,0.,0.)==0.);
        const auto f=face::cast[id];
        const auto chin=face::bind({.098,.001*f.mouthY,.001*f.mouthZ-.016},id);
        for(double elevation:{-2.76,.7,1.44})
        for(double blink:{0.,.5,1.})for(double jaw:{0.,.42,1.})for(double smile:{-1.,1.15}){
            std::array<V,Detail::count> points{};
            std::array<bool,Detail::count> seen{};
            const face::Motion motion{blink,1.57,0.,smile,elevation,jaw,elevation<0.?1.09:.48,
                                      !portrait,portrait?0.:1.-blink};
            detail.pose(eyes,motion,[&](int i,const auto& sample){
                assert(!seen.at(i));
                seen[i]=true;
                assert(std::abs(face::inner(sample.normal,sample.normal)-1.)<.0001);
                for(float c:{sample.color.x,sample.color.y,sample.color.z})assert(c>=0.f && c<=1.f);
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

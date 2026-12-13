#include "Expression.h"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace bw;
int main(){
    for(int id=0;id<6;id++){
        std::ifstream file("Content/Crowd/Walker"+std::to_string(id)+".bwc",std::ios::binary);
        int n,m;
        file.read((char*)&n,4);file.read((char*)&m,4);
        assert(file && n>0 && m>0);
        std::vector<V> points(n);
        std::vector<int> indices(m);
        std::vector<bool> rigid;
        for(auto& p:points){
            file.read((char*)&p,12);
            file.ignore(20);
            unsigned char links[4];float weights[4];
            file.read((char*)links,4);file.read((char*)weights,16);
            rigid.push_back(links[0]==11 && weights[0]==1);
        }
        file.read((char*)indices.data(),4*m);
        assert(file);
        auto area=[&]{
            assert(indices.size()%3==0);
            double sum=0;
            for(size_t i=0;i<indices.size();i+=3){
                const auto a=points.at(indices[i]);
                const auto d=(points.at(indices[i+1])-a).cross(points.at(indices[i+2])-a);
                sum+=std::sqrt(double(d.x*d.x+d.y*d.y+d.z*d.z))*.5;
            }
            return sum;
        };
        const double original=area();
        face::refine(id,points,indices,[&](int a,int b){
            assert(rigid.at(a) && rigid.at(b));
            rigid.push_back(true);
        });
        assert(std::abs(area()-original)<1.e-6 && rigid.size()==points.size());
        assert(points.size()>size_t(n) && points.size()<size_t(n+2800));
        assert(int(indices.size())>m && int(indices.size())<=m+6*(int(points.size())-n));
        double low=0,high=0;
        int eyes[2]{};
        for(auto p:points){
            auto s=face::bind(p,id);
            if(s.iris>.8f)eyes[p.y>0]++;
            low=std::min(low,double(s.lid));high=std::max(high,double(s.lid));
            if(p.z<1.55 || p.x<.05)assert(!s.iris && !s.lid && !s.brow && !s.lip);
        }
        assert(eyes[0]>15 && eyes[1]>15 && low<-5 && high>1);
        for(int hz:{15,30,60,120}){
            int closures=0;
            double previous=0.;
            for(int k=0;k<30*hz;k++){
                auto s=face::sample(double(k)/hz,id,0.);
                assert(s.blink>=0 && s.blink<=1 && std::abs(s.glance)<=1.);
                closures+=s.blink>.6 && previous<=.6;
                previous=s.blink;
            }
            assert(closures>=7 && closures<=10);
        }
        printf("Face %d: +%zu vertices, %d/%d eye samples, %.1f..%.1f mm lid travel\n",
            id,points.size()-n,eyes[0],eyes[1],low,high);
    }
}

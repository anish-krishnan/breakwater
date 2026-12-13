#pragma once
#include "Life.h"
#include <unordered_map>

// The six fitted scans have continuous skin over the eyes and lips. Work in
// millimetres in bind space, before head rotation, including at UV seams.
namespace bw::face {
struct Features { double left,right,zLeft,zRight,opening,mouthY,mouthZ; };
constexpr Features cast[]={
    {-34,33,1682,1682,5.8,-2,1616},
    {-30,34,1667,1667,5.5,-2,1604},
    {-34,33,1675,1675,5.8,0,1611},
    {-37,34,1678,1679,5.6,-1,1616},
    {-26,37,1657,1657,4.7,5,1593},
    {-35,29,1635,1635,6.3,-4,1577}
};
struct Motion { double blink,glance,brow,smile; };
inline Motion sample(double t,int id,double alarm){
    // Each identity has a different pattern of fixation periods. No dependence
    // on frame rate or the number of intervening off-camera updates.
    const double phase=t+id*1.87451;
    const double cycle=13.6+.37*(id%5);
    double blink=0;
    for(double start:{.73,4.22+.13*(id%4),7.41,11.87+.15*(id%3)}){
        const double d=std::remainder(phase-start,cycle);
        blink+=life::smooth(d/.077)*(1.-life::smooth((d-.105)/.143));
    }
    const double shift=std::tanh(5.*std::sin(phase*1.71)+2.*std::sin(phase*.97));
    return {blink,shift*(1.-alarm),.38*std::sin(.98*phase)+.94*alarm-.42*blink,
            .48+.46*std::sin(phase*.83)-1.28*alarm};
}
struct Shape {
    float lid,iris,brow,lip;
    V offset(const Motion& m) const {
        return {0,.00115*iris*m.glance,
                .001*(lid*m.blink+brow*m.brow+lip*m.smile)};
    }
};
inline Shape bind(V p,int id){
    const auto& f=cast[id];
    const double y=p.y*1000,z=p.z*1000;
    const double dx=y-(y<0?f.left:f.right);
    const double dz=z-(y<0?f.zLeft:f.zRight);
    const double front=life::smooth((p.x-.052)/.025);
    const double inside=front*(1.-life::smooth((std::abs(dx)-9.)/11.));
    const double radius=f.opening;
    // Upper lid travels farther. Compress the iris into a narrow lash line.
    // The skin above/below stretches into the opening without crossing over.
    const double lid=-inside*(.88*limit(dz,-radius,radius)+.46*radius)*
                     (1.-life::smooth((std::abs(dz)-radius)/10.));
    const double iris=inside*(1.-life::smooth((std::abs(dz)-radius)/5.));
    const double brow=front*1.95*(1.-life::smooth(std::abs(dx)/30.))*
                      (1.-life::smooth(std::abs(dz-19.)/14.));
    const double lip=front*2.15*(1.-life::smooth(std::abs(std::abs(y-f.mouthY)-23.)/20.))*
                     (1.-life::smooth(std::abs(z-f.mouthZ)/19.));
    return {float(lid),float(iris),float(brow),float(lip)};
}

// Bisect an edge on both adjacent faces using the same new vertex. The
// edge decision uses positions only so duplicate UV seams remain watertight.
template<class Add>
inline void refine(int id,std::vector<V>& points,std::vector<int>& indices,Add add){
    const auto& f=cast[id];
    for(int pass=0;pass<4;pass++){
        std::unordered_map<uint64_t,int> edges;
        auto split=[&](int a,int b){
            const auto p=(points[a]+points[b])*.5;
            if(p.x<.055 || std::abs(p.z-0.001*(p.y<0?f.zLeft:f.zRight))>.015 ||
               std::abs(p.y-0.001*(p.y<0?f.left:f.right))>.023)return -1;
            const auto d=points[a]-points[b];
            if(d.x*d.x+d.y*d.y+d.z*d.z<.0028*.0028)return -1;
            const auto key=(uint64_t(std::min(a,b))<<32)|uint32_t(std::max(a,b));
            auto entry=edges.emplace(key,int(points.size()));
            if(entry.second){points.push_back(p);add(a,b);}
            return entry.first->second;
        };
        std::vector<int> out;
        out.reserve(indices.size()+2048);
        for(size_t i=0;i<indices.size();i+=3){
            int v[]={indices[i],indices[i+1],indices[i+2]};
            int e[]={split(v[0],v[1]),split(v[1],v[2]),split(v[2],v[0])};
            int count=(e[0]>=0)+(e[1]>=0)+(e[2]>=0);
            if(!count)out.insert(out.end(),{v[0],v[1],v[2]});
            else if(count==3)out.insert(out.end(),{v[0],e[0],e[2],e[0],v[1],e[1],e[2],e[1],v[2],e[0],e[1],e[2]});
            else{
                int k=0;
                while((e[k]>=0)!=(count==1))++k;
                int a=v[k],b=v[(k+1)%3],c=v[(k+2)%3];
                if(count==1)out.insert(out.end(),{a,e[k],c,e[k],b,c});
                else{
                    int x=e[(k+1)%3],y=e[(k+2)%3];
                    out.insert(out.end(),{c,y,x,a,b,x,a,x,y});
                }
            }
        }
        indices.swap(out);
        if(edges.empty())break;
    }
}
}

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
struct Motion { double blink,glance,brow,smile,elevation=0.,jaw=0.; };
// Separate jaw motion from the smile. Leave short rests between phrases
// and close fully when the speaker yields the turn.
inline double articulation(double time,int style,double speaking,double alarm){
    const double t=time+style*.897;
    const double vowel=life::smooth(.49+.38*std::sin(17.8*t)+.21*std::sin(27.2*t));
    const double pause=life::smooth(.78+.61*std::sin(4.71*t));
    return limit(speaking*(.18+.82*vowel)*pause+.48*alarm,0.,1.);
}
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
            .48+.46*std::sin(phase*.83)-1.28*alarm,
            (.32*std::tanh(4.*std::sin(phase*.92))+.08*std::sin(phase*4.9))*(1.-alarm)};
}
struct Attention {double yaw=0.,pitch=0.;};
// In the portrait camera, notice a nearby observer intermittently. Eyes
// acquire first, then give up part of the rotation as the head catches up.
inline Attention notice(Motion& m,V observer,double time,int style,double alarm){
    if(observer.x<.1)return {};
    const double yaw=std::atan2(observer.y,observer.x)*life::degrees;
    const double pitch=std::atan2(observer.z,std::hypot(observer.x,observer.y))*life::degrees;
    const double visible=(1.-life::smooth((std::abs(yaw)-30.)/30.))*
        (1.-life::smooth((std::abs(pitch)-23.)/20.))*(1.-limit(alarm,0.,1.));
    const double phase=std::remainder(time+style*1.043,6.85);
    const auto hold=[&](double lead,double ease){
        return visible*(1.-life::smooth((std::abs(phase+lead)-.68)/ease));
    };
    const double eyes=hold(.095,.18),head=hold(-.075,.48);
    const Attention result{head*limit(.62*yaw,-16.,16.),head*limit(.61*pitch,-8.,8.)};
    m.glance+=eyes*(limit((yaw-result.yaw)*.108,-1.57,1.57)-m.glance);
    m.elevation+=eyes*(limit((pitch-result.pitch)*.19,-1.72,1.72)-m.elevation);
    m.brow+=.24*head;
    m.smile+=.24*head*(1.-m.smile);
    return result;
}
struct Shape {
    float lid,iris,brow,lip,cheek,spread,jaw;
    V offset(const Motion& m) const {
        return {.001*(cheek-.24*lip)*m.smile-.0014*jaw*m.jaw,
                .00115*iris*m.glance+.001*spread*m.smile,
                .001*(lid*m.blink+brow*m.brow+(lip+1.38*cheek)*m.smile-5.2*jaw*m.jaw)};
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
    const double cheek=front*(1.-life::smooth(std::abs(dx)/25.))*
                      (1.-life::smooth(std::abs(dz+29.)/18.));
    const double jaw=life::smooth((p.x-.002)/.076)*life::smooth((f.mouthZ+3.-z)/10.)*
        life::smooth((z-f.mouthZ+76.)/38.)*(1.-life::smooth((std::abs(y-f.mouthY)-25.)/48.));
    return {float(lid),float(iris),float(brow),float(lip),float(cheek),
            float(lip*(y<f.mouthY?-.52:.63)),float(jaw)};
}

// Bisect an edge on both adjacent faces using the same new vertex. The
// edge decision uses positions only so duplicate UV seams remain watertight.
template<class Spacing,class Add>
inline void tessellate(std::vector<V>& points,std::vector<int>& indices,Spacing spacing,Add add){
    for(int pass=0;pass<4;pass++){
        std::unordered_map<uint64_t,int> edges;
        auto split=[&](int a,int b){
            const auto p=(points[a]+points[b])*.5;
            const double step=spacing(p);
            if(step<=0.)return -1;
            const auto d=points[a]-points[b];
            if(d.x*d.x+d.y*d.y+d.z*d.z<step*step)return -1;
            const auto key=(uint64_t(std::min(a,b))<<32)|uint32_t(std::max(a,b));
            auto entry=edges.emplace(key,int(points.size()));
            if(entry.second)points.push_back(add(a,b,p));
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

inline double eyeSpacing(V p,int id){
    const auto& f=cast[id];
    if(p.x<.055 || std::abs(p.z-0.001*(p.y<0?f.zLeft:f.zRight))>.015 ||
        std::abs(p.y-0.001*(p.y<0?f.left:f.right))>.023)return 0.;
    return .0028;
}
template<class Add>
inline void refine(int id,std::vector<V>& points,std::vector<int>& indices,Add add){
    tessellate(points,indices,[=](V p){return eyeSpacing(p,id);},
        [&](int a,int b,V p){add(a,b);return p;});
}
}

#pragma once
#include "Life.h"
#include <unordered_map>

// The fitted scans have continuous skin over the eyes and lips. Work in
// millimetres in bind space, before head rotation, including at UV seams.
namespace bw::face {
struct Features { double left,right,zLeft,zRight,opening,mouthY,mouthZ; };
constexpr Features cast[]={
    {-34,33,1682,1682,5.8,-2,1616},
    {-30,34,1667,1667,5.5,-2,1604},
    {-34,33,1675,1675,5.8,0,1611},
    {-37,34,1678,1679,5.6,-1,1616},
    {-26,37,1657,1657,4.7,5,1593},
    {-35,29,1635,1635,6.3,-4,1577},
    // The shaded eyes of #6 stay behind the sunglasses. Use the mouth
    // and jaw landmarks only. The remaining heads have exposed eyes.
    {-31,31,1684,1684,4.6,0,1616},
    {-35,35,1661,1661,5.18,0,1586},
    {-30,30,1680,1680,4.6,0,1612},
    {-31,31,1661,1661,5.1,0,1596}
};
struct Motion {
    double blink,glance,brow,smile,elevation=0.,jaw=0.,vergence=.48;
    bool streetLight=false;
    double round=0.;
};
// Separate jaw motion from the smile. Leave short rests between phrases
// and close fully when the speaker yields the turn.
inline double articulation(double time,int style,double speaking,double alarm){
    const double t=time+style*.897;
    const double vowel=life::smooth(.49+.38*std::sin(17.8*t)+.21*std::sin(27.2*t));
    const double pause=life::smooth(.78+.61*std::sin(4.71*t));
    return limit(speaking*(.18+.82*vowel)*pause+.48*alarm,0.,1.);
}
inline double eyelidCycle(double t,int id){
    // Each identity has a different pattern of fixation periods. No dependence
    // on frame rate or the number of intervening off-camera updates.
    const double phase=t+id*1.87451;
    const double cycle=13.6+.37*(id%5);
    double blink=0;
    for(double start:{.73,4.22+.13*(id%4),7.41,11.87+.15*(id%3)}){
        const double d=std::remainder(phase-start,cycle);
        blink+=life::smooth(d/.077)*(1.-life::smooth((d-.105)/.143));
    }
    return blink;
}
inline Motion sample(double t,int id,double alarm){
    const double phase=t+id*1.87451;
    const double blink=eyelidCycle(t,id);
    const double shift=std::tanh(5.*std::sin(phase*1.71)+2.*std::sin(phase*.97));
    return {blink,shift*(1.-alarm),.38*std::sin(.98*phase)+.94*alarm-.42*blink,
            .48+.46*std::sin(phase*.83)-1.28*alarm,
            (.32*std::tanh(4.*std::sin(phase*.92))+.08*std::sin(phase*4.9))*(1.-alarm)};
}
// The ambient scans look around in short saccades followed by a period
// of stable fixation. Vary the starting key, direction, duration and lid
// rest position independently. A cut can sample any instant directly.
inline Motion street(double t,int id,double alarm){
    struct Fixation {double start,horizontal,vertical;};
    constexpr Fixation keys[]={{0.,.08,-.36},{1.21,.63,-.22},{1.68,.94,.15},
        {2.83,.12,-.23},{4.49,-.38,-1.12},{5.14,-.14,-.67},{5.54,.06,-.42},
        {7.08,-.81,.27},{8.29,-.52,.04},{8.98,.11,-.46},{10.1,.36,-.61}};
    constexpr int n=int(sizeof(keys)/sizeof(keys[0]));
    const double phase=t+id*1.87451,free=1.-alarm;
    const double scaled=phase*(.87+.032*(id%9));
    const double clock=scaled-11.3*std::floor(scaled/11.3);
    int k=n-1;
    while(k && clock<keys[k].start)--k;
    const double shift=life::smooth((clock-keys[k].start)/.119);
    const int next=(k+7*id)%n;
    const auto& a=keys[(next+n-1)%n];
    const auto& b=keys[next];
    const double blink=eyelidCycle(t,id);
    const double rest=(.068+.017*(id%6)+.026*std::sin(.81*phase))*free;
    const double glance=(a.horizontal+(b.horizontal-a.horizontal)*shift)*(id%2?1.:-1.);
    const double elevation=a.vertical+(b.vertical-a.vertical)*shift;
    const double smile=.08+.12*(id%4)+.32*life::smooth(1.62*std::sin(.68*phase)-.55);
    return {blink+(1.-blink)*rest,glance*free,.22*std::sin(.98*phase)+.91*alarm-.39*blink,
            smile*free-.65*alarm,elevation*free,0.,.094,true};
}
// A held conversation still has short shifts between the eyes and the
// moving lips. Screen fixations scan a shorter path within the glass.
// Offsets are in the observer's head frame. Sample absolute time so that
// a person resuming after a long cut never needs to catch up.
inline V targetOffset(double time,int guest,double speaking,bool phone){
    const double t=time*(.88+.059*(guest%6))+1.718*guest;
    const double phase=t+.09*std::sin(t*1.73)+.047*std::sin(t*3.21);
    const double cycle=phone?2.89:4.37;
    const double stamp=phase-cycle*std::floor(phase/cycle);
    const auto shift=[&](double start){return life::smooth((stamp-start)/.108);};
    if(phone){
        const double line=shift(.45)-shift(.89)+shift(1.95)-shift(2.49);
        const double advance=shift(.89)+shift(1.42)-2.*shift(2.49);
        return {0.,-.011+.021*line,.014-.016*advance};
    }
    const double other=shift(1.06)-shift(2.54);
    const double lips=(shift(1.94)-shift(2.54)+shift(3.21)-shift(3.88))*(1.-.76*speaking);
    const double side=guest%2?1.:-1.;
    return {0.,side*.028*(1.-2.*other)*(1.-lips),-.062*lips};
}

// Input is a vector from the midpoint of the eyes to the subject in head
// space. A handset at arm's length requires more convergence than a face.
// Keep small eye movements around the target while holding a conversation.
inline void fixate(Motion& m,V to,double weight){
    const double horizontal=std::hypot(to.x,to.y);
    const double distance=std::hypot(horizontal,to.z);
    if(distance<.01 || weight<=0.)return;
    const double lock=weight*life::smooth((to.x/distance-.48)/.29);
    const double yaw=std::atan2(to.y,to.x);
    const double pitch=std::atan2(to.z,horizontal);
    m.glance+=lock*(limit(6.1*yaw+.12*m.glance,-1.57,1.57)-m.glance);
    m.elevation+=lock*(limit(11.3*pitch+.16*m.elevation,-2.76,1.44)-m.elevation);
    m.vergence+=lock*(limit(.36/distance,.08,1.09)-m.vergence);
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
        return {.001*(cheek-.24*lip)*m.smile-.0014*jaw*m.jaw+.00062*lip*m.round,
                .00115*iris*m.glance+.001*spread*(m.smile-1.46*m.round),
                .001*(lid*m.blink+brow*m.brow+(lip+1.38*cheek)*m.smile-5.2*jaw*m.jaw)};
    }
};
inline Shape bind(V p,int id){
    const auto& f=cast[id];
    const double y=p.y*1000,z=p.z*1000;
    const double dx=y-(y<0?f.left:f.right);
    const double dz=z-(y<0?f.zLeft:f.zRight);
    const double front=life::smooth((p.x-.052)/.025);
    const double inside=id==6?0.:front*(1.-life::smooth((std::abs(dx)-9.)/11.));
    const double radius=f.opening;
    // Upper lid travels farther. Compress the iris into a narrow lash line.
    // The skin above/below stretches into the opening without crossing over.
    const double lid=-inside*(.88*limit(dz,-radius,radius)+.46*radius)*
                     (1.-life::smooth((std::abs(dz)-radius)/10.));
    const double iris=inside*(1.-life::smooth((std::abs(dz)-radius)/5.));
    const double brow=id==6?0.:front*1.95*(1.-life::smooth(std::abs(dx)/30.))*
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

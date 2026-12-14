#include "Portrait.h"
#include "Eyelids.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <map>
using namespace bw;

namespace {
// Count open borders after welding position duplicates at texture seams.
int borders(const std::vector<V>& points,const std::vector<int>& tris){
    std::map<std::array<float,3>,int> ids;
    std::vector<int> weld;
    for(auto p:points)weld.push_back(ids.emplace(std::array<float,3>{p.x,p.y,p.z},int(ids.size())).first->second);
    std::map<std::pair<int,int>,int> edges;
    for(size_t i=0;i<tris.size();i+=3)for(int j=0;j<3;j++){
        int a=weld.at(tris[i+j]),b=weld.at(tris[i+(j+1)%3]);
        if(a!=b)++edges[std::minmax(a,b)];
    }
    int open=0;
    for(auto& edge:edges)open+=edge.second==1;
    return open;
}
void portrait(){
    std::ifstream in("Content/Crowd/Walker3.bwc",std::ios::binary);
    int n,m;
    in.read((char*)&n,4);in.read((char*)&m,4);
    assert(in && n>0 && m>0);
    std::vector<V> p(n),norm(n);
    std::vector<int> tris(m);
    std::vector<bool> head;
    for(int i=0;i<n;i++){
        in.read((char*)&p[i],12);in.read((char*)&norm[i],12);in.ignore(8);
        unsigned char links[4];float weights[4];
        in.read((char*)links,4);in.read((char*)weights,16);
        head.push_back(links[0]==11 && weights[0]==1);
    }
    in.read((char*)tris.data(),m*4);
    assert(in);
    int initial=borders(p,tris);
    assert(initial==0); // Both sides of the released sleeve must be closed.
    face::tessellate(p,tris,[](V v){return face::portraitSpacing(v,3);},[&](int a,int b,V){
        assert(head.at(a) && head.at(b));
        head.push_back(true);
        const V v=face::rounded(p[a],p[b],norm[a],norm[b]);
        norm.push_back((norm[a]+norm[b]).unit());
        return v;
    });
    size_t mouth=0;
    for(size_t i=0;i<p.size();i++){
        V prev=p[i];
        face::sculpt(p[i],norm[i]);
        assert(std::abs(p[i].x-prev.x)<.002 && p[i].y==prev.y && p[i].z==prev.z);
        if(p[i].x>.085 && std::abs(p[i].z-1.616)<.01 && std::abs(p[i].y)<.029){
            ++mouth;
            assert(std::abs(face::inner(norm[i],norm[i])-1.)<.001);
        }
    }
    std::printf("Portrait +%zu vertices, %zu mouth vertices, borders %d -> %d\n",
                p.size()-n,mouth,initial,borders(p,tris));
    assert(borders(p,tris)==initial && mouth>200 && p.size()<size_t(n+6500));
    face::Eyes eyes{};
    assert(eyes.fit(3,p,tris));
    const auto ix=face::Eyes::indices();
    for(double tilt:{-1.72,1.72})for(double smile:{-1.28,1.15})for(double blink:{0.,.5,.99,1.}){
        std::array<V,face::Eyes::count> positions;
        eyes.pose({blink,1.57,0.,smile,tilt},[&](int i,auto s){
            positions.at(i)=s.position;
            assert(s.u>0 && s.u<1 && s.v>0 && s.v<1);
        });
        for(size_t j=0;j<ix.size();j+=3){
            V a=positions[ix[j]],b=positions[ix[j+1]],c=positions[ix[j+2]];
            assert((b-a).cross(c-a).x<0.);
        }
    }
}
void gaze(){
    for(double side:{-1.,1.}){
        face::Motion m{};
        V observer(1.55,side*.58,.23);
        const auto turn=face::notice(m,observer,0.,0,0.);
        assert(turn.yaw*side>10. && turn.pitch>3.);
        assert(m.glance*side>.65 && m.elevation>.55 && m.elevation<1.72);
        for(V target:{V(-1.,0.,0.),V(.15,1.5,0.)}){
            face::Motion neutral{};
            const auto ignore=face::notice(neutral,target,0.,0,0.);
            assert(!ignore.yaw && !ignore.pitch && !neutral.glance);
        }
        assert(!face::notice(m,observer,0.,0,1.).yaw);
    }
}
}
int main(){portrait();gaze();}

#include "Wharf.h"
#include <cassert>
#include <cstdio>
#include "WharfVisitors.h"
using namespace bw;
struct Envelope {
    double bottom=1000.,top=-1000.;
    size_t triangles=0,curved=0;
    void inspect(const Mesh& m){
        assert(!m.data.empty() && m.data.size()%3==0);
        for(size_t i=0;i<m.data.size();i+=3){
            V a=m.data[i].pos,b=m.data[i+1].pos,c=m.data[i+2].pos;
            V plane=(b-a).cross(c-a);
            assert(craft::dot(plane,plane)>1.e-19);
            for(size_t j=i;j<i+3;++j){
                const auto& v=m.data[j];
                assert(std::isfinite(v.pos.x+v.pos.y+v.pos.z));
                assert(std::abs(craft::dot(v.n,v.n)-1.)<.003);
                bottom=std::min(bottom,double(v.pos.z));
                top=std::max(top,double(v.pos.z));
            }
            if(craft::dot(m.data[i].n,m.data[i+1].n)<.999)++curved;
            ++triangles;
        }
    }
};
// Separating axes for a triangle and a stationary, axis-aligned volume.
// Sampling the corners alone misses an entire counter going through a hip.
static bool crosses(V centre,V half,V a,V b,V c){
    a=a-centre;b=b-centre;c=c-centre;
    auto away=[&](V axis){
        double r=std::abs(axis.x)*half.x+std::abs(axis.y)*half.y+std::abs(axis.z)*half.z;
        const double d=craft::dot(a,axis),e=craft::dot(b,axis),f=craft::dot(c,axis);
        return std::min({d,e,f})>r || std::max({d,e,f})< -r;
    };
    if(away((b-a).cross(c-a)))return false;
    for(V n:{V(1,0,0),V(0,1,0),V(0,0,1)}){
        if(away(n) || away(n.cross(b-a)) || away(n.cross(c-b)) || away(n.cross(a-c)))return false;
    }
    return true;
}
static void workstations(){
    wharf::Scene m;
    m.seafoodRow();
    for(double y:{-12.91,-20.09}){
        int top=0;
        for(auto layer:{&m.solid,&m.hardware,&m.fittings,&m.printLayer,&m.lamps,&m.glass,&m.panes}){
            for(size_t i=0;i<layer->data.size();i+=3){
                const auto* tri=&layer->data[i];
                auto hits=[&](V centre,V half){return crosses(centre,half,tri[0].pos,tri[1].pos,tri[2].pos);};
                // The staff stand behind the inset worktop. World grade is
                // added later, equally to room and feet.
                assert(!hits({-6.824,y,1.104},{.214,.317,.953}));
                assert(!hits({-6.516,y,1.384},{.32,.356,.199}));
                if(hits({-6.252,y,1.176},{.031,.047,.001}))top++;
            }
        }
        assert(top>0);
    }
}
int main(){
    workstations();
    // Inspect the same metres, clearances and fine features used by the
    // bake. Millimetre-scale features must still survive float storage.
    wharf::Scene s;
    // Occupied dining benches share the plaza with the fixed bins.
    // The pedestrian solver starts outside these authored stations.
    for(auto site:wharfBins){
        for(auto guest:visitors::places)
            assert(std::hypot(site.x-guest.x,site.y-guest.y)>.68);
        for(double x:{-12.,-16.4,-20.8,-25.2})for(double y:{-37.15,-40.59}){
            const double dx=std::max(0.,std::abs(x-site.x)-1.135);
            const double dy=std::max(0.,std::abs(y-site.y)-.945);
            assert(std::hypot(dx,dy)>.43);
        }
    }
    size_t total=0;
    auto verify=[&](double floor,double ceiling){
        Envelope e;
        e.inspect(s.fittings);
        std::printf("%zu triangles, %zu curved, height %.4f to %.4f\n",e.triangles,e.curved,e.bottom,e.top);
        assert(std::abs(e.bottom-floor)<.015 && std::abs(e.top-ceiling)<.015);
        assert(e.curved>40);
        total+=e.triangles;
        s.fittings=Mesh{};
    };
    s.hydrant(wharfHydrants[2]);verify(.141,1.271);
    s.receptacle(13.73,-9.458,false);
    for(auto v:s.fittings.data)assert(std::hypot(v.pos.x-13.73,v.pos.y+9.458)<.412);
    verify(.14,1.477);
    s.receptacle(14.583,-9.458,true);verify(.14,1.477);
    s.bicycle(7.14,82.812,.037,0xa94a22);verify(.14,1.16);
    s.bicycle(-129.70,97.276,.017,0x2a7276);verify(.14,1.16);
    s.paystation(wharfKiosks[0]);verify(.14,2.989);
    s.hoop(172.2,-10.38,turn);verify(.14,1.104);
    auto b=s.elevation(-7.25,-16.5,-turn);
    s.cooktop(b,0,true);verify(1.346,2.057);
    s.counterDisplay(b,-3.59,-1);verify(1.346,2.057);
    s.cardStand();verify(.14,1.72);
    Envelope art;
    art.inspect(s.prints);
    assert(art.triangles>=120 && art.triangles<=144);
    for(auto& v:s.prints.data){
        assert(std::hypot(v.pos.x-wharfCards.x,v.pos.y-wharfCards.y)<.32);
        assert((v.irradiance>>12)<4095 && (v.irradiance&4095)<4095);
    }
    for(double inset:{0.,.5,.8}){
        for(int i=-80;i<=80;i++){
            auto pos=wharfSurface({8.,wharfCards.y+i*.0125},inset);
            assert((pos-wharfCards).magnitude()>.659+inset);
            assert((pos-wharfSurface(pos,inset)).magnitude()<1.e-5);
        }
        assert(wharfSurface({146.,wharfCards.y},inset).x>140.);
    }
    assert(total<130000);
}

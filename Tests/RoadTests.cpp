#include "RoadDetail.h"
#include <cassert>
#include <cstdio>

namespace {
bw::road::Surface readRoad(double s,double d){
    return bw::road::sample(s,d,bw::route(s,d));
}
}

int main(){
    using namespace bw;
    static_assert(road::columns==33 && road::offset(0)==-6. &&
                  road::offset(road::columns-1)==6.);
    constexpr int rows=960;
    int wet=0,total=0;
    double centre=0,shoulder=0,inside=0,outside=0;
    double pathGreen=0,centreGreen=0;
    for(int j=0;j<road::columns;++j){
        const double d=road::offset(j);
        assert(j==0 || d>road::offset(j-1));
        const auto a=readRoad(0.,d),b=readRoad(length,d);
        assert(std::hypot(a.u-b.u,a.v-b.v)<1.e-9);
        assert(a.r==b.r && a.g==b.g && a.b==b.b && a.roughness==b.roughness);
        for(int i=0;i<rows;++i){
            const double s=length*i/rows;
            const auto q=readRoad(s,d);
            assert(q.r>=5 && q.b<=29 && q.roughness>=24 && q.roughness<=165);
            assert(std::isfinite(q.u) && std::isfinite(q.v));
            if(std::abs(d)<5.){
                ++total;
                if(q.roughness<85)++wet;
            }
            // UVs must not fold over, including the inside of either bend.
            if(j+1<road::columns){
                const auto f=readRoad(length*(i+1)/rows,d);
                const auto g=readRoad(s,road::offset(j+1));
                const auto opposite=readRoad(length*(i+1)/rows,road::offset(j+1));
                assert((f.u-q.u)*(opposite.v-q.v)>(opposite.u-q.u)*(f.v-q.v));
                assert((opposite.u-q.u)*(g.v-q.v)>(g.u-q.u)*(opposite.v-q.v));
            }
        }
    }
    for(int sign:{-1,1}){
        for(int i=0;i<rows;++i){
            const double s=length*i/rows;
            const auto lane=readRoad(s,sign*2.5);
            const auto l=readRoad(s,sign*1.66),r=readRoad(s,sign*3.34);
            inside+=l.roughness;
            outside+=r.roughness;
            centre+=lane.roughness;
            shoulder+=readRoad(s,sign*6.).roughness;
            pathGreen+=l.g+r.g;
            centreGreen+=2.*lane.g;
        }
    }
    assert(inside<.85*centre && outside<.85*centre && shoulder<.80*centre);
    assert(pathGreen<.90*centreGreen);
    assert(wet>.02*total && wet<.40*total);
    std::printf("Road: %d triangles, %d/%d low-roughness lane samples. Mean alpha center %.1f, wheel paths %.1f/%.1f, gutter %.1f.\n",
                rows*(road::columns-1)*2,wet,total,centre/(2*rows),
                inside/(2*rows),outside/(2*rows),shoulder/(2*rows));
}

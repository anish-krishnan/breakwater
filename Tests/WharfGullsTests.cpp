#include "WharfGulls.h"
#include <cassert>
#include <cstdio>
using namespace bw;
int main(){
    using namespace gulls;
    size_t triangles=0;
    for(auto& mesh:{head(),body(true),body(false),wing(-1,true),wing(1,true),wing(-1,false),wing(1,false)}){
        for(size_t i=0;i<mesh.data.size();i+=3){
            V a=mesh.data[i].pos,b=mesh.data[i+1].pos,c=mesh.data[i+2].pos;
            V n=(b-a).cross(c-a);
            assert(craft::dot(n,n)>1.e-20);
            for(size_t j=i;j<i+3;j++){
                auto v=mesh.data[j];
                assert(std::abs(craft::dot(v.n,v.n)-1.)<.001 && craft::dot(v.pos,v.pos)<.6);
            }
        }
        triangles+=mesh.data.size()/3;
    }
    assert(triangles<7000);
    for(auto& route:routes)for(int i=0;i<3600;i++){
        const auto a=flight(route,i/30.),b=flight(route,(i+1)/30.);
        const auto dp=b.center-a.center;
        assert(a.center.z>5. && a.center.z<20.);
        assert(dp.x*std::cos(a.yaw)+dp.y*std::sin(a.yaw)>.1);
        assert(std::abs(a.bank)<.65 && std::abs(a.hand-b.hand)<.31 && std::abs(a.arm-b.arm)<.31);
    }
    std::printf("%zu source faces and 120 seconds of gull routes verified.\n",triangles);
}

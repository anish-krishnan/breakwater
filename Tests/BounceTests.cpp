// Exercise the actual offline integrator without writing a port bake.
#define main bakePortMain
#include "../Scripts/BakePort.cpp"
#undef main
#include <cassert>

namespace {
struct Reading { V surface,actor; };

// Look east at the shaded side of a white panel. A secondary ray travelling
// due west reaches a return panel. The low sun misses the first panel, but
// we can block it at the return panel without touching either diffuse ray.
Reading room(RGB paint,bool screen=false,bool lamp=false){
    tree.clear();
    faces.clear();
    Mesh wall,back;
    wall.quad({1,-.3,-.3},{1,.3,-.3},{1,.3,.3},{1,-.3,.3},0xffffff);
    if(screen)wall.box({0,.45,.19},.04,.3,.3,0x111111);
    back.quad({-1,-.3,-.3},{-1,.3,-.3},{-1,.3,.3},{-1,-.3,.3},paint);
    add(wall);
    add(back,lamp);
    build(0,int(faces.size()));
    const V axisX(1,0,0),pole(0,0,1);
    return {indirect({},axisX,{{pole,pole}},8.f,.6f),
            actorIrradiance({},{{axisX,pole}})};
}
}

int main(){
    auto blackRoom=room(0),redRoom=room(0xff0000),shade=room(0xff0000,true);
    auto lamp=room(0x0000ff,true,true);
    for(auto field:{&Reading::surface,&Reading::actor}){
        const auto dark=blackRoom.*field,lit=redRoom.*field,dim=shade.*field,blue=lamp.*field;
        assert(lit.x>dim.x+.10 && dim.x>dark.x+.015);
        assert(lit.y==dark.y && lit.z==dark.z);
        assert(blue.z>dark.z+.15 && blue.x==dark.x);
    }
    // Verify a cosine-weighted hemisphere, including downward-facing hits.
    const V normal=V(1,1,-3).unit();
    V mean;
    for(int i=0;i<1024;++i){
        const V d=hemisphere(normal,cosineSample(i));
        assert(std::abs(dot(d,d)-1.f)<1.e-5 && dot(d,normal)>0);
        mean=mean+d*(1./1024.);
    }
    const V error=mean-normal*(2./3.);
    assert(dot(error,error)<.0001);
    std::puts("Static and actor light respond to second-surface color, shadow and emission.");
}

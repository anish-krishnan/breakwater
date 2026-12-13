#include "DrivingControls.h"
#include <cassert>
#include <cstdio>

using namespace bw;

int main(){
    for(double start:{-5.,0.,4.,8.99,10.,20.,28.}){
        for(double steer:{-1.,0.,.3,.5,1.})for(double pedal:{-1.,-.45,0.,1.}){
            CornerBrake b;
            const bool engage=start>=9. && pedal<-.6 && std::abs(steer)>.4;
            for(int i=0;i<65;++i){
                auto out=b.apply({steer,pedal},start,step);
                if(!engage || i>=30)assert(out.handbrake==0 && out.pedal==pedal);
                if(engage && i<15)assert(out.handbrake==1 && out.pedal<0.);
            }
            b.apply({0,0},start,step);
            assert(b.armed);
        }
    }
    CornerBrake stopping;
    assert(!stopping.apply({0,-1},20,step).handbrake);
    assert(!stopping.apply({1,-1},20,step).handbrake);
    stopping.apply({},20,step);
    assert(stopping.apply({1,-1},20,step).handbrake==1.);
    assert(!stopping.apply({-1,-1},20,step).handbrake);
    for(int hz:{30,60,120}){
        CarLook look;
        for(int i=0;i<hz;i++)look.update(2./hz,-.3/hz,true,0.,1./hz);
        look.update(0.,0.,false,0.,2.);
        assert(std::abs(look.yaw-2.)<1e-8 && std::abs(look.pitch+.42)<1e-8);
        for(int i=0;i<hz*3;i++)look.update(0.,0.,false,12.,1./hz);
        assert(!look.active && look.yaw==0);
        for(double sign:{-1.,1.}){
            Drive car;
            car.speed=20.;car.car={10.,0.,0.};
            CornerBrake b;
            Clock clock;
            double peak=0.;
            for(int i=0;i<hz*1.15;i++){
                Input input=i<hz*.45?Input{sign,-1.}:Input{};
                clock.advance(car,b.apply(input,car.speed,1./hz),1./hz);
                peak=std::max(peak,std::abs(car.slip));
            }
            std::printf("Corner %+.0f at %d Hz, peak %.1f deg, settled %.2f deg\n",sign,hz,peak*180/pi,car.slip*180/pi);
            assert(!car.hits && peak>.20 && peak<.35 && std::abs(car.slip)<.025);
        }
    }
}

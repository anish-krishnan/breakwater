#include "CameraLight.h"
#include <cassert>
#include <cstdio>
int main(){
    bw::CameraLight meter;
    assert(meter.step(25,3,1,1,false,.03f)==-.24f);
    const float entry=meter.step(-6,-15,.5,.5,false,.03f);
    assert(entry>-.24f && entry<-.19f);
    for(int i=0;i<90;++i)meter.step(-6,-15,.5,.5,false,1.f/30);
    assert(meter.bias>.47f && meter.bias<.53f);
    for(int i=0;i<30;++i)meter.step(25,-7,1,1,false,1.f/30);
    assert(meter.bias<-.23f);
    auto a=meter,b=meter;
    for(int i=0;i<60;++i)a.step(-6,-15,.5,.5,false,1.f/60);
    for(int i=0;i<30;++i)b.step(-6,-15,.5,.5,false,1.f/30);
    assert(std::abs(a.bias-b.bias)<.00001f);
    assert(std::abs(a.step(-6,-7,1,1,true,0,true)-.19f)<.00001f);
    const auto bay=meter.step(-6,-15,.5,.5,false,.03f,true,true);
    assert(bay>-.04f && bay<.04f);
    assert(bay==meter.step(72,5,.5,.5,false,.03f,true,true));
    assert(meter.step(0,0,1,1,false,.03f,true,true)==-.21f);
    puts("Exposure: lobby threshold, shade, camera cuts and frame rate independence passed");
}

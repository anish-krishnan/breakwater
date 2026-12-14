#include "PhoneQuality.h"
#include "TouchDrive.h"
#include <cassert>
#include <cstdio>
int main(){
    bw::PhoneQuality q;
    assert(q.fps()==30 && q.scale==100);
    for(int i=0;i<10;i++)assert(!q.evaluate(90,5.,68,0,12)); // CPU bound
    assert(!q.evaluate(100,5.,56,0,44));
    assert(q.evaluate(100,5.,56,0,44) && q.scale==95);
    assert(q.evaluate(150,5.,34,2) && q.scale==90);
    assert(q.evaluate(150,5.,34,3) && q.scale==80);
    for(int i=0;i<6;i++)assert(!q.evaluate(150,5.,34,1,22));
    for(int i=0;i<12;i++)q.evaluate(150,5.,34,0,22);
    assert(q.scale==100);
    for(int i=0;i<10;i++)q.evaluate(90,5.,68);
    assert(q.scale==80 && q.fps()==30);
    bw::TouchDrive touch;
    bw::Finger points[5]={{.62,.10,true}};
    auto p=touch.update(points,2.,false,true);
    assert(p.quality && !p.vehicle && !p.option);
    assert(!touch.update(points,2.,false,true).quality);
    points[0].down=false;touch.update(points,2.,false,true);
    points[0].down=true;assert(touch.update(points,2.,false,false).vehicle);
    q.toggle();
    assert(q.fps()==60 && q.scale==80);
    assert(!q.evaluate(210,5.,27));
    assert(!q.evaluate(1,75.,250));
    assert(q.evaluate(210,5.,27) && q.scale==75);
    for(int i=0;i<80;i++)q.evaluate(240,5.,33);
    assert(q.scale==65);
    for(int i=0;i<80;i++)q.evaluate(300,5.,17);
    assert(q.scale==90);
    q.toggle();
    assert(q.scale==100 && q.fps()==30);
    puts("Phone quality: touch, 30/60 targets, scale limits and hysteresis passed");
}

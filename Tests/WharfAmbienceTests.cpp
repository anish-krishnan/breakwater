#include "WharfAmbience.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace bw;
constexpr int rate=WharfAmbience::rate;
static_assert(rate==48000);

struct Meter {
    double peak=0.,energy=0.,sum=0.;
    int count=0;
    void add(double value){
        assert(std::isfinite(value));
        peak=std::max(peak,std::abs(value));
        energy+=value*value;
        sum+=value;
        ++count;
    }
    double rms()const{return std::sqrt(energy/count);}
};
Meter render(WharfAmbience& sound,const Drive& d,int frames){
    sound.listen(d);
    Meter meter;
    while(frames-->0)meter.add(sound.sample());
    return meter;
}
Drive street(Pose p){
    Drive d;
    d.wharf=true;
    d.reset();
    d.parked=true;
    d.driver=p;
    for(auto& car:d.cars)car.velocity={};
    return d;
}
void gating(){
    auto d=street({-26.,-28.});
    WharfAmbience bed;
    assert(bed.sample()==0.);
    d.wharf=false;
    assert(render(bed,d,rate).peak==0.);
    d.wharf=true;
    d.parked=false;
    assert(render(bed,d,rate).peak==0.);
    d.parked=true;
    d.demo=true;
    assert(render(bed,d,rate).peak==0.);
    d.demo=false;
    d.race.active=true;
    assert(render(bed,d,rate).peak==0.);
    d.race.active=false;
    const auto attack=render(bed,d,rate/50);
    const auto hold=render(bed,d,rate);
    d.parked=false;
    const auto tail=render(bed,d,rate/50);
    assert(attack.rms()>0. && attack.rms()<.2*hold.rms());
    assert(tail.rms()>.3*hold.rms());
    render(bed,d,rate);
    assert(render(bed,d,rate).peak==0.);
}
void motion(){
    auto d=street({100.,105.});
    d.cars[0].pose={101.,105.,0.};
    WharfAmbience still,parked,nearby,distant;
    auto empty=d;
    empty.cars[0].pose.x=-100.;
    still.listen(empty);
    parked.listen(d);
    for(int k=0;k<rate;++k)assert(still.sample()==parked.sample());
    d.cars[0].velocity={10.,0.};
    empty.cars[0].velocity={10.,0.};
    const auto close=render(nearby,d,rate);
    const auto far=render(distant,empty,rate);
    assert(close.rms()>1.9*far.rms() && close.rms()<.025);
    assert(close.peak<.13);
}
void carBell(){
    // Matched shelter, traffic and seed. Only the Jones streetcar is
    // close to the first listener. No periodic cue starts at spawn.
    WharfAmbience jones,mason;
    jones.listen(street({-146.,91.}));
    mason.listen(street({146.,91.}));
    for(int k=0;k<rate*4-1;++k)assert(jones.sample()==mason.sample());
    Meter strike;
    for(int k=0;k<rate/6;++k)strike.add(jones.sample()-mason.sample());
    assert(strike.rms()>.002 && strike.peak<.06);
}
void repeatability(){
    auto d=street({0.,-32.});
    WharfAmbience a,b;
    Meter meter;
    // Recorded 30 Hz frames and procedural 1024-sample chunks should
    // produce identical PCM for an unchanged listener and scene.
    for(int i=0;i<rate*12;++i){
        if(i%(rate/30)==0)a.listen(d);
        if(i%1024==0)b.listen(d);
        const double value=a.sample();
        assert(value==b.sample());
        meter.add(value);
    }
    assert(meter.rms()>.003 && meter.rms()<.014);
    assert(meter.peak<.09 && std::abs(meter.sum/meter.count)<.00003);
}
void stress(){
    auto d=street({29.,-7.});
    WharfAmbience mix;
    Meter meter;
    for(int frame=0;frame<60*100;++frame){
        // Force the energy cap, opposing Doppler shifts, both bell
        // positions, open water, dropouts and different exposure.
        if(frame%1200==0)d.driver={29.,-7.};
        if(frame%1200==360)d.driver={-10.,-33.};
        if(frame%1200==780)d.driver={-149.,91.};
        d.parked=frame%1200<1140;
        for(int i=0;i<d.activeTraffic();++i){
            d.cars[i].pose=d.driver;
            d.cars[i].pose.x+=.1*i;
            d.cars[i].velocity={(frame%71<35?1.:-1.)*(1.+i*2.),.5};
        }
        mix.listen(d);
        for(int k=0;k<rate/60;++k)meter.add(mix.sample());
    }
    assert(meter.rms()<.03 && meter.peak<.16);
    std::printf("Wharf ambience, 100 s stress at %d Hz, peak %.4f, RMS %.4f\n",rate,meter.peak,meter.rms());
}
}
int main(){
    gating();
    motion();
    carBell();
    repeatability();
    stress();
}

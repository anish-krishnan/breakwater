#pragma once
namespace bw {
// Adapt the scene only. The drawable and touch surface keep their native size.
// Require sustained headroom before raising resolution. Never react to a
// single long tick (system overlays, app resume or a screenshot).
struct PhoneQuality {
    bool fast=false;
    int scale=100;
    int slow=0,spare=0;
    int fps()const{return fast?60:30;}
    void toggle(){fast=!fast;scale=fast?80:100;slow=spare=0;}
    bool evaluate(int frames,double elapsed,int p95){
        if(!fast || elapsed<4.9 || elapsed>6. || frames<30)return false;
        const double rate=frames/elapsed;
        if(rate<53 && p95>=22){ ++slow;spare=0; }
        else if(rate>58 && p95<=19){ ++spare;slow=0; }
        else slow=spare=0;
        if(slow>=2 && scale>65){ scale-=5;slow=0;return true; }
        if(spare>=3 && scale<90){ scale+=5;spare=0;return true; }
        return false;
    }
};
}

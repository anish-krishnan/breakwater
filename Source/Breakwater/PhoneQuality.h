#pragma once
namespace bw {
// Keep the native touch surface. Adapt only the 3D scene in five-point
// steps, with hysteresis so a single hitch cannot drop resolution.
struct PhoneQuality {
    bool fast=false;
    int scale=100;
    int slow=0,spare=0;
    int fps()const{return fast?60:30;}
    void toggle(){fast=!fast;scale=fast?80:100;slow=spare=0;}
    // UE maps iOS nominal, fair, serious and critical to 0..3.
    // GPU time is optional. Avoid scaling for a known CPU bottleneck.
    bool evaluate(int frames,double elapsed,int p95,int thermal=-1,int gpuP95=0){
        if(elapsed<4.9 || elapsed>6. || frames<30)return false;
        const int floor=fast?65:80;
        const int ceiling=fast?90:100;
        const double rate=frames/elapsed;
        const bool overloaded=fast?(rate<53 && p95>=22):(rate<28 && p95>=39);
        const bool stable=fast?(rate>58 && p95<=19):(rate>29 && p95<=36);
        const bool gpuBusy=gpuP95==0 || gpuP95>=(fast?15:30);
        if(thermal>=2){
            // Act on the system's sustained pressure signal immediately.
            slow=spare=0;
            if(scale<=floor)return false;
            scale=thermal>=3?floor:scale-5;
            return true;
        }
        if(overloaded && gpuBusy){++slow;spare=0;}
        else if(stable && thermal<=0 && (gpuP95==0 || gpuP95<=(fast?14:28))){++spare;slow=0;}
        else slow=spare=0;
        if(slow>=2 && scale>floor){scale-=5;slow=0;return true;}
        if(spare>=3 && scale<ceiling){scale+=5;spare=0;return true;}
        return false;
    }
};
}

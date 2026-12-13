#pragma once
#include "TouchDrive.h"
#include <cstdint>

namespace bw::tv {
// UIKit reports begin/move/end independently of the game clock. Keep a short
// tap until the next poll and publish a neutral frame before reusing a slot.
struct Controller {
    struct Contact {
        uintptr_t id=0;
        Finger start{}, sample{};
        bool pending=false, release=false, delivered=false;
    } contacts[5];
    double aspect=0;
    bool active=false;

    void begin(uintptr_t id,double x,double y){
        if(!active || !id) return;
        for(auto& c:contacts)if(c.id==id)return;
        for(auto& c:contacts)if(!c.id && !c.pending){
            c.id=id;
            c.start=c.sample={x,y,true};
            c.pending=true;
            return;
        }
    }
    void move(uintptr_t id,double x,double y){
        for(auto& c:contacts)if(id && c.id==id)c.sample={x,y,true};
    }
    void end(uintptr_t id,bool cancel){
        for(auto& c:contacts)if(id && c.id==id){
            c.id=0;
            if(cancel)c.pending=false;
            c.release=c.delivered;
            c.delivered=false;
        }
    }
    void poll(Finger (&samples)[5]){
        for(int i=0;i<5;i++){
            auto& c=contacts[i];
            samples[i]={};
            if(c.release){ c.release=false; continue; }
            if(c.id || c.pending){
                samples[i]=c.pending ? c.start : c.sample;
                c.pending=false;
                c.release=!c.id;
                c.delivered=!!c.id;
            }
        }
    }
};

// Use a mode's actual pixel count when the external scene uses points.
// During a resize, the new mode and old bounds can briefly disagree.
inline double backingScale(double w,double h,double pixelsX,double pixelsY,double native){
    if(w<=0 || h<=0 || pixelsX<=0 || pixelsY<=0)return native;
    const double scale=pixelsX/w;
    if(!std::isfinite(scale) || scale<1. || std::abs(h*scale-pixelsY)>1.)return native;
    return scale;
}

// Keep the current mode on ties. Avoid anamorphic SD modes if a square
// pixel option is available, even when the source is a legacy projector.
inline double modeScore(double w,double h,double pixelAspect) {
    return w>=h && h>0 && std::abs(pixelAspect-1.)<.01 ? w*h : 0.;
}
}

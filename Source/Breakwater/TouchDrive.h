#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace bw {

// One slot per device touch index, in viewport fractions, with +Y down.
struct Finger {
    double x=0, y=0;
    bool down=false;
};

struct Stick {
    double x, y, thumbX, thumbY;
    bool active=false;
    Stick(double cx, double cy):x(cx),y(cy),thumbX(cx),thumbY(cy){}
};

struct TouchInput {
    double steer=0, pedal=0;
    double forward=0, strafe=0, panYaw=0, panPitch=0;
    bool panning=false, reset=false, option=false, portrait=false, vehicle=false, run=false;
    bool talk=false, punch=false, quality=false;
};

// Both render paths and the input sampler share the same thumb arc. Convert
// offsets from screen heights just once, leaving room for a swipe above it.
enum class WalkKey : unsigned { Punch=1, Talk=2, Vehicle=4 };
struct WalkButton {
    WalkKey key;
    double x,y,radius;
    bool contains(double px,double py,double aspect)const{
        return std::hypot((px-x)*aspect,py-y)<=radius;
    }
    // Vector strokes for the UIKit controller and the in-game HUD. Coordinates
    // are relative to the button radius. The lower third is for the caption.
    template<class Stroke> void icon(Stroke stroke)const{
        struct Point { double x,y; };
        auto line=[&](std::initializer_list<Point> points){
            for(auto b=points.begin()+1;b!=points.end();++b)
                stroke(.037*b[-1].x,.037*b[-1].y-.22,.037*b->x,.037*b->y-.22);
        };
        switch(key){
        case WalkKey::Talk:
            line({{-11,-8},{11,-8},{11,5},{1,5},{-5,10},{-5,5},{-11,5},{-11,-8}});
            for(int dot:{-6,0,6})line({{dot-.9,-1.5},{dot+.9,-1.5}});
            break;
        case WalkKey::Vehicle:
            line({{-12,6},{-12,0},{-9,-2},{-6,-8},{6,-8},{9,-2},{12,0},{12,6},{-12,6}});
            line({{-9,-2},{9,-2}});
            for(double s:{-1.,1.}){
                line({{s*6,2},{s*10,2}});
                line({{s*9,6},{s*9,9}});
            }
            break;
        case WalkKey::Punch:
            line({{-8,9},{-8,5},{-11,0},{-11,-4},{-8,-4},{-8,-9},{5,-9},
                  {9,-7},{9,2},{6,6},{6,9},{-8,9}});
            line({{-8,-4},{0,-4},{0,0},{-5,1}});
            line({{-3.5,-9},{-3.5,-5}});
            line({{1,-9},{1,-4}});
            line({{5,-9},{5,-4}});
            line({{-8,5},{6,5}});
            break;
        }
    }
};
struct WalkLayout {
    WalkButton buttons[3];
    explicit WalkLayout(double aspect){
        const double scale=std::min(1.,aspect/1.42),dx=scale/aspect;
        buttons[0]={WalkKey::Punch,  .93-.143*dx,.751,.096*scale};
        buttons[1]={WalkKey::Talk,   .93-.353*dx,.795,.080*scale};
        buttons[2]={WalkKey::Vehicle,.93-.114*dx,.536,.080*scale};
    }
};

class TouchDrive {
    struct Grip {
        int owner=-1;
        double startX=0, startY=0;
    };
    Grip steering, power, view;
    bool held[5]={};
    unsigned action[5]={};

    static double ramp(double v, double low, double high){
        return std::clamp((v-low)/(high-low),0.,1.);
    }
    static double axis(double v, double dead, double end){
        return std::copysign(ramp(std::abs(v),dead,end),v);
    }
    static bool pressed(const Finger& f){
        return f.down && std::isfinite(f.x) && std::isfinite(f.y);
    }
public:
    // Centers and knobs use viewport fractions. The radius uses screen height.
    Stick left{.17,.72}, right{.83,.72};
    double radius=.14;
    bool sliding=false, driftReady=false, panning=false;
    bool running=false,tapped=false;
    unsigned heldActions=0;

    // Keep contacts latched across a context switch until the fingers lift.
    void release(){
        steering={}; power={}; view={}; sliding=driftReady=panning=running=false;
        for(auto& key:action)key=0;
        heldActions=0;
        left=Stick(.17,.72); right=Stick(.83,.72);
    }
    TouchInput update(const Finger (&f)[5],double aspect,bool walking=false,bool replay=false){
        TouchInput out;
        if(!std::isfinite(aspect) || aspect<=0){
            *this=TouchDrive{};
            return out;
        }
        radius=.14*std::min(1.,aspect);
        const double rx=radius/aspect;
        tapped=false;
        const WalkLayout layout(aspect);
        // Release all owners before accepting a new touch, independent of slot order.
        for(Grip* g:{&steering,&power,&view})
            if(g->owner>=0 && !pressed(f[g->owner])) *g={};
        if(!walking || steering.owner<0)running=false;
        heldActions=0;
        for(int i=0;i<5;++i){
            if(!pressed(f[i]))action[i]=0;
            heldActions|=action[i];
        }
        for(int i=0;i<5;++i){
            const bool fresh=pressed(f[i]) && !held[i];
            held[i]=pressed(f[i]);
            if(!fresh) continue;
            // Only a new contact may press a menu button or claim a stick.
            // Fingers crossing the centerline stay with their original control.
            const double x=f[i].x,y=f[i].y;
            if(y<.19){
                if(replay && std::abs(x-.62)<.085){out.quality=true;continue;}
                if(std::abs(x-.867)<.105){out.option=true;continue;}
                if(!replay && std::abs(x-.133)<.105){out.reset=true;continue;}
                if(!replay && !walking && std::abs(x-.38)<.105){out.portrait=true;continue;}
                if(!replay && !walking && std::abs(x-.62)<.105){out.vehicle=tapped=true;continue;}
            }
            if(walking && !replay){
                for(const auto& button:layout.buttons){
                    if(!button.contains(x,y,aspect))continue;
                    const auto bit=unsigned(button.key);
                    action[i]=bit;
                    if(!(heldActions&bit)){
                        tapped=true;
                        if(button.key==WalkKey::Punch)out.punch=true;
                        if(button.key==WalkKey::Talk)out.talk=true;
                        if(button.key==WalkKey::Vehicle)out.vehicle=true;
                    }
                    heldActions|=bit;
                    break;
                }
                if(action[i])continue;
            }
            // A camera finger crossing a button never triggers it. Contacts
            // that started on an action can't become a look or movement drag.
            Grip& g=(!replay && y>=.43 && x<.35)?steering:
                    (!replay && y>=.43 && x>.65 && !walking)?power:view;
            if(g.owner<0)g={i,x,y};
        }
        panning=out.panning=view.owner>=0;
        if(panning){
            const auto& finger=f[view.owner];
            out.panYaw=(finger.x-view.startX)*aspect*2.8;
            out.panPitch=(view.startY-finger.y)*1.96;
            view.startX=finger.x;view.startY=finger.y;
        }
        // Clamp the graphic clear of the bezel and home indicator. Measure from
        // the actual touch-down point so even an edge press starts at neutral.
        auto draw=[&](const Grip& g,bool isLeft,double dx,double dy){
            const double edge=.07+rx;
            const double home=std::max(.17,edge);
            if(g.owner<0) return Stick(isLeft?home:1.-home,.72);
            const double inset=std::clamp(isLeft?g.startX:1.-g.startX,edge,.47-rx);
            Stick s(isLeft?inset:1.-inset,std::clamp(g.startY,.46,.91-radius));
            const double scale=1./std::max(1.,std::hypot(dx,dy));
            s.thumbX+=dx*rx*scale;
            s.thumbY+=dy*radius*scale;
            s.active=true;
            return s;
        };

        if(walking){
            // Preserve diagonal movement while applying a radial dead zone.
            double dx=0.,dy=0.;
            if(steering.owner>=0){
                const auto& finger=f[steering.owner];
                dx=(finger.x-steering.startX)/rx;
                dy=(steering.startY-finger.y)/radius;
                const double magnitude=std::hypot(dx,dy);
                const double scale=ramp(magnitude,.105,.75)/std::max(magnitude,.001);
                // Don't oscillate between walking and sprinting when a
                // thumb wobbles around the outer rim.
                out.run=running=magnitude>=(running?.81:.93);
                out.strafe=dx*scale;out.forward=dy*scale;
            }
            left=draw(steering,true,dx,-dy);
            right=draw(power,false,0,0);
            return out;
        }
        if(steering.owner>=0){
            const double dx=(f[steering.owner].x-steering.startX)/rx;
            const double t=axis(dx,.1,.96);
            // Keep fine corrections precise without sacrificing full lock.
            out.steer=t*(.62+.38*t*t);
        }
        left=draw(steering,true,out.steer,0);
        if(power.owner>=0){
            const Finger& p=f[power.owner];
            const double up=(power.startY-p.y)/radius;
            out.pedal=axis(up,.11,.94);
        }
        right=draw(power,false,0,-out.pedal);
        return out;
    }
};
}

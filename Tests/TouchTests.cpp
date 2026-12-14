#include "TouchDrive.h"
#include <cassert>
#include <cstdio>

using namespace bw;

int main(){
    {
        TouchDrive pad;
        Finger taps[5]={{.435,.099,true}};
        assert(pad.update(taps,2.17,false,true).benchmark);
        assert(!pad.update(taps,2.17,false,true).benchmark);
        taps[0].down=false;
        pad.update(taps,2.17,false,true);
        taps[0].down=true;
        assert(!pad.update(taps,2.17,false,false).benchmark);
        // The AirPlay controller has no benchmark or quality buttons.
        pad={};
        taps[1]={MenuLayout::exit,MenuLayout::y,true};
        auto external=pad.update(taps,2.17,false,true,false,false,false);
        assert(!external.benchmark && !external.quality && !pad.tapped);
        pad={};
        taps[0]={};
        assert(pad.update(taps,2.17,false,true).quality && pad.tapped);
        // The old center of the thumb arc is now open camera space.
        pad={};
        taps[1]={.93-.143/2.17,.751,true};
        auto look=pad.update(taps,2.17,true);
        assert(look.panning && !look.vehicle && !look.talk && !pad.tapped);
    }
    for(double aspect:{1.,4./3.,16./9.,2.19,2.5}){
        const MenuLayout menu(aspect);
        assert(menu.hitHeight*320>=44 && menu.width*aspect*320>40);
        assert(menu.width<menu.exit-menu.street && menu.reset-menu.width*.5>.06);
        assert(menu.contains(menu.reset,.133,.11) && !menu.contains(menu.reset,.133,.18));
        TouchDrive pad;
        Finger f[5]={{menu.exit,menu.y,true},{menu.street,menu.y,true}};
        auto hidden=pad.update(f,aspect,false,false,false,false);
        assert(!hidden.vehicle && !hidden.portrait && !pad.tapped && hidden.panning);
        f[0]=f[1]={};
        pad.update(f,aspect);
        auto sample=[&](){
            TouchInput cmd=pad.update(f,aspect);
            for(const Stick* s:{&pad.left,&pad.right}){
                assert(s->x-pad.radius/aspect>=.069);
                assert(s->x+pad.radius/aspect<=.931);
                assert(s->y+pad.radius<=.911);
                assert(std::hypot((s->thumbX-s->x)*aspect,s->thumbY-s->y)<=pad.radius+1e-8);
            }
            return cmd;
        };
        const double r=pad.radius, rx=r/aspect;
        f[4]={.25,.72,true};
        f[2]={.75,.71,true};
        auto a=sample();
        assert(a.pedal==0 && a.steer==0 && pad.left.active && pad.right.active);
        f[4].x+=.07*rx;
        f[2].y-=.07*r;
        a=sample();
        assert(a.steer==0 && a.pedal==0);
        f[4].x=.25-.5*rx;
        f[2].y=.71-.5*r;
        a=sample();
        assert(a.steer<-.2 && a.steer>-.5 && a.pedal>.3 && a.pedal<.6);
        f[4].x=.25+rx;
        f[2].y=.71-r;
        f[2].x=.75-.39*rx;
        a=sample();
        assert(a.steer==1 && a.pedal==1);
        f[2].x=.75-.57*rx;
        a=sample();
        assert(a.pedal==1 && !a.panning);
        f[2].x=.75-.707*rx;
        f[2].y=.71-.707*r;
        a=sample();
        assert(a.pedal>.66 && a.pedal<.74 && !a.panning);
        f[2].y=.71+r;
        a=sample();
        assert(a.pedal==-1);

        // Crossing the center and dragging through either menu cannot toggle it.
        f[4]={.91,.09,true};
        f[2]={.08,.09,true};
        a=sample();
        assert(a.steer==1 && a.pedal==1 && !a.reset && !a.option);
        f[0]={.8,.74,true}; // third finger cannot take over
        sample();
        f[2]={};
        a=sample();
        assert(!pad.right.active && a.pedal==0 && pad.left.active);
        f[0].y=.06;
        a=sample();
        assert(!a.option && !pad.right.active);

        f[4]={};
        f[1]={.01,.99,true}; // same-frame replacement in a lower index
        a=sample();
        assert(pad.left.active && a.steer==0);
        f[1].x=.25;
        assert(sample().steer==1);
        f[3]={.9,.11,true};
        assert(sample().option && !sample().option);
        f[3]={.1,.11,true};
        assert(!sample().reset);
        f[3]={};
        sample();
        f[3]={.1,.11,true};
        assert(sample().reset && pad.tapped);
        assert(!sample().reset && !pad.tapped);
        for(auto& p:f) p={};
        a=sample();
        assert(!pad.left.active && !pad.right.active && !a.reset && !a.option);
        assert(a.pedal==0 && a.steer==0);
        f[2]={.38,.11,true};
        f[1]={.62,.11,true};
        a=sample();
        assert(a.portrait && a.vehicle && !a.reset && !a.option);
        assert(!sample().vehicle);
        f[2]={};f[1]={};
        f[0]={.2,.72,true};f[4]={.74,.51,true};
        auto walk=[&](){return pad.update(f,aspect,true);};
        assert(walk().forward==0);
        f[0].y-=.66*r;
        f[4].x+=.5*rx;f[4].y+=.55*r;
        a=walk();
        assert(a.forward>.8 && !a.run && a.panYaw>0 && a.panPitch<0 && !a.pedal && !a.steer);
        assert(walk().panYaw==0 && walk().panPitch==0);
        f[0].x-=rx;
        a=walk();
        assert(a.run && a.strafe<0 && std::abs(std::hypot(a.strafe,a.forward)-1)<1e-6);
        f[0].x=.2;f[0].y=.72-.87*r;
        assert(walk().run && pad.running);
        f[0].y=.72-.8*r;
        assert(!walk().run && !pad.running);
        f[0].y=.72-.9*r;
        assert(!walk().run);
        f[0].y=.72-r;
        // Panning over an action never fires it. A third finger can
        // independently tap actions without changing a sprint or the camera.
        WalkLayout layout(aspect);
        static_assert(sizeof(layout.buttons)/sizeof(WalkButton)==2);
        assert(layout.buttons[0].key==WalkKey::Talk && layout.buttons[1].key==WalkKey::Vehicle);
        for(const auto& button:layout.buttons){
            assert(button.x-button.radius/aspect>.60 && button.x+button.radius/aspect<.93);
            assert(button.y+button.radius<.90 && button.y-button.radius>.4);
            if(aspect>=1.5)assert(2*button.radius*320.>=44.);
            for(const auto& other:layout.buttons){
                if(&button==&other)continue;
                assert(std::hypot((button.x-other.x)*aspect,button.y-other.y)>button.radius+other.radius);
            }
            int lines=0;
            button.icon([&](double x,double y,double x2,double y2){
                ++lines;
                assert(std::hypot(x,y)<.8 && std::hypot(x2,y2)<.8);
            });
            assert(lines>5);
            f[4]={button.x,button.y,true};
            a=walk();
            assert(a.panning && a.run && !a.talk && !a.vehicle && !pad.tapped);
            f[1]=f[4];
            f[1].x+=.94*button.radius/aspect;
            a=walk();
            assert(a.panning && a.run && !a.panYaw && !a.panPitch && pad.tapped);
            assert(a.talk==(button.key==WalkKey::Talk));
            assert(a.vehicle==(button.key==WalkKey::Vehicle));
            assert(pad.heldActions==unsigned(button.key));
            f[1]={.867,.1,true}; // drifting off an action doesn't fire replay
            f[2]=f[4]; // auxiliary tap while held cannot retrigger
            a=walk();
            assert(!a.talk && !a.vehicle && !a.option && !pad.tapped);
            f[1]={};f[2]={};walk();
            assert(!pad.heldActions);
        }
        f[4]={};f[1]={.62,.1,true};
        a=walk();
        assert(a.panning && !a.vehicle); // legacy exit position is open look space
        f[1]={};walk();
        const auto& talk=layout.buttons[0];
        f[1]={talk.x,talk.y,true};
        assert(walk().talk);
        f[1]={.61,.49,true};
        a=walk();
        assert(!a.panning && !a.vehicle && !a.talk);
        pad.release();
        a=sample();
        assert(!a.steer && !a.pedal && !pad.right.active && !pad.left.active && !pad.heldActions);
        f[4]={};f[0]={};f[1]={};
        sample();
        f[0]={.5,.1,true};a=sample();
        assert(!a.vehicle && !a.portrait);
        f[0]={};sample();
        f[0]={.2,.71,true};f[1]={.8,.71,true};f[2]={.5,.55,true};
        assert(sample().panning);
        f[0].x-=rx;f[1].y-=r;f[2].x+=.35;f[2].y-=.3;
        a=sample();
        assert(a.steer==-1 && a.pedal==1 && a.panning);
        assert(std::abs(a.panYaw-.35*aspect*2.8)<1e-8 && a.panPitch>.58);
        assert(!sample().panYaw);
        f[2]={};
        a=sample();
        assert(!a.panning && a.steer==-1 && a.pedal==1);
        f[2]={.22,.34,true};
        assert(!sample().panYaw);
        f[2]={.88,.1,true};a=sample();
        assert(!a.option && a.panYaw>0);
        assert(!pad.update(f,0.).panning);
    }
    std::puts("Passed move, sprint hysteresis, view, action geometry, independent taps, menu isolation and release.");
}

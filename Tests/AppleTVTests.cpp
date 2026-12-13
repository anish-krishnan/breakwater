#include "AppleTV.h"
#include "AppleTVInput.h"
#include "DisplayRoute.h"
#include <cassert>
#include <cstdio>

static void handoff(){
    using Route=bw::tv::DisplayRoute;
    using Action=Route::Action;
    Route route;
    route.connected();
    assert(route.next(false,true,true)==Action::Wait);
    route.foreground();
    assert(route.next(false,true,true)==Action::Attach);
    assert(route.next(true,true,true)==Action::Wait);
    // Missing window scene or a dropped display while Control Center is up.
    assert(route.next(true,false,false)==Action::Return);
    route.background();
    assert(route.next(true,false,true)==Action::Return);
    route.restorePending=true;
    assert(route.next(false,false,true)==Action::Wait);
    assert(route.next(false,true,true)==Action::Restore);
    route.restorePending=false;
    // Returning to the app alone must not reattach the offscreen accessory.
    assert(route.next(false,true,true)==Action::Wait);
    route.foreground();
    assert(route.next(false,true,true)==Action::Attach);
    route.playHere();
    assert(route.next(true,true,true)==Action::Return);
    route.background();
    route.foreground();
    assert(route.next(false,true,true)==Action::Wait);
    // A fresh connection resets the manual choice but still needs a visible TV.
    route.connected();
    route.foreground();
    assert(route.next(false,true,false)==Action::Wait);
    assert(route.next(false,true,true)==Action::Attach);
    route.background();
    route.background();
    assert(route.next(false,true,false)==Action::Wait);
    std::puts("Phone return passed background, suspension, stale scene, Play Here and reconnect checks.");
}

int main(){
    handoff();
    using namespace bw;
    tv::Controller input;
    Finger f[5]{};
    double aspect=2.18;
    TouchDrive touch;
    auto poll=[&](bool walking=false){
        input.poll(f);
        return touch.update(f,aspect,walking);
    };
    input.begin(1,.62,.1);
    assert(!poll().vehicle);
    input.active=true;
    // A one-tick exit gesture still works below the phone's event rate.
    input.begin(1,.62,.1); input.end(1,false);
    assert(poll().vehicle);
    assert(!poll().vehicle);
    // New contacts cannot steal a stick or start at the wrong position
    // even if movement is delivered before the game polls.
    input.begin(2,.17,.72); input.begin(3,.63,.63);
    input.move(2,.17,.57); input.move(3,.91,.72);
    auto first=poll(true);
    assert(first.forward==0 && first.panYaw==0);
    auto run=poll(true);
    assert(run.run && run.forward>.99 && run.panYaw>.48 && run.panning && !poll(true).panYaw);
    const WalkLayout layout(aspect);
    const auto& vehicle=layout.buttons[2];
    input.end(2,true); input.begin(4,vehicle.x,vehicle.y);
    assert(!poll(true).vehicle);
    assert(poll(true).vehicle);
    input.end(4,false); input.end(3,false);
    assert(!poll(true).panYaw);
    // A short tap can begin and end between game frames. Use the starting
    // position and emit the edge once, including after a cancelled tap.
    for(const auto& b:layout.buttons){
        input.begin(9,b.x,b.y);input.end(9,true);
        poll(true);assert(!touch.tapped);
        input.begin(9,b.x,b.y);input.move(9,.1,.1);input.end(9,false);
        const auto edge=poll(true);
        assert(edge.punch==(b.key==WalkKey::Punch) && edge.talk==(b.key==WalkKey::Talk));
        assert(edge.vehicle==(b.key==WalkKey::Vehicle) && !edge.reset && !edge.panning);
        poll(true);assert(!touch.tapped && !touch.heldActions);
    }
    input.begin(5,.133,.1); input.end(5,true);
    assert(!poll().reset);
    input.begin(6,.17,.72); input.begin(7,.83,.72); poll();
    input.move(6,.26,.72); input.move(7,.83,.51);
    auto drive=poll();
    assert(drive.steer>.99 && drive.pedal>.99);
    input={}; auto reset=poll();
    assert(!reset.steer && !reset.pedal && !touch.left.active && !touch.right.active);
    input.active=true;
    for(int i=1;i<7;i++)input.begin(i,.133,.1);
    poll();
    for(auto& contact:f)assert(contact.down);
    input.end(3,false); input.move(6,.87,.1);
    assert(!poll().option && !f[2].down);
    assert(tv::modeScore(3840,2160,1)>tv::modeScore(1920,1080,1));
    assert(tv::modeScore(1920,1080,1)>tv::modeScore(720,576,1.46));
    assert(!tv::modeScore(1080,1920,1) && !tv::modeScore(0,0,1));
    // The same 1920-point scene can be backed by either 1080p or UHD.
    assert(tv::backingScale(1920,1080,3840,2160,1)==2);
    assert(tv::backingScale(1920,1080,1920,1080,1)==1);
    assert(tv::backingScale(3840,2160,3840,2160,1)==1);
    assert(tv::backingScale(1280,720,3840,2160,1)==3);
    assert(tv::backingScale(0,0,3840,2160,1)==1);
    assert(tv::backingScale(1920,1080,0,0,2)==2);
    assert(tv::backingScale(1024,768,3840,2160,1)==1);
    std::puts("AirPlay controller passed fast taps, cancel, reuse, drive, run, look, disconnect and mode ranking.");
}

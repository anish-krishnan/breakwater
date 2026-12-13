#include "Walkthrough.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>

int main(){
    using namespace bw;
    Drive game;
    registerStreet(game);
    game.crowdEnabled=true;
    game.car=walkthrough::start;
    Clock timer;
    OnFoot player;
    double distance=0;
    for(int i=0;i<walkthrough::end;i++){
        bool action=false;
        auto input=walkthrough::controls(i,action);
        if(action)assert(player.toggle(game));
        timer.advance(game,{},1.f/30.f);
        player.update(game,input,1.f/30.f);
        if(player.active){
            assert(game.parked);
            assert(std::hypot(game.car.x-36.,game.car.y-2.5)<.02);
            distance=std::max(distance,std::hypot(game.car.x-player.pose.x,game.car.y-player.pose.y));
            if(i==walkthrough::warmup+166)assert(!player.canEnter(game));
        }
    }
    assert(distance>4. && !player.active && !game.parked);
    for(int i=0;i<60;i++)game.update({0,1,0});
    assert(game.speed>1.);
    std::printf("Walk replay: %.2fm away, returned to driver seat and drove off.\n",distance);
}

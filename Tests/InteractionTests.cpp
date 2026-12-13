#include "PortObjects.h"
#include "InteractionRun.h"
#include <cassert>
#include <cstdio>
using namespace bw;
int main(){
    Drive d;registerStreet(d);
    for(int stage=inspection::first;stage<=inspection::last;stage++){
        inspection::start(d,stage);
        auto shot=inspection::shots[stage-inspection::first];
        for(int j=0;j<shot.ticks;j++)d.update(inspection::controls(stage,j));
        int moved=0;
        for(int i=0;i<d.propCount;i++)if((physics::at(d.props[i].pose)-physics::at(d.props[i].home)).magnitude()>.12)moved++;
        std::printf("Shot %d car %.2f %.2f speed %.2f hits %d person contacts %d reaction %.2f fall %.2f at %.2f %.2f props %d\n",
          stage,d.car.x,d.car.y,d.speed,d.hits,d.personHits,d.people[1].brace,d.people[1].fall,d.people[1].pose.x,d.people[1].pose.y,moved);
        assert(!d.demo);
        if(stage==19)assert(moved>=4);
        if(stage==20)assert(d.hits==1 && d.damage[0][0]>.05 && d.damage[1][1]>.05);
        if(stage==21)assert(d.hits==0 && d.ride.loose[2]>.9);
        if(stage==22)assert(moved==4);
        if(stage==23)assert(d.personHits==0 && d.people[1].brace>.5);
        if(stage==24){
            const auto& person=d.people[1];
            assert(d.personHits==1 && person.fall>.7);
            // With the car stopped across the route the walker used to circle
            // between the wheel and the bumper for over nine seconds.
            for(int j=shot.ticks;j<540;++j){
                d.update(inspection::controls(stage,j));
                assert(d.personHits==1);
                if(j>=210 && j<290){
                    assert(!person.fall && person.pose.x>d.car.x+2.45);
                    assert(person.velocity.y>1.);
                }
            }
            assert(person.pose.y>4. && std::abs(person.pose.x-63.)<.05);
            std::puts("Recovered around the stopped bumper and rejoined the crossing.");
        }
    }
}

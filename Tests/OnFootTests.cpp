#include "OnFoot.h"
#include "Orbit.h"
#include "PortObjects.h"
#include <cassert>
#include <cstdio>

using namespace bw;

static void advance(Drive& d,OnFoot& foot,FootInput input,int frames){
    for(int i=0;i<frames;++i){
        d.update({});
        foot.update(d,input,step);
    }
}

static void switches(){
    Drive d; OnFoot foot;
    assert(!foot.canEnter(d));
    d.demo=true;assert(!foot.toggle(d));
    d.demo=false;d.speed=.2;assert(!foot.toggle(d));
    d.speed=0;d.sideways=-2.;assert(!foot.toggle(d));
    d.sideways=0;d.yawRate=-.3;assert(!foot.toggle(d));
    d.yawRate=0;
    assert(foot.canExit(d) && foot.toggle(d) && d.parked && foot.active);
    assert(!foot.canExit(d) && foot.canEnter(d));
    assert(foot.pose.x==-30 && foot.pose.y==1. && foot.eyeZ==1.64);
    assert(foot.toggle(d) && !d.parked && !foot.active);
    d.addProp({-30,1},.6);
    assert(foot.toggle(d) && foot.pose.y==4.);
    assert(foot.toggle(d));
    d.addProp({-30,4},.6);
    assert(!foot.toggle(d) && !d.parked);
    d=Drive{};
    d.cars[0].pose={-36,1,0};d.cars[0].velocity={11,0};
    assert(foot.toggle(d) && foot.pose.y==4.);
    d.reset();foot.update(d,{},step);
    d.car={60,-108.1,0};
    assert(foot.toggle(d) && foot.pose.y>-108.);
    foot.pose={60,-109.7,0};
    assert(!foot.canEnter(d));
    d.reset();foot.update(d,{},step);
    assert(!foot.active && !d.parked);
}
static void roundTrip(){
    Drive d;OnFoot foot;
    registerStreet(d);d.crowdEnabled=true;
    d.car={36,2.5,0};
    assert(foot.toggle(d) && foot.pose.x==36 && foot.pose.y==1.);
    advance(d,foot,{-1},162);
    advance(d,foot,{},45);
    const double far=foot.pose.x;
    assert(!foot.toggle(d) && foot.active && d.parked);
    assert(std::abs(foot.pose.x-31.896)<.001);
    advance(d,foot,{1},143);
    advance(d,foot,{},45);
    assert(foot.canEnter(d) && d.car.x==36 && d.car.y==2.5);
    std::printf("Round trip x 36 -> %.3f -> %.3f, y %.3f. Car still at %.3f, %.3f.\n",
        far,foot.pose.x,foot.pose.y,d.car.x,d.car.y);
    assert(foot.toggle(d));
    for(int i=0;i<60;i++)d.update({0,1});
    assert(d.car.x>37 && d.speed>2.);
}
static void motion(){
    Drive d;OnFoot foot;
    assert(foot.toggle(d));
    foot.update(d,{0,0,2*pi+.3,4},step);
    assert(std::abs(foot.pose.yaw-.3)<1.e-8 && foot.pitch<turn);
    foot.update(d,{0,0,-.3,-4},step);
    assert(foot.pitch>-turn);
    int beats=0;
    for(int i=0;i<120;++i){
        advance(d,foot,{1},1);
        if(foot.stepped){
            ++beats;
            assert(foot.eyeZ<1.63);
        }
    }
    assert(beats==4);
    assert(std::abs(foot.speed-1.72)<.001 && std::abs(foot.roll)<.005);
    advance(d,foot,{1,0,0,0,true},90);
    assert(std::abs(foot.speed-4.35)<.001);
    advance(d,foot,{0,1},360);
    assert(foot.pose.y>8.5 && foot.pose.y<9);
    advance(d,foot,{},120);
    assert(std::abs(foot.eyeZ-1.76)<1.e-7 && std::abs(foot.roll)<1.e-7 && foot.speed==0);
    OnFoot slow=foot;
    for(int i=0;i<240;++i)foot.update(d,{1},step);
    for(int i=0;i<16;++i)slow.update(d,{1},.25);
    assert(std::abs(foot.pose.x-slow.pose.x)<1.e-8);
}
static void world(){
    Drive d; OnFoot foot;
    d.car={15,4,0};
    assert(foot.toggle(d));
    auto march=[&](Pose start,int steps){
        foot.pose=start;foot.velocity={};
        for(int i=0;i<steps;i++)foot.update(d,{1,0,0,0,true},step);
    };
    march({15,2,turn},120);
    assert(foot.pose.y<=2.64);
    march({62,6,turn},550);
    assert(foot.pose.y>37. && foot.pose.y<37.5 && std::abs(foot.eyeZ-1.715)<.001);
    march({62,-6,-turn},1300);
    assert(foot.pose.y<-95.);
    march({40,-106,-turn},420);
    assert(foot.pose.y<-129. && foot.pose.y>-130.);
    march({80,-113,turn},100);
    assert(foot.pose.y>-107.);
    march({62,-106,-turn},200);
    assert(foot.pose.y>-109.);
    d.addGuest({7,3,0});
    march({4,3,0},100);
    assert(std::abs(foot.pose.x-6.39)<.001);
    d.addProp({0,-4},.42);
    march({-4,-4,0},100);
    assert(foot.pose.x<-.71 && foot.pose.x>-.73);
    d.cars[0].pose={2,2,turn};
    march({-3,2,0},90);
    assert(foot.pose.x<.75 && foot.pose.x>.72);
    for(int j=0;j<360;j++){
        const auto p=route(length*j/360.,j%2?-6:6);
        march({p.x,p.y,p.yaw+(j%2?-turn:turn)},60);
        const double edge=lateral(foot.pose.x,foot.pose.y);
        assert((edge>=-8.671 && edge<=8.581) || (foot.pose.x>56 && foot.pose.x<68) ||
               (foot.pose.y<-108 && driveway(foot.pose.x)) ||
               azure::inside(foot.pose.x,foot.pose.y,OnFoot::reach));
    }
    d.reset();
    assert(d.guests.size()==1 && d.guests.front().x==7);
}
static void doorSweep(){
    Drive d;
    registerStreet(d);
    d.crowdEnabled=true;
    OnFoot foot;
    int landings=0;
    for(int i=0;i<600;i++)for(int sideSign:{-1,1}){
        d.car=route(i*length/600.,sideSign*2.5);
        if(sideSign<0)d.car.yaw+=pi;
        if(!foot.toggle(d))continue;
        const auto p=physics::at(foot.pose);
        assert((OnFoot::surface(p)-p).magnitude()<1.e-6);
        for(int j=0;j<d.propCount;j++){
            const Prop& o=d.props[j];
            assert((p-physics::at(o.pose)).magnitude()>=o.clearance()+OnFoot::reach-.0001);
        }
        assert(foot.toggle(d) && !d.parked);
        ++landings;
    }
    assert(landings>1100);
    std::printf("Checked %d clear door landings in both directions around the circuit.\n",landings);
}
static void trafficYield(){
    Drive d;OnFoot foot;
    d.car={10,5,0};assert(foot.toggle(d));
    foot.pose={10,2.5,0};foot.update(d,{},step);
    d.cars[0].pose={-10,2.5,0};
    advance(d,foot,{},360);
    const auto stop=d.cars[0].pose;
    assert(stop.x<7 && stop.x>4 && std::abs(d.trafficSpeed(0))<.1 && d.trafficBrake(0));
    assert(foot.pose.x==10 && foot.pose.y==2.5);
    advance(d,foot,{0,-1},100);
    advance(d,foot,{},240);
    assert(d.cars[0].pose.x>10);
    d.cars[0].pose={5.5,5,0};d.cars[0].velocity={18,0};
    for(int i=0;i<60;i++)d.update({1,1});
    assert(d.car.x==10 && d.car.y==5 && d.car.yaw==0 && d.speed==0 && d.sideways==0);
    std::printf("Traffic yielded at %.2f m and resumed. Parked body remained fixed after collision.\n",stop.x);
}
static void walkHotel(){
    Drive d;registerStreet(d);
    OnFoot foot;
    d.car={azure::x,-4.,0.};
    assert(foot.toggle(d));
    foot.pose.yaw=-turn;
    Orbit camera;
    auto walk=[&](double f,double r,int count){
        for(int i=0;i<count;i++){
            foot.update(d,{f,r,0,0,true},step);
            auto shot=camera.walk(d,foot,step);
            assert(Orbit::open({shot.eye.x,shot.eye.y}));
            if(shot.eye.y< -9.2 && shot.eye.y>azure::throat)
                assert(shot.eye.z<2.01);
        }
    };
    walk(1,0,240);
    auto area=azure::lobby(OnFoot::reach);
    assert(std::abs(foot.pose.y-area.back)<.001);
    assert(std::abs(foot.floorZ-azure::floor)<.001);
    walk(0,1,110);
    assert(std::abs(foot.pose.x-area.right)<.001);
    for(int i=0;i<180;i++){
        foot.pose.yaw=2*pi*i/180;
        foot.pitch=(i%3==1?-1.16:i%3==2?.29:-.075);
        auto shot=camera.walk(d,foot,step);
        assert(Orbit::open({shot.eye.x,shot.eye.y}) && shot.eye.z<2.32);
    }
    foot.pose.yaw=turn;
    foot.pitch=-.075;
    walk(1,0,130);
    assert(std::abs(foot.pose.y-area.front)<.001);
    assert(!OnFoot::connected(physics::at(foot.pose),{foot.pose.x,-8.}));
    for(int i=0;i<80 && foot.pose.x>azure::x+.3;i++)walk(0,1,1);
    walk(1,0,93);
    assert(foot.pose.y> -8. && std::abs(foot.pose.x-azure::x)<.65);
    std::puts("Entered Azure lobby, reached desk, checked side tables, walls, overhead clearance and exit.");
}
int main(){
    walkHotel();
    switches();roundTrip();motion();world();doorSweep();trafficYield();
    std::puts("On-foot transitions, locomotion, world geometry and traffic checks passed.");
}

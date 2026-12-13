#include "Street.h"
#include "Marina.h"
#include "Coast.h"
#include "PortObjects.h"
#include "Crush.h"
#include "Coachwork.h"
#include "Bodywork.h"
#include "Apron.h"
#include "Ferry.h"
#include "Seaway.h"
#include "Frontages.h"
#include "TouchDrive.h"
#include "DrivingControls.h"
#include <cassert>
#include <cstdio>

using namespace bw;
static int check(const Mesh& m){
    assert(!m.data.empty() && !(m.data.size()%3));
    for(const auto& v:m.data){
        assert(std::isfinite(v.pos.x+v.pos.y+v.pos.z));
        assert(std::abs(v.n.x*v.n.x+v.n.y*v.n.y+v.n.z*v.n.z-1)<.012);
    }
    return int(m.data.size()/3);
}
int main(){
    Mesh lamps;
    coach::lamps(lamps);
    auto wheel=coach::wheelFace();
    assert(check(lamps)<1500 && check(wheel)<900);
    for(const auto& v:wheel.data){
        assert(std::hypot(v.pos.x,v.pos.z)<.28 && std::abs(v.pos.y)<.08);
    }
    for(const auto& v:lamps.data){
        assert(v.pos.x< -1.9 && v.pos.x> -2.25 && std::abs(v.pos.y)<.82);
    }
    std::printf("Vehicle: %d triangles per wheel face and %d rear lighting triangles.\n",check(wheel),check(lamps));
    Mesh solid,light,glasswork;
    frontages(solid,light,glasswork);
    for(const auto& v:solid.data)if(v.pos.z>.25 && v.pos.z<2.4 && v.pos.y<-10 && v.pos.y>-90)
        assert(v.pos.x<=61 || v.pos.x>=65);
    marina(solid,light,glasswork);
    boulevard(solid,light);
    assert(patrons().size()>19);
    auto looks=patronLooks();
    assert(looks.size()==patrons().size());
    for(size_t i=0;i<looks.size();i++)for(size_t j=0;j<i;j++)if(looks[i]==looks[j]){
        Pose a=patrons()[i].pose,b=patrons()[j].pose;
        assert(std::hypot(a.x-b.x,a.y-b.y)>4.);
    }
    Mesh ballast,lines;
    const auto lampStart=light.data.size();
    ferryHalls(solid,light,glasswork);
    // From the northern approach (+Y), the first letter of EAST FERRIES
    // is on the lower-X end. Prevent mirrored lettering on the ticket wall.
    bool ticketSign=false;
    for(size_t j=lampStart;j<light.data.size();j++){
        const auto& v=light.data[j];
        if(v.rgb==0xffe1b5 && v.pos.y>-25. && v.pos.x>145.){
            ticketSign=true;
            assert(v.pos.x<151.);
            break;
        }
    }
    assert(ticketSign);
    apron(solid,light,glasswork,ballast);
    assert(check(ballast)>1000);
    for(const auto& v:ballast.data)assert(std::abs(v.pos.z-.12)<.0001 && v.n.z>.999);
    markings(lines);
    assert(check(lines)>1000);
    Drive world;
    registerStreet(world);
    assert(world.propCount>150 && world.propCount<256);
    for(int i=0;i<int(streetObjects().size());i++){
        const auto& item=streetObjects()[i];
        assert(world.props[i].mass==item.mass);
        assert(std::abs(world.props[i].elevation-item.ground)<.001);
        Mesh obj,glow;
        streetObject(item.kind,obj,glow,i);
        check(obj);
        if(!glow.data.empty())check(glow);
    }
    for(double x:{40.,80.}){
        world.reset(false);
        world.car={x,-102.5,-turn};world.speed=10;
        for(int i=0;i<72;i++)world.update({0,.3,0});
        assert(gravel(world.car.x,world.car.y) && world.hits==0 && world.elevation>.11);
    }
    world.reset(false);
    world.car={-25.,4.65,0};world.speed=11;
    for(int i=0;i<155;i++)world.update({0,.22,0});
    int moved=0;
    for(int i=0;i<world.propCount;i++){
        const auto& obj=world.props[i];
        if(std::hypot(obj.pose.x-obj.home.x,obj.pose.y-obj.home.y)>.1)moved++;
    }
    assert(moved>=5);
    world.reset(false);
    for(int i=0;i<world.propCount;i++)assert(world.props[i].pose.x==world.props[i].home.x);
    double rearHit[4]={0,1,0,0};
    assert(crush({-2.2,0,.66},rearHit).x>-2.03);
    assert(crush({2.2,0,.66},rearHit).x==float(2.2));
    assert(check(wreckage(rearHit))>0);
    printf("Port: %zu patrons, %d fixtures and props, %d objects displaced, both driveways passed.\n",
        patrons().size(),world.propCount,moved);
    int near=check(solid)+check(light)+check(glasswork);
    Mesh buildings,beacons,windows;
    coast(buildings,beacons,windows);
    seaway(buildings,beacons,windows);
    for(int i=0;i<sailCount;i++){
        Mesh boat,glow,panes;
        sailboat(i,boat,glow,panes);
        check(boat);
        if(!glow.data.empty())check(glow);
        if(!panes.data.empty())check(panes);
    }
    int distant=check(buildings)+check(beacons)+check(windows);
    for(int i=0;i<gondolaCount;++i)for(int n=0;n<1320;n++){
        const auto delta=gondolaPivot(i,n*.1)-wheelHub();
        assert(std::abs(std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z)-wheelRadius)<.001);
    }
    Mesh trunks,fronds;
    auto streetMesh=street(false,false,&trunks,&fronds);
    printf("District: %d near, %d distant, %d roadway and %d palm triangles. Wheel orbit passed.\n",
           near,distant,check(streetMesh),check(trunks)+check(fronds));
    TouchDrive controls;
    CornerBrake brake;
    Finger f[5]{};
    Drive car;
    f[0]={.17,.72,true};f[1]={.83,.72,true};
    auto stepControl=[&](){
        auto input=controls.update(f,2.);
        car.update(brake.apply({input.steer,input.pedal},car.speed,step));
    };
    stepControl();
    f[1].y-=.14;
    for(int i=0;i<180;++i)stepControl();
    assert(car.gear>=2 && car.speed>18.);
    f[0].x-=.06;f[1].y+=.28;
    for(int i=0;i<36;++i)stepControl();
    assert(std::abs(car.slip)>.16 && car.handbrake<.15);
    f[0].down=f[1].down=false;
    for(int i=0;i<60;++i)stepControl();
    assert(std::abs(car.slip)<.065 && car.handbrake<.01);
    f[2]={.38,.1,true};
    assert(controls.update(f,2.).portrait && !controls.update(f,2.).portrait);
    puts("Passed joystick-to-drivetrain test and Street camera button debouncing.");
}

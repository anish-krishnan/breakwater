#include "Orbit.h"
#include "DrivingControls.h"
#include <cassert>
#include <cstdio>

using namespace bw;

static void mapping(){
    assert(wharfLength>776. && wharfLength<777.);
    for(double lane:{-2.4,0.,1.45,2.4}){
        for(int i=-10000;i<10000;i++){
            const double d=i*.163;
            const Pose p=wharfRoute(d,lane);
            assert(std::abs(std::remainder(wharfStation(p.x,p.y)-d,wharfLength))<1.e-8);
            assert(std::abs(wharfPath::offset(p.x,p.y)-lane)<1.e-8);
            const auto delta=physics::at(wharfRoute(d+.001,lane))-physics::at(p);
            assert(delta.dot(physics::heading(p))>.00074);
            assert(std::abs(delta.cross(physics::heading(p)))<1.e-7);
            assert(wharfClear(p.x,p.y,false));
        }
    }
    assert(wharfApproach(0.)==222.);
    assert(wharfApproach(224.)==0.);
    assert(wharfGround(40.,0.)==wharfGrade(40.,0.) && wharfGround(40.,-7.)==wharfGrade(40.,-7.)+.14);
    assert(wharfGround(-122.,wharfPath::track)==wharfGrade(-122.,wharfPath::track));
    assert(wharfGround(-122.,wharfPath::north(-122.)-.25)==wharfGrade(-122.,wharfPath::north(-122.)-.25)+.14);
    assert(wharfGround(-146.,50.)>.41 && wharfGround(0.,70.)>.25);
    assert(wharfGround(32.,105.)==wharfGrade(32.,105.) && wharfGround(32.,112.)==wharfGrade(32.,112.)+.14);
    // Beach east of Jones. Both lanes must remain between the
    // metered curb and the eastbound F-line tracks on the south side.
    for(double x:{-78.,61.}){
        assert(wharfCurb(x,97.95)>0. && wharfCurb(x,98.05)<0.);
        assert(wharfCurb(x,110.75)<0. && wharfCurb(x,110.85)>0.);
        assert(wharfGround(x,beachPath::rail)==wharfGrade(x,beachPath::rail));
        assert(beachPath::rail-.83>beachPath::transitEdge && beachPath::rail+.83<beachPath::south);
    }
    assert(!wharfClear(112.,113.) && !wharfClear(120.,111.5) && !wharfClear(129.,112.));
    for(double x=106.;x<134.;x+=.1)assert(wharfClear(x,114.35));
    // One projection must suffice even beside parked bumpers and poles.
    for(double x=-140.;x<=140.;x+=.2)for(double y:{97.3,97.8,98.2,111.5,111.8}){
        const auto q=wharfSurface({x,y});
        assert(wharfClear(q.x,q.y));
    }
    for(const auto& h:wharfHydrants){
        assert(!wharfClear(h.x,h.y));
        assert(wharfCurb(h.x,h.y)>.36);
    }
    assert(wharfClear(-8.86,71.) && !wharfClear(-9.52,71.));
    assert(wharfCurb(-28.,4.18)<0. && wharfCurb(28.,4.18)>0.);
    assert(!wharfClear(-44.,wharfPath::post(-44.)));
    assert(wharfClear(0.,52.) && !wharfClear(24.,52.));
    for(const auto& v:wharfParking){
        assert(!wharfClear(v.x,v.y));
        const auto p=wharfSurface({v.x,v.y});
        assert(wharfClear(p.x,p.y));
        const auto left=physics::heading(Pose{v.x,v.y,v.yaw}).right()*-2.21;
        assert(wharfClear(v.x+left.x,v.y+left.y));
    }
    // Surveyed sign replaces a palm inferred from the very same returns.
    // Test its physical location, not only the shared anchor constant.
    assert(!wharfClear(9.53,-10.69) && wharfClear(6.,-9.) && wharfClear(18.,-17.));
    for(int i=0;i<72;i++){
        const physics::XY unit{std::cos(i*pi/36.),std::sin(i*pi/36.)};
        const auto q=wharfSurface(wharfHelm::center+unit*.413);
        assert(wharfClear(q.x,q.y));
        assert(std::abs((q-wharfHelm::center).magnitude()-wharfHelm::clearance)<1.e-6);
    }
    for(int j=0;j<=40;j++){
        auto p=wharfBins[2]+(wharfBins[3]-wharfBins[2])*(j/40.);
        assert(!wharfClear(p.x,p.y));
        auto q=wharfSurface(p);
        assert(wharfClear(q.x,q.y));
    }
    assert(!wharfClear(wharfPath::platform,wharfPath::track));
    assert(wharfClear(wharfPath::platform,wharfPath::track,false));
    assert(!wharfClear(-149.6,80.) && wharfClear(-149.6,80.,false));
    assert(!wharfClear(44.,4.15) && !wharfClear(-122.,wharfPath::overhead(-122.)));
}

static void walk(){
    Drive d;
    d.wharf=true;d.reset();
    assert(d.car.x==86. && d.car.y==-1.45 && d.car.yaw==pi);
    OnFoot foot;
    assert(foot.toggle(d));
    assert(foot.canEnter(d) && foot.toggle(d));
    assert(foot.toggle(d));
    Orbit view;
    for(int i=0;i<620;++i){
        d.update({});
        foot.update(d,i<132?FootInput{1.,0.}:FootInput{0.,1.},step);
        const auto shot=view.walk(d,foot,step);
        assert(wharfClear(shot.eye.x,shot.eye.y));
        assert(wharfClear(foot.pose.x,foot.pose.y));
    }
    assert(foot.pose.y<-8. && std::abs(foot.floorZ-wharfGround(foot.pose.x,foot.pose.y))<.002);
    // Sweep the lagoon, Taylor connector, both sides of the streetcar
    // and the sliver of pavement immediately behind the crab wheel.
    for(physics::XY p: {physics::XY{-67.,-10.7},{0.,57.},{-149.,75.},{-149.,95.},{9.53,-12.28},{8.01,-10.69}}){
        foot.pose={p.x,p.y,0.};
        for(int i=0;i<180;++i){
            foot.pose.yaw=i*2.*pi/180.;
            const auto shot=view.walk(d,foot,step);
            assert(wharfClear(shot.eye.x,shot.eye.y));
        }
    }
    d.reset();
    assert(d.wharf && !d.parked && !d.demo);
    for(int i=0;i<1200;++i)d.update({0.,1.});
    assert(d.car.x>=-154. && d.car.x<=154.);
    d.reset(true);
    bool steered=false;
    for(int i=0;i<5000;i++){
        const auto prev=physics::at(d.car),other=physics::at(d.trafficPose(0));
        const double wheel=d.trafficWheel(0);
        d.update({});
        const double metres=(physics::at(d.car)-prev).magnitude();
        assert(std::abs(metres-d.speed*step)<2.e-6);
        const double distance=(physics::at(d.trafficPose(0))-other).magnitude();
        assert(std::abs(distance-(d.trafficWheel(0)-wheel)*d.tireRadius(1))<2.e-6);
        steered|=d.trafficSteer(0)<-.20;
        assert(wharfClear(d.car.x,d.car.y,false));
        for(int j=0;j<d.peopleCount();++j){
            const auto p=d.personPose(j);
            assert(wharfClear(p.x,p.y));
            assert(std::abs(d.personGround(j)-wharfGrade(p.x,p.y)-.14)<1.e-6);
        }
    }
    assert(steered);
    d.wharf=false;d.reset();
    assert(!d.wharf && d.car.x==route(0.).x);
}

static void traffic(){
    Drive d;
    d.wharf=true;d.reset();
    for(int i=0;i<60*110;i++){
        d.update({});
        for(int j=0;j<d.activeTraffic();++j){
            const auto p=d.trafficPose(j);
            assert(wharfClear(p.x,p.y));
            if(std::abs(p.x)<124. && p.y>98.){
                const auto& body=d.cars[j];
                const double half=std::abs(std::sin(p.yaw))*body.lengthRadius+std::abs(std::cos(p.yaw))*body.widthRadius;
                if(j==5)assert(p.y-half>beachPath::north && p.y+half<beachPath::parkingEdge);
                else assert(p.y-half>beachPath::parkingEdge && p.y+half<beachPath::transitEdge);
            }
            if(p.x<-140. && p.y>76. && p.y<94.)assert(p.x>-147.2);
        }
        for(int j=0;j<d.peopleCount();++j){
            const auto p=d.personPose(j);
            assert(wharfClear(p.x,p.y) && std::abs(d.personGround(j)-wharfGrade(p.x,p.y)-.14)<1.e-6);
            for(int k=0;k<j;++k){
                const auto gap=physics::at(d.personPose(k))-physics::at(p);
                assert(gap.dot(gap)>=.64*.64);
            }
        }
    }
    for(int j=0;j<d.activeTraffic();j++)assert(d.cars[j].lastHitTime<0.);
    assert(!d.hits && !d.personHits);
    std::printf("Wharf: %d cars and %d walkers, 110s without contacts or off-path pedestrians\n",
                d.activeTraffic(),d.peopleCount());
}

static void race(){
    Drive d;
    d.wharf=true;d.startRace();
    assert(d.race.lapLength()==wharfLength && d.race.position()==4);
    for(int i=0;i<60*120;++i)d.update({});
    for(int i=1;i<=3;++i){
        assert(d.race.stamp[i]>0. && d.cars[i-1].lastHitTime<0.);
        std::printf("Wharf rival %d in %.2fs\n",i,d.race.stamp[i]);
    }
    assert(d.race.stamp[1]>d.race.stamp[2] && d.race.stamp[1]>d.race.stamp[3]);
    // Taylor is open to ordinary driving. The event closes both entrances,
    // preventing a jump of half a lap when the nearest street changes.
    Drive::Body test{{0.,7.,turn},{0.,9.}};
    d.scenery(0,test,{0.,6.8,turn});
    assert(test.pose.y<6.);
    d.reset();
    test={{0.,7.,turn},{0.,9.}};
    d.scenery(0,test,{0.,6.8,turn});
    assert(test.pose.y==7.);
    d.startRace();
    for(double dist=-12.;dist<2.*wharfLength;dist+=.25){
        d.race.score(0,wharfRoute(dist,1.4),dist+13.);
        assert(!d.race.finished());
        assert(std::abs(d.race.distance[0]-dist)<.0001);
    }
    d.race.score(0,wharfRoute(2.*wharfLength+.1),1600.);
    assert(d.race.finished() && d.race.lap()==2);
    d.startRace();
    // Drive the same controls available to the player against the AI.
    CornerBrake brake;
    for(int n=0;n<60*115 && !d.race.finished();n++){
        const double s=wharfStation(d.car.x,d.car.y);
        const double room=std::max(0.,wharfApproach(s)-6.);
        const double target=std::min(31.,std::sqrt(81.+15.*room));
        const double look=limit(d.speed*.49,4.,10.);
        const auto aim=wharfRoute(s+look,d.race.distance[0]<115?1.52:0.);
        const double err=std::remainder(std::atan2(aim.y-d.car.y,aim.x-d.car.x)-d.car.yaw,2*pi);
        const double steer=std::atan2(2.*d.wheelbase*std::sin(err),look)/(.034+.54/(1.+d.speed*d.speed*.01));
        Input in{limit(steer*1.15,-1.,1.),limit((target-d.speed)*.8,-1.,1.)};
        d.update(brake.apply(in,d.speed,step));
    }
    assert(d.race.finished() && d.race.position()==1);
    std::printf("Wharf test driver wins in %.2fs\n",d.race.stamp[0]);
}

static void beachContacts(){
    // Include hard overlap cases at parked bumpers and the high boarding
    // pad. Resolving the same contact twice must not cause another jump.
    int samples=0;
    for(double inset:{0.,.66,.69,.71})for(int x=-1510;x<1510;x+=2)for(int y=960;y<1150;y+=2){
        const physics::XY p{.1*x,.1*y};
        const auto resolved=wharfSurface(p,inset);
        const auto repeated=wharfSurface(resolved,inset);
        assert((resolved-repeated).magnitude()<1.e-5);
        if(std::abs(p.x)<136. && p.y>=101.4 && p.y<=106.5)
            assert((p-resolved).magnitude()<1.e-5);
        ++samples;
    }
    std::printf("Beach Street %d stable contact projections across four clearances\n",samples);
}

int main(){
    mapping();
    beachContacts();
    walk();
    traffic();
    race();
}

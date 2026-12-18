// Included inside bw::Drive. Keep the physical and animated roots on the
// same trajectory even when several fixed steps occur in one render frame.
// On terminal approaches the route runs along Y at a fixed X instead.
struct Walk { double start,end,across,phase,speed; bool vertical; };
static constexpr int firstCounter=26,counterCount=6,replayWalkers=firstCounter+counterCount;
// Break up the promenade with quiet stretches between groups. Do not walk
// through the crossing or reverse direction in front of a shop entrance.
static constexpr Walk walks[]={
    {-18,11,7.32,19,1.34,false}, {15,56,7.32,60,1.21,false},
    {-18,18,-7.70,45,1.45,false}, {22,57,-7.70,12,1.34,false},
    {68,102,7.32,22,1.49,false}, {107,146,7.32,45,1.18,false},
    {69,103,-7.70,14,1.36,false}, {-19,55,-92.30,21,1.32,false},
    {69,143,-92.30,102,1.25,false}, {-17,1,-107.32,7,1.2,false},
    {29,89,-107.32,90,1.46,false}, {95,145,-107.32,23,1.26,false},
    // Companions walk abreast on the wide, shop-side pavement, a
    // quarter step apart. Different stride lengths keep the feet out
    // of sync. Their route clocks remain independent during a detour.
    {22,57,-8.56,11.73,1.34,false}, {-18,18,-8.57,45.24,1.45,false},
    // Approaching the first block, then along the two long shop fronts.
    {-29,-19.5,-7.70,5.2,1.21,false}, {-29,-19.5,-8.56,5.48,1.21,false},
    {-29,-20,7.32,13.4,1.47,false}, {15,56,6.49,59.67,1.21,false},
    {69,103,-8.56,14.29,1.36,false},
    {107,146,-7.70,61.,1.30,false}, {107,146,-8.56,61.27,1.30,false},
    {4,26,-107.32,8.1,1.53,false},
    // Ferry passengers follow the clear strip between palms and bollards.
    {-76,-24,-59.32,43.,1.44,true}, {-76,-24,179.32,69.,1.52,true},
    // Each customer approaches from the left of the register, each
    // server from the right. These aisles are beyond the promenade rail.
    // Keep clear of the stools, menu boards, fixed guests and foot rail.
    {35.02,37.94,15.05,1.1,1.18,false}, {38.16,40.93,17.42,1.1,1.25,false},
    {43.02,45.88,15.05,6.4,1.29,false}, {46.10,48.82,17.42,6.4,1.14,false},
    {123.78,126.98,15.05,10.7,1.20,false}, {127.20,129.67,17.42,10.7,1.32,false},
    // Ferry queues on the landward walks, and the second row of
    // passengers abreast on the outer boardwalk and inland high street.
    {-74,-27,-44.30,8.6,1.31,true}, {-74,-27,-43.47,8.87,1.31,true},
    {-74,-27,164.30,27.3,1.39,true}, {-74,-27,163.47,27.02,1.39,true},
    {68,102,6.49,21.74,1.49,false}, {107,146,6.49,45.28,1.18,false},
    {-19,55,-91.47,20.71,1.32,false}, {69,143,-91.47,102.26,1.25,false}
};
static constexpr int walkerTotal=2+sizeof(walks)/sizeof(walks[0]);
static constexpr int companion(int i){
    switch(i){
        case 4:return 15; case 15:return 4;
        case 5:return 14; case 14:return 5;
        case 3:return 19; case 19:return 3;
        case 8:return 20; case 20:return 8;
        case 16:return 17; case 17:return 16;
        case 21:return 22; case 22:return 21;
        case 32:return 33; case 33:return 32;
        case 34:return 35; case 35:return 34;
        case 6:return 36; case 36:return 6;
        case 7:return 37; case 37:return 7;
        case 9:return 38; case 38:return 9;
        case 10:return 39; case 39:return 10;
        default:return -1;
    }
}
static constexpr int personStyle(int i){return i<walkerTotal?i:i-walkerTotal+2;}
static bool verticalWalk(int i){return i<2 || (i<walkerTotal && walks[i-2].vertical);}

// Reverse over a short interval rather than flipping the entire skeleton
// in one frame. The crossing walkers still match Drive.h on the roadway.
static double walkPace(int i){return i<2?1.45:i>=walkerTotal?1.58:walks[i-2].speed;}
static double walkStride(int i){return 1.217+.32*(walkPace(i)-1.2)+.018*(i%3)-(i==14?.031:0.);}
static constexpr bool atCounter(int i){return i>=firstCounter && i<firstCounter+counterCount;}
struct CounterVisit {
    Pose pose;
    double phase,strideTime,standing;
    XY velocity;
};
// A paired timetable lets the customer and server finish a conversation
// together despite starting from different distances. Integrate a trapezoid
// in speed so feet stop cycling while waiting and never snap on a loop.
static CounterVisit counterVisit(int i,double seconds){
    const auto& w=walks[i-2];
    const bool server=i%2;
    const double period=13.8+.73*((i-firstCounter)/2);
    const double laps=std::floor((seconds+w.phase)/period);
    const double t=seconds+w.phase-period*laps;
    constexpr double ramp=.57;
    const double trip=(w.end-w.start)/w.speed+ramp;
    const bool outbound=t<7.8;
    const double u=limit(outbound?t-4.1:period-t,0.,trip);
    const double speed=std::min({1.,u/ramp,(trip-u)/ramp});
    const double q=std::min(u,trip-u);
    const double elapsed=q<ramp?.5*q*q/ramp:q-.5*ramp;
    const double travel=u<trip*.5?elapsed:trip-ramp-elapsed;
    const double stride=2.*(trip-ramp)*(laps+(outbound?0.:1.))+(outbound?travel:-travel);
    const double sign=server?1.:-1.,direction=outbound?sign:-sign;
    const double x=(server?w.start:w.end)+sign*w.speed*travel;
    const double yaw=-sign*turn+turn*(outbound?1.:-1.)*speed*speed*(3.-2.*speed);
    return {{x,w.across,yaw},t,stride,1.-speed,{direction*speed*w.speed,0.}};
}
// Short promenades stay on their side of the intersections. Paired
// walkers use a second track and retain the same phase when they turn.
struct WharfWalk { double start,end,y,phase; bool vertical; };
static constexpr WharfWalk wharfWalks[]={
    { 71, 92,-10.35,15,false}, { 80,111, 5.71, 8,false}, { 68, 79, 5.71, 9,false}, { 18, 49,-8.96,38,false},
    {12,45,153.57,17,true}, { 40, 67, 5.55,11,false}, { 16, 38, 6.12,19,false}, { 96,124,-9.47,34,false},
    {-77,-54, 5.82, 6,false}, {-40,-14,-7.84,35,false}, { 55, 69,-9.285,17,false}, {-133,-98,5.68,28,false},
    { 14, 31,-13.97,21,false}, {11,79,-6.91,54,true}, { 40,67, 6.39,11.25,false}, {-91,-54,-8.97,17.25,false},
    { 72, 92,-9.44, 7,false}, { 72, 92,-8.58, 7.3,false}, {-44,-15, 5.72,11,false}, { 18, 49,-9.77,38.1,false},
    {-77,-54, 6.69,6.18,false}, {-129,-94,-8.99,29,false}, {43,79,139.04,29.25,true}, {48,77,6.94,42,true},
    { 11, 37,-10.69,14,false}, {-132,-99, 112.74,21,false}, {18,54,96.805,4,false}, {13,38,7.53,12,true},
    {39,104,112.41,49,false}, { 12, 34,-15.69,21,false}, { 70,95, 4.96,35,false}, {12,85,-153.34,18,true},
    {-99,-80, 6.61,19,false}, {-99,-80, 5.75,19.2,false}, {-114,-78, 96.823,45,false}, {-114,-78, 96.073,45.2,false},
    { 16, 38, 5.46,19.27,false}, {96,124,-8.59,34.2,false}, {-40,-14,-7.04,35.18,false}, {55,69,-8.48,17.24,false}
};
static_assert(sizeof(wharfWalks)/sizeof(wharfWalks[0])==walkerTotal);
static Pose walkRoute(int style,double time,bool onWharf=false){
    if(!onWharf && atCounter(style))return counterVisit(style,time).pose;
    const auto& w=walks[style<2?0:style-2];
    const double speed=walkPace(style);
    const auto& local=wharfWalks[onWharf?style:0];
    const double span=onWharf?local.end-local.start:style<2?26.:w.end-w.start;
    const double t=(onWharf?local.phase:style<2?17.*style:w.phase)+time*speed;
    const double half=std::floor(t/span),u=t-span*half;
    const bool back=std::fmod(half,2.)!=0;
    const double d=back?span-u:u;
    const double r=.91, end=std::min(d,span-d);
    const double f=limit(end/r,0.,1.);
    const double offset=(d<span*.5?1.:-1.)*r*(1.-f)*(1.-f)*.5;
    const double t0=.5-.5*f;
    const double angle=pi*(back?1.:0.)+(back?-1.:1.)*pi*t0*t0*(3.-2.*t0);
    if(onWharf){
        const double at=local.start+d+offset;
        return local.vertical?Pose{local.y,at,angle+turn}:Pose{at,local.y,angle};
    }
    if(style<2)return {61.+style*2.,-17.+d+offset,angle+turn};
    const double station=w.start+d+offset;
    return w.vertical?Pose{w.across,station,angle+turn}:Pose{station,w.across,angle};
}


// "walkers" supplies optional stationary test markers in the lightweight
// simulation. The full scene uses the same analytical routes as the renderer.
bool crowdEnabled=false;
int personHits=0;
double personImpact=0;
struct Pedestrian {
    Pose pose{};
    XY velocity{},evade{},focus{},release{};
    double pathTime=0,strideTime=0;
    double alarm=0,attention=0,turnHead=0,brace=0,fall=0;
    double down=0,dodge=0,watch=0,contact=0;
    double conversation=0,standing=0,shaken=0;
    int lastBody=-1;
    bool active=false;
};
static constexpr int maxPeople=walkerTotal+trafficCount;
Pedestrian people[maxPeople]{};
int formerDrivers=0;
Pose refuge[trafficCount]{};
// A disturbance has a short lifetime, even if the player immediately drives away.
XY incident{};
double incidentTime=-100., greetingTime=-100.;
int greetedGuest=-1;

void disturbance(XY point){
    incident=point;
    incidentTime=time;
    for(auto& person:people){
        if(!person.active)continue;
        const auto delta=physics::at(person.pose)-point;
        if(delta.dot(delta)>81.)continue;
        person.focus=point;
        person.watch=1.55;
        person.conversation=0.;
        person.alarm=std::max(person.alarm,.68-.05*delta.magnitude());
    }
}
// A displaced motorist starts on the vacated door side and retreats
// toward the pavement. Keep the same body for subsequent encounters.
void leaveVehicle(Pose door){
    if(!crowdEnabled || formerDrivers>=trafficCount)return;
    auto& p=people[walkerTotal+formerDrivers];
    const XY here=physics::at(door),away=here-physics::at(car);
    XY normal=wharf?wharfPath::normal(here):physics::normal(here);
    if(normal.dot(away)<0.)normal=normal*-1.;
    const XY goal=wharf?wharfSurface(here+normal*4.65):here+normal*(7.36-lateral(here.x,here.y)*normal.dot(physics::normal(here)));
    refuge[formerDrivers++]={goal.x,goal.y,std::atan2(-normal.y,-normal.x)};
    p.pose={here.x,here.y,std::atan2(-away.y,-away.x)};
    p.active=true;
    p.alarm=1.;p.watch=2.3;p.shaken=6.;
    p.focus=physics::at(car);
    p.evade=away*(1./std::max(.1,away.magnitude()));
    p.dodge=.29;
}
int peopleCount()const{
    if(!crowdEnabled)return 2+std::min(14,walkerCount);
    return fullDistrict()?walkerTotal+formerDrivers:replayWalkers;
}
Pose personRoute(int i,double t)const{
    if(wharf)return i>=walkerTotal?refuge[i-walkerTotal]:walkRoute(i,t,true);
    // Close the crosswalk for the event. Keep its two walkers on the plaza.
    if(race.active && i<2)return walkRoute(i,std::min(t,4.)-17.*i/walkPace(i));
    return i>=walkerTotal?refuge[i-walkerTotal]:i<2 || crowdEnabled?walkRoute(i,t):walkers[i-2];
}
Pose personPose(int i)const{
    return people[i].active?people[i].pose:personRoute(i,time);
}
XY personVelocity(int i)const{
    if(people[i].active)return people[i].velocity;
    return (physics::at(personRoute(i,time+step))-physics::at(personRoute(i,time)))*(1./step);
}
double personGround(int i)const{
    if(wharf){
        const auto p=personPose(i);
        return wharfGround(p.x,p.y);
    }
    if(atCounter(i))return .115;
    const auto p=personPose(i);
    const double u=limit((std::abs(lateral(p.x,p.y))-5.59)/.65,0.,1.);
    if(p.y<-105 && driveway(p.x))return groundHeight(p.x,p.y);
    return .027+.093*u*u*(3.-2.*u);
}
// Predict closest approach in the plane of the oncoming car. A closing car
// draws a glance before it warrants a flinch. Retain a chosen escape flank
// across frames to avoid shuffling left and right at the centreline.
void noticeTraffic(Pedestrian& p,int i,const Body& player){
    const auto pos=physics::at(p.pose);
    double priority=0.;
    auto look=[&](XY at,double level){
        if(level<=priority)return;
        priority=level;
        p.focus=at;
        p.watch=.75+.11*(i%5);
        p.alarm=std::max(p.alarm,level);
    };
    if(impact>.1 && impactSpeed>1.8){
        const auto at=physics::at(impactPoint);
        look(at,limit((16.-(at-pos).magnitude())*.1,0.,.85));
    }
    for(const auto& other:people)if(other.contact>.35 && &other!=&p){
        const auto at=physics::at(other.pose);
        look(at,limit((13.-(at-pos).magnitude())*.13,0.,.88));
    }
    for(int j=0;j<=activeTraffic();++j){
        const auto& a=j?cars[j-1]:player;
        const auto at=physics::at(a.pose),d=pos-at;
        if(d.dot(d)>56.*56.)continue;
        if(a.velocity.dot(a.velocity)<.16)continue;
        const XY rel=a.velocity-p.velocity;
        const double v2=rel.dot(rel);
        if(v2<.25 || d.dot(rel)<=0.)continue;
        const double v=std::sqrt(v2);
        const XY axis=physics::heading(a.pose),direction=rel*(1./v);
        const double extent=a.lengthRadius*std::abs(axis.dot(direction))+a.widthRadius*std::abs(axis.cross(direction));
        const double edge=a.widthRadius*std::abs(axis.dot(direction))+a.lengthRadius*std::abs(axis.cross(direction));
        const double along=d.dot(direction),flank=d.dot(direction.right());
        const double eta=(along-extent)/v;
        const double miss=std::abs(flank)-edge;
        if(eta>1.18 || miss>1.8)continue;
        const double urgency=limit((1.18-eta)*1.22,0.,1.)*limit((1.8-miss)*.74,0.,1.);
        look(at,urgency);
        if(p.down>0 || eta>.63+.04*(i%4) || miss>.55 || urgency<.36)continue;
        if(p.dodge<=0){
            const double sign=std::abs(flank)<.08?(i%2?1.:-1.):(flank>0?1.:-1.);
            p.evade=direction.right()*sign;
            // At the kerb choose an escape along the path if the rail
            // leaves too little space to clear the car sideways.
            const XY ahead=pos+p.evade*1.15;
            if(wharf?!wharfClear(ahead.x,ahead.y):std::abs(lateral(ahead.x,ahead.y))>8.82 && std::abs(lateral(pos.x,pos.y))<9.)
                p.evade=direction.right()*(-sign);
        }
        p.dodge=.31;
    }
}

static XY bounded(XY v,double size){
    return v.dot(v)>size*size?v*(size/v.magnitude()):v;
}
// A parked vehicle should divert the path itself. Repeated evasive steps
// would otherwise pull the walker back toward the same blocked waypoint.
// Express the obstruction in route space so the chosen side stays stable
// even when the walker reverses at the end of their promenade section.
XY passingOffset(int i,Pose path,const Body& player)const{
    if(!crowdEnabled && i>=2)return {};
    const bool northSouth=wharf?(i<walkerTotal && wharfWalks[i].vertical):verticalWalk(i);
    const XY along=northSouth?XY{0.,1.}:XY{1.,0.},across=along.right();
    const XY origin=physics::at(path);
    XY detour{};
    for(int j=0;j<=activeTraffic();++j){
        const auto& a=j?cars[j-1]:player;
        const XY d=physics::at(a.pose)-origin;
        if(d.dot(d)>30. || a.velocity.dot(a.velocity)>=.16)continue;
        const XY f=physics::heading(a.pose);
        const double frontExtent=a.lengthRadius*std::abs(along.dot(f))+a.widthRadius*std::abs(across.dot(f));
        const double gap=std::abs(d.dot(along))-frontExtent;
        if(gap>2.32)continue;
        const double width=a.lengthRadius*std::abs(across.dot(f))+a.widthRadius*std::abs(along.dot(f));
        const double lateralGap=d.dot(across),clearance=width+.43;
        if(std::abs(lateralGap)>=clearance)continue;
        const double a0=lateralGap-clearance,a1=lateralGap+clearance;
        auto score=[&](double offset){
            const auto pos=origin+across*offset;
            const double edge=lateral(pos.x,pos.y);
            // After a fall the old route can be on the far side of the
            // car. Prefer an exit reachable from the actual landing point.
            const double current=(physics::at(people[i].pose)-origin).dot(across);
            double cost=std::abs(offset-current)+.12*std::abs(offset);
            if((current-lateralGap)*(offset-lateralGap)<0 && std::abs(current-lateralGap)>width)
                cost+=2.*width;
            if(wharf)return cost+(!wharfClear(pos.x,pos.y)?9.:wharfCurb(pos.x,pos.y)<.2?1.35:0.);
            if(i>=2 && std::abs(edge)<6.12)cost+=1.35;
            if(std::abs(edge)>8.77 && !(i<2 && edge<0))cost+=9.;
            return cost;
        };
        const double diversion=score(a0)<score(a1)?a0:a1;
        const double u=limit((2.32-gap)/1.92,0.,1.);
        const double eased=diversion*u*u*(3.-2.*u);
        if(std::abs(eased)>detour.magnitude())detour=across*eased;
    }
    // Yield to the driver on foot before the two capsules meet. Choose
    // the nearest passing side with space out to the edge of the encounter.
    // The local route axis stays fixed when either walker turns round.
    if(wharf && parked && i<walkerTotal && people[i].conversation<=0.){
        const XY delta=physics::at(driver)-origin;
        const double gap=std::abs(delta.dot(along)),lateralGap=delta.dot(across);
        if(gap<3.4 && std::abs(lateralGap)<.817){
            const double current=(physics::at(people[i].pose)-origin).dot(across);
            auto score=[&](double offset){
                const XY mid=origin+across*offset;
                double cost=std::abs(offset-current)+.32*std::abs(offset);
                for(double d:{-.713,0.,.713}){
                    const XY q=mid+along*d;
                    if(!wharfClear(q.x,q.y))cost+=1.1;
                    if(wharfCurb(q.x,q.y)<.2)cost+=1.5;
                }
                if(std::abs(current)>.22 && offset*current<0.)cost+=1.9;
                return cost;
            };
            const double l=lateralGap-.825,r=lateralGap+.825;
            const double diversion=score(l)<score(r)?l:r;
            const double t=limit((3.4-gap)/2.25,0.,1.);
            const double stepAside=diversion*t*t*(3.-2.*t);
            if(std::abs(stepAside)>detour.magnitude())detour=across*stepAside;
        }
    }
    // When both companions sidestep the driver toward the same edge
    // of the pavement, preserve their order on the two walking tracks.
    // The second follows the first, leaving shoulder space. Skip partners
    // on unrelated routes and don't push anybody into the traffic lane.
    const int buddy=companion(i);
    if(wharf && parked && origin.y<wharfPath::north(origin.x) && i<walkerTotal && buddy>=0 && buddy<i &&
       people[buddy].active && !people[i].conversation && !people[i].down &&
       wharfWalks[i].vertical==wharfWalks[buddy].vertical){
        const auto partner=physics::at(people[buddy].pose);
        const auto adjacent=partner-origin;
        const double spacing=wharfWalks[i].y-wharfWalks[buddy].y;
        if(std::abs(spacing)<1.55 && std::abs(adjacent.dot(along))<1.5){
            const double sign=std::copysign(1.,northSouth?-spacing:spacing);
            const double desired=adjacent.dot(across)+sign*.761;
            const auto spot=origin+across*desired;
            if((desired-detour.dot(across))*sign>0. && std::abs(desired)<2.26 &&
               wharfClear(spot.x,spot.y) && wharfCurb(spot.x,spot.y)>.12)
                detour=across*desired;
        }
    }
    // A stopped car can divert one pedestrian onto the other half of
    // the crossing. The walker with a free lane makes room in advance.
    if(!wharf && i<2 && !detour.x && people[1-i].active){
        const auto& other=people[1-i];
        const double sign=i?1.:-1.;
        const double gap=sign*(path.x-other.pose.x);
        const double distance=std::abs(path.y-other.pose.y);
        if(gap<.82 && gap>-.3 && distance<2.5 && !other.fall){
            const double u=limit((2.5-distance)/1.78,0.,1.);
            detour.x=sign*(.82-gap)*u*u*(3.-2.*u);
        }
    }
    return detour;
}
void advancePerson(Pedestrian& p,int i,const Body& player){
    const auto pos=physics::at(p.pose);
    const auto path=personRoute(i,p.pathTime);
    const XY detour=passingOffset(i,path,player);
    const XY offset=physics::at(path)+detour-pos;
    const bool onRoute=p.strideTime==p.pathTime && detour.dot(detour)==0.;
    const double pace=walkPace(i);
    p.fall=limit(p.fall+(p.down>0.?2.45:-.93)*step,0.,1.);
    p.brace+=limit(p.alarm-p.brace,-step*2.4,step*6.2);
    const bool down=p.fall>0.;
    const bool escaping=p.dodge>0;
    if(escaping || down || !parked || (physics::at(driver)-pos).magnitude()>3.65)p.conversation=0.;
    const bool chatting=p.conversation>0.;
    if(chatting){p.focus=physics::at(driver);p.watch=.46;}
    // Solo passengers stop to look towards the water. Pause the route
    // clock too, so leaving the rail never requires a catch-up sprint.
    // Greetings, hazards and blocked pavement take precedence.
    bool watching=false;
    if(i>=16 && i<walkerTotal && companion(i)<0 && !chatting &&
       !down && !escaping && !p.alarm && !p.shaken && !p.brace && offset.dot(offset)<.032){
        const double period=16.4+1.7*(i%5);
        const double phase=std::fmod(time+i*4.123,period);
        if(phase<2.3+.28*(i%4)){
            watching=true;
            p.focus=pos+(wharf?XY{0.,-1.}:physics::normal(pos))*9.+physics::heading(path)*2.;
            p.watch=.19;
        }
    }
    const bool resting=chatting || watching || (i>=walkerTotal && offset.dot(offset)<.018 && !escaping);
    p.standing+=limit((resting && !down?1.:0.)-p.standing,-step*5.,step*4.);
    const bool delayed=resting || down || escaping || offset.dot(offset)>.16;
    if(!delayed){
        double rate=1.;
        const int partner=companion(i);
        if(crowdEnabled && partner>=0 && people[partner].active && !p.alarm){
            // Match the other walker's progress after a stop. Ignore one
            // simulation tick of lead from the sequential update order.
            const double lag=people[partner].pathTime-p.pathTime;
            if(std::abs(lag)>step*1.1)rate+=limit(lag*.36,-.25,.16);
        }
        p.pathTime+=step*rate;
    }
    const Pose next=personRoute(i,p.pathTime);
    const XY goal=physics::at(next)+detour-pos;
    if(down){
        // Ground friction arrests the slide. Hold until the car clears.
        p.velocity=p.velocity-bounded(p.velocity,step*(4.8+3.*p.fall));
    }else if(resting){
        p.velocity=p.velocity-bounded(p.velocity,step*10.);
    }else{
        const XY target=escaping?p.evade*(2.75+.18*(i%4)):bounded(goal*(1./step),pace+.6);
        p.velocity=p.velocity+bounded(target-p.velocity,(escaping?12.:7.)*step);
        if(!escaping && goal.magnitude()<pace*step*1.3)p.velocity=goal*(1./step);
    }
    physics::translate(p.pose,p.velocity*step);
    const double speedNow=p.velocity.magnitude();
    // Keep the planted body facing the vehicle while rising. Nearby
    // traffic can draw the eyes without swivelling the seated hips.
    const XY facing=p.lastBody<0?p.focus:physics::at(p.lastBody?cars[p.lastBody-1].pose:player.pose);
    const double turnTo=chatting?std::atan2(p.focus.y-pos.y,p.focus.x-pos.x):down?std::atan2(facing.y-pos.y,facing.x-pos.x):
        ((delayed || detour.dot(detour)>.0001) && speedNow>.35?std::atan2(p.velocity.y,p.velocity.x):next.yaw);
    const double turnRate=down?(p.down>0.?8.4*(1.-p.fall):0.):6.5;
    p.pose.yaw+=limit(std::remainder(turnTo-p.pose.yaw,2.*pi),-turnRate*step,turnRate*step);
    if(!down){
        if(!delayed && onRoute && offset.dot(offset)<.0001)
            p.strideTime=p.pathTime;
        else p.strideTime+=step*limit(speedNow/pace,0.,1.95);
        // Ease the step phase back onto the authored path after a detour.
        // Ordinary walking always uses the original world-space foot lock.
        if(!delayed && offset.dot(offset)<.0001){
            const double period=walkStride(i)/pace;
            const double error=std::remainder(p.pathTime-p.strideTime,period);
            p.strideTime+=limit(error,-step*.22,step*.22);
            if(std::abs(error)<.004)p.strideTime=p.pathTime;
        }
    }
    p.attention+=limit((p.watch>0.?1.:0.)-p.attention,-step*2.1,step*5.2);
    const double bearing=std::atan2(p.focus.y-pos.y,p.focus.x-pos.x);
    const double aim=limit(std::remainder(bearing-p.pose.yaw,2.*pi),-1.29,1.29)*p.attention;
    p.turnHead+=limit(aim-p.turnHead,-step*4.,step*4.);
}

// Sweep the ankle/hip column against the inset rectangle and its rounded
// bumper ends. Subdivide relative motion only when a car is nearby. The
// contact normal is established on entry so a one-frame crossing at speed
// cannot be mistaken for contact with the far flank of the vehicle.
void personCar(Pedestrian& p,int i,XY start,Body& a,Pose before,int index){
    const auto end=physics::at(p.pose),center=physics::at(a.pose);
    const XY from=start-physics::at(before),to=end-center;
    if(to.dot(to)>25. && from.dot(from)>25.)return;
    constexpr double corner=.19,column=.255;
    const double l=a.lengthRadius-corner,w=a.widthRadius-corner;
    const double yawChange=std::remainder(a.pose.yaw-before.yaw,2.*pi);
    const int samples=int(limit(std::ceil(((to-from).magnitude()+2.4*std::abs(yawChange))/.13),1.,24.));
    for(int s=1;s<=samples;++s){
        const double fraction=double(s)/samples;
        const XY d=from+(to-from)*fraction;
        const XY f=physics::heading({0,0,before.yaw+yawChange*fraction}),r=f.right();
        const double x=d.dot(f),y=d.dot(r);
        const XY arm=f*limit(x,-l,l)+r*limit(y,-w,w);
        const XY out=d-arm;
        if(out.dot(out)>=(column+corner)*(column+corner))continue;
        const double range=out.magnitude();
        XY n=range>.0001?out*(1./range):r*(y>0?1.:-1.);
        const double speedIn=(a.velocity+arm.right()*a.spin-p.velocity).dot(n);
        const bool frontContact=std::abs(n.dot(f))>.6;
        // Resolve tangentially toward the nearest free flank. Release
        // once past the rounded bumper, even for a centred impact.
        const XY tangent=frontContact?r:f;
        const double flank=d.dot(tangent);
        XY escape=tangent*(std::abs(flank)<.025?(i%2?1.:-1.):(flank>0?1.:-1.));
        const auto clearance=end+escape*.95;
        if(wharf?!wharfClear(clearance.x,clearance.y):std::abs(lateral(clearance.x,clearance.y))>8.8 && std::abs(lateral(end.x,end.y))<8.9)
            escape=escape*(-1.);
        const double depth=column+corner-(to-arm).dot(n);
        if(depth>0.){
            const double push=speedIn>3.6 || p.fall>0.?0.:step*1.1;
            physics::translate(p.pose,n*depth+escape*push);
        }
        const double incoming=(a.velocity+arm.right()*a.spin).dot(n);
        if(speedIn>.25 && incoming>.35 && (p.contact<=0 || p.lastBody!=index)){
            // Inelastic normal impulse shared with the vehicle, including
            // off-axis torque. Limit slide energy after the initial blow.
            const double weight=64.+3.*(i%6);
            const double lever=arm.cross(n);
            const double j=std::min(12.,speedIn)/(1./weight+1./mass+lever*lever/inertia);
            a.velocity=a.velocity-n*(j/mass);
            a.spin-=lever*j/inertia;
            p.release=escape;
            p.velocity=bounded(p.velocity+n*(j/weight)+escape*limit(speedIn*.26,0.,3.8),7.2);
            p.contact=.72;
            p.lastBody=index;
            p.brace=std::max(p.brace,.5);
            if(speedIn>3.6)p.down=1.45+limit((speedIn-3.6)*.095,0.,1.25);
            if(index==0){
                ++personHits;
                personImpact=limit(speedIn*.11,.12,1.);
            }else a.brakeHold=std::max(a.brakeHold,1.2);
        }
        // Sustained bumper pressure counts once. Require a short gap
        // before this body can deliver a new impulse to the same walker.
        if(p.lastBody==index && p.contact>0)p.contact=std::max(.18,p.contact);
        p.watch=1.5;
        p.focus=center;
        p.alarm=1.;
        p.evade=escape;
        p.dodge=.38;
        if(p.fall>.4)p.down=std::max(p.down,.4);
        return;
    }
}
// A seated body takes more horizontal space than an upright walker.
// Sweep a short chain of discs from the shoulder to the toes. Move the
// hips with the whole chain, without applying a second bumper impulse.
// Once the legs extend, the heel must stay outside the chassis even if
// the driver brakes to a stop directly alongside the walker.
void clearLimbs(Pedestrian& p,const Body& a,int id){
    const auto center=physics::at(a.pose);
    const XY d=physics::at(p.pose)-center;
    if(d.dot(d)>16.)return;
    const double folded=p.fall*p.fall*(3.-2.*p.fall);
    const XY along=physics::heading(p.pose);
    const XY f=physics::heading(a.pose),r=f.right();
    const double l=a.lengthRadius,w=a.widthRadius;
    double slide=0.;
    auto separate=[&](double distance,double span){
        const XY point=physics::at(p.pose)-center+along*distance;
        const double x=point.dot(f),y=point.dot(r);
        const double dx=l-std::abs(x),dy=w-std::abs(y);
        if(dx<=-span || dy<=-span)return;
        const XY n=dx<dy?f*(x<0?-1.:1.):r*(y<0?-1.:1.);
        physics::translate(p.pose,n*(std::min(dx,dy)+span));
        slide=std::max(slide,a.velocity.dot(n));
    };
    separate(-.37*folded,.22);
    separate(.26*folded,.235);
    separate(.47*folded,.24);
    separate(.27+.405*folded,.265);
    if(slide>.1 && id==p.lastBody){
        p.contact=std::max(.18,p.contact);
        physics::translate(p.pose,p.release*(step*limit(slide*.54,0.,6.5)));
    }
}
// Keep a diversion out of the street furniture. Loose objects can also
// startle somebody after the initiating car has passed.
void personScenery(Pedestrian& p,int i){
    for(int j=0;j<propCount;++j){
        const auto& o=props[j];
        const XY delta=physics::at(p.pose)-physics::at(o.pose);
        const double clearance=o.clearance()+.24;
        const double d2=delta.dot(delta);
        if(d2>=clearance*clearance)continue;
        const double distance=std::sqrt(d2);
        const auto normal=distance>.001?delta*(1./distance):XY{0.,1.};
        physics::translate(p.pose,normal*(clearance-distance));
        const double approach=normal.dot(p.velocity);
        if(approach<0)p.velocity=p.velocity-normal*approach;
        if(normal.dot({o.vx,o.vy})>1.){
            p.focus=physics::at(o.pose);
            p.watch=1.;p.alarm=.91;
            p.evade=normal;
            p.dodge=.25;
        }
    }
    if(wharf){
        const XY q=wharfSurface(physics::at(p.pose),0.,false,!race.active && !demo);
        p.pose.x=q.x;p.pose.y=q.y;
        return;
    }
    // The marked crossing continues past the inner kerb into the plaza.
    // The repair yard has two openings through the perimeter railing.
    const double edge=lateral(p.pose.x,p.pose.y);
    const bool plaza=i<2 && edge<0;
    const bool yard=gravel(p.pose.x,p.pose.y) || (driveway(p.pose.x) && p.pose.y<-107.);
    if(!plaza && !yard && std::abs(edge)>8.81)physics::translate(p.pose,
        physics::normal(physics::at(p.pose))*(limit(edge,-8.81,8.81)-edge));
}
void updatePeople(Body& player,Pose before,const Pose* previous){
    personImpact=std::max(0.,personImpact-step*2.25);
    for(int i=0;i<peopleCount();++i){
        auto& p=people[i];
        // The terrace is on the far side of the railing. Keep the actual
        // walkway collision solver from clamping these people into the road.
        if(!wharf && atCounter(i)){
            const auto visit=counterVisit(i,time);
            p.active=true;
            p.pathTime=time;p.strideTime=visit.strideTime;
            p.pose=visit.pose;p.velocity=visit.velocity;
            p.standing=p.attention=visit.standing;
            continue;
        }
        if(!p.active){
            p.active=true;
            p.pathTime=p.strideTime=time-step;
            p.pose=personRoute(i,p.pathTime);
            p.velocity=(physics::at(personRoute(i,time))-physics::at(p.pose))*(1./step);
        }
        for(double* timer:{&p.down,&p.dodge,&p.watch,&p.contact,&p.alarm,&p.conversation,&p.shaken})*timer=std::max(0.,*timer-step);
        const auto start=physics::at(p.pose);
        noticeTraffic(p,i,player);
        advancePerson(p,i,player);
        personCar(p,i,start,player,before,0);
        for(int k=0;k<activeTraffic();++k)personCar(p,i,start,cars[k],previous[k],k+1);
        if(p.contact>0. || p.fall>0.){
            clearLimbs(p,player,0);
            for(int j=0;j<activeTraffic();j++)clearLimbs(p,cars[j],j+1);
        }
        personScenery(p,i);
    }
}

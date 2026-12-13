// Included inside bw::Drive. Keep the physical and animated roots on the
// same trajectory even when several fixed steps occur in one render frame.
struct Walk { double x0,x1,y,phase,speed; };
// Break up the promenade with quiet stretches between groups. Do not walk
// through the crossing or reverse direction in front of a shop entrance.
static constexpr Walk walks[]={
    {-18,11,7.32,19,1.34}, {15,56,7.32,60,1.21},
    {-18,18,-7.70,45,1.45}, {22,57,-7.70,12,1.34},
    {68,102,7.32,22,1.49}, {107,146,7.32,45,1.18},
    {69,103,-7.70,14,1.36}, {-19,55,-92.30,21,1.32},
    {69,143,-92.30,102,1.25}, {-17,1,-107.32,7,1.2},
    {29,89,-107.32,90,1.46}, {95,145,-107.32,23,1.26},
    // Companions walk abreast on the wide, shop-side pavement, a
    // quarter step apart. Different stride lengths keep the feet out
    // of sync. Their route clocks remain independent during a detour.
    {22,57,-8.56,11.73,1.34}, {-18,18,-8.57,45.24,1.45}
};
static constexpr int companion(int i){
    return i==4?15:i==15?4:i==5?14:i==14?5:-1;
}

// Reverse over a short interval rather than flipping the entire skeleton
// in one frame. The crossing walkers still match Drive.h on the roadway.
static double walkPace(int i){return i<2?1.45:i>=16?1.58:walks[i-2].speed;}
static double walkStride(int i){return 1.217+.32*(walkPace(i)-1.2)+.018*(i%3)-(i==14?.031:0.);}
static Pose walkRoute(int style,double time){
    const auto& w=walks[style<2?0:style-2];
    const double speed=walkPace(style);
    const double span=style<2?26.:w.x1-w.x0;
    const double t=(style<2?17.*style:w.phase)+time*speed;
    const double half=std::floor(t/span),u=t-span*half;
    const bool back=std::fmod(half,2.)!=0;
    const double d=back?span-u:u;
    const double r=.91, end=std::min(d,span-d);
    const double f=limit(end/r,0.,1.);
    const double offset=(d<span*.5?1.:-1.)*r*(1.-f)*(1.-f)*.5;
    const double t0=.5-.5*f;
    const double angle=pi*(back?1.:0.)+(back?-1.:1.)*pi*t0*t0*(3.-2.*t0);
    return style<2?Pose{61.+style*2.,-17.+d+offset,angle+turn}:
                   Pose{w.x0+d+offset,w.y,angle};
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
    double conversation=0,standing=0,recoil=0,shaken=0;
    int lastBody=-1;
    bool active=false;
};
static constexpr int maxPeople=22;
Pedestrian people[maxPeople]{};
int formerDrivers=0;
Pose refuge[6]{};
// A disturbance has a short lifetime, even if the player immediately drives away.
XY incident{};
double incidentTime=-100., greetingTime=-100.;
int struckGuest=-1,greetedGuest=-1;

void disturbance(XY point,int guest=-1){
    incident=point;
    incidentTime=time;
    struckGuest=guest;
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
    if(!crowdEnabled || formerDrivers>=6)return;
    auto& p=people[16+formerDrivers];
    const XY here=physics::at(door),away=here-physics::at(car);
    XY normal=physics::normal(here);
    if(normal.dot(away)<0.)normal=normal*-1.;
    const XY goal=here+normal*(7.36-lateral(here.x,here.y)*normal.dot(physics::normal(here)));
    refuge[formerDrivers++]={goal.x,goal.y,std::atan2(-normal.y,-normal.x)};
    p.pose={here.x,here.y,std::atan2(-away.y,-away.x)};
    p.active=true;
    p.alarm=1.;p.watch=2.3;p.shaken=6.;
    p.focus=physics::at(car);
    p.evade=away*(1./std::max(.1,away.magnitude()));
    p.dodge=.29;
}
int peopleCount()const{return crowdEnabled?16+formerDrivers:2+std::min(14,walkerCount);}
Pose personRoute(int i,double t)const{return i>=16?refuge[i-16]:i<2 || crowdEnabled?walkRoute(i,t):walkers[i-2];}
Pose personPose(int i)const{
    return people[i].active?people[i].pose:personRoute(i,time);
}
XY personVelocity(int i)const{
    if(people[i].active)return people[i].velocity;
    return (physics::at(personRoute(i,time+step))-physics::at(personRoute(i,time)))*(1./step);
}
double personGround(int i)const{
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
    for(int j=0;j<7;++j){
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
            if(std::abs(lateral(ahead.x,ahead.y))>8.82 && std::abs(lateral(pos.x,pos.y))<9.)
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
    const XY along=i<2?XY{0.,1.}:XY{1.,0.},across=along.right();
    const XY origin=physics::at(path);
    XY detour{};
    for(int j=0;j<7;++j){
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
            if(i>=2 && std::abs(edge)<6.12)cost+=1.35;
            if(std::abs(edge)>8.77 && !(i<2 && edge<0))cost+=9.;
            return cost;
        };
        const double diversion=score(a0)<score(a1)?a0:a1;
        const double u=limit((2.32-gap)/1.92,0.,1.);
        const double eased=diversion*u*u*(3.-2.*u);
        if(std::abs(eased)>detour.magnitude())detour=across*eased;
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
    const bool resting=chatting || (i>=16 && offset.dot(offset)<.018 && !escaping);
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
        if(std::abs(lateral(clearance.x,clearance.y))>8.8 && std::abs(lateral(end.x,end.y))<8.9)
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
        if(!p.active){
            p.active=true;
            p.pathTime=p.strideTime=time-step;
            p.pose=personRoute(i,p.pathTime);
            p.velocity=(physics::at(personRoute(i,time))-physics::at(p.pose))*(1./step);
        }
        for(double* timer:{&p.down,&p.dodge,&p.watch,&p.contact,&p.alarm,&p.conversation,&p.recoil,&p.shaken})*timer=std::max(0.,*timer-step);
        const auto start=physics::at(p.pose);
        noticeTraffic(p,i,player);
        advancePerson(p,i,player);
        personCar(p,i,start,player,before,0);
        for(int k=0;k<6;++k)personCar(p,i,start,cars[k],previous[k],k+1);
        if(p.contact>0. || p.fall>0.){
            clearLimbs(p,player,0);
            for(int j=0;j<6;j++)clearLimbs(p,cars[j],j+1);
        }
        personScenery(p,i);
    }
}

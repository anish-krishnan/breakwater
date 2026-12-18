    // Included inside Drive. Lamp state lives with the simulated car, so a
    // reset, replay, or dropped render frame cannot leave the lights latched.
    bool trafficBrake(int i)const{return !demo && cars[i].brakeHold>0.;}
    bool trafficHazard(int i)const{
        const auto& a=cars[i];
        return !demo && time<a.hazardUntil && std::fmod(time-a.lastHitTime,.72)<.36;
    }

    void follow(int i){
        Body& a=cars[i];
        matchHull(a,i+1);
        const auto p=a.pose;
        const XY f=physics::heading(p),normal=wharf?wharfPath::normal(physics::at(p)):physics::normal(physics::at(p));
        const bool incoming=wharf && !race.active && wharfSignals::inbound(i);
        const double dir=(incoming || (!wharf && !race.active && i%2))?-1.:1.,v=a.velocity.dot(f);
        const double edge=wharf?wharfPath::offset(p.x,p.y):lateral(p.x,p.y);
        const XY right=normal*dir,along={right.y,-right.x};
        const double bend=(std::abs(normal.x*normal.y)>.0001)?
            -dir/(wharf?std::max(7.,wharfPath::radius+edge):std::max(12.,radius+edge)):0.;
        double grip=1.;
        if(std::abs(edge)>4.)for(int k=0;k<4;k++)grip+=(tirePatch(p,k,wharf).grip-1.)*.25;
        a.recovery=std::max(0.,a.recovery-step);
        a.brakeHold=std::max(0.,a.brakeHold-step);
        a.passHold=std::max(0.,a.passHold-step);
        if(!a.passHold)a.passOffset=0.;
        // An empty car can be shoved by a collision but never steers
        // itself back into traffic, even after the recovery timer expires.
        const bool occupied=hasDriver(i+1);
        if(a.recovery>0. || !occupied){
            // Slide with the impact, scrubbing speed and rotation on the
            // tires before the driver attempts to return to the lane.
            const double m=a.velocity.magnitude();
            if(m>0.)a.velocity=a.velocity*std::max(0.,1.-4.6*grip*step/m);
            a.spin*=1.-1.87*step*grip;
            if(std::abs(a.spin)<.001)a.spin=0.;
            if(occupied)a.steering*=1.-5.*step;
            a.advance(tireRadius(i+1));
            return;
        }

        const double lane=edge*dir;
        // Through traffic runs at different speeds. Keep each driver's
        // preference attached to the vehicle until it leaves the flow.
        constexpr double extraPace[]={10.8,11.6,9.7,12.8,10.4,12.2,11.3,10.9,10.6,12.4};
        static_assert(sizeof(extraPace)/sizeof(extraPace[0])==trafficCount-baseTraffic);
        // Westbound traffic returns to its own lane after a pass with
        // lateral momentum. Ease the target away from the parked PCC
        // one car length before its rear bumper, then blend back out.
        const double platformRoom=wharf && !race.active && !incoming && p.y<6. ?
            .26*limit((28.-std::abs(p.x-wharfPath::platform))/13.,0.,1.):0.;
        // Give the stopped streetcar on Jones a full mirror clearance.
        const double railOffset=wharf && !race.active?wharfPath::tramShift(p)+beachPath::shift(p):0.;
        const double home=wharf?(race.active?(i==1?1.52:-1.52):incoming?1.48+railOffset:1.45-railOffset-platformRoom):
                                  race.active?Race::lane(i):2.5;
        double preferred=race.active?Race::pace(i,circuit::station(p.x,p.y)):
            i<baseTraffic?(i%2?12.:10.):extraPace[i-baseTraffic];
        if(wharf){
            // Ten-metre turns need earlier braking and a lower entry speed
            // than the broad promenade. Retain the cars' distinct strengths.
            const double room=std::max(0.,wharfApproach(wharfStation(incoming?-p.x:p.x,p.y))-4.);
            const double corner=race.active?Race::lineup[i].corner*.57:incoming?4.59:5.2;
            const double decel=race.active?Race::lineup[i].braking:3.8;
            preferred=std::min(race.active?Race::lineup[i].top:preferred,
                               std::sqrt(corner*corner+2.*decel*room));
        }
        const double headway=race.active?.16:i<baseTraffic?.34:.34+.055*((i*7)%5);
        double cruise=preferred;
        bool blocked=false;
        auto brakeFor=[&](double gap,double leadSpeed,double margin,double decel){
            const double available=std::max(0.,gap-margin);
            const double cap=std::sqrt(leadSpeed*leadSpeed+2.*decel*grip*available);
            if(cap<cruise){
                cruise=cap;
                blocked=true;
            }
        };
        if(wharf && !race.active){
            double stopLine=wharfSignals::distanceToStop(wharfStation(incoming?-p.x:p.x,p.y),a.lengthRadius,v,time);
            if(stopLine<40.)brakeFor(stopLine,0.,1.19+.16*std::max(0.,v),3.57);
        }
        // Compare offsets from the same curved road, not from a straight
        // extrapolation of the current heading (which misses stopped queues
        // in the bends). Anticipate vehicles merging across lane boundaries.
        auto ahead=[&](Pose other,XY velocity,bool player){
            const XY d=physics::at(other)-physics::at(p);
            if(d.dot(d)>32.*32.)return;
            const XY n=(wharf?wharfPath::normal(physics::at(other)):physics::normal(physics::at(other)))*dir;
            const XY tangent={n.y,-n.x};
            const double distance=d.dot(along+tangent)/std::max(1.,(along+tangent).magnitude());
            const double offset=(wharf?wharfPath::offset(other.x,other.y):lateral(other.x,other.y))*dir;
            const XY frontAxis=physics::heading(other);
            const double width=physics::extent(frontAxis,n);
            const double tail=physics::extent(frontAxis,tangent);
            // Keep the passing side stable when the player crosses the
            // centreline. Prefer the nearest clear path to our racing line.
            // Stay behind a stationary obstruction until the approaching
            // lane clears. Once committed keep the chosen passing side.
            // Hold back from the parked car if an oncoming driver is
            // using our lane. Measure from the obstacle so the returning
            // car has a fixed length of road to complete the manoeuvre.
            if(wharf && !race.active && player && velocity.dot(velocity)<.16 &&
               distance>0. && offset<-.35){
                const double station=wharfStation(other.x,other.y);
                for(int j=0;j<activeTraffic();++j){
                    const auto& otherCar=cars[j];
                    if(j==i || !hasDriver(j+1) || wharfSignals::inbound(j)==incoming)continue;
                    const auto& q=otherCar.pose;
                    const double lead=dir*std::remainder(wharfStation(q.x,q.y)-station,wharfLength);
                    if(lead< -12. || lead>32.)continue;
                    if(otherCar.passHold || (lead<0. && dir*wharfPath::offset(q.x,q.y)>-.91)){
                        brakeFor(distance,0.,18.8+.1*std::max(v,0.),4.95);
                        break;
                    }
                }
            }
            // Compare both cars against the lane divide *at the obstacle*.
            // Beside the Jones streetcar both lanes shift east. A player
            // queuing in the southbound lane otherwise looks like an
            // obstruction to a northbound car still turning off Beach.
            const double localLane=wharf?offset+dir*(wharfPath::tramShift(other)+beachPath::shift(other)):offset;
            bool clearToPass=!wharf || race.active || localLane>=-.35 || a.passHold;
            if(wharf && !race.active && clearToPass && player && velocity.dot(velocity)<.16 &&
               std::abs(offset-home)<width+1.32 && !a.passHold){
                const double station=wharfStation(other.x,other.y);
                for(int j=0;j<activeTraffic();++j){
                    const auto& oncoming=cars[j];
                    if(j==i || !hasDriver(j+1) || wharfSignals::inbound(j)==incoming)continue;
                    const auto& q=oncoming.pose;
                    const double lead=dir*std::remainder(wharfStation(q.x,q.y)-station,wharfLength);
                    if(lead < -distance-6. || lead>47.)continue;
                    clearToPass=false;
                    // Leave enough room to pull around the parked vehicle
                    // from rest without turning into its rear corner.
                    if(distance>0.)brakeFor(distance,0.,11.68+.15*std::max(v,0.),3.82);
                    break;
                }
            }
            if((race.active || (wharf && clearToPass && velocity.dot(velocity)<.16)) && player && std::abs(offset-home)<width+1.32 &&
               ((distance>5. && velocity.dot(tangent)<preferred-1.) ||
                (distance>(wharf && !race.active?-4.01:-6.) && a.passHold))){
                const double shoulder=wharf?2.30:4.25;
                double side=lane<offset?-1.:1.;
                if(a.passHold)side=home+a.passOffset<offset?-1.:1.;
                else if(std::abs(offset+side*(width+1.65))>shoulder)side=-side;
                a.passOffset=limit(offset+side*(width+1.65),-shoulder,shoulder)-home;
                a.passHold=wharf && !race.active?.124:.45;
            }
            // Free drive leaves the oncoming lane clear when passing.
            if(!wharf && !race.active && player && velocity.dot(velocity)<.16 && std::abs(offset-2.5)<width+1.1 &&
               width<1.20 && distance<24. && (distance>12. || (distance>-5.5 && a.passHold))){
                const double bypass=offset>2.2?offset-width-1.48:offset+width+1.68;
                if(bypass>=0. && bypass<4.35){
                    a.passOffset=bypass-2.5;
                    a.passHold=.35;
                }
            }
            if(distance<=0.)return;
            const double eta=limit((distance-4.)/std::max(v,3.),0.,1.3);
            const double future=offset+velocity.dot(n)*eta;
            const double planned=lane+(home+a.passOffset-lane)*limit(eta*.88,0.,1.);
            if(std::abs(future-planned)>width+1.18 && (distance>8. || std::abs(offset-lane)>width+1.15))return;
            const double lead=std::max(0.,velocity.dot(tangent));
            brakeFor(distance-a.lengthRadius-tail,lead,1.25+headway*std::max(0.,v),4.5);
        };
        const auto facing=physics::heading(car);
        ahead(car,facing*speed+facing.right()*sideways,true);
        for(int k=0;k<activeTraffic();k++)if(k!=i)ahead(cars[k].pose,cars[k].velocity,!hasDriver(k+1));

        // Reserve the crossing for the whole interval between our front
        // and rear bumper passing it, including a walking-speed margin.
        // The player can change direction abruptly. Yield both to the
        // current position and to the projected path between bumpers.
        for(int k=parked?-1:0;k<peopleCount();k++){
            const Pose person=k<0?driver:personPose(k);
            const XY d=physics::at(person)-physics::at(p);
            const double distance=d.dot(along);
            if(distance<=0. || d.dot(d)>24.*24.)continue;
            const XY velocity=k<0?driverVelocity:personVelocity(k);
            const double closing=std::max(3.,v-velocity.dot(along));
            const double first=limit((distance-a.lengthRadius)/closing,0.,2.);
            const double last=limit((distance+a.lengthRadius)/closing,0.,2.6);
            const double across=wharf?d.dot(right):lateral(person.x,person.y)*dir-lane;
            const double future=across+velocity.dot(right)*last;
            const double start=k<0?across:across+velocity.dot(right)*first;
            if(std::min(start,future)>1.77 || std::max(start,future)<-1.77)continue;
            brakeFor(distance-a.lengthRadius,0.,1.65,5.5);
        }
        // Leave time to round the bumper after a stop. Renew while
        // the pedestrian stands by either door.
        if(parked){
            const XY delta=physics::at(driver)-physics::at(p);
            const double x=delta.dot(f),y=std::abs(f.cross(delta));
            if(std::abs(v)<1.8 && ((x>0. && x<4.35 && y<1.77) || (std::abs(x)<2. && y<2.6)))
                a.yieldUntil=time+3.;
            if(time<a.yieldUntil){cruise=0.;blocked=true;}
        }else a.yieldUntil=0.;
        const auto target=along-right*((lane-home-a.passOffset)*(wharf && !race.active && (a.passHold || lane<-.03)?.377:.21));
        const double error=std::atan2(f.cross(target),f.dot(target));
        const double desired=limit(v*bend+error*3.7,-1.2,1.2);
        cruise=std::min(cruise,preferred*limit(1.-.46*std::abs(error),.22,1.));
        if(!race.active && a.passHold)cruise=std::min(cruise,8.);
        // Brake progressively on approach, then hold while waiting. A hard
        // stop uses all available longitudinal traction after pedal take-up.
        const double accel=race.active?Race::lineup[i].accel:3.8;
        const double request=limit((cruise-v)*(blocked?5.:2.),-9.8*grip,accel*grip);
        a.brakeForce=limit(-request,0.,a.brakeForce+step*148.);
        if(a.brakeForce>.7 || (blocked && cruise<.3))a.brakeHold=.27;
        const double speedChange=(std::max(0.,request)-a.brakeForce)*step;
        const double yawLimit=step*5.*grip;
        a.spin+=limit(desired-a.spin,-yawLimit,yawLimit);
        a.steering=std::atan(a.spin*wheelbase/std::max(3.,std::abs(v)));
        const double sideSlip=f.cross(a.velocity);
        const double lateralChange=limit(a.spin*v-sideSlip*7.,-10.*grip,10.*grip)*step;
        a.velocity=a.velocity+f*speedChange+f.right()*lateralChange;
        a.advance(tireRadius(i+1));
    }

    // A fast off-centre hit can move farther in one tick than the width of
    // the contact patch. The final poses alone then report a side scrape
    // with zero closing speed. Locate the first touch before choosing the
    // normal. Subsequent solver passes handle only residual penetration.
    static bool firstContact(const Body& a,Pose startA,const Body& b,Pose startB,
                             XY& n,XY& point,double& depth){
        const XY end=physics::at(b.pose)-physics::at(a.pose);
        if(end.dot(end)>64.)return false;
        const XY da=physics::at(a.pose)-physics::at(startA);
        const XY db=physics::at(b.pose)-physics::at(startB);
        const double yawA=a.pose.yaw-startA.yaw,yawB=b.pose.yaw-startB.yaw;
        const double sweepLength=(da-db).magnitude()+2.52*(std::abs(yawA)+std::abs(yawB));
        if(sweepLength<.16)return physics::overlap(a,b,n,point,depth);
        Body u=a,v=b;
        auto sample=[&](double t){
            u.pose={startA.x+t*da.x,startA.y+t*da.y,startA.yaw+t*yawA};
            v.pose={startB.x+t*db.x,startB.y+t*db.y,startB.yaw+t*yawB};
            XY axis,where;
            double overlap;
            if(!physics::overlap(u,v,axis,where,overlap))return false;
            n=axis;point=where;depth=overlap;
            return true;
        };
        if(sample(0.) && depth>.002)return physics::overlap(a,b,n,point,depth);
        const int samples=int(std::min(24.,std::ceil(sweepLength/.10)));
        for(int k=1;k<=samples;k++){
            double hi=double(k)/samples;
            if(!sample(hi))continue;
            double lo=double(k-1)/samples;
            for(int refine=0;refine<6;refine++){
                const double mid=(lo+hi)*.5;
                if(sample(mid))hi=mid;
                else lo=mid;
            }
            auto support=[&](const Body& body){
                const auto f=physics::heading(body.pose);
                return .19+(body.lengthRadius-.19)*std::abs(f.dot(n))+
                           (body.widthRadius-.19)*std::abs(f.cross(n));
            };
            depth=std::max(0.,support(a)+support(b)-end.dot(n));
            point=point+(da+db)*(.5*(1.-hi));
            return true;
        }
        return false;
    }

    void trafficContacts(Body& player,const Pose* previous){
        // A strike can send another vehicle into a third car or a wall.
        // Revisit only bodies touched by a pair correction after pass one.
        for(int pass=0;pass<6;pass++){
            unsigned touched=0;
            for(int i=0;i<activeTraffic();i++){
                Body& a=i?cars[i-1]:player;
                for(int j=i+1;j<=activeTraffic();j++){
                    XY n,point;double depth;
                    const bool contact=pass?physics::overlap(a,cars[j-1],n,point,depth):
                        firstContact(a,i?previous[i-1]:car,cars[j-1],previous[j-1],n,point,depth);
                    if(!contact)continue;
                    collide(i,a,n,point,depth,j);
                    touched|=(1u<<i)|(1u<<j);
                }
            }
            for(int i=0;i<=activeTraffic();i++)if(!pass || (touched&(1u<<i))){
                Body& a=i?cars[i-1]:player;
                scenery(i,a,i?previous[i-1]:car);
            }
            if(pass && !touched)break;
        }
    }

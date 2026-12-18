    // Included in Drive. Offsets follow the actual wheel mounts in Harbor.cpp,
    // in metres. Order is front left, front right, rear left, rear right.
    static constexpr double halfTrack=.91, mountFront=1.35, mountRear=1.292;
    struct TirePatch {
        XY center,curbNormal;
        double grip=1.,loose=0.,paving=0.,height=0.,ripple=0.;
        double drag(double v)const{return .23*paving+loose*(.70+.035*v);}
    };
    static TirePatch tirePatch(Pose vehicle,int i,bool isWharf=false){
        const XY f=physics::heading(vehicle);
        TirePatch patch;
        patch.center=physics::at(vehicle)+f*(i<2?mountFront:-mountRear)+f.right()*(i%2?halfTrack:-halfTrack);
        const double x=patch.center.x,y=patch.center.y;
        if(isWharf){
            patch.height=wharfGrade(x,y);
            const double edge=wharfCurb(x,y);
            if(edge<-.30)return patch;
            patch.paving=limit((edge+.12)/.24,0.,1.);
            patch.grip-=.17*patch.paving;
            const double setback=limit(-edge,0.,wheelRadius);
            patch.height+=std::max(0.,.14-wheelRadius+std::sqrt(wheelRadius*wheelRadius-setback*setback));
            const XY n{wharfCurb(x+.025,y)-wharfCurb(x-.025,y),
                       wharfCurb(x,y+.025)-wharfCurb(x,y-.025)};
            patch.curbNormal=n*(1./std::max(.001,n.magnitude()));
            return patch;
        }
        const double edge=std::abs(lateral(x,y));
        if(edge<5.65)return patch;
        // The tire first meets the vertical curb face ahead of the axle.
        // Roll around its top edge, then settle off the raised cap onto paving.
        constexpr double cap=.135;
        const double setback=std::max(0.,6.-edge);
        double across=0.;
        if(y<-105 && x>30. && x<90.){
            // Street.h chooses ramps by the midpoint of each of its 480
            // road spans. Round the four jambs to those mesh boundaries.
            constexpr double span=length/480.,start=150.+length*.5;
            const auto gate=[](double u){
                return start-span*std::round((start-u)/span);
            };
            const double middle=x<60.?40.:80.;
            const double a=gate(middle-8.),b=gate(middle+8.);
            if(x>=a && x<=b){
                patch.height=.12*limit((edge-5.94)/1.26,0.,1.);
                across=x<(a+b)*.5?a-x:b-x;
            }
        }
        const double d2=across*across+setback*setback;
        if(d2<wheelRadius*wheelRadius){
            const double rise=cap-wheelRadius+std::sqrt(wheelRadius*wheelRadius-d2);
            const double z=rise-.015*limit((edge-6.20)/.14,0.,1.);
            if(z>patch.height){
                patch.height=edge>=6.34 && across==0.?.12:z;
                patch.curbNormal=across==0.?physics::normal(patch.center):XY{across,-setback}*(1./std::sqrt(d2));
            }
        }
        // Blend material over a contact patch, including the edges of the
        // gravel gates. The centre of the car can be on a different surface.
        patch.loose=limit((std::min({x-25.,95.-x,-109.1-y,y+130.})+.12)/.24,0.,1.);
        patch.paving=(1.-patch.loose)*limit((edge-5.88)/.24,0.,1.);
        patch.grip-=.17*patch.paving;
        if(patch.loose>0.){
            // Follow the arc of packed tire paths and damp seawall in Apron.h.
            const double lane=std::hypot(std::max(0.,std::abs(x-60.)-10.),y+109.)-10.;
            const double groove=std::abs(lane)-.83;
            const double packed=std::exp(-4.*groove*groove);
            const double damp=limit((-y-127.)*.34,0.,1.);
            patch.grip+=patch.loose*(-.395+.060*packed-.07*damp);
            // Spatial frequencies instead of a time-based random number keep
            // the rear axle on the same path and a parked car completely still.
            patch.ripple=patch.loose*(1.-.45*packed)*(.006*std::sin(3.1*x+4.7*y)+
                .004*std::sin(8.1*x-5.3*y)+.003*std::cos(1.7*x-1.4*y));
        }
        return patch;
    }
    // NPCs use a plane fit rather than four additional simulated springs.
    // Any diagonal twist left over from the fit belongs to individual rims.
    struct RoadPlane {
        double height=0.,pitch=0.,roll=0.,wheelZ[4]={};
    };
    static RoadPlane trafficPlane(Pose vehicle,bool isWharf=false){
        // All four wheels are on level asphalt if even their furthest
        // possible reach is still inside the curb envelope.
        if(!isWharf && std::abs(lateral(vehicle.x,vehicle.y))<4.)return {};
        RoadPlane plane;
        auto& z=plane.wheelZ;
        for(int i=0;i<4;++i){
            const auto patch=tirePatch(vehicle,i,isWharf);
            z[i]=patch.height+patch.ripple;
        }
        const double frontZ=.5*(z[0]+z[1]),rearZ=.5*(z[2]+z[3]);
        const double slopeX=(frontZ-rearZ)/(mountFront+mountRear);
        const double slopeY=(z[1]+z[3]-z[0]-z[2])/(4.*halfTrack);
        plane.height=rearZ+mountRear*slopeX;
        // Unreal rotates +X up for positive pitch and +Y down for positive
        // roll. Solve for the exact vertical components of those basis axes.
        const double cp=std::sqrt(1.-slopeX*slopeX);
        const double vertical=std::sqrt(cp*cp-slopeY*slopeY);
        plane.pitch=std::asin(slopeX)*(180./pi);
        plane.roll=-std::asin(slopeY/cp)*(180./pi);
        for(int i=0;i<4;++i){
            const double fitted=(i<2?frontZ:rearZ)+slopeY*(i%2?halfTrack:-halfTrack);
            z[i]=(z[i]-fitted)/vertical;
        }
        return plane;
    }
    struct Ride {
        double pitch=0.,roll=0.,heave=0.,roughness=0.,bump=0.;
        double wheelZ[4]={},loose[4]={};
        struct Corner {
            XY curbNormal;
            double sprung=0.,velocity=0.,height=0.,ground=0.;
            double load()const{
                // Reduced normal load as a wheel drops off a ledge. Bound
                // transient changes for stability with the arcade tire model.
                return limit(1.+3.*(height-sprung)-.08*velocity,.52,1.22);
            }
        } corners[4];
        bool ready=false;
    } ride;
    void settleSuspension(){
        const XY f=physics::heading(car);
        // Sample all four contacts against the same pre-impact velocity so
        // crossing a straight curb square-on doesn't induce a yaw bias.
        const XY velocity=f*speed+f.right()*sideways;
        const double spin=yawRate;
        const double v=std::hypot(speed,sideways);
        double terrain=0.,vibration=0.;
        elevation=0.;
        ride.bump=std::max(0.,ride.bump-step*3.8);
        for(int i=0;i<4;i++){
            const auto patch=tirePatch(car,i,wharf);
            auto& c=ride.corners[i];
            elevation+=patch.height*.25;
            ride.loose[i]=patch.loose;
            terrain+=.25*(patch.loose+.13*patch.paving);
            const double z=patch.height+patch.ripple;
            if(!ride.ready){
                c.sprung=c.height=z;
                c.ground=patch.height;
            }
            const double change=(patch.height-c.ground)/.135;
            const XY n=change>0.?patch.curbNormal:c.curbNormal;
            if(std::abs(change)>.00001 && (wharf || std::min(c.ground,patch.height)<.12) && n.dot(n)>.5){
                // A glancing scrape loses only velocity normal to the curb.
                // Use the contact-point velocity so a turning wheel can lift
                // even when the vehicle's centre is moving parallel to it.
                const XY arm=patch.center-physics::at(car);
                const double crossing=(velocity+arm.right()*spin).dot(n);
                const double rate=std::abs(crossing);
                const double kick=limit(rate/8.,0.,1.)*(change>0.?1.:.63);
                ride.bump=limit(ride.bump+.52*kick*std::abs(change),0.,1.);
                if(change>0.){
                    // Each corner lifts about a quarter of the car. Bound the
                    // work term near zero to allow creeping over a curb.
                    const double loss=.25*change*std::min(.32*rate,9.81*.135/std::max(1.,rate)+.054*rate);
                    const XY delta=n*std::copysign(loss,crossing);
                    speed-=delta.dot(f);
                    sideways-=f.cross(delta);
                    yawRate-=mass*arm.cross(delta)/inertia;
                }
            }
            c.ground=patch.height;
            c.curbNormal=patch.curbNormal;
            // Independent damped corner springs, with a bump stop at the
            // travel limit. Wheels follow the contact surface directly.
            const double inputRate=limit((z-c.height)/step,-1.8,1.8);
            c.height=z;
            const double compression=z-c.sprung;
            const double stop=compression-limit(compression,-.08,.065);
            c.velocity+=step*(165.*compression+680.*stop+7.*inputRate-15.*c.velocity);
            c.sprung=limit(c.sprung+step*c.velocity,z-.077,z+.09);
            vibration+=.25*std::abs(inputRate);
        }
        ride.ready=true;
        double frontZ=0.,rearZ=0.,leftZ=0.,rightZ=0.;
        for(int i=0;i<4;i++){
            const auto& c=ride.corners[i];
            ride.wheelZ[i]=c.height-elevation;
            (i<2?frontZ:rearZ)+=.5*c.sprung;
            (i%2?rightZ:leftZ)+=.5*c.sprung;
        }
        ride.heave=.5*(frontZ+rearZ)-elevation;
        ride.pitch=std::atan((frontZ-rearZ)/(mountFront+mountRear))*(180./pi);
        ride.roll=std::atan((leftZ-rightZ)/(2.*halfTrack))*(180./pi);
        const double rough=limit(v/13.,0.,1.)*terrain*(.58+.42*limit(vibration/.4,0.,1.));
        ride.roughness+=(rough-ride.roughness)*step*12.;
    }

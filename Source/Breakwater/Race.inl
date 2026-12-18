    // Included in Drive. Race entrants share the road contact solver, suspension
    // and panel damage with free drive. Slot zero remains the player's coupe.
    struct Race {
        static constexpr int rivals=3, laps=2, startTicks=180;
        static constexpr double line=40., finish=length*laps;
        bool active=false,wharf=false;
        double lapLength()const{return wharf?wharfLength:length;}
        int lights=0;
        double distance[rivals+1]{},stamp[rivals+1]{};
        double backwards=0.;
        int countdown()const{return (lights+59)/60;}
        bool finished()const{return stamp[0]>0.;}
        int lap()const{return int(limit(1.+distance[0]/lapLength(),1.,laps));}
        int position()const{
            int place=1;
            for(int i=1;i<=rivals;i++){
                if(finished()?stamp[i]>0. && stamp[i]<stamp[0]:stamp[i]>0. || distance[i]>distance[0])++place;
            }
            return place;
        }
        // Project onto the same path for all lanes. Unwrapping signed progress
        // lets a spin or a reverse crossing undo distance without awarding a lap.
        void score(int slot,Pose p,double now){
            if(stamp[slot])return;
            const double old=distance[slot];
            const double next=wharf?old+std::remainder(wharfStation(p.x,p.y)-old,wharfLength):
                circuit::unwrap(circuit::station(p.x,p.y)-line,old);
            distance[slot]=next;
            if(slot==0)backwards=limit(backwards+old-next,0.,6.);
            const double target=lapLength()*laps;
            if(next>=target && next>old)stamp[slot]=now-step*(next-target)/(next-old);
        }
        // Leave enough braking distance for the next bend, including the
        // short straight between the paired turns at either end of the port.
        static double approach(double station){
            const double s=std::fmod(station,length*.5);
            if(s<straight)return straight-s;
            if(s>=straight+arc && s<straight+arc+side)return straight+arc+side-s;
            return 0.;
        }
        // SI units. The GT keeps the inside, the winged car carries speed
        // through turns and the fastback has the strongest launch.
        struct Rival {
            std::uint32_t tint;
            double roof,lane,top,corner,accel,braking;
        };
        static constexpr Rival lineup[rivals]={
            {0x1964ee,1.355,-3.7,21.0,10.4,3.8,6.0},
            {0xb6ef19,1.205, 1.7,26.0,13.3,4.7,6.8},
            {0xe51d45,1.285,-1.0,28.5,11.4,4.8,5.8}
        };
        static constexpr double lane(int i){return lineup[i].lane;}
        static double pace(int i,double station){
            const auto& spec=lineup[i];
            const double room=std::max(0.,approach(station)-3.);
            return std::min(spec.top,std::sqrt(spec.corner*spec.corner+2.*spec.braking*room));
        }
    } race;

    void startRace(){
        reset();
        race.active=true;
        race.wharf=wharf;
        race.lights=Race::startTicks;
        constexpr double grid[]={-13.,-3.,-5.,-9.};
        for(int i=0;i<=Race::rivals;i++){
            if(wharf){
                constexpr double stagger[]={-14.,-10.,-5.,-3.};
                race.distance[i]=stagger[i];
                const Pose start=wharfRoute(stagger[i],i%2?-1.52:1.52);
                if(i)cars[i-1]={start,{}};
                else {car=start;elevation=wharfGrade(car.x,car.y);}
                continue;
            }
            race.distance[i]=grid[i];
            const Pose p=route(Race::line+grid[i],i?Race::lane(i-1):4.1);
            if(i)cars[i-1]={p,{}};
            else car=p;
        }
    }

#pragma once
#include "Street.h"
#include "CaptureCycles.h"
#include <initializer_list>

namespace bw {
// Elliptical cross sections in ascending height. Use the same ring normals
// on neighbouring faces, including over the seam at the back of a garment.
namespace life {
struct Band { double z,x,y,rx,ry; RGB tint; };
inline void loft(Mesh& m,int count,std::initializer_list<Band> rings){
    auto point=[&](const Band& b,int k){
        double t=k*2*pi/count;
        return V(b.x+b.rx*std::cos(t),b.y+b.ry*std::sin(t),b.z);
    };
    auto vertex=[&](const Band* band,int k, RGB tint){
        const Band& prev=*(band==rings.begin()?band:band-1);
        const Band& next=*(band==rings.end()-1?band:band+1);
        V tangent=point(*band,k+1)-point(*band,k-1);
        V vertical=point(next,k)-point(prev,k);
        m.data.push_back({point(*band,k),tangent.cross(vertical).unit(),tint});
    };
    const auto& low=*rings.begin();
    const auto& high=*(rings.end()-1);
    for(int k=0;k<count;k++){
        m.tri({low.x,low.y,low.z},point(low,k+1),point(low,k),low.tint);
        m.tri({high.x,high.y,high.z},point(high,k),point(high,k+1),high.tint);
        for(auto p=rings.begin();p+1!=rings.end();++p){
            vertex(p,k,p->tint);vertex(p,k+1,p->tint);vertex(p+1,k+1,p->tint);
            vertex(p,k,p->tint);vertex(p+1,k+1,p->tint);vertex(p+1,k,p->tint);
        }
    }
}
struct Look { RGB skin,hair,top,lower,accent; bool shorts; };
constexpr Look looks[]={
    {0x945338,0x25191a,0xc65b43,0x273647,0xffe2a4,false},
    {0xcf9270,0x53302a,0xefe5d0,0x416e80,0x693e26,true},
    {0xad6946,0x201b1b,0x17676e,0xc7af88,0xde9948,true},
    {0xefba93,0x986445,0xe8bb61,0x3f5360,0x7f332d,false},
    {0x743f2d,0x191519,0xe9e4e1,0x2f3746,0xe75e41,true},
    {0xdb9673,0x372124,0x9a4051,0xe4d1ab,0x463641,false},
    {0xbd7850,0x312525,0x31547a,0x27394d,0xe7b787,false},
    {0xecbb98,0xb98650,0x70aea7,0xf0dfc7,0x964d2b,true},
    {0x734233,0x211b1b,0xd0894c,0x32383a,0x7e2f24,true},
    {0xca855b,0x1b1718,0xefe5d7,0x24535b,0xe26851,false},
    {0xb57851,0x48382e,0x4b5457,0x9a805d,0xc8893d,false},
    {0x643d2e,0x151317,0xe17856,0x2d3d55,0xc5bc9e,true},
    {0xe6b091,0x74645a,0x76a3ad,0x374958,0xe9d19e,true},
    {0x945b44,0x2d1e1c,0x373b4a,0x333444,0xb46137,false},
    {0x744431,0x201716,0xe4c38b,0x604e4a,0x9e3c39,true},
    {0xebb18d,0x633d30,0x9a4759,0x34485b,0xd1a667,false}
};
inline double smooth(double t){
    t=limit(t,0.,1.);
    return t*t*(3.-2.*t);
}
inline double pace(int style){return Drive::walkPace(style);}
inline double stride(int style){return Drive::walkStride(style);}
inline double cycle(int style,double time){
    return time*pace(style)/stride(style)+style*.371;
}
inline double surface(int style,double y){
    if(style>=2)return .12;
    return .027+.093*smooth((std::abs(y)-5.59)/.65);
}
} // namespace life

inline Pose stroll(int style,double time){ return Drive::walkRoute(style,time); }

struct Bone {V offset;double pitch=0,yaw=0,roll=0;};
struct Gait {
    Pose root;
    double ground=0;
    Bone bones[12];
    double attention=0,lookYaw=0,lookPitch=0,plant=0;
    double palmTurn=0,socialSmile=0,speaking=0;
    double turnLead=0;
};

namespace capture {
// Sample in distance phase, including negative phases on the preceding
// step. Wrap all four Catmull-Rom keys to preserve velocity at the seam.
struct Swing {
    double value[ChannelCount]{};
    // Correct the free-foot arc only. The contact envelope has zero slope
    // at both ends and takes precedence over the performer's floor level.
    double clearance(int leg,double weight)const{
        return 1.+weight*limit((value[LeftLiftCm+leg]-8.)*.019,-.21,.17);
    }
};
inline Swing sample(int take,double phase){
    const double cycles=phase/(2.*pi);
    const double key=(cycles-std::floor(cycles))*24.;
    const int index=int(key);
    const double t=key-index;
    const auto& track=keys[take];
    Swing pose;
    for(int j=0;j<ChannelCount;++j){
        const double a=track[(index+23)%24][j],b=track[index%24][j];
        const double c=track[(index+1)%24][j],d=track[(index+2)%24][j];
        pose.value[j]=.01*(b+.5*t*(c-a+t*(2.*a-5.*b+4.*c-d+t*(3.*(b-c)+d-a))));
    }
    return pose;
}

inline Swing stride(int style,double phase,double run){
    auto motion=sample(style%2,phase);
    if(run>0.){
        const auto jog=sample(2,phase);
        for(int i=0;i<ChannelCount;++i)motion.value[i]+=(jog.value[i]-motion.value[i])*run;
    }
    return motion;
}

inline void locomotion(Gait& g,const Swing& motion,int style,double weight,double run=0.){
    if(weight<=0.)return;
    const auto& key=motion.value;
    auto& torso=g.bones[11];
    torso.yaw+=weight*.67*(key[ChestYaw]-torso.yaw-g.bones[0].yaw);
    torso.roll+=weight*.64*(key[ChestRoll]-torso.roll);
    torso.pitch+=weight*key[TrunkPitch];
    g.lookPitch+=weight*(key[HeadPitch]-key[TrunkPitch]);
    const double amplitude=.80+.045*(style%5);
    for(int i=0;i<2;++i){
        auto& arm=g.bones[3+i];
        auto& elbow=g.bones[7+i];
        const double pitch=-9.-14.*run+amplitude*key[LeftArm+2*i];
        const double flex=26.+55.*run+.73*key[LeftElbow+2*i];
        arm.pitch+=weight*(pitch-arm.pitch);
        arm.roll+=weight*limit(.51*key[LeftArmRoll+i],-3.4,3.4);
        elbow.pitch+=weight*(flex-elbow.pitch);
    }
}
}
// Carry the chest's translation on the scene component. Unreal can reproject
// component motion, but has no previous positions for procedural vertices.
inline V strideOffset(const Gait& g){
    const auto& hip=g.bones[0].offset;
    return {hip.x,hip.y,hip.z-.910};
}
inline bool updateStride(int frame,int index,double rangeSquared,double depth){
    if(frame==1 || rangeSquared<30.*30.)return true;
    // Skin the extended cast at full rate while close. For the other
    // shore, stagger updates and skip poses outside the camera cone.
    // Keep a generous margin around the view for shadows and fast pans.
    if(index>=16){
        if(rangeSquared>45.*45. && depth<.28*std::sqrt(rangeSquared)-12.)return false;
        const int interval=rangeSquared>100.*100.?6:rangeSquared>58.*58.?4:2;
        return (frame+index)%interval==0;
    }
    // Keep the full shadow range and a margin for the low evening sun.
    // Resume before the walker can enter the view, even during a turn.
    if(rangeSquared>100.*100. && depth < -18.)return false;
    return (frame+index)%(rangeSquared>75.*75.?4:2)==0;
}
// One clock per rendered walker. On the Wharf, the sun clears the
// pavement by 28 degrees, so a standing shadow extends under four metres.
// The extra margin covers that shadow and camera movement before entering
// the view. A hard camera cut always wakes the pose on the first frame.
// This throttles only skin deformation. Root motion runs on every tick.
struct PoseSchedule {
    int observed=0,posed=0;
    bool sample(int frame,int index,double rangeSquared,double depth,bool wharf){
        if(!wharf)return updateStride(frame,index,rangeSquared,depth);
        if(frame>1 && rangeSquared>=11.*11. && depth<.406*std::sqrt(rangeSquared)-8.5)
            return false;
        const bool entering=observed!=frame-1;
        observed=frame;
        const int interval=rangeSquared<30.*30.?1:rangeSquared<60.*60.?2:rangeSquared<110.*110.?4:6;
        if(!entering && frame>1 && frame-posed<interval && (frame+index)%interval)return false;
        posed=frame;
        return true;
    }
};
// Only the two nearest guests near the view cone receive the full
// animation budget. Keep a margin for a turn of the camera and favour
// the previous pair slightly so adjacent guests do not swap every tick.
struct GuestFocus {
    int first=-1,second=-1;
    double best=1.e9,next=1.e9;
    void consider(int id,double range2,double depth,bool retained){
        const double radiusM=retained?6.45:6.;
        if(range2>radiusM*radiusM || depth<.34*std::sqrt(range2)-(retained?.93:.57))return;
        const double score=range2*(retained?.86:1.);
        if(score<best){
            second=first;next=best;
            first=id;best=score;
        }else if(score<next){second=id;next=score;}
    }
    bool has(int id)const{return id==first || id==second;}
};

// Each guest advances on a phase of the fixed simulation clock. A change
// of frame rate cannot postpone the next update or replay missed poses.
struct GuestSchedule {
    double seen=-1.,last=-1.;
    int frameSeen=-1;
    bool focused=false,reacting=false;
    bool sample(double now,int frame,int id,bool close,bool response,double range2){
        const bool cut=frameSeen+1!=frame || now<seen;
        const bool wake=(close && (!focused || cut)) || (response && (!reacting || cut));
        frameSeen=frame;seen=now;focused=close;reacting=response;
        const int rate=close?30:response && range2<196.?12:range2<81.?6:4;
        // Adjacent pairs land on opposite 60 Hz frames at close range.
        // Give background residents a phase before their first upload.
        const double phase=(id%2)*.5+((id/2*7)%17+.5)/34.;
        if(!wake && last<0.)last=now;
        if(!wake && now>=last && std::floor(now*rate+phase)==std::floor(last*rate+phase))return false;
        last=now;
        return true;
    }
};

// A greeting still turns the head toward the player, but it should not
// produce the same flinch as a collision. Ease through the nod and release.
inline double guestWelcome(const Drive& drive,int style){
    if(drive.greetedGuest!=style-16 || !drive.parked || drive.impact>0. ||
       drive.time-drive.incidentTime<4.)return 0.;
    const double age=drive.time-drive.greetingTime;
    // Witness holds a look for up to 1.36 s after the greeting. Avoid a
    // delayed alarm as the head returns to rest.
    return age<0.?0.:1.-life::smooth((age-2.92)/1.18);
}
inline int parentBone(int part){
    constexpr int parents[]={-1,0,0,11,11,1,2,3,4,5,6,0};
    return parents[part];
}

namespace life {
constexpr double degrees=180./pi, thigh=.419, shin=.414, ankle=.077;
struct Basis {
    V x,y,z;
    V apply(V a)const{return x*a.x+y*a.y+z*a.z;}
    Basis operator*(const Basis& b)const{return {apply(b.x),apply(b.y),apply(b.z)};}
    Basis inverse()const{return {{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}};}
    Bone local(V offset)const{
        return {offset,std::atan2(x.z,std::hypot(x.x,x.y))*degrees,
                std::atan2(x.y,x.x)*degrees,std::atan2(-y.z,z.z)*degrees};
    }
};
inline Basis yaw(double a){
    double c=std::cos(a),s=std::sin(a);
    return {{c,s,0},{-s,c,0},{0,0,1}};
}
inline Basis pitch(double a){
    double c=std::cos(a),s=std::sin(a);
    return {{c,0,s},{0,1,0},{-s,0,c}};
}
inline Basis roll(double a){
    double c=std::cos(a),s=std::sin(a);
    return {{1,0,0},{0,c,-s},{0,s,c}};
}
struct Goal {V position;Basis orientation;};
inline Goal foot(int style,int leg,double time,const Pose& root,bool local=false,double ground=0.,
                 double clearance=1.,bool wharf=false){
    // Pin the shoe to a fixed point in the world for 60% of the gait
    // cycle. Sample both footfalls analytically, including through turns.
    const double period=stride(style)/pace(style);
    const double t=cycle(style,time)+leg*.5;
    const double phase=t-std::floor(t);
    const double contact=time+(.246-phase)*period;
    auto plant=[&](double when){
        Pose p=local?Pose{(when-time)*pace(style),0,0}:Drive::walkRoute(style,when,wharf);
        double lateral=(leg?1.:-1.)*.084;
        p.x-=lateral*std::sin(p.yaw);p.y+=lateral*std::cos(p.yaw);
        return p;
    };
    Pose p=plant(contact);
    double lift=0;
    double tilt=11.*(1.-smooth(phase/.105))-34.*smooth((phase-.415)/.185);
    if(phase>.6){
        const Pose next=plant(contact+period);
        const double u=(phase-.6)/.4, blend=smooth(u);
        p.x+=(next.x-p.x)*blend;
        p.y+=(next.y-p.y)*blend;
        p.yaw+=(next.yaw-p.yaw)*blend;
        lift=.052*clearance*std::pow(std::sin(pi*u),2);
        tilt=-34.-6.*smooth(u/.21)+51.*smooth((u-.21)/.69);
    }
    // Pivot the sole about the heel during load and the toe at push-off.
    double angle=tilt/degrees, pivot=angle>=0?-.076:.168;
    V rocker=V(pivot,0,0)-pitch(angle).apply({pivot,0,-ankle});
    if(local)return {V(p.x,p.y,ground+lift)+rocker,pitch(angle)};
    const double grade=wharf?wharfGround(p.x,p.y):surface(style,p.y);
    V rel{p.x-root.x,p.y-root.y,grade+lift};
    V target=yaw(-root.yaw).apply(rel)+yaw(p.yaw-root.yaw).apply(rocker);
    return {target,yaw(p.yaw-root.yaw)*pitch(angle)};
}
} // namespace life

// Keep the close-up cast and seat offsets. Exchange two distant outfits
// to give a shop-side speaker the articulated right arm of Walker3.
constexpr int walkerLook(int style){
    // Avoid repeating the same scan on both sides of a walking pair.
    if(style==20)return 5;
    if(style==36)return 4;
    if(style==37)return 1;
    if(Drive::atCounter(style)){
        constexpr int service[]={1,3,3,5,4,3};
        return service[style-Drive::firstCounter];
    }
    if(style==1 || style==15)return 3;
    if(style==12)return 0;
    return style==0?2:(style*5+3)%6;
}
constexpr double seatedHeight(int style){
    constexpr double seated[]={.097,.069,.084,.151,.07,.076};
    return seated[walkerLook(style)];
}
// The fitted palm has no separate wrist bone. Rotate its bind vertices
// around the cuff and blend across 6 cm of sleeve before skinning.
struct Wrist {
    V pivot;
    life::Basis rotation;
    explicit Wrist(double plant):pivot(.004,plant>0?.19:-.19,.904),
        rotation(life::roll(-plant*79./life::degrees)){}
    static double weight(V p){return life::smooth((.936-p.z)/.06);}
    V point(V p)const{return pivot+rotation.apply(p-pivot);}
};

inline Gait gait(int style,double time,const Drive::Pedestrian* reacting=nullptr,double ground=0.,bool wharfTrack=false){
    Gait g{};
    g.root=reacting?reacting->pose:stroll(style,time);
    g.ground=reacting?ground:life::surface(style,g.root.y);
    const double fall=reacting?life::smooth(reacting->fall):0.;
    const double brace=reacting?reacting->brace*(1.-fall):0.;
    const double gaze=reacting?reacting->turnHead*life::degrees:0.;
    const double phase=life::cycle(style,time)*2*pi;
    const double idle=reacting?life::smooth(reacting->standing):0.;
    const double walking=(1.-idle)*(1.-fall);
    const double freeSwing=walking*(1.-brace)*(1.-(reacting?reacting->attention:0.));
    const auto motion=capture::sample(style%2,phase);
    const double twist=walking*4.4*std::cos(phase)+
        .66*freeSwing*(motion.value[capture::HipYaw]-4.4*std::cos(phase));
    const double sway=walking*-.024*std::sin(phase)+
        .55*freeSwing*(.01*motion.value[capture::SwayCm]+.024*std::sin(phase));
    const double drop=.61*freeSwing*motion.value[capture::HipRoll];
    const auto hipBasis=life::yaw(twist/life::degrees)*life::roll(drop/life::degrees);
    // Lead the descent into the crosswalk and wait for the trailing shoe
    // to clear the curb on the way up, avoiding a late hip drop at contact.
    const double support=!reacting && style<2?life::surface(style,std::max(0.,std::abs(g.root.y)-.4)):g.ground;
    double height=support+.893-.013*std::cos(2*phase-.27);
    height+=.56*freeSwing*(.01*motion.value[capture::RiseCm]+.013*std::cos(2*phase-.27));
    // The scans have different fabric bulk below the hip. Lower the
    // seated hips to support the garment as well as both heels.
    const double seat=seatedHeight(style);
    height+=(g.ground+seat-height)*fall-.087*brace;
    life::Goal goals[2];
    V hips[2],delta[2];
    for(int i=0;i<2;i++){
        goals[i]=life::foot(style,i,time,g.root,reacting!=nullptr && !wharfTrack,ground,motion.clearance(i,freeSwing),wharfTrack);
        if(reacting && !wharfTrack){
            // Bend the knees under a flinch. During a fall let the heels
            // lead, holding an asymmetric seated pose until it is safe
            // to tuck the feet under the body and regain balance.
            auto& goal=goals[i];
            const double flank=i?1.:-1.;
            const V planted(.026*flank,.101*flank,ground+life::ankle);
            goal.position=goal.position+(planted-goal.position)*idle;
            const double toe=(i?6.:11.)*fall/life::degrees;
            const double tuck=reacting->down>0.?0.:life::smooth((1.-fall)*3.);
            const double forward=(i?.57:.694)-.11*tuck;
            const V heel=V(forward,.089*flank,ground)-life::pitch(toe).apply({-.076,0,-life::ankle});
            goal.position.y+=flank*.054*brace;
            goal.position=goal.position+(heel-goal.position)*fall;
            const double angle=std::atan2(goal.orientation.x.z,goal.orientation.x.x);
            goal.orientation=life::pitch(angle*(1.-idle)*(1.-fall)+toe*fall);
        }
        hips[i]=V(0,(i?1.:-1.)*.089,0);
        delta[i]=goals[i].position-hipBasis.apply(hips[i])-V(0,sway,0);
        // Keep both targets reachable without abruptly snapping a knee
        // straight at the limit. A few millimetres remain in reserve.
        const auto d=delta[i];
        const double reach=life::thigh+life::shin-.002;
        const double cap=d.z+std::sqrt(std::max(.001,reach*reach-d.x*d.x-d.y*d.y));
        const double blend=std::max(0.,.018-std::abs(height-cap));
        height=std::min(height,cap)-blend*blend/.072;
    }
    g.bones[0]={{0,sway,height-g.ground},0,twist,drop};
    g.bones[11]={{0,0,.135},-2.1,-twist*2.12,-1.45*std::sin(phase)};
    if(reacting){
        g.attention=std::max(reacting->attention,fall);
        g.lookYaw=.64*gaze*(1.-fall);
        // A brief nod acknowledges the greeting.
        const double nod=life::smooth((2.45-reacting->conversation)/.42);
        g.lookPitch=-7.*brace-15.*fall-10.*std::sin(pi*nod)*idle;
        const double flank=style%2?1.:-1.;
        g.bones[11].yaw+=.36*gaze*(1.-fall);
        g.bones[11].pitch+=-14.*brace+39.*fall;
        if(reacting->down<=0.)g.bones[11].pitch-=42.*std::sin(pi*fall);
        g.bones[11].roll+=flank*(6.*brace+8.*fall);
        if(walkerLook(style)==3 && fall>0.){
            const double plant=life::smooth((fall-.48)/.50);
            g.plant=flank*plant;
            g.bones[11].roll+=plant*(flank*18.-g.bones[11].roll);
            g.bones[11].pitch+=plant*(46.-g.bones[11].pitch);
        }
    }
    for(int i=0;i<2;i++){
        // Two-link inverse kinematics in the plane from hip to ankle.
        V d=delta[i]-V(0,0,height);
        const double a=life::thigh,b=life::shin;
        const double knee=-std::acos(limit((d.x*d.x+d.y*d.y+d.z*d.z-a*a-b*b)/(2*a*b),-1.,1.));
        // A seated heel can rise above its hip. Keep the knee pointing
        // up by using a vertical bend plane through that ankle; the
        // upright formula would flip its roll by 180 degrees at hip level.
        const double seatedLeg=life::smooth((fall-.58)/.28);
        const auto plane=life::yaw(seatedLeg*std::atan2(d.y,d.x));
        const auto local=plane.inverse().apply(d);
        const double roll=seatedLeg==1.?0.:std::atan2(-local.y,-local.z);
        const double flex=std::atan2(local.x,seatedLeg==1.?-local.z:std::hypot(local.y,local.z))
                         -std::atan2(b*std::sin(knee),a+b*std::cos(knee));
        const auto upper=plane*life::roll(roll)*life::pitch(flex);
        g.bones[1+i]=(hipBasis.inverse()*upper).local(hips[i]);
        g.bones[5+i]={{0,0,-a},knee*life::degrees,0,0};
        g.bones[9+i]=((upper*life::pitch(knee)).inverse()*goals[i].orientation).local({0,0,-b});
        const double sideSign=i?1.:-1.;
        const double arm=(1.-idle)*sideSign*std::cos(phase-.13);
        g.bones[3+i]={{.014,.185*sideSign,.379},-8.+arm*(14.+style%5),0,-7.*sideSign};
        g.bones[7+i]={{0,0,-.307},19.+arm*6.+2.*std::sin(phase*2),0,0};
    }
    capture::locomotion(g,motion,style,.88*freeSwing);
    g.bones[11].roll-=.91*drop;
    if(reacting)for(int i=0;i<2;i++){
        const double flank=i?1.:-1.;
        g.bones[3+i].roll-=flank*(31.*brace+28.*fall);
        g.bones[3+i].pitch+=27.*brace-24.*fall;
        g.bones[7+i].pitch+=48.*brace+5.*fall;
        if(walkerLook(style)==3){
            // Raise the arm on the threat side first. Arrest the walking
            // swing as the opposite arm reaches down for support.
            const double near=flank*limit(gaze/50.,-1.,1.);
            auto& upper=g.bones[3+i];
            auto& elbow=g.bones[7+i];
            upper.pitch+=brace*(9.+16.*near);
            elbow.pitch+=brace*(6.+12.*near);
            const bool supportSide=i==(style%2);
            upper.pitch+=fall*((supportSide?-56.:-9.)-upper.pitch);
            upper.roll+=fall*(-flank*(supportSide?26.:22.)-upper.roll);
            elbow.pitch+=fall*((supportSide?17.:44.)-elbow.pitch);
            // An early protective flexion clears the approaching hood,
            // relaxing before the hand takes weight on the ground.
            if(reacting->down>0.)elbow.pitch+=23.*std::sin(pi*life::smooth(fall/.52));
        }
    }
    return g;
}

inline Mesh person(int style,int part){
    using life::loft;
    Mesh m;
    const auto& c=life::looks[style%(sizeof(life::looks)/sizeof(life::looks[0]))];
    const double sign=part%2?-1.:1.;
    const bool fitted=style%2==1, jacket=style==5||style==6||style==13;
    const RGB shoe=style%3==0?0x262a31:0xddd6c6,sole=0xbeb4a4;
    const RGB calf=c.shorts?c.skin:c.lower;
    if(part==1||part==2){
        const double width=fitted?.072:.084;
        loft(m,8,{
            {-.455,.008,0,.045,.044,calf},{-.421,.008,0,.068,.061,calf},
            {-.366,.013,0,.077,width*.92,calf},
            {-.352,.011,0,.087,width,c.lower},{-.206,.013,0,.099,width,c.lower},
            {-.069,-.004,0,.105,.088,c.lower},{.035,-.015,0,.089,.078,c.lower}
        });
    }else if(part==5||part==6){
        loft(m,8,{
            {-.442,0,0,.039,.037,calf},{-.361,-.003,0,.047,.041,calf},
            {-.20,-.021,0,.066,.057,calf},{-.095,-.016,0,.068,.064,calf},
            {-.017,.002,0,.065,.060,calf},{.037,.004,0,.048,.047,calf}
        });
    }else if(part==9||part==10){
        loft(m,8,{
            {-.077,.046,0,.122,.052,sole},{-.055,.046,0,.124,.056,shoe},
            {-.023,.052,0,.115,.054,shoe},{.024,0,0,.066,.048,shoe}
        });
        m.pole({.045,.051*sign,-.028},{.088,.045*sign,-.040},.007,c.accent,4);
    }else if(part==3||part==4){
        auto sleeve=jacket?c.top:c.skin;
        loft(m,7,{
            {-.339,-.003,0,.034,.033,sleeve},
            {-.297,0,0,.047,.045,sleeve},
            {-.2,0,0,.058,.054,sleeve},
            {-.19,0,0,.065,.064,c.top},
            {-.06,0,.004*sign,.071,.069,c.top},
            {.017,0,0,.069,.062,c.top},{.056,0,-.018*sign,.035,.034,c.top}
        });
    }else if(part==7||part==8){
        auto sleeve=jacket?c.top:c.skin;
        loft(m,7,{
            {-.264,0,-.018*sign,.033,.026,c.skin},
            {-.248,0,-.018*sign,.036,.031,sleeve},
            {-.12,.004,-.007*sign,.048,.044,sleeve},
            {-.042,0,0,.052,.047,sleeve},
            {.028,0,0,.041,.037,sleeve}
        });
        loft(m,6,{
            {-.39,.02,-.045*sign,.025,.018,c.skin},
            {-.338,.01,-.026*sign,.046,.027,c.skin},
            {-.293,0,-.022*sign,.044,.029,c.skin},
            {-.255,0,-.018*sign,.032,.026,c.skin}
        });
        if(part==7)m.pole({0,.018,-.248},{0,.016,-.224},.039,c.accent,7);
    }else if(part==0){
        loft(m,10,{
            {-.072,-.011,0,.075,.125,c.lower},{.005,-.022,0,.118,.169,c.lower},
            {.095,-.012,0,.11,.167,c.lower},{.126,-.01,0,.114,.17,c.top},
            {.164,-.01,0,.103,.124,c.top}
        });
    }else{
        double waist=fitted?.125:.158, chest=fitted?.163:.18;
        loft(m,10,{
            {1.,-.01,0,.114,.17,c.top},
            {1.08,-.009,0,.111,waist,c.top},{1.20,.005,0,.111,waist+.013,c.top},
            {1.323,.02,0,.124,chest,c.top},{1.405,.012,0,.104,.203,c.top},
            {1.452,.008,0,.078,.163,c.top},{1.488,.01,0,.066,.077,c.accent}
        });
        loft(m,8,{{1.46,.019,0,.067,.066,c.skin},{1.565,.04,0,.058,.055,c.skin}});
        loft(m,10,{
            {1.525,.089,0,.044,.041,c.skin},{1.552,.066,0,.082,.066,c.skin},
            {1.618,.048,0,.104,.081,c.skin},{1.691,.04,0,.105,.084,c.skin},
            {1.741,.03,0,.082,.067,c.skin}
        });
        loft(m,10,{
            {1.60,-.011,0,.068,.073,c.hair},{1.678,.023,0,.099,.094,c.hair},
            {1.716,.04,0,.118,.098,c.hair},{1.766,.029,0,.089,.08,c.hair},
            {1.783,.021,0,.045,.04,c.hair}
        });
        loft(m,5,{{1.601,.152,0,.018,.015,c.skin},{1.65,.138,0,.008,.007,c.skin}});
        for(int s:{-1,1}){
            m.pole({.02,.081*s,1.587},{.028,.084*s,1.634},.017,c.skin,6);
            if(style%3!=1){
                m.box({.146,.039*s,1.642},.024,.069,.042,0x21242a,-.33*s);
                m.pole({.026,.088*s,1.65},{.133,.068*s,1.646},.005,dark,4);
            }else m.box({.142,.036*s,1.642},.013,.023,.009,c.hair,-.3*s);
        }
        if(style%3!=1)m.box({.159,0,1.644},.012,.028,.009,dark);
        if(style%4==0){
            loft(m,10,{{1.695,.033,0,.124,.106,c.accent},{1.76,.03,0,.111,.10,c.accent},
                       {1.804,.026,0,.058,.057,c.accent}});
            loft(m,10,{{1.692,.141,0,.098,.093,c.accent},{1.704,.141,0,.098,.093,c.accent}});
        }else if(style%4==1){
            loft(m,8,{{1.37,-.118,0,.026,.04,c.hair},{1.516,-.101,0,.052,.051,c.hair},
                      {1.64,-.079,0,.049,.053,c.hair},{1.685,-.06,0,.04,.039,c.hair}});
        }
        if(style%3==2){
            loft(m,8,{{1.048,-.159,0,.052,.105,dark},{1.092,-.169,0,.087,.14,c.accent},
                      {1.354,-.145,0,.087,.142,c.accent},{1.423,-.118,0,.059,.102,dark}});
            for(int s:{-1,1}){
                m.pole({-.136,s*.099,1.378},{.018,s*.117,1.459},.022,dark,5);
                m.pole({.018,s*.117,1.459},{.129,s*.086,1.308},.021,dark,5);
                m.pole({.129,s*.086,1.308},{-.015,s*.157,1.12},.017,dark,5);
            }
        }else if(jacket){
            m.pole({.102,0,1.016},{.147,0,1.31},.006,c.accent,5);
            m.pole({.147,0,1.31},{.074,0,1.473},.006,c.accent,5);
        }
    }
    if(part==11)for(auto& v:m.data)v.pos.z-=1.03f;
    return m;
}
}

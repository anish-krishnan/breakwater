#include "WharfTreeSites.inl"
// Included in namespace bw after physics. Distances are metres. The origin
// is Jefferson at Taylor, X east along Jefferson, Y south towards Beach.
// Lap distance starts at the bakery and rises westbound toward Jones.
// Taylor is a free-drive connector, closed to shortcuts during an event.
// SFMTA Beach Street Quick-Build, Figure 2, east of Jones. The 42 ft
// cross section agrees with the 2023 USGS curb breaks near Y 97.7–98.2
// and Y 110.8. Use a shared mid-block width, with the F-line at the
// southern curb. Widths of individual lanes and tapers are estimates.
namespace beachPath {
constexpr double north=98.,south=110.8,park=north+1.15,rail=south-1.74;
constexpr double parkingEdge=north+2.29,divider=104.,transitEdge=south-3.25;
// USGS curb platform and canopy at Beach & Mason. The high boarding
// pad sits west of the sloping approach. A through walk passes behind.
constexpr double waitX=112.31,waitY=112.99;
constexpr double deck=119.34,slope=122.25,foot=131.,front=110.92,back=112.84;
constexpr double northPost=north-.46,southPost=south+.48;
constexpr double signal(bool inland){return inland?southPost:north-.625;}
// Keep the final southern wire support west of the boarding pad.
constexpr double support(double x,bool inland){return inland && x==122.?117.43:x;}
// Flaring back to the existing ten-metre turns keeps the lap stationing
// shared with races and the original replay. Both free-drive lanes shift.
inline double shift(Pose p){
    if(p.y<north)return 0.;
    const double t=limit((135.-std::abs(p.x))/28.,0.,1.);
    return (105.-divider)*t*t*(3.-2.*t);
}
inline double center(double x){return 105.-shift({x,105.,0.});}
}
// SFMTA Parking Meters 8vzz-qzz9, active_meter_flag=P only. Use the
// longitudinal station of each kiosk. Snap transversely to our curbs.
struct WharfKiosk {double x,y,yaw;const char* id;};
constexpr WharfKiosk wharfKiosks[]={
    {-140.08,68.8,-turn,"502-28004"},
    {-80.8,beachPath::northPost,0.,"326-04008"},{-52.5,beachPath::northPost,0.,"326-04006"},{-24.3,beachPath::northPost,0.,"326-04004"},
    {-6.22,27.,-turn,"681-27007"},{-6.22,62.8,-turn,"681-27005"},{-6.22,83.9,-turn,"681-27003"},
    {6.22,63.,turn,"681-27004"},
    {31.8,beachPath::northPost,0.,"326-03008"},{77.9,beachPath::northPost,0.,"326-03006"},{112.4,beachPath::northPost,0.,"326-03004"},
    {139.78,36.1,-turn,"562-26007"},{139.78,86.6,-turn,"562-26003"},{152.22,54.4,turn,"562-26004"}
};
// Parked cars only in the general parking portions of SFMTA atn5-adnf.
// The centre of each car is 1.15 m off our curb. Avoid commercial zones,
// the streetcar stop, fire access, intersection visibility and driveways.
struct WharfParking {double x,y,yaw;int model;std::uint32_t paint;};
inline constexpr WharfParking wharfParking[]={
    {-117.86,beachPath::park,pi,12,0xf1efe7},{-112.26,beachPath::park,pi,13,0x283b48},
    {-59.54,beachPath::park,pi,16,0x52595e},{-38.59,beachPath::park,pi,9,0x163442},
    {-31.37,beachPath::park,pi,11,0xe1ddd0},{-17.82,beachPath::park,pi,5,0x923f32},
    {21.4,beachPath::park,pi,2,0x1d2429},{27.47,beachPath::park,pi,6,0xb5ae9e},
    {60.57,beachPath::park,pi,1,0x8e9b9b},{92.1,beachPath::park,pi,3,0x315668},
    {107.4,beachPath::park,pi,8,0xd8d6cd},
    {-4.45,41.51,turn,4,0x963631},{-4.45,80.1,turn,18,0xdedddb},
    {4.45,55.9,-turn,13,0x272a30},{4.45,74.8,-turn,17,0x606669},
    {141.55,25.6,turn,10,0x232425},{141.55,32.37,turn,2,0xa39d90},
    {150.45,62.1,-turn,12,0xceccc5},{141.55,81.5,turn,3,0x862d2c}
};
// Jefferson at Taylor, northeast plaza. Distances in metres. Match the
// wheel, pedestrian and vehicle contact, and pavement occlusion. See
// Scripts/wharf-helm.py for the 2023 USGS fit and the limits of accuracy.
namespace wharfHelm {
inline constexpr physics::XY center{9.53,-10.69};
inline constexpr double yaw=.746, axle=6.35, rim=2.21, top=11.87;
inline constexpr double clearance=1.5;
}
// Small display outside the east bank on Taylor, against a window.
inline constexpr physics::XY wharfCards{7.929,87.57};
// First two bins are curb-corrected city inventory 5buk-jp7b
// (CAN-602466, CAN-621367). The Port group is a visual interpretation.
inline constexpr physics::XY wharfBins[]={
    {4.2,111.213},{152.3,111.323},{13.73,-9.458},{14.583,-9.458},
    {-7.82,-26.79},{-27.782,-40.112}
};
// Illustrative positions on clear curb segments, not a utility survey.
inline constexpr physics::XY wharfHydrants[]={
    {-48.9,5.21},{-14.7,5.18},{14.6,3.959},{124.82,-7.43},
    {130.2,3.869},{-134.1,beachPath::northPost},{-12.66,beachPath::northPost},{132.6,beachPath::northPost}
};
namespace wharfPath {
// The Phase II alignment has a separate westbound F-line reservation
// on the bay side of the two travel lanes. Model Y=0 remains the road
// datum. Keep the rail axis, platform and collision on the same curb.
// The south lip between Jones and Taylor is farther inland than the
// one in front of the east block. Heights in 10 m bins from 2023 3DEP
// returns break at y=4.7–4.8 in the west and 3.1–3.4 in the east.
constexpr double south(double station){return station<0.?4.75:3.3;}
constexpr double post(double station){return south(station)+(station<0.?.43:.85);}
// Model the changing width of the F-line reservation. 3DEP shows
// a bayward shift beside the western lot, a pinch by the crab stands,
// then a broader platform at Taylor. These transitions interpolate the
// curb break, not rail survey points. Leave room for the grate edges.
constexpr double fractionAt(double f){
    return f<0?0.:f>1.?1.:f;
}
constexpr double north(double station){
    return -5.20-2.86*fractionAt((-station-48.)/40.)-1.68*fractionAt((station+12.)/28.);
}
constexpr double railAt(double station){return north(station)+1.665;}
constexpr double overhead(double station){return north(station)-.47;}
constexpr double signal(double station){return north(station)-.613;}
constexpr double platform=34.68,track=railAt(platform);
constexpr double x=146.,height=105.,radius=10.,startX=86.;
constexpr double half=x-radius,wide=2.*half,side=height-2.*radius;
constexpr double arc=radius*turn,halfLap=wide+side+2.*arc,shift=half-startX;
inline double wrap(double s,double loop){
    const double t=std::fmod(s,loop);
    return t<0.?t+loop:t;
}
inline physics::XY radial(physics::XY p){
    return {p.x-limit(p.x,-half,half),p.y-limit(p.y,radius,height-radius)};
}
inline physics::XY normal(physics::XY p){
    const auto v=radial(p);
    const double r=v.magnitude();
    return r>1.e-8?v*(1./r):physics::XY{0.,p.y<height*.5?-1.:1.};
}
inline double tramShift(Pose p){
    if(p.x>=-130.)return 0.;
    return 1.55*limit((p.y-48.)/18.,0.,1.)*limit((106.-p.y)/10.,0.,1.);
}
inline double offset(double x0,double y0){return radial({x0,y0}).magnitude()-radius;}
}
constexpr double wharfLength=2.*wharfPath::halfLap;
// Racing measures progress at the centreline for all lanes. The replay
// instead counts actual metres travelled along the longer outside lane.
inline Pose wharfRoute(double distance,double offset=0.,bool laneDistance=false){
    namespace w=wharfPath;
    const double r=w::radius+offset;
    const double scale=laneDistance?r:w::radius;
    const double bend=scale*turn,halfLoop=w::wide+w::side+2.*bend;
    double d=w::wrap(distance+w::shift,2.*halfLoop);
    const bool second=d>=halfLoop;
    if(second)d-=halfLoop;
    Pose p;
    if(d<w::wide)p={w::half-d,-offset,pi};
    else if(d<w::wide+bend){
        const double a=(d-w::wide)/scale;
        p={-w::half-r*std::sin(a),w::radius-r*std::cos(a),pi-a};
    }else if(d<w::wide+bend+w::side)
        p={-w::x-offset,w::radius+(d-w::wide-bend),turn};
    else {
        const double a=(d-w::wide-bend-w::side)/scale;
        p={-w::half-r*std::cos(a),w::height-w::radius+r*std::sin(a),turn-a};
    }
    return second?Pose{-p.x,w::height-p.y,p.yaw-pi}:p;
}
inline double wharfStation(double x,double y){
    namespace w=wharfPath;
    const bool second=x>w::half || (x>=-w::half && y>w::height*.5);
    if(second){x=-x;y=w::height-y;}
    double d;
    if(x>=-w::half)d=w::half-x;
    else if(y<w::radius)d=w::wide+w::radius*std::atan2(-w::half-x,w::radius-y);
    else if(y<=w::height-w::radius)d=w::wide+w::arc+y-w::radius;
    else d=w::wide+w::arc+w::side+w::radius*std::atan2(y-w::height+w::radius,-w::half-x);
    return w::wrap(d+(second?w::halfLap:0.)-w::shift,wharfLength);
}
inline double wharfApproach(double station){
    namespace w=wharfPath;
    const double d=w::wrap(station+w::shift,w::halfLap);
    if(d<w::wide)return w::wide-d;
    if(d>=w::wide+w::arc && d<w::wide+w::arc+w::side)return w::wide+w::arc+w::side-d;
    return 0.;
}

// Signed distance to the nearest road edge. Vertical streets stop at
// Jefferson and Beach. Extending their asphalt into the plaza floats feet.
inline double wharfCurb(double x,double y){
    const double vertical=std::min(std::abs(x),std::abs(std::abs(x)-146.))-5.6;
    return std::min({std::max({wharfPath::north(x)-y,y-wharfPath::south(x),std::abs(x)-151.6}),
                     std::max({beachPath::north-y,y-beachPath::south,std::abs(x)-151.6}),
                     std::max({vertical,-y,y-105.}),
                     std::max({std::abs(x)-4.4,11.5+y,-43.5-y})});
}
// Ground returns from the 2023 USGS CA_SanFrancisco_1_B23 point cloud.
// Medians within 4 m of DataSF centerline junctions, NAVD88 metres.
// Jefferson at Taylor (3.29 m) is our datum. Keep each intersection flat
// along its crossing and blend between the measured grades on side streets.
inline double wharfGrade(double x,double y){
    const double west=limit(-x/146.,0.,1.),east=limit(x/146.,0.,1.);
    const double jefferson=.02*west+.12*east;
    const double beach=.38+.46*west-.21*east;
    const double inland=limit((y-3.6)/95.8,0.,1.);
    return (jefferson+(beach-jefferson)*inland)*limit((y+31.5)/20.,0.,1.);
}
inline double wharfGround(double x,double y){
    return wharfGrade(x,y)+.14*limit((wharfCurb(x,y)+.04)/.08,0.,1.);
}

// Project onto the union of five street corridors and the plaza. Bounds
// already include walking clearance. Use a larger inset for chassis caps.
inline physics::XY wharfProjection(physics::XY p,double inset,bool race,bool tram){
    using physics::XY;
    XY best{};
    double nearest=1.e24;
    auto box=[&](double xl,double xr,double yt,double yb){
        const XY q{limit(p.x,xl,xr),limit(p.y,yt,yb)};
        const double d=(q-p).dot(q-p);
        if(d<nearest){best=q;nearest=d;}
    };
    const double outer=154.-inset,sidewalk=8.-inset,back=7.7-inset;
    box(-outer,outer,-8.7+inset,back);
    box(-outer,-49.-inset,-10.8+inset,back);
    box(-5.98+inset,outer,-10.8+inset,back);
    if(!race){
        box(-5.44+inset,46.-inset,-18.+inset,back);
        box(-5.44+inset,7.95-inset,-42.85+inset,back);
        // The striped crossing leads to the tables and fleet overlook.
        // Keep vehicle chassis on the Taylor approach.
        if(inset==0.)box(-30.97,6.,-42.62,-24.43);
    }
    box(-outer,outer,105.-sidewalk,105.+sidewalk);
    // On foot the building line matters. Keep the inner walk between the
    // shortened paving and the meters, including the Jones parking lot.
    if(inset==0.){
        box(-139.6,139.6,96.54,99.);
        box(-116.,-77.,95.93,97.);
        box(106.,134.,112.,114.65);
    }
    for(double x:{-146.,0.,146.})
        if(!race || x!=0.)box(x-sidewalk,x+sidewalk,0.,105.);
    // Recessed shop doors, curbside parking meters and the diner return.
    if(inset==0.)box(-9.02,-6.35,51.2,92.85);
    const bool arcade=inset==0. && best.y>=51.2 && best.y<=92.85;
    if(!arcade && best.y>=49.9 && best.y<94. && best.x>-12. && best.x<0.)
        best.x=std::max(best.x,-7.15+inset);
    if(best.x>=-55. && best.x<-10. && best.y>110.)
        best.y=std::min(best.y,111.75-inset);
    auto column=[&](XY center,double clearance){
        XY delta=best-center;
        if(delta.dot(delta)<clearance*clearance){
            const double lengthM=delta.magnitude();
            best=center+(lengthM>.00001?delta*(clearance/lengthM):XY{0.,clearance});
        }
    };
    // The rack sits against a wall. Push toward the pavement to prevent
    // a trapped character between the carousel and the display window.
    if(best.x>5. && best.x<10. && std::abs(best.y-wharfCards.y)<.66+inset){
        const double r=.66+inset,dy=best.y-wharfCards.y;
        best.x=std::min(best.x,wharfCards.x-std::sqrt(std::max(0.,r*r-dy*dy)));
    }
    column(wharfHelm::center,wharfHelm::clearance+inset);
    for(auto h:wharfHydrants)if(std::abs(h.x-best.x)<.68+inset)column(h,.583+inset);
    // At most one of the 24 signal masts can touch a capsule.
    if(std::abs(best.y)<10. || std::abs(best.y-105.)<9.){
        const double crossing=146.*std::round(best.x/146.);
        const bool beach=best.y>50.;
        column({crossing+std::copysign(6.57,best.x-crossing),
                beach?beachPath::signal(best.y>105.):(best.y<0.?wharfPath::signal(crossing+std::copysign(6.57,best.x-crossing)):wharfPath::south(best.x)+.625)},.492+inset);
    }
    if(best.y<-21. && best.x<9.){
        auto bench=[&](double x,double y,double dx,double dy,double r){
            const XY q{limit(best.x,x-dx,x+dx),limit(best.y,y-dy,y+dy)};
            column(q,r+inset);
        };
        for(double sign:{-1.,1.})for(double y:{-25.,-30.8,-35.2,-41.9})
            column({sign*4.85,y},.39+inset);
        if(best.x<-5.){
            column({-6.46,-29.75},.92+inset);
            if(best.y<-35.)for(double x:{-12.,-16.4,-20.8,-25.2})
                for(double y:{-37.15,-40.59})bench(x,y,.94,.67,.46);
            if(best.y>-32.6 && best.x<-11. && best.x>-25.){
                const double t=limit(best.x,-23.,-13.);
                column({t,-29.68+.81*std::sin((t+13.)*.81)},1.);
            }
            if(best.y>-28.5)bench(-12.1,-25.64,2.94,.9,.49);
            for(double y:{-27.,-32.7,-38.4})bench(-29.86,y,0.,1.16,.68);
            for(double x:{-26.8,-9.1})for(double y:{-28.95,-41.6})column({x,y},1.02);
        }
    }
    for(const auto& site:wharfTrees){
        if(std::abs(site.x-best.x)>1.+inset || std::abs(site.y-best.y)>1.+inset)continue;
        column({site.x,site.y},(site.family==WharfTree::Palm?.69:.45)+inset);
    }
    if(best.y< -7. || best.y>109.){
        // The paired trash and recycling cans east of the wheel have no
        // walkable gap. A single capsule avoids projecting back into either.
        for(int i=0;i<int(sizeof(wharfBins)/sizeof(wharfBins[0]));++i){
            if(i==2){
                column({limit(best.x,wharfBins[2].x,wharfBins[3].x),wharfBins[2].y},.637+inset);
                ++i;
            }else column(wharfBins[i],.637+inset);
        }
    }
    if(best.y<-6. && std::abs(best.x-26.9)<2.)column({26.9,-8.348},.519+inset);
    if(best.y>108. && best.x>105.){
        // A car cannot fit between the platform and the building. Inside
        // a deep contact use the road-facing envelope of the three capsules.
        // Projecting toward the sidewalk would trap the car against the
        // street limit on the next tick. The walk behind them stays open.
        if(inset>0. && best.x<134.){
            auto envelope=[&](double x,double y,double radius){
                const double gap=best.x-x;
                const double r=radius+inset;
                if(std::abs(gap)<r)best.y=std::min(best.y,y-std::sqrt(r*r-gap*gap));
            };
            envelope(limit(best.x,beachPath::waitX-2.31,beachPath::waitX+2.31),beachPath::waitY,1.058);
            envelope(beachPath::support(122.,true),beachPath::southPost,.43);
            envelope(limit(best.x,beachPath::deck,beachPath::foot),(beachPath::front+beachPath::back)*.5,
                     (beachPath::back-beachPath::front)*.5+.323);
        }
        column({limit(best.x,beachPath::waitX-2.31,beachPath::waitX+2.31),beachPath::waitY},1.058+inset);
        column({limit(best.x,beachPath::deck,beachPath::foot),(beachPath::front+beachPath::back)*.5},
               (beachPath::back-beachPath::front)*.5+.323+inset);
        column({135.43,111.6},.511+inset);
    }
    if(best.x<-150. && best.y>92.)column({-152.16,95.96},.523+inset);
    if(std::abs(best.y-82.)<2.5 && best.x>5.)for(double s:{-1.,1.})
        column({limit(best.x,6.762,7.538),82.+s*.656},.384+inset);
    if(std::abs(best.y-beachPath::northPost)<2. && best.x< -126.)
        column({limit(best.x,-130.838,-128.562),97.396},.524+inset);
    if(std::abs(best.y-82.81)<1.72 && best.x>5.)
        column({limit(best.x,6.38,7.91),82.81},.411+inset);
    // Only the closest of the twenty catenary posts can be in range.
    if(std::abs(best.y)<10.){
        const double n=limit(std::round((std::abs(best.x)-18.)/26.),0.,4.);
        const double station=std::copysign(18.+n*26.,best.x);
        column({station,best.y<0.?wharfPath::overhead(station):wharfPath::post(station)},.43+inset);
    }
    if(best.y<-7. && best.x<-59. && best.x>-133.){
        const double bx=-128.+16.*limit(std::round((best.x+128.)/16.),0.,4.);
        column({limit(best.x,bx-1.07,bx+1.07),-9.68},.63+inset);
    }
    for(auto& k:wharfKiosks)if(std::abs(best.y-k.y)<1.+inset)column({k.x,k.y},.589+inset);
    if(best.y>94.){

        const double n=limit(std::round((std::abs(best.x)-18.)/26.),0.,4.);
        const bool inland=best.y>105.;
        const double station=beachPath::support(std::copysign(18.+n*26.,best.x),inland);
        column({station,beachPath::signal(inland)},.43+inset);
    }
    if(best.x<-149. && best.y>15.)
        for(double y:{19.,44.,69.,91.})column({-152.24,y},.44+inset);
    // Rounded collision footprint shared by orbit rays, people and the
    // five chassis sample points. Cull before projecting into local axes.
    if((best.y>97.-inset && best.y<104.+inset) ||
       (best.y>20. && best.y<88. && (std::abs(best.x)<8. || best.x>138.))){
        for(const auto& vehicle:wharfParking){
            double x=best.x-vehicle.x,y=best.y-vehicle.y;
            if(std::abs(x)>3.7+inset || std::abs(y)>3.7+inset)continue;
            const bool along=vehicle.yaw==pi;
            const double l=along?1.856:.674,w=along?.674:1.856;
            if(std::abs(x)>l+.64+inset || std::abs(y)>w+.64+inset)continue;
            XY near{limit(x,-l,l),limit(y,-w,w)};
            if(x==near.x && y==near.y){
                if(l-std::abs(x)<w-std::abs(y))best.x=vehicle.x+std::copysign(l+.64+inset,x);
                else best.y=vehicle.y+std::copysign(w+.64+inset,y);
            }else column({vehicle.x+near.x,vehicle.y+near.y},.64+inset);
        }
    }
    // The PCCs hold at Jones & Beach and Jefferson & Taylor. Keep
    // rounded bumper ends so a pedestrian can pass the boarding doors.
    if(tram && !race){
        auto streetcar=[&](double x,double y,double w,double h){
            const XY center{limit(best.x,x-w,x+w),limit(best.y,y-h,y+h)};
            if((best-center).dot(best-center)<1.e-12){
                const double dx=best.x-x,dy=best.y-y;
                if(w-std::abs(dx)<h-std::abs(dy))
                    best.x=x+std::copysign(w+.55+inset,dx);
                else best.y=y+std::copysign(h+.55+inset,dy);
            }else column(center,.55+inset);
        };
        if(best.x<-146. && best.y>74. && best.y<96.)streetcar(-149.6,85.,1.12,6.75);
        if(best.x>24. && best.x<45. && best.y<0.)streetcar(wharfPath::platform,wharfPath::track,6.75,1.12);
    }
    return best;
}
// A chassis cap can be inside more than one solid after a hard contact.
// Resolve the overlapping constraints in this tick. The nearest legal point
// is normally already stable. Only at a trapped corner do we search back
// toward the middle of Beach, keeping the same station along the block.
inline physics::XY wharfSurface(physics::XY p,double inset=0.,bool race=false,bool tram=true){
    auto project=[&](physics::XY q){return wharfProjection(q,inset,race,tram);};
    auto q=project(p);
    if(inset<=0. || q.y<95. || std::abs(q.x)>153. || (q-p).dot(q-p)<1.e-12)return q;
    for(int i=0;i<3;++i){
        const auto next=project(q);
        if((q-next).dot(q-next)<1.e-12)return q;
        q=next;
    }
    const auto stable=[&](physics::XY a){
        const auto err=a-project(a);
        return err.dot(err)<1.e-12;
    };
    physics::XY clear{q.x,beachPath::divider};
    if(!stable(clear))return q;
    for(int i=0;i<12;++i){
        const auto middle=(q+clear)*.5;
        if(stable(middle))clear=middle;
        else q=middle;
    }
    return clear;
}
inline bool wharfClear(double x,double y,bool tram=true){
    const physics::XY p{x,y};
    const auto d=wharfSurface(p,0.,false,tram)-p;
    return d.dot(d)<1.e-10;
}

// The reflection atlas reserves its last row for the Taylor connector.
// Keep the continuous perimeter and the spur separate at the wrap seam.
namespace wharfPath {
constexpr int perimeterViews=112,connectorViews=16;
constexpr double spacing=wharfLength/perimeterViews;
inline Pose capture(int index){
    if(index<perimeterViews)return wharfRoute(index*spacing);
    return {0.,(index-perimeterViews)*height/(connectorViews-1),turn};
}
struct Lookup {double index,across,yaw;};
inline Lookup reflection(double px,double py,bool connector){
    if(connector)return {perimeterViews+limit(py/height,0.,.999999)*(connectorViews-1),-px,turn};
    const double s=wharfStation(px,py);
    return {s/spacing,offset(px,py),wharfRoute(s).yaw};
}
inline Lookup reflection(Pose p){
    return reflection(p.x,p.y,std::abs(p.x)<8. && p.y>3.6 && p.y<beachPath::north);
}
}

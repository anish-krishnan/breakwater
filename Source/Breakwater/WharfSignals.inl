// Six signalized intersections in the SFMTA Traffic Signals inventory
// (DataSF ybh5-27n2). The phase lengths are a gameplay approximation,
// with explicit all-red clearance. Closed-course modes use flashing amber.
namespace wharfSignals {
enum Aspect { Stop, Caution, Go, Off };
constexpr double period=42.;
inline bool inbound(int i){return i%2==1 && i!=5;}
// Mirror X so both directions can reuse the six approach stop bars.
inline double progress(int i,Pose p){
    return wharfStation(inbound(i)?-p.x:p.x,p.y);
}
inline Aspect aspect(double time,bool crossing,bool closed=false){
    if(closed)return std::fmod(time,1.)<.5?Caution:Off;
    const double t=wharfPath::wrap(time,period);
    if(crossing)return t<24.?Stop:t<38.?Go:t<41.?Caution:Stop;
    return t<20.?Go:t<23.?Caution:Stop;
}
struct StopBar {double station;bool across;};
inline constexpr StopBar lines[]={
    {86.-8.84,false}, {86.+135.49,false},
    {86.+136.+wharfPath::arc+82.7,true},
    {wharfPath::halfLap+86.-8.84,false}, {wharfPath::halfLap+86.+135.49,false},
    {wharfPath::halfLap+86.+136.+wharfPath::arc+82.7,true}
};
inline double distanceToStop(double station,double front,double speed,double time){
    double distance=1.e8;
    for(const auto& line:lines){
        double gap=wharfPath::wrap(line.station-station,wharfLength)-front;
        if(gap<-.05 || gap>40.)continue;
        const auto state=aspect(time,line.across);
        // Continue through amber if already too close to brake smoothly.
        if(state==Go || (state==Caution && gap<.6+speed*speed/9.7 && speed>.8))continue;
        distance=std::min(distance,gap);
    }
    return distance;
}
}

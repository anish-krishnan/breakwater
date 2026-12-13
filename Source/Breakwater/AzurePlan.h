#pragma once
#include <cmath>
#include <initializer_list>

namespace bw::azure {
// Metres in the same coordinate system as the first row of Frontages.
// Centreline of the open doors and the clear, furnished hall behind them.
constexpr double x=-6.30, street=-10., floor=.133, throat=-12.96;
constexpr double rail=1.06, table=2.88, counter=-18.05;
struct Bounds {double left,right,back,front;};
constexpr Bounds passage(double radius){
    return {x-rail+radius,x+rail-radius,throat-.86,-8.3};
}
constexpr Bounds lobby(double radius){
    return {x-table+radius,x+table-radius,counter+radius,throat-radius};
}
inline bool near(double a,double b){return std::abs(a-x)<3.2 && b<-8. && b>-19.;}
inline bool inside(double a,double b,double radius){
    for(auto area:{passage(radius),lobby(radius)})
        if(a>=area.left && a<=area.right && b>=area.back && b<=area.front)return true;
    return false;
}
} // namespace bw::azure

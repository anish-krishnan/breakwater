// Original periodic contour-feather relief. R and G encode the direction
// of the vane normal, B the shadow of the feather immediately above it.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>

namespace {
constexpr int N=512,rows=13,cols=12;
double seed(int x,int y,int k){
    uint32_t h=((x+cols)%cols)*0x83de0a9U+((y+rows)%rows)*0x1f56353U+k*0x913c4dfU;
    h=(h^(h>>16))*0x7feb352dU;
    h=(h^(h>>15))*0x846ca68bU;
    return (h^(h>>16))/4294967295.;
}
double sq(double v){return v*v;}
double smooth(double t){t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);}
struct Sample {double h,tone;};
Sample vane(double u,double v){
    double x=u*cols+.17*std::sin(v*12.56637061)+.071*std::cos(u*18.84955592);
    double y=v*rows+.095*std::sin(u*43.98229715)+.14*std::cos(v*18.84955592);
    Sample out={0.,.5};
    // Stack courses toward the head. Tilt and stagger advance independently.
    for(int j=int(std::floor(y))+1;j>=int(std::floor(y))-2;j--){
        double d=y-j,shift=x-seed(0,j,46)*.64-.09*d;
        int mid=int(std::round(shift));
        for(int i=mid-1;i<=mid+1;i++){
            double a=seed(i,j,0),b=seed(i,j,1),c=seed(i,j,2);
            double q=shift-i+.15*(b-.5)+.21*(c-.5)*d;
            double l=.76+.48*a-.69*sq(q)-2.21*sq(sq(q));
            double shaft=std::abs(q+.048*std::sin(4.*d+5.*c));
            double barb=d+.91*shaft+.044*std::cos(4.*q+d*3.);
            double noise=std::sin(66.*barb+a*24.)*.4+std::sin(89.*barb+18.*a)*.28+
                std::sin(123.*barb+14.*b)*.32;
            double edge=l-d+.047*noise;
            double blend=smooth((edge+.085)*6.)*smooth((d+.73)*2.3)*smooth((.68-std::abs(q))*7.);
            double relief=.08+.49*smooth(edge*1.56)+.065*noise+.08*std::exp(-sq(shaft*18.));
            double value=.32+.23*b+.15*noise+.19*std::exp(-sq(shaft*18.))-
                .31*std::exp(-sq((edge+.061)*5.))+.13*std::exp(-sq((edge-.109)*6.4));
            out.h+=(relief-out.h)*blend;
            out.tone+=(value-out.tone)*blend;
        }
    }
    return out;
}
}
int main(){
    std::ofstream out("Build/Lighting/T_WharfPlumage.tga",std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    const unsigned char header[]={0,0,2,0,0,0,0,0,0,0,0,0,0,N/256,0,N/256,24,32};
    out.write(reinterpret_cast<const char*>(header),18);
    static Sample map[N][N];
    for(int y=0;y<N;y++)for(int x=0;x<N;x++)map[y][x]=vane((x+.5)/N,(y+.5)/N);
    auto channel=[&](double v){out.put(char(uint8_t(std::clamp(v,0.,1.)*255.+.5)));};
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        channel(map[y][x].tone);
        channel(.5+.86*(map[(y+N-1)%N][x].h-map[(y+1)%N][x].h));
        channel(.5+.86*(map[y][(x+N-1)%N].h-map[y][(x+1)%N].h));
    }
}

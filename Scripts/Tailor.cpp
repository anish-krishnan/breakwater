// A single linear sample for knitted shirts, the checked overshirt and fleece.
// RG stores signed fine relief, B stores seam shadow, yarn and fold contrast,
// A stores a second, optional checked pattern. All lengths are in metres.
// clang++ -std=c++17 -O2 Scripts/Tailor.cpp -o /tmp/tailor
// /tmp/tailor Build/Crowd/T_Tailor.tga
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace {
double hash(int x,int y){
    uint32_t h=uint32_t(x)*0x85937433u+uint32_t(y)*0x41c64e6du;
    h=(h^(h>>16))*0x7feb352du;
    h=(h^(h>>15))*0x846ca68bu;
    return (h^(h>>16))/4294967295.-.5;
}
double noise(double u,double v){
    const int x=int(std::floor(u)),y=int(std::floor(v));
    auto cubic=[](double t){return t*t*(3.-2.*t);};
    const double a=cubic(u-x),b=cubic(v-y);
    return (hash(x,y)*(1.-a)+hash(x+1,y)*a)*(1.-b)
         + (hash(x,y+1)*(1.-a)+hash(x+1,y+1)*a)*b;
}
constexpr double tau=6.283185307179586;
double wool(double x,double y){
    // Heathered yarn and a herringbone twill. Mip filtering averages
    // opposing slopes to zero when the thread spacing is subpixel.
    const double a=noise(x*294.,y*531.);
    const double b=noise(y*103.,x*242.);
    const double twill=std::sin(tau*(y*261.+.83*std::abs(std::remainder(120.*x,2.)))+.63*a);
    return .11*twill+.61*a+.45*b+.25*noise(x*41.,y*105.);
}
double bump(double x,double radius){
    double q=x/radius;
    return std::exp(-q*q);
}
double check(double x){
    const double d=std::abs(std::remainder(x,.076));
    return .61-.33*bump(d,.017)-.21*bump(d-.019,.0033)+.28*bump(d-.027,.0019)
        +.13*bump(d-.031,.00092)-.072*bump(d-.006,.0018);
}
double seam(double d,double along){
    const double thread=std::sin(tau*along/.0043);
    return -.228*bump(d,.0017)-.063*bump(d,.008)
         +(.135+.076*thread)*bump(d-.0031,.0012)+.083*bump(d-.0065,.0011);
}
}

int main(int argc,char**argv){
    if(argc!=2)return 1;
    FILE* output=std::fopen(argv[1],"wb");
    if(!output)return 2;
    constexpr uint8_t header[]={0,0,2,0,0,0,0,0,0,0,0,0,0,4,0,4,32,40};
    std::fwrite(header,1,sizeof header,output);
    constexpr double h=.4/1024.;
    for(int v=0;v<1024;++v)for(int u=0;u<1024;++u){
        const double x=(u+.5)*2.*h-.4,y=(v+.5)*2.*h;
        const double side=std::abs(x);
        const double shoulder=.168-.08*(y-.17)+.011*std::sin(y*21.);
        const double placket=shoulder-side;
        const double yoke=y-.213+.030*bump(side-.188,.07);
        const double tension=noise(x*12.,y*4.);
        const double drape=noise(12.*x+2.*std::sin(y*6.),y*6.);
        const double wrinkle=noise((x+side)*3.2+5.*x,y*47.+drape*3.5);
        const double stitches=seam(placket,y)*bump(y-.225,.2)
            +seam(yoke,x)*std::clamp(placket*230.,0.,1.);
        const double fibre=wool(x,y);
        const double pucker=noise(x*83.,y*21.)*bump(yoke,.032);
        const double color=.5+stitches+.32*fibre+.12*tension+.11*drape+.14*pucker
            +(.06+.093*bump(y-.52,.12))*wrinkle+.09*noise(87.*x,79.*y);
        const double dx=.5+.91*(wool(x-h,y)-wool(x+h,y));
        const double dy=.5+.91*(wool(x,y-h)-wool(x,y+h));
        const double plaid=.10+.44*(check(x+.004*tension+.008*drape)+check(y+.002*wrinkle+.006*tension));
        for(double c:{color,dy,dx,plaid})std::fputc(int(255.*std::clamp(c,0.,1.)+.5),output);
    }
    const bool failed=std::ferror(output)!=0;
    return std::fclose(output)!=0 || failed;
}

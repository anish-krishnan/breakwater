// Periodic choppy-water tangents. Integral wave vectors make the tile seamless.
// The material advects two scales in different directions around the marina.
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>
#include <algorithm>
int main(){
    constexpr int size=512;
    constexpr double tau=6.283185307179586;
    std::vector<double> dx(size*size),dy(dx);
    unsigned seed=0x47414C45;
    auto random01=[&](){seed=1664525u*seed+1013904223u;return double(seed)/4294967296.;};
    for(int j=0;j<196;j++){
        const double theta=(random01()+random01()-1.)*.94+.23;
        const double freq=std::pow(2.,1.4+6.*random01());
        const int u=int(std::round(freq*std::cos(theta))),v=int(std::round(freq*std::sin(theta)));
        const double phase=tau*random01(),scale=.029*std::pow(freq/7.,-.18)/freq;
        double wave[size];
        for(int i=0;i<size;i++)wave[i]=std::cos(phase+tau*i/size)*scale;
        for(int y=0;y<size;y++)for(int x=0;x<size;x++){
            const double gradient=wave[(x*u+y*v)&(size-1)];
            dx[y*size+x]+=u*gradient;
            dy[y*size+x]+=v*gradient;
        }
    }
    std::ofstream out("Build/Lighting/T_Sea_N.tga",std::ios::binary);
    uint8_t head[18]={0,0,2};
    head[13]=head[15]=size/256;
    head[16]=24;head[17]=32;
    out.write(reinterpret_cast<const char*>(head),18);
    double rms=0.;
    for(size_t i=0;i<dx.size();i++){
        double l=dx[i]*dx[i]+dy[i]*dy[i];
        double norm=1/std::sqrt(1+l);rms+=l;
        for(double val:{1.,-dy[i],-dx[i]})out.put(char(uint8_t(127.5+127.5*val*norm+.5)));
    }
    printf("Wave map %dx%d RMS slope %.3f\n",size,size,std::sqrt(rms/dx.size()));
    return !out.good();
}

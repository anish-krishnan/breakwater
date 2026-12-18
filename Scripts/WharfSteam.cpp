// Three tileable fields for the small plumes over the boil pots: density
// and two independent distortion channels. Original periodic value noise.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
static double field(int seed,double u,double v,int scale){
    auto lattice=[&](int x,int y){
        uint32_t h=(x%scale)*0x4f9939adU+(y%scale)*0x1ef1565bU+seed*0x715517U;
        h=(h^(h>>16))*0x7feb352dU;
        h=(h^(h>>15))*0x846ca68bU;
        return (h^(h>>16))/4294967295.;
    };
    const int x=int(u*scale),y=int(v*scale);
    auto mix=[](double a,double b,double t){return a+(b-a)*(t*t*(3.-2.*t));};
    return mix(mix(lattice(x,y),lattice(x+1,y),u*scale-x),
               mix(lattice(x,y+1),lattice(x+1,y+1),u*scale-x),v*scale-y);
}
int main(){
    std::ofstream out("Build/Lighting/T_WharfVapour.tga",std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    const unsigned char header[]={0,0,2,0,0,0,0,0,0,0,0,0,0,1,0,1,24,32};
    out.write(reinterpret_cast<const char*>(header),18);
    for(int y=0;y<256;y++)for(int x=0;x<256;x++)for(int k=2;k>=0;k--){
        double c=.5;
        for(int i=0;i<6;i++)c+=(field(19*k+i,(x+.5)/256.,(y+.5)/256.,(k?4:7)<<i)-.5)*.671*std::pow(.61,i);
        out.put(char(std::clamp(c,0.,1.)*255.+.5));
    }
}

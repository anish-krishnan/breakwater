// Prepare the public-domain environment for the mobile sky, BVH reflections
// and analytic sunlight. Radiance RGBE scanlines are stored north pole first.
// Source: https://polyhaven.com/a/kloofendal_38d_partly_cloudy_puresky (CC0).
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <vector>
#include <cstdio>
#include <string>
using Pixel=std::array<unsigned char,4>;
constexpr int w=4096,h=2048;
constexpr double pi=3.141592653589793;
static double channel(Pixel p,int j){return std::ldexp(double(p[j]),int(p[3])-136);}
int main(){
    std::ifstream src("Build/Surfaces/Kloofendal.hdr",std::ios::binary);
    std::string line;
    while(std::getline(src,line)&&line!="-Y 2048 +X 4096"){}
    if(!src)throw std::runtime_error("Expected the 4K Kloofendal Pure Sky Radiance file");
    src.exceptions(std::ios::failbit|std::ios::badbit);
    std::vector<Pixel> dome(w*h);
    int top=0;
    for(int y=0;y<h;++y){
        Pixel key;
        src.read(reinterpret_cast<char*>(key.data()),4);
        if(key!=Pixel{2,2,16,0})throw std::runtime_error("Invalid RLE scanline");
        for(int j=0;j<4;++j)for(int i=0;i<w;){
            int n=src.get();
            const bool same=n>128;
            if(same)n-=128;
            if(n<=0||i+n>w)throw std::runtime_error("Invalid run");
            int value=same?src.get():0;
            while(n-->0)dome[y*w+i++][j]=same?value:src.get();
        }
        for(int x=0;x<w;x++)if(channel(dome[y*w+x],1)>channel(dome[top],1))top=y*w+x;
    }
    double peak=channel(dome[top],1);
    double xsum=0,ysum=0,weight=0;
    for(int i=0;i<w*h;i++){
        double v=channel(dome[i],1);
        if(v>peak*.25){weight+=v;xsum+=v*((i%w)+.5);ysum+=v*((i/w)+.5);}
    }
    double sunU=xsum/weight/w,sunV=ysum/weight/h;
    printf("sun UV %.8f %.8f elevation %.5f peak %.2f\n",sunU,sunV,90.-180.*sunV,peak);
    // Dome UV0 ranges from the zenith to 0.2 radians below the horizon.
    // Rotate the environment so the sun is on the city side of Jefferson.
    // Reproject the photographed hemisphere to the physical light. A
    // constant vertical translation gives two suns and a broken horizon.
    // Vertical scaling in tangent space preserves the pole and horizon.
    const double altitude=28.29369*pi/180.;
    const double vertical=std::tan((.5-sunV)*pi)/std::tan(altitude);
    constexpr int width=3072,height=1024;
    std::ofstream out("Build/Lighting/T_WharfSky.tga",std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    unsigned char header[18]={0,0,2};
    header[13]=width/256; header[15]=height/256; header[16]=24; header[17]=32;
    out.write(reinterpret_cast<char*>(header),18);
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        double sum[3]={};
        for(double dy:{.25,.75})for(double dx:{.25,.75}){
            const double u=sunU+(x+dx)/width-.5-148./360.;
            const double theta=pi*.5-(y+dy)/height*(pi*.5+.2);
            const double v=.5-std::atan(vertical*std::tan(theta))/pi;
            const auto p=dome[int(std::min(.498,v)*h)*w+int((u-std::floor(u))*w)%w];
            const double peakRGB=std::max({channel(p,0),channel(p,1),channel(p,2)});
            // Thin the marine layer in linear light. Separate the bright,
            // neutral cloud tops from the blue air in the scan. Keeping
            // their edge detail avoids tinting white clouds or the sun blue.
            const double red=channel(p,0),blue=channel(p,2);
            const double elevation=std::max(0.,theta);
            const double z=std::sin(elevation);
            const double facing=std::cos(elevation)*std::cos(altitude)*
                std::cos(2.*pi*(u-sunU))+z*std::sin(altitude);
            const double angle2=std::max(0.,2.-2.*facing);
            const double halo=1./(1.+15.*angle2);
            const double air=std::exp(-5.4*z),marine=std::exp(-19.*z);
            const double grey=red/std::max(blue,.00001);
            const double mask=std::clamp((grey-.79-.10*marine)*5.2,0.,1.);
            const double cloud=mask*mask*(3.-2.*mask)*(.16+.59*z)*(1.-marine);
            const double sun=1./(1.+425.*angle2);
            const double clear[]={
                .024+.117*air+.178*marine+.285*halo,
                .132+.169*air+.143*marine+.267*halo,
                .351+.241*air+.042*marine+.181*halo};
            for(int j=0;j<3;j++){
                const double light=std::min(1.,channel(p,j)/(.28+.81*peakRGB));
                const double scatter=clear[j]+(.88-.16*j)*sun;
                sum[j]+=.25*std::min(1.,scatter+cloud*std::max(0.,light-scatter));
            }
        }
        for(int j:{2,1,0}){
            double c=sum[j];
            c=c<=.0031308?12.92*c:1.055*std::pow(c,1./2.4)-.055;
            out.put(static_cast<char>(std::lround(255*c)));
        }
    }
}

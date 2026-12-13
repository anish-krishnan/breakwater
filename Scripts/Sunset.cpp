// Bake the sky dome for the mobile renderer. Angles are in radians, colors are
// authoring-space sRGB. No UV seam: the cloud layers sample in world direction.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <thread>
#include <vector>

namespace {
constexpr double pi=3.141592653589793, sunAz=24*pi/180, sunEl=10*pi/180;
constexpr int width=3072,height=1024;
struct C {
    double r,g,b;
    C operator*(double s)const{return {r*s,g*s,b*s};}
    C operator+(C x)const{return {r+x.r,g+x.g,b+x.b};}
};
template <class T> T blend(T a,T b,double f){return a*(1-f)+b*f;}
double clamp01(double x){return std::clamp(x,0.,1.);}
double smooth(double x){return x*x*(3-2*x);}
double fade(double a,double b,double x){return smooth(clamp01((x-a)/(b-a)));}
double hash(unsigned x,unsigned y){
    unsigned h=x*0x9e3779b1u+y*0x68e31da4u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
    return double(h)/4294967296.;
}
double noise(double x,double y){
    int i=int(std::floor(x)),j=int(std::floor(y));
    double a=smooth(x-i),b=smooth(y-j);
    return blend(blend(hash(i,j),hash(i+1,j),a),blend(hash(i,j+1),hash(i+1,j+1),a),b);
}
double fbm(double x,double y,int n=6,double fall=.53){
    double sum=0,amp=1,norm=0;
    for(int i=0;i<n;++i){
        sum+=noise(x,y)*amp;norm+=amp; amp*=fall;
        double a=x*1.69-y*1.19+26.21;
        y=y*1.69+x*1.19+4.91; x=a;
    }
    return sum/norm;
}
// A broken bank of tropical cumulus with a flat condensation level, towers,
// and a high shelf pulled sideways by the wind. Return optical depth.
double bank(double az,double el,int layer){
    double scale=layer?1.88:1.;
    double x=(az+layer*3.1)*scale*.82+.14,z=el*scale;
    double th=fbm(x*3.3+6,2.+layer,4);
    double base=.066+.025*(th-.5);
    if(z<base-.04 || z>.52) return -.1;
    double bulk=fbm(x*3.8+6,5.+layer,4);
    double tower=.195*fade(.40,.79,bulk);
    double cap=.093+tower;
    double wind=fade(.09,.32,z)*.045;
    double detail=fbm((x-wind)*11+24,z*16+8,6,.59);
    double curl=fbm(z*39+11, x*37+detail*1.75,5);
    double billow=.22*(detail-.5)+.087*(curl-.5);
    double upper=cap-z+billow;
    double lower=z-base+.25*billow;
    double mass=(th-.395)*.46 + .11*(bulk-.5)+billow;
    double body=std::min({upper,lower,mass});
    double anvil=.032-std::abs(z-.262+.012*(bulk-.5))+.48*billow;
    return std::max(body,std::min(anvil,.25*(bulk-.535)+.64*billow));
}
double cloud(double az,double el,int layer){
    // Smooth the wrap on the opposite horizon.
    if(az>pi)az-=2*pi;
    if(az< -pi)az+=2*pi;
    double local=bank(az,el,layer);
    if(std::abs(az)<2.73)return local;
    return blend(local,bank(az-std::copysign(2*pi,az),el,layer),.5*fade(2.73,pi,std::abs(az)));
}
C sky(double az,double el){
    const double x=std::cos(az),y=std::sin(az);
    double bearing=std::cos(az-sunAz);
    double mu=std::cos(el)*std::cos(sunEl)*bearing+std::sin(el)*std::sin(sunEl);
    double d=std::sqrt(std::max(0.,2*(1-mu)));
    double glow=std::exp(-2.7*d);
    double forward=std::pow(.5+.5*bearing,3)*fade(1.55,.2,el);
    C coral=blend(C{213,148,151},C{245,156,117},forward);
    C haze=blend(C{155,132,165},C{217,142,138},forward);
    C mid=blend(C{67,126,164},C{64,151,172},forward);
    C c=blend(coral,haze,fade(-.01,.18,el));
    c=blend(c,mid,fade(.055,.48,el));
    c=blend(c,C{26,54,109},fade(.39,1.53,el));
    c=blend(c,C{255,206,152},.69*glow);
    // High ice streaks on a foreshortened plane.
    if(el>.06){
        double span=1./std::tan(el);
        double u=x*span,v=y*span;
        double warp=fbm(u*.68,v*.8,4);
        double veil=fbm(u*.83+warp*1.9,v*3.15+warp*3.,6,.59);
        double feather=fbm(u*2+warp*6.,v*13+warp*9.,4);
        double opacity=fade(.48,.85,.68*veil+.32*feather)*fade(.055,.19,el)*fade(1.54,.5,el);
        c=blend(c,blend(C{170,161,181},C{255,191,158},forward),opacity*.7);
    }
    for(int j=1;j>=0;--j){
        double t=cloud(az,el,j);
        if(t<-.008)continue;
        double shade=fade(-.006,.104,t);
        // Sample two distances along the projected light ray for the silver
        // lining and warm light leaking between adjacent cloud silhouettes.
        double da=std::sin(sunAz-az),dz=std::sin(sunEl-el)+.17;
        double inv=1./std::sqrt(da*da+dz*dz+.001);
        da*=inv;dz*=inv;
        double lit=fade(.012,-.004,cloud(az+.014*da,el+.014*dz,j));
        double broad=fade(.060,-.01,cloud(az+.054*da,el+.054*dz,j));
        C shadeColor=blend(C{81,82,117},C{172,108,126},forward);
        C body=blend(C{173,140,164},C{247,151,118},forward);
        C rim=blend(C{246,174,157},C{255,222,164},forward);
        C q=blend(body,shadeColor,.37+.60*shade);
        q=blend(q,rim,clamp01(.34*broad+.48*lit+.16*(1-shade)+.31*glow));
        c=blend(c,q,fade(-.008,.013,t)*(j?.52:.88)*fade(.005,.073,el));
    }
    c=c+C{32,34,15}*std::exp(-4.*d)+C{28,34,45}*std::exp(-17.*d);
    c=blend(c,C{255,255,241},fade(.009,.006,d));
    return c;
}
}
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"Usage: Sunset output.tga\n");return 2;}
    std::vector<unsigned char> bgr(width*height*3);
    auto render=[&](int start){
        for(int j=start;j<height;j+=6){
            double el=pi/2-(j+.5)/height*(pi/2+.2);
            for(int i=0;i<width;++i){
                double az=((i+.5)/width-.5)*2*pi;
                C pixel=sky(az,el);
                double dither=hash(i+173,j);
                int idx=3*(j*width+i);
                for(double v:{pixel.b,pixel.g,pixel.r})
                    bgr[idx++]=static_cast<unsigned char>(std::clamp(v+dither,0.,255.));
            }
        }
    };
    std::thread workers[6];
    for(int i=0;i<6;++i)workers[i]=std::thread(render,i);
    for(auto& t:workers)t.join();
    // True-color TGA, top-left origin.
    const unsigned char header[18]={0,0,2,0,0,0,0,0,0,0,0,0,width&255,width>>8,height&255,height>>8,24,32};
    std::ofstream out(argv[1],std::ios::binary);
    out.write(reinterpret_cast<const char*>(header),sizeof header);
    out.write(reinterpret_cast<const char*>(bgr.data()),bgr.size());
    out.close();
    return out?0:1;
}

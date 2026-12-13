// Directional iris fibres on a 40 x 20 mm patch. The moving aperture, lid
// shadow and moist rims come from the surrounding dynamic mesh.
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace {
struct Color { double r,g,b; };
Color mix(Color a,Color b,double t){
    return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};
}
double ramp(double a,double b,double v){
    double t=std::clamp((v-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}
Color eye(double x,double y){
    const double radius=std::hypot(x,y-.55),theta=std::atan2(y-.55,x);
    const double rays=.47*std::sin(77*theta+.53*radius)+.24*std::sin(131*theta-.38*radius)
               +.18*std::sin(31*theta+1.6*radius)+.11*std::sin(11*theta-2.*radius);
    auto iris=mix({39,27,25},{133,91,52},
                   std::clamp(.48+.37*rays-.056*y+.09*std::sin(radius*7),0.,1.));
    iris=mix({15,12,15},iris,ramp(2.23,2.58,radius));
    iris=mix(iris,{33,24,25},ramp(4.6,5.65,radius));
    const auto white=mix({206,199,190},{150,89,77},ramp(7.,15.,std::abs(x)));
    auto c=mix(iris,white,ramp(5.57,6.08,radius));
    // Sky strip and soft catchlight, underneath the real specular highlight.
    c=mix(c,{139,151,165},.14*ramp(-.4,2.5,y)*(1.-ramp(4.,6.,radius)));
    return mix(c,{245,243,229},.8*(1.-ramp(.34,1.,std::hypot(x+2.,y-2.1))));
}
}
int main(int argc,char**argv){
    if(argc!=2)return 1;
    FILE* file=std::fopen(argv[1],"wb");
    if(!file)return 2;
    const unsigned char header[18]={0,0,2,0,0,0,0,0,0,0,0,0,0,1,128,0,24,32};
    std::fwrite(header,1,18,file);
    for(int row=0;row<128;row++)for(int col=0;col<256;col++){
        auto c=eye((col+.5-128.)/6.4,(64.-row-.5)/6.4);
        for(double v:{c.b,c.g,c.r})std::fputc(int(v+.5),file);
    }
    const bool failed=std::ferror(file)!=0;
    return std::fclose(file)!=0 || failed;
}

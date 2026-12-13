// One periodic linear RGBA sample shared by the close-up residents. The
// half-texel central differences let ordinary mipmaps cancel distant slopes.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>

namespace {
double randomCell(int x,int y,int nx,int ny){
    uint32_t n=uint32_t((x%nx+nx)%nx)*0x85ebca6bu ^ uint32_t((y%ny+ny)%ny)*0x9e3779b9u;
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return double(n^(n>>16))/4294967295.-.5;
}
double noise(double u,double v,int nx,int ny){
    u*=nx;v*=ny;
    int x=int(std::floor(u)),y=int(std::floor(v));
    auto ease=[](double t){return t*t*(3.-2.*t);};
    const double s=ease(u-x),t=ease(v-y);
    auto row=[&](int j){return (1.-s)*randomCell(x,j,nx,ny)+s*randomCell(x+1,j,nx,ny);};
    return (1.-t)*row(y)+t*row(y+1);
}
double pores(double u,double v){
    const double fine=noise(u,v,216,208);
    return fine-.62*std::max(0.,-fine-.18)+.56*noise(u,v,107,113)+.24*noise(u,v,43,41);
}
double locks(double u,double v){
    const double arc=u+.029*noise(u,v,5,3)+.007*noise(u,v,17,6);
    return .41*noise(arc,v,32,4)+.81*noise(arc,v,131,6)+.73*noise(arc,v,224,9);
}
}
int main(int argc,char**argv){
    if(argc!=2)return 1;
    FILE* out=std::fopen(argv[1],"wb");
    if(!out)return 2;
    const unsigned char header[18]={0,0,2,0,0,0,0,0,0,0,0,0,0,2,0,2,32,40};
    std::fwrite(header,1,18,out);
    constexpr double h=.5/512.;
    for(int y=0;y<512;y++)for(int x=0;x<512;x++){
        const double u=x/512.,v=y/512.;
        const double cloth=.5+.33*noise(u,v,148,116)+.26*noise(v,u,193,58)+.16*noise(u,v,94,155);
        const double hair=.5+.90*(locks(u-h,v)-locks(u+h,v));
        const double dx=.5+.87*(pores(u-h,v)-pores(u+h,v));
        const double dy=.5+.87*(pores(u,v-h)-pores(u,v+h));
        for(double c:{dx,hair,cloth,dy})std::fputc(int(255.*std::clamp(c,0.,1.)+.5),out);
    }
    const bool failed=std::ferror(out)!=0;
    return std::fclose(out)!=0 || failed;
}

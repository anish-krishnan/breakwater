// Periodic, linear mask channels. A 20 cm repeat at bind scale. Mipmaps
// integrate fibres back to their mean well before the far pedestrian LOD.
#include <cmath>
#include <cstdio>
#include <algorithm>
int main(int argc,char**argv){
    if(argc!=2)return 1;
    FILE* out=std::fopen(argv[1],"wb");
    if(!out)return 2;
    unsigned char header[18]={0,0,2,0,0,0,0,0,0,0,0,0,0,2,0,2,24,32};
    std::fwrite(header,1,18,out);
    constexpr double turn=6.283185307179586;
    auto wave=[](double x){return std::sin(turn*x);};
    for(int y=0;y<512;y++)for(int x=0;x<512;x++){
        double u=x/512.,v=y/512.;
        double warp=u+.003*wave(5*v+2*u)+.001*wave(11*v+9*u);
        double weft=v+.0018*wave(4*u-7*v)+.002*wave(5*u);
        double cloth=.5+.16*wave(108*warp)+.15*wave(106*weft)+
            .09*wave(54*warp+53*weft)+.08*wave(25*warp-28*weft);
        double lock=u+.012*wave(2*v+2*u)+.003*wave(3*v+9*u)+.001*wave(6*v+19*u);
        double hair=.5+.16*wave(lock*43)+.13*wave(lock*82+2*v)+
            .11*wave(lock*126-v)+.07*wave(lock*13+v);
        double grain=.5+.17*wave(70*u+104*v)+.11*wave(83*v-103*u)+.09*wave(19*u+29*v);
        for(auto c:{grain,hair,cloth})std::fputc(int(255.*std::clamp(c,0.,1.)+.5),out);
    }
    return std::fclose(out)!=0;
}

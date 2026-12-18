// One tile of close-range wear, 6 mm per texel. The survey masks in
// WharfWeather determine the longer-scale distribution, damp and AO.
// R = gum & tar, G = aggregate chips, B = linked cracks and patch seams.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <random>
#include <vector>
namespace {
constexpr int n=2048;
std::vector<std::array<uint8_t,3>> map(n*n);
std::mt19937 randomBits(415927);
double unit(){return randomBits()*(1./4294967296.);}
double signedUnit(){return 2.*unit()-1.;}
struct P{
    double x,y;
    P advance(double angle,double d) const{return {x+d*std::cos(angle),y+d*std::sin(angle)};}
};
P point(){return {unit()*n,unit()*n};}
void dab(P p,double rx,double ry,double angle,int channel,double strength){
    const double s=std::sin(angle),c=std::cos(angle);
    const int r=int(std::max(rx,ry)*1.25)+2;
    for(int y=int(p.y)-r;y<=int(p.y)+r;++y)for(int x=int(p.x)-r;x<=int(p.x)+r;++x){
        double u=(x+.5-p.x),v=(y+.5-p.y);
        double f=(u*c+v*s)/rx,g=(v*c-u*s)/ry;
        double d=f*f+g*g;
        if(d>1.6)continue;
        const double coverage=std::clamp((1.-d+signedUnit()*.28)*1.7,0.,1.);
        auto& a=map[(x&(n-1))+n*(y&(n-1))][2-channel];
        a=std::max(a,uint8_t(std::min(255.,255.*coverage*strength)));
    }
}
void breakLine(P p,double angle,double length,double w,int level){
    const double start=angle;
    for(double t=0.;t<length;){
        const double segment=std::min(6.+unit()*24.,length-t);
        angle=angle*.59+start*.41+.46*signedUnit();
        const double bend=angle+.3*signedUnit();
        for(double k=0.;k<segment;k+=.74){
            P at=p.advance(bend,k);
            double width=w*(.96+.31*signedUnit())*(1.-.62*t/length);
            dab(at,width*1.5,width,bend,2,.84+.15*unit());
            if(unit()<.071)dab(at.advance(angle+1.5,2.*signedUnit()),width*1.4,width*.86,bend,1,.63);
        }
        p=p.advance(bend,segment);
        t+=segment;
        if(level && unit()<.081)
            breakLine(p,bend+(unit()>.5?1.:-1.)*(.51+unit()),length*(.08+unit()*.4),w*.6,level-1);
    }
}
}
int main(){
    for(int k=0;k<5100;k++){
        const P p=point();
        double a=unit()*6.28,r=.44+std::pow(unit(),3)*3.76;
        const int type=unit()<.76?0:1;
        dab(p,r,r*(.38+.55*unit()),a,type,.16+.82*unit());
        for(int j=0;j<3;j++)dab(p.advance(a+1.6*signedUnit(),r*unit()),r*.5,r*.39,a,type,.17+.53*unit());
    }
    for(int i=0;i<11;i++){
        P p=point();
        for(int j=0;j<107;++j)dab(p.advance(6.28*unit(),unit()*64.),.9+unit()*1.1,.68+unit(),unit()*6.,0,.36+unit()*.48);
    }
    for(int i=0;i<21;i++)breakLine(point(),unit()*6.28,86.+unit()*591.,1.21+2.41*unit(),2);
    std::ofstream f("Build/Lighting/T_WharfScuff.tga",std::ios::binary);
    f.exceptions(std::ios::failbit|std::ios::badbit);
    uint8_t header[18]={0,0,2};
    header[13]=header[15]=n/256;header[16]=24;header[17]=32;
    f.write(reinterpret_cast<const char*>(header),18);
    f.write(reinterpret_cast<const char*>(map.data()),n*n*3);
    std::printf("Wharf pavement scuffs %dx%d\n",n,n);
}

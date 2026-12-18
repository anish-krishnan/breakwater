// Original procedural broadleaf sprays. Build four branch textures at 2x
// resolution and resolve coverage independently of the leaf albedo.
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <random>
#include <vector>
using Pixel=std::array<unsigned char,4>;
constexpr int side=1024;
static std::vector<Pixel> atlas(side*side*4);
static std::mt19937 rng(60117);
static double randomUnit(){return rng()*(1./4294967296.);}
struct Point {
    double x,y;
    Point add(double a,double l)const{return {x+std::sin(a)*l,y-std::cos(a)*l};}
};
static void draw(Point p,double angle,double len,double width,int layer,bool leaf,double brightness){
    Point q=p.add(angle,len);
    double s=std::sin(angle),c=std::cos(angle),curl=(randomUnit()-.5)*.58;
    const int border=std::ceil(width*1.5);
    for(int y=int(std::min(p.y,q.y))-border;y<=int(std::max(p.y,q.y))+border;y++){
        if(y<2||y>=side-2)continue;
        for(int x=int(std::min(p.x,q.x))-border;x<=int(std::max(p.x,q.x))+border;x++){
            if(x<2||x>=side-2)continue;
            double t=((x-p.x)*s-(y-p.y)*c)/len;
            if(t<0.||t>1.)continue;
            double u=((x-p.x)*c+(y-p.y)*s)/width;
            double bulge=4*t*(1-t);
            u+=leaf?curl*bulge:0.;
            double edge=leaf?(layer==0?bulge*(.92+.21*std::cos(t*18.)+.1*std::cos(t*31.)):std::sqrt(bulge)*(1.23-.52*t)):1.-.45*t;
            if(std::abs(u)>edge)continue;
            double f=brightness;
            if(leaf){
                f*=(.80+.2*t+.065*std::sin(39.*(t-.10*std::abs(u))))*(u<0?.91:1.);
                if(std::abs(u)<.032)f+=.19;
            }
            auto byte=[f](double v){return (unsigned char)std::clamp(int(f*v),0,255);};
            atlas[(side*2)*((layer>>1)*side+y)+(layer&1)*side+x]=leaf?
                Pixel{byte(200),byte(243),byte(237),255}:Pixel{byte(97),byte(95),byte(166),255};
        }
    }
}
static void fork(Point p,double a,double len,int level,int tile){
    double tilt=(randomUnit()-.5)*.63;
    for(int k=0;k<6;k++){
        double b=a+tilt*(k/5.);
        draw(p,b,len/5.87,level*2.33+2.5,tile,false,.9);
        p=p.add(b,len/6.);
        const int sign=k%2?1:-1;
        if(level && k>0)fork(p,b+sign*(.34+.80*randomUnit()),len*(.40+.18*randomUnit()),level-1,tile);
        if(!level){
            double shade=.51+.62*randomUnit();
            for(int j:{-1,1}){
                double size=(tile==0?46.:40.)*(.53+.72*randomUnit());
                draw(p,b+j*(.42+.91*randomUnit()),size,size*(tile==0?.37:tile==2?.17:.28),tile,true,shade);
            }
        }
    }
}
int main(){
    for(int tile=0;tile<4;tile++)for(int i:{-1,1,0}){
        fork({512,1005},i*(.46+.18*randomUnit()),i?359.:512.,2,tile);
    }
    unsigned char header[18]={0,0,2};header[13]=4;header[15]=4;header[16]=32;header[17]=40;
    std::ofstream out("Build/Lighting/T_WharfLeaf.tga",std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.write(reinterpret_cast<char*>(header),18);
    for(int y=0;y<2*side;y+=2)for(int x=0;x<2*side;x+=2){
        int sum[3]={},n=0;
        for(int j=0;j<2;j++)for(int i=0;i<2;i++){
            auto c=atlas[(y+j)*2*side+x+i];
            if(!c[3])continue;
            n++;for(int k=0;k<3;k++)sum[k]+=c[k];
        }
        Pixel p={141,175,167,0};
        if(n){
            for(int k=0;k<3;k++)p[k]=sum[k]/n;
            p[3]=n*255/4;
        }
        out.write(reinterpret_cast<char*>(p.data()),4);
    }
}

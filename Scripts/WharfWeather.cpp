// One world-space texture read on the phone for ambient contact, surface
// soiling and moisture. The CPU bake samples the same geometry as the game.
// TGA order B,G,R. 89.84 mm ground samples in a 368 x 184 metre rectangle.
#include "Wharf.h"
#include "RoadDetail.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <thread>
#include <vector>

namespace {
using namespace bw;
constexpr int width=4096,height=2048;
constexpr double resolution=368./width;
std::vector<float> relief(width*height);
std::vector<unsigned char> output(width*height*3);
void skyline(const Mesh& m){
    // Cap obstacles at first floor height. Upper-storey occlusion has
    // already been accounted for by the diffuse radiance bake. Discard
    // floating detail, rain grates, kerbs, moving actors and glazing.
    auto toPixel=[](V p){
        double base=bw::wharfGround(p.x,p.y);
        return V((p.x+184.)/resolution,(p.y+55.)/resolution,p.z-base);
    };
    auto splat=[](V p){
        int x=int(p.x),y=int(p.y);
        if(p.z<.081f || p.z>3.1f || x<0 || x>=width || y<0 || y>=height)return;
        auto& h=relief[x+y*width];
        h=std::max(h,std::min(p.z,2.8f));
    };
    for(size_t k=0;k<m.data.size();k+=3){
        const auto a=toPixel(m.data[k].pos),b=toPixel(m.data[k+1].pos),c=toPixel(m.data[k+2].pos);
        if(std::min({a.z,b.z,c.z})>1.75f || std::max({a.z,b.z,c.z})<.081f)continue;
        if(std::min({a.x,b.x,c.x})>=width || std::max({a.x,b.x,c.x})<0 ||
           std::min({a.y,b.y,c.y})>=height || std::max({a.y,b.y,c.y})<0)continue;
        // Edge samples preserve subpixel posts and standing walls.
        auto edge=[&](V u,V v){
            V delta=v-u;
            const int n=1+int(std::max({std::abs(delta.x),std::abs(delta.y),std::abs(delta.z)*7.f})*1.3);
            for(int j=0;j<=n;j++)splat(u+delta*(double(j)/n));
        };
        edge(a,b);edge(b,c);edge(c,a);
        V ab=b-a,ac=c-a;
        const float area=ab.x*ac.y-ac.x*ab.y;
        if(std::abs(area)<1.f)continue;
        const int first=std::max(0,int(std::min({a.x,b.x,c.x}))),last=std::min(width-1,int(std::max({a.x,b.x,c.x})));
        const int lo=std::max(0,int(std::min({a.y,b.y,c.y}))),hi=std::min(height-1,int(std::max({a.y,b.y,c.y})));
        for(int y=lo;y<=hi;y++)for(int x=first;x<=last;x++){
            float u=x+.5f-a.x,v=y+.5f-a.y;
            float j=(u*ac.y-v*ac.x)/area,l=(v*ab.x-u*ab.y)/area;
            if(j>=0 && l>=0 && j+l<=1)splat(a+ab*j+ac*l);
        }
    }
}
struct Step {int dx,dy; float distance;};
constexpr int directions=16,samples=10;
Step ray[directions][samples];
void render(int begin,int end){
    using road::mottling;
    using road::smooth;
    auto channel=[](double value){return static_cast<unsigned char>(limit(255.*value+.5,0.,255.));};
    for(int j=begin;j<end;j++)for(int i=0;i<width;i++){
        double x=(i+.5)*resolution-184.,y=(j+.5)*resolution-55.;
        const int index=j*width+i;
        // The maximum apparent height in each radial direction gives
        // the blocked fraction of the cosine-weighted hemisphere.
        double blocked=0.;
        if(i>45 && i<width-46 && j>45 && j<height-46){
            for(const auto& line:ray){
                float horizon=0.;
                for(const auto& pt:line){
                    const auto h=relief[index+pt.dx+pt.dy*width];
                    horizon=std::max(horizon,h*pt.distance);
                }
                blocked+=horizon*horizon/(1.+horizon*horizon);
            }
        }
        blocked/=directions;
        const double edge=std::abs(wharfCurb(x,y));
        const double wide=mottling(.158*x,.158*y);
        const double band=mottling(.353*x+y*.14,1.87*y+.07*x);
        const double moss=mottling(x*.723+y*.11,y*.81);
        const double fine=mottling(4.93*x,4.93*y);
        const double dust=mottling(11.14*x,11.14*y);
        const double sediment=(1.-smooth(edge/(.226+.54*moss)))*(.51+.49*band);
        const double stain=smooth((.36*wide+.29*moss+.22*fine+.13*dust-.47)*4.);
        const double fleck=smooth((dust-.834)*6.6);
        const double soil=.27*wide+.15*moss+.13*fine+.28*sediment+.31*stain+.45*fleck;
        const double damp=.49*wide+.18*band+.27*moss+.12*fine+.054*dust+.29*sediment;
        const double shadow=1.-std::min(.75,1.31*blocked+.10*smooth(relief[index]*4.));
        output[3*index+2]=channel(shadow);
        output[3*index+1]=channel(soil);
        output[3*index]=channel(damp);
    }
}
}
int main(){
    {
        bw::wharf::Scene scene;
        scene.build();
        skyline(scene.solid);skyline(scene.hardware);skyline(scene.stems);
    }
    constexpr int radii[]={1,2,3,5,7,10,14,20,29,44};
    for(int n=0;n<directions;n++){
        double angle=(n+.17)*2.*bw::pi/directions;
        for(int i=0;i<samples;i++){
            const int u=std::lround(std::cos(angle)*radii[i]),v=std::lround(std::sin(angle)*radii[i]);
            ray[n][i]={u,v,float(1./(resolution*std::hypot(u,v)))};
        }
    }
    std::thread jobs[4];
    for(int i=0;i<4;i++)jobs[i]=std::thread(render,i*height/4,(i+1)*height/4);
    for(auto& job:jobs)job.join();
    std::ofstream out("Build/Lighting/T_WharfWeather.tga",std::ios::binary);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    unsigned char header[18]={0,0,2};
    header[13]=width/256;header[15]=height/256;header[16]=24;header[17]=32;
    out.write(reinterpret_cast<char*>(header),18);
    out.write(reinterpret_cast<char*>(output.data()),output.size());
    std::printf("Wharf pavement %dx%d, %d ambient directions\n",width,height,directions);
}

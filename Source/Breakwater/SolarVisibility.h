#pragma once
#include "LightProbes.h"

namespace bw {
// Orthographic depth seen from the sun. Store a single distance per texel
// instead of a volume of camera positions. At 64 units/m the quantization
// error is smaller than a leaf. No render pass or GPU readback is necessary.
class SolarVisibility {
    std::vector<uint8_t> data;
public:
    static constexpr int width=1536,height=384, texels=width*height;
    static constexpr float pitch=.1875f;
    static constexpr uint32_t version=0x42575301;
    static V axis(bool sf=false){
        if(sf)return V(-.746733,.466608,.473991).unit();
        return V(.8997,.4006,.1736).unit();}
    static V right(bool sf=false){return V(0,0,1).cross(axis(sf)).unit();}
    static V up(bool sf=false){return axis(sf).cross(right(sf));}
    static float dx(bool sf){return sf?.24f:pitch;}
    static float dy(bool sf){return sf?.55f:pitch;}
    bool wharf=false;
    static V centre(bool sf=false){return sf?V(0,52.5,4):V(60,-50,4); }
    static V origin(int index,bool sf=false){
        return centre(sf)+axis(sf)*760.+right(sf)*((index%width-.5*(width-1))*dx(sf))
                                    +up(sf)*((index/width-.5*(height-1))*dy(sf));
    }
    static float project(V p,V a){return p.x*a.x+p.y*a.y+p.z*a.z;}
    static uint16_t encode(float depth){return uint16_t(limit((depth+256.f)*64+.5,0,65535));}
    bool load(const uint8_t* p,size_t n){
        data.clear();
        if(!p || n!=8+texels*2)return false;
        auto read=[&](int i){return uint32_t(p[i])<<24|uint32_t(p[i+1])<<16|uint32_t(p[i+2])<<8|p[i+3];};
        if(read(0)!=version || read(4)!=LightProbes::checksum(p+8,n-8))return false;
        data.assign(p+8,p+n);
        return true;
    }
    float visibility(V point)const{
        // Missing data should never produce glare in a dark interior.
        if(data.empty())return 0;
        const V d=point-centre(wharf);
        const float u=project(d,right(wharf))/dx(wharf)+.5f*(width-1);
        const float v=project(d,up(wharf))/dy(wharf)+.5f*(height-1);
        if(!(u>=1 && u<width-2 && v>=1 && v<height-2))return 0;
        const int x=int(u),y=int(v);
        const int z=encode(project(d,axis(wharf))+.04f);
        // Interpolate visibility, never depth across a silhouette. A
        // separable 3-tap tent softens brief occlusion by rails and leaves.
        auto weight=[](float f,int i){
            return .25f*(i==-1?1-f:i==0?2-f:i==1?1+f:f);
        };
        float visible=0;
        for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++){
            const int k=2*((y+j)*width+x+i);
            if((data[k]*256+data[k+1])<=z)
                visible+=weight(u-x,i)*weight(v-y,j);
        }
        return visible;
    }
};
}

#pragma once
#include "Street.h"

namespace bw {
// A small static field for moving subjects. Samples are linear RGB ratios
// relative to an open sky. Keep the bytes packed until lookup on mobile.
class LightProbes {
public:
    static constexpr int width=321,height=201,layers=3;
    static constexpr int cells=width*height*layers;
    static constexpr int header=8;
    static constexpr float white=160.f;
    static constexpr float stepXY=.8f,stepZ=.66f;
    static constexpr float minX=-68.f,minY=-135.f,minZ=.42f;
    static constexpr uint32_t version=0x42575001u;
    bool wharf=false;
    static V center(int i,bool sf=false){
        if(sf){
            const double x=i%width-160.,y=i/width%height-50.;
            return {x,y,wharfGrade(x,y)+minZ+(i/(width*height))*stepZ};
        }
        return {minX+(i%width)*stepXY,minY+(i/width%height)*stepXY,minZ+(i/(width*height))*stepZ};
    }
    static uint32_t checksum(const uint8_t* data,size_t count){
        uint32_t h=2166136261u;
        for(size_t i=0;i<count;++i)h=(h^data[i])*16777619u;
        return h;
    }
    bool load(const uint8_t* data,size_t count){
        bytes.clear();
        if(!data || count!=header+3*cells)return false;
        auto read=[&](size_t i){
            return (uint32_t(data[i])<<24)|(uint32_t(data[i+1])<<16)|(uint32_t(data[i+2])<<8)|data[i+3];
        };
        if(read(0)!=version || read(4)!=checksum(data+header,count-header))return false;
        bytes.assign(data+header,data+count);
        return true;
    }
    V sample(V pos)const{
        if(bytes.empty())return {1,1,1};
        const float x=wharf?pos.x+160.f:(pos.x-minX)/stepXY,y=wharf?pos.y+50.f:(pos.y-minY)/stepXY;
        if(!(x>=0 && x<=width-1 && y>=0 && y<=height-1 && std::isfinite(pos.z)))return {1,1,1};
        const float z=float(limit((pos.z-(wharf?wharfGrade(pos.x,pos.y):0.)-minZ)/stepZ,0.,layers-1));
        const int i=std::min(int(x),width-2),j=std::min(int(y),height-2),k=std::min(int(z),layers-2);
        const auto* base=bytes.data()+3*(i+width*(j+height*k));
        auto row=[&](int offset){
            const auto* a=base+3*offset;
            V left(a[0],a[1],a[2]),right(a[3],a[4],a[5]);
            return left+(right-left)*(x-i);
        };
        auto plane=[&](int offset){
            V lower=row(offset),upper=row(offset+width);
            return lower+(upper-lower)*(y-j);
        };
        V low=plane(0),high=plane(width*height);
        return (low+(high-low)*(z-k))*(1./white);
    }
private:
    std::vector<uint8_t> bytes;
};
}

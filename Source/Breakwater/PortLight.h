#pragma once
#include "Street.h"
#include "Frontages.h"
#include "Marina.h"
#include "Boulevard.h"
#include "Apron.h"
#include "Ferry.h"
#include "Coast.h"
#include "Seaway.h"

// Keep bake and game generation in the same order. Each vertex retains its
// material id until batches are formed. Lighting is multiplied during upload.
namespace bw {
inline void buildBlock(Mesh& buildings,Mesh& lights,Mesh& windows,Mesh& yard,Mesh* roomGlass=nullptr){
    patrons().clear();
    frontages(buildings,lights,windows,roomGlass);
    marina(buildings,lights,windows);
    boulevard(buildings,lights);
    ferryHalls(buildings,lights,windows);
    apron(buildings,lights,windows,yard);
}
inline void buildHorizon(Mesh& walls,Mesh& beacons,Mesh& panes){
    coast(walls,beacons,panes);
    seaway(walls,beacons,panes);
}
// FNV on ordered material IDs avoids platform-dependent float checksums.
inline uint32_t topology(const Mesh& m){
    uint32_t result=2166136261u;
    for(size_t j=0;j<m.data.size();j+=3)result=(result^m.data[j].rgb)*16777619u;
    return result;
}
// Version 2 reserves headroom for local emitters. The in-memory flag
// distinguishes these samples from the 0..255 shading on dynamic meshes.
constexpr uint32_t lightingVersion=0x42574c02u;
constexpr float lightingWhite=160.f;
constexpr RGB bakedFlag=0x01000000u;
inline float irradianceScale(RGB packed){
    return (packed&bakedFlag)?1.f/lightingWhite:1.f/255.f;
}
inline bool applyLighting(Mesh& m,const uint8_t* data,size_t count){
    if(count!=m.data.size()*3+8)return false;
    auto read=[&](size_t i){
        return (uint32_t(data[i])<<24)|(uint32_t(data[i+1])<<16)|(uint32_t(data[i+2])<<8)|data[i+3];
    };
    if(read(0)!=lightingVersion || read(4)!=topology(m))return false;
    data+=8;
    for(auto& v:m.data){
        v.irradiance=bakedFlag|(RGB(data[0])<<16)|(RGB(data[1])<<8)|data[2];
        data+=3;
    }
    return true;
}
}

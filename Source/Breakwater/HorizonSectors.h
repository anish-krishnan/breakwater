#pragma once
#include "Street.h"
#include <array>

namespace bw {
// Split after applying the vertex bake. Keep each triangle whole and let
// Unreal cull the resulting components by their actual, untrimmed bounds.
inline std::array<Mesh,9> splitHorizon(const Mesh& solid){
    std::array<Mesh,9> tiles;
    std::array<size_t,9> counts{};
    auto sector=[](const Vertex* tri){
        const V a=tri[0].pos,b=tri[1].pos,c=tri[2].pos;
        // A single 612 m bridge beam or shore slab could expand a whole
        // sector across the view. Batch these few broad faces separately.
        auto spans=[](V d){return std::abs(d.x)>100.f || std::abs(d.y)>100.f;};
        if(spans(a-b) || spans(b-c) || spans(c-a))return 8;
        // Octants around the centre of the circuit at (60, -50) metres.
        const V sum=a+b+c;
        const float x=sum.x-180.f,y=sum.y+150.f;
        return (x<0?4:0)+(y<0?2:0)+(std::abs(x)<std::abs(y)?1:0);
    };
    for(size_t i=0;i<solid.data.size();i+=3)counts[sector(&solid.data[i])]+=3;
    for(size_t k=0;k<tiles.size();++k)tiles[k].data.reserve(counts[k]);
    for(size_t i=0;i<solid.data.size();i+=3){
        const Vertex* tri=&solid.data[i];
        auto& out=tiles[sector(tri)].data;
        out.insert(out.end(),tri,tri+3);
    }
    return tiles;
}
}

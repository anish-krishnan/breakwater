#pragma once
#include "Street.h"
#include <cstring>

namespace bw {
// A corner can recur on several adjacent faces with different normals.
// Keep the last four variants in each bucket, bounded per section.
// The hash only selects candidates. All attributes must match exactly.
struct StaticCorners {
    struct Entry { const Vertex* vertex=nullptr; int index=0; };
    struct Bucket { Entry entries[4]{}; unsigned cursor=0; };
    Bucket cache[128]{};
    int count=0;

    static unsigned bits(float x){
        unsigned u;
        static_assert(sizeof(u)==sizeof(x));
        std::memcpy(&u,&x,sizeof(u));
        return u;
    }
    static unsigned slot(const Vertex& v){
        unsigned h=bits(v.pos.x)*0x9e3779b1u ^ bits(v.pos.y)*0x85ebca77u ^ bits(v.pos.z)*0xc2b2ae3du;
        return (h^(h>>15)^(h>>23))&127;
    }
    int index(const Vertex& v){
        auto& bucket=cache[slot(v)];
        static_assert(sizeof(Vertex)==8*sizeof(unsigned));
        for(const auto& entry:bucket.entries){
            if(entry.vertex && std::memcmp(entry.vertex,&v,sizeof(v))==0)return entry.index;
        }
        auto& entry=bucket.entries[bucket.cursor++&3];
        entry={&v,count++};
        return entry.index;
    }
};
}

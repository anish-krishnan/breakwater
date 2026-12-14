#pragma once
#include "Street.h"

// Profiles recovered from the photoscanned pebbles by rubberduck in
// ambientCG Gravel022 (CC0, https://ambientcg.com/view?id=Gravel022).
// Preserve the UVs for the existing scanned albedo, normal and roughness.
namespace bw::riprap {
struct Ray { uint8_t radius; int8_t inner,mid,outer; };
struct Profile { int x,y; Ray rays[12]; };
inline constexpr Profile profiles[]={
#include "RiprapProfiles.inl"
};

struct Point { V pos,normal,tangent; float u,v,light; };
struct Bank {
    std::vector<Point> points;
    std::vector<int32_t> indices;
    void stone(int id,V summit,double angle,double scale,bool small){
        const auto& scan=profiles[id%8];
        const V east(std::cos(angle),std::sin(angle),0),north(-east.y,east.x,0),up(0,0,1);
        int32_t base=int32_t(points.size());
        // The normal map already contains the slope of the scanned upper
        // surface. Blend toward the geometric frame only near the skirt.
        auto add=[&](double x,double y,double h,double roll,double value){
            const V radial=east*x+north*y;
            const V n=(up+radial.unit()*roll).unit();
            const V tangent=(east-n*(n.x*east.x+n.y*east.y)).unit();
            const V p=summit+(radial-up*h)*scale;
            // Darken the splash zone and the contact with the gravel bed.
            double tide=small?1.:limit(.53+(p.z+1.52)*.47,.43,1.);
            points.push_back({p,n,tangent,float((scan.x+.5+x)/2048.),
                              float((scan.y+.5+y)/2048.),float(value*tide)});
        };
        add(0,0,0,0,1.);
        // Low stones sit in the gravel. Large stones at the waterline
        // have a fourth, buried ring to hide the open underside.
        const int sides=small?6:12;
        for(int ring=0;ring<(small?2:4);ring++){
            int32_t first=int32_t(points.size());
            for(int j=0;j<sides;j++){
                int k=j*(12/sides);
                const Ray& r=scan.rays[k];
                // Leave at least 1.5 texels between the last two rings
                // so half-precision UVs retain a nonzero triangle area.
                const double radius[]={.38,.69,.83,.93};
                const double drop[]={.25*r.inner,.25*r.mid,.25*r.outer,42.};
                const double roll[]={.03,.10,.32,2.2};
                const double shade[]={.99,.89,.75,.42};
                int level=small?(ring?3:1):ring;
                double d=radius[level]*r.radius;
                add(d*std::cos(pi*k/6.),d*std::sin(pi*k/6.),drop[level],roll[level],shade[level]);
                const int32_t a=first+j,b=first+(j+1)%sides;
                if(!ring)indices.insert(indices.end(),{base,a,b});
                else indices.insert(indices.end(),{a-sides,a,b,b,b-sides,a-sides});
            }
        }
    }
};

inline Bank shore(){
    Bank bank;
    bank.points.reserve(9400);
    bank.indices.reserve(43800);
    // Explicit integer sequence so neither the bake nor game simulation
    // depends on the order in which scenery is built.
    uint32_t seed=18352;
    auto sample=[&](){
        seed=seed*1664525u+1013904223u;
        return (seed>>8)*(1./16777216.);
    };
    auto scatter=[&](V center,double size,bool small){
        int id=int(sample()*8);
        bank.stone(id,center,sample()*2*pi,size,small);
    };
    auto bankRun=[&](V start,V along,V out,int count){
        for(int j=0;j<count;j++){
            const double size=.041+.032*sample();
            double d=1.24*j+.31*sample();
            V a=start+along*d;
            // Keep the inner edge behind the parapet even for the widest
            // scanned contour. The skirt extends through the water plane.
            V b=a+out*(size*36);
            b.z=float(-1.68+size*(32.+6.*sample()));
            scatter(b,size,false);
            double offset=2.7+sample()*1.8;
            V c=a+along*.65+out*offset;
            c.z=float(-1.29+.57*sample());
            scatter(c,.019+sample()*.019,false);
        }
    };
    bankRun({57.6,-131,0},{1,0,0},{0,-1,0},13);
    bankRun({88.,-131,0},{1,0,0},{0,-1,0},7);
    for(int side:{-1,1}){
        bankRun({60.+side*35.7,-130.,0},{0,1,0},{double(side),0,0},16);
    }
    // Small windrows caught against the toe of the concrete barriers.
    // Stay out of the two open driveways, wheel paths and drain covers.
    auto drift=[&](V start,V along,V inward,int groups){
        for(int i=0;i<groups;i++){
            V center=start+along*(i*2.32+sample()*.87);
            for(int j=0;j<6;j++){
                double size=.0011+.0026*sample();
                double distance=.16+.19*sample()+.009*j*j;
                V p=center+inward*distance+along*(sample()*.94);
                p.z=float(.12+size*(9.+10.*sample()));
                scatter(p,size,true);
            }
        }
    };
    drift({25.6,-129.93,0},{1,0,0},{0,1,0},29);
    drift({49.,-109.08,0},{1,0,0},{0,-1,0},9);
    for(int side:{-1,1})
        drift({60.+34.94*side,-128.8,0},{0,1,0},{double(-side),0,0},8);
    return bank;
}
}

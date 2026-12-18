#pragma once
#include "Street.h"
#include "WharfRelief.inl"

// Distant scenery. No baked occlusion or gameplay collision here. Keep
// actual distance, perspective, motion parallax and environmental fog.
// The imported hill data is at coarser resolution than the street.
namespace bw::wharf {
inline void hills(Mesh& m){
    using namespace relief;
    auto point=[](int i){auto r=ridge[i];return V(r.x,r.y,r.z*.1);};
    for(auto& f:faces){
        auto a=point(f[0]),b=point(f[1]),d=point(f[2]);
        const auto mid=(a+b+d)*(1./3.);
        const bool fortMason=mid.x< -935 && mid.x> -1350 && mid.y<230 && mid.y> -250;
        const bool green=(mid.y< -500 || mid.x< -1800 || mid.x>1650 || fortMason);
        RGB tone=green?(mid.z>160?0x777865:mid.z>12?0x566854:0x545950):0x66645e;
        if(mid.y<-3300 || mid.x<-3800 || mid.x>3800)tone=mid.z>180?0x788489:0x69787b;
        m.tri(a,b,d,tone);
    }
    // Bay skirt behind the animated water, continued past the near
    // extent. Both surfaces meet just below the swell.
    m.quad({-16100,-17000,-2.68},{16100,-17000,-2.68},{16100,900,-2.68},{-16100,900,-2.68},0x476a79);
}
inline void hillsideHomes(Mesh& m){
    constexpr RGB paint[]={0xc6b6a8,0xddd9d0,0xa97760,0xd9caa6,0xbec4ba,0xb09c90,0xacbec0,0x708c94,0xc2b5a4,
        0xe2d5bf,0xccc08d,0xaf8d8c,0x9eb2af,0xbdb8af,0xd7c2b2,0xe7e1d7,0xc4c4bf};
    for(const auto& block:relief::roofs){
        const V center(block.x*.1,block.y*.1,0.);
        const double yaw=block.yaw*.001,w=block.w*.1,d=block.d*.1;
        const V u(std::cos(yaw),std::sin(yaw),0),v(-u.y,u.x,0);
        const double hi=block.hi*.1,lo=block.lo*.1;
        const bool tower=hi-lo>39;
        const int pattern=block.id%17;
        const RGB body=tower && block.id%5?paint[block.id%2?15:1]:paint[pattern];
        constexpr RGB panes[]={0x425562,0x727b7c,0x6d716e,0x3e4e53,0x4a626e,0x8e7c64,0x65767c,0x847869};
        const double reach=std::hypot(center.x,center.y);
        const auto roof=center+V(0,0,hi);
        m.quad(roof-u*(w*.5)-v*(d*.5),roof+u*(w*.5)-v*(d*.5),roof+u*(w*.5)+v*(d*.5),roof-u*(w*.5)+v*(d*.5),(pattern%3==0?0x817666:pattern%3==1?0xa59d8f:0x736e66));
        if(tower || (reach<665 && pattern%5==1 && std::min(w,d)>9)){
            const double size=tower?2.36:1.;
            m.box(roof+u*(.076*w)+V(0.,0.,size*.791),std::min(w*.47,5.69*size),
                  std::min(d*.54,4.91*size),size*1.601,pattern%2?0x8b887e:0xb5b0a2,yaw);
        }
        for(int k=0;k<4;k++){
            const V along=(k%2?v:u)*(k>1?-1.:1.);
            const V facing=along.cross({0,0,1});
            const double span=k%2?d:w;
            const V edge=center+facing*(.5*(k%2?w:d));
            // The back face can never be seen from either block.
            if(edge.x*facing.x+edge.y*facing.y>158.*std::abs(facing.x)+123.*std::abs(facing.y))continue;
            auto band=[&](double l,double r,double a,double b,double offset,RGB ink){
                const auto p=edge+facing*offset;
                m.quad(p+along*l+V(0,0,a),p+along*r+V(0,0,a),
                       p+along*r+V(0,0,b),p+along*l+V(0,0,b),ink);
            };
            band(-span*.5,span*.5,lo,hi,0,body);
            if(tower || (reach<645 && pattern%3==0)){
                band(-span*.508,span*.508,hi-.654,hi-.17,.154,tower?0x726c62:0x5c5347);
                band(-span*.508,span*.508,hi-.173,hi+.126,.214,0xe7d8be);
            }
            const int count=std::max(1,int((hi-lo-6.)/3.27));
            const int width=std::max(1,int(span/3.77));
            for(int j=0;j<count;j++){
                double z=hi-2.54-j*3.25;
                if(reach>800 && !tower && j>0)break;
                if(reach>540 || tower){
                    // Distant openings are intentionally grouped on one
                    // plane. Vary their proportions with the building.
                    const double ran=.294+.038*(pattern%5);
                    band(-span*ran,span*ran,z-.42,z+.683+.126*(pattern%4),.13,
                         panes[(pattern*3+j/3+k)%8]);
                    if(!tower && j==0 && reach<780 && pattern%3==2)
                        band(-.49,.49,z-.46,z+1.16,.235,body);
                }else for(int i=0;i<width;i++){
                    const double t=span*((i+.5)/width-.5);
                    const double half=span*(.185+.032*(pattern%5))/width;
                    const double head=z+.816+.145*(pattern%4);
                    band(t-half,t+half,z-.66,head,.077,panes[(pattern+j*5+i/2)%8]);
                    if(reach<452. && pattern%4==0)
                        band(t-half,t+half,head-.417,head,.14,0xb0a68f);
                }
            }
            if(tower)for(int i=1;i<width;i+=2){
                const double t=span*(double(i)/width-.5);
                band(t-.318,t+.318,lo,hi,.247,body);
            }
        }
    }
}
#include "WharfHighRises.inl"
#include "WharfOutlooks.inl"
#include "WharfPierView.inl"
#include "WharfBeachOutlook.inl"
inline void bayLandmarks(Mesh& m){
    downtown(m);
    outlook::south(m);
    outlook::waterfront(m);
    outlook::beachDistance(m);
    outlook::easternWharf(m);
    outlook::pier(m);
    outlook::pioneer(m);
    // Coit Tower and Pioneer Park. The tower rises 212 ft above the hill.
    const V foot(767.,774.,87.4);
    constexpr RGB stone=0xcec4ae,creamTower=0xe2dbcb;
    auto drum=[&](V base,double h,double r,RGB ink,int n){
        m.pole(base,base+V(0,0,h),r,ink,n);
    };
    drum(foot-V(0,0,3.),11.,12.,stone,18);
    drum(foot,54.,7.1,stone,22);
    for(int k=0;k<16;k++){
        V p=foot+V(6.82*std::cos(k*pi/8),6.82*std::sin(k*pi/8),6.);
        drum(p,49.,.55,creamTower,5);
        if(k%2==0)drum(p+V(0,0,49.),9.3,1.76,creamTower,6);
    }
    drum(foot+V(0,0,53.),2.,8.19,creamTower,20);
    drum(foot+V(0,0,54.),9.7,6.42,0x6c665d,20);
    drum(foot+V(0,0,63.),1.58,8.62,creamTower,20);
    // Alcatraz. Simplified cellhouse silhouette, roof monitors, light
    // tower, powerhouse and dock. Anchored to the local island ridge.
    const V prison(-308.,-2129.,35.);
    m.box(prison,116.,53.,27.,0xaba89e,.69);
    for(int k=-1;k<=1;k++)m.box(prison+V(-11.*k,13.26*k,15.3),104.,5.4,3.9,0x837c72,.69);
    m.box({-224,-2053,11},63,22,25,0xb4a891,.69);
    m.box({-195,-2134,7},46,23,19,0x92634d,.09);
    drum({-191,-2152,6},40.,2.8,0x978f83,9);
    drum({-282,-2082,29},30.,3.38,creamTower,8);
    drum({-282,-2082,57},3.,4.1,creamTower,8);
    drum({-282,-2082,60},4.,2.38,0x333c40,8);
    // Golden Gate in International Orange. 1,280 m main span, tower
    // crowns 227 m above the water. Approximate midspan and bearing.
    const V bridge(-5231.,-2147.,-2.);
    V along(.298,-.9546,0),side(.9546,.298,0);
    auto p=[&](double u,double v,double h){return bridge+along*u+side*v+V(0,0,h);};
    constexpr RGB oxide=0xa54531;
    for(double u:{-640.,640.}){
        for(double v:{-15.,15.})m.pole(p(u,v,0),p(u,v,227),6.,oxide,6);
        for(double z:{13.,52.,86.,121.,155.,188.,218.})
            m.pole(p(u,-16.,z),p(u,16.,z),4.7,oxide,4);
    }
    m.box(p(0,0,67.),2600.,32.,12.,oxide,std::atan2(along.y,along.x));
    auto cable=[&](double u){
        const double t=std::abs(u)/640.;
        return p(u,0,t<1.?85.+139.*t*t:224.-165.*(t-1.));
    };
    for(int i=-40;i<40;i++){
        double u=i*32.;
        m.pole(cable(u),cable(u+32.),2.33,oxide,4);
        if(i%2==0 && std::abs(i)<39)m.pole(cable(u),p(u,0,73.),1.17,oxide,4);
    }
}
} // namespace bw::wharf

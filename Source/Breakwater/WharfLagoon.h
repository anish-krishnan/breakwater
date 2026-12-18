#pragma once
#include "Street.h"
#include "Frontages.h"
#include "WharfCraft.h"
#include "WharfType.h"

namespace bw::wharf_fleet {
constexpr RGB porcelain=0xedeadd, iron=0x354446, timber=0x895336, cable=0x413f39,
              steel=0xa0aba7, rubber=0x252f32, safety=0xde5529, line=0xd5c5a3;
constexpr double waterline=-2.2, walkway=-1.53;

// Local waterline coordinates. The hull stations run from the transom to
// the stem, with lengths and beams fitted to each slip independently.
struct Berth {
    double x, y, yaw, length, beam;
    RGB topsides, stripe;
    enum Rig { Salmon, Charter, Crab } rig;
    const char* name;
};

inline void rod(Mesh& m,V a,V b,double r,RGB colour,int sides=4){
    const auto n=(b-a).unit(), u=n.cross(std::abs(n.z)<.9?V(0,0,1):V(1,0,0)).unit()*r,
               v=n.cross(u);
    V last=u;
    for(int i=1;i<=sides;i++){
        double t=2*pi*i/sides;
        V next=u*std::cos(t)+v*std::sin(t);
        m.quad(a+last,a+next,b+next,b+last,colour);
        last=next;
    }
}

inline void rope(Mesh& m,V a,V b,double sag,RGB colour){
    V last=a;
    for(int i=1;i<=4;i++){
        double t=i*.25;
        V p=a+(b-a)*t-V(0,0,4*t*(1-t)*sag);
        rod(m,last,p,.021,colour,3);
        last=p;
    }
}

inline void vessel(Mesh& m,Mesh& lamps,Mesh& panes,const Berth& boat,int id,V mooring,bool near,Mesh* lettering=nullptr){
    const double angle=boat.yaw, lx=boat.length/12., by=boat.beam/3.6;
    const V axis(std::cos(angle),std::sin(angle),0), side(-axis.y,axis.x,0), up(0,0,1);
    auto p=[&](double x,double y,double z){return V(boat.x,boat.y,waterline)+axis*(lx*x)+side*(by*y)+up*z;};
    auto box=[&](double x,double y,double z,double w,double d,double h,RGB colour){
        m.box(p(x,y,z),lx*w,by*d,h,colour,angle);
    };
    const bool charter=boat.rig==Berth::Charter, crab=boat.rig==Berth::Crab;
    // The Jefferson lagoon mixes charter cabins with trollers and
    // Dungeness crab gear. Fictional boat identities and mooring order.
    // https://www.sfport.com/wharfharborwalk
    // https://www.fishermanswharfsf.com/sport-fishing
    const RGB stripe=boat.stripe,frames=charter?porcelain:crab?iron:id%2?0x6b412d:0xbeb7a6;
    constexpr RGB gasket=0x233037, nickel=0x8a938e, brass=0xb28b4f, rust=0x905234;
    const RGB canvas=id%4==0?0x265063:id%4==1?0x297878:id%4==2?0x384d6b:0xc68837;
    auto muted=[](RGB colour,double scale){
        RGB result=0;
        for(int shift:{0,8,16})result|=RGB(std::min(255.,((colour>>shift)&255)*scale))<<shift;
        return result;
    };
    struct Section {double x,w,h;};
    // Chine, flare and sheer vary independently, especially near the forefoot.
    const Section stations[]={{-6,1.24,1.31},{-5.48,1.54,1.28},{-4,1.72,1.25},
        {-1.4,1.8,1.25},{1.,1.77,1.30},{2.85,1.61,1.41},{4.25,1.25,1.59},
        {5.23,.77,1.79},{5.78,.31,1.93},{6,.035,2.02}};
    auto edge=[&](Section s,int k,int level){
        const double flare=std::max(0.,s.x-3.5)*.16, z=s.h;
        const double h[]={-.48,.09,.23,z-.22,z-.11,z,z,z-.08,.93};
        const double w[]={.62,.80,.85,.985,1.,1.,.935,.935,.887};
        const double rake[]={2.1,1.4,1.1,.17,.09,0.,0.,.04,.85};
        return p(s.x-rake[level]*flare,s.w*k*w[level],h[level]);
    };
    const RGB buff=charter?0xf0ecdf:0xe2dac4;
    const RGB colours[]={id%3==0?0x53362bU:0x344444U,stripe,boat.topsides,stripe,boat.topsides,
                         charter?0x665f55U:timber,buff,0xafa993};
    // Average neighbouring stations, not successive face normals, to
    // carry one continuous highlight from the bow around to the quarters.
    auto shellPoint=[&](int index,int k,int j,int level){
        auto pos=[&](int n,double v){
            const auto station=stations[std::clamp(n,0,9)];
            const V a=edge(station,k,j),b=edge(station,k,j+1);
            return a+(b-a)*v;
        };
        const double v=level-j;
        V along=pos(index+1,v)-pos(index-1,v);
        V out=(pos(index,1)-pos(index,0)).cross(along).unit()*k;
        const double tide=level==0?.43:level==1?.67:level==2?.827:level==7?.83:1.;
        const double patina=1.-(charter?.028:.071)*(.5+.5*std::sin(7.2*index+id*1.82+level*2.81));
        return Vertex{edge(stations[index],k,level),out,muted(colours[j],tide*patina)};
    };
    for(int k:{-1,1}){
        for(int i=0;i<9;i++){
            Section a=stations[i],b=stations[i+1];
            for(int j=0;j<8;j++){
                const int lo=j+(k>0),hi=j+(k<0);
                auto l=shellPoint(i,k,j,lo),r=shellPoint(i+1,k,j,lo);
                auto u=shellPoint(i+1,k,j,hi),v=shellPoint(i,k,j,hi);
                m.data.insert(m.data.end(),{l,r,u,l,u,v});
            }
            if(!near && i<4)continue;
            if(near){
                // Raised rub rail with a sun-faded cap. Scuppers carry
                // streaks down the paint a short way above the waterline.
                rod(m,edge(a,k,4),edge(b,k,4),.035,id%2?iron:0x76685b,4);
                if(i>=1 && i<=4){
                    auto plate=[&](double u,double v){
                        V low=edge(a,k,2)*(1.-u)+edge(b,k,2)*u;
                        V high=edge(a,k,3)*(1.-u)+edge(b,k,3)*u;
                        return low*(1.-v)+high*v+side*(k*.015);
                    };
                    const double f=.33+.127*std::cos(id*1.82+i*2.14);
                    V hole=plate(f,.874);
                    rod(m,hole-axis*.096,hole+axis*.096,.034,rubber,5);
                    for(int n=0;n<3;n++){
                        const double u=f+(n-1)*.019;
                        const double drip=.81-.384*std::abs(std::sin(2.8*n+id+.609*i));
                        auto c=plate(u,.847),d=plate(u+.005,drip);
                        craft::facet(m,c+axis*(k*.013),d,c-axis*(k*.013),
                                     n==1 && !charter?rust:muted(boat.topsides,.79));
                    }
                }
                // Lettering follows the local rake of the painted bow.
                if(i==6 && lettering){
                    V start=edge(a,k,2)*.302+edge(a,k,3)*.698;
                    V finish=edge(b,k,2)*.302+edge(b,k,3)*.698;
                    V horizontal=(finish-start).unit()*k;
                    V rising=(edge(a,k,3)-edge(a,k,2)).unit();
                    V n=rising.cross(horizontal).unit();
                    RGB ink=(boat.topsides>>16)>135?0x263944:buff;
                    wharf::print::text(*lettering,(start+finish)*.5+n*.034,horizontal,
                                       boat.name,.947*lx,.163,ink,false,wharf::print::Book,.062,rising);
                }
            }
            if(i>=5 || charter){
                V r=edge(a,k,5),s=edge(b,k,5);
                rod(m,r,r+up*.63,.025,steel);
                rod(m,r+up*.63,s+up*.63,.029,steel);
                if(near)rod(m,r+up*.32,s+up*.32,.016,steel);
            }
        }
        const Section cap=stations[k<0?0:9];
        for(int j=0;j<5;j++)
            m.quad(edge(cap,-k,j),edge(cap,k,j),edge(cap,k,j+1),edge(cap,-k,j+1),colours[j]);
        if(near && k<0){
            // Stainless transom eyes with water staining either side
            // of the hand lettered home port and vessel name.
            for(int s:{-1,1}){
                V eye=p(-6.005,s*.907,.982);
                m.box(eye-axis*.011,.047,.157,.094,nickel,angle);
                craft::hoop(m,eye-axis*.052,axis*.052,side*.053,.014,iron,6,3);
                const V spot=eye+side*(s*.032);
                craft::facet(m,spot-side*.019,spot+side*.019,
                             spot-up*(.211+.181*std::abs(std::sin(id+s)))+side*.017,
                             charter?muted(boat.topsides,.79):rust);
            }
        }
        // The gunwale sweeps horizontally across the stern and stem.
        V lip=edge(cap,-k,6),end=edge(cap,k,6),inset=axis*(k<0?.11:-.023);
        m.quad(lip,end,end+inset,lip+inset,timber);
        m.quad(lip+inset,end+inset,edge(cap,k,8)+inset,edge(cap,-k,8)+inset,0xb4b3a2);
    }
    for(int i=0;i<9;i++){
        auto a=stations[i],b=stations[i+1];
        m.quad(edge(a,-1,8),edge(b,-1,8),edge(b,1,8),edge(a,1,8),0xab9f85);
    }
    rod(m,p(6,0,2),p(6,0,2.64),.03,steel);
    // Rounded forehatch laid over a sloping trunk, secured by dogs.
    if(near){
        craft::shell(m,p(3.79,0,.926),axis,side,1.364*lx,1.543*by,.174,
                     {{0.,0,buff},{.55,.066,stripe},{.619,.074,buff},{.647,.102,buff}},2,false);
        craft::shell(m,p(3.78,0,1.561),axis,side,.774*lx,.767*by,.123,
                     {{0,0,iron},{.083,.014,nickel},{.092,.071,0x4c6366}},2,false);
        for(int k:{-1,1})box(3.71,k*.377,1.662,.202,.063,.052,steel);
        // Low windlass and anchor roller on the tapered foredeck.
        V post=p(4.822,0,1.689);
        craft::turn(m,post,up,7,{{-.775,.106,iron},{.016,.106,steel},
                    {.037,.166,nickel},{.163,.161,iron},{.184,.128,steel},{.188,0}});
        rod(m,post+up*.128,p(5.971,0,2.029),.032,iron,4);
        box(5.928,0,2.034,.513,.204,.085,nickel);
        rod(m,p(6.122,0,2.041),p(6.085,0,1.483),.041,iron,5);
        for(int k:{-1,1}){
            V heel=p(6.093,0,1.511),tip=p(6.067,k*.279,1.742);
            rod(m,heel,tip,.029,nickel);
            craft::facet(m,tip,heel+axis*.118,heel-axis*.124,nickel);
            craft::facet(m,tip,heel-axis*.124,heel+axis*.118,iron);
        }
    }else{
        box(3.8,0,1.25,1.33,1.58,.66,buff);
        box(3.8,0,1.60,1.39,1.61,.065,stripe);
    }
    #include "WharfBoatCabin.inl"
    #include "WharfBoatRig.inl"
    #include "WharfBoatGear.inl"
    // Lead the breast lines down to the actual dock timber, regardless
    // of whether the boat is moored bow or stern first.
    for(int k:{-1,1}){
        const double sign=(mooring.x-boat.x)*side.x+(mooring.y-boat.y)*side.y>0?1.:-1.;
        V cleat=mooring+axis*(k*boat.length*.36)-side*(sign*.32);
        V eye=p(k*4.35,sign*(k<0?1.624:1.158),k<0?1.259:1.612);
        if(near){
            m.box(eye,.139,.069,.102,iron,angle);
            m.box(eye+up*.055,.301,.075,.044,nickel,angle);
        }
        rope(m,eye+up*.035,cleat,.17,line);
        m.box(cleat,.18,.14,.12,iron,angle);
        m.box(cleat+up*.08,.41,.082,.054,steel,angle);
    }
}

inline void piling(Mesh& m,V foot,int seed){
    const double h=2.47+.16*(seed%6);
    auto band=[&](double a,double b,double d,RGB c){
        m.pole(foot+V(0,0,a),foot+V(0,0,b),d,c,7);
    };
    band(-.55,.22,.192,0x3f4841);
    band(.22,.65,.189,0x595443);
    band(.65,h,.182,seed%2?0x796958:0x63564b);
    band(h-.29,h-.19,.20,iron);
    band(h,h+.09,.207,0xc6c4b5);
}
} // namespace bw::wharf_fleet

namespace bw {
inline void wharfLagoon(Mesh& solid,Mesh& glow,Mesh& panes,Mesh* lettering=nullptr){
    using namespace wharf_fleet;
    // Jefferson's innermost floats, with side channels left for maneuvering.
    solid.box({-86.4,-14.33,walkway-.25},96.8,1.92,.48,0x595349);
    for(int i=0;i<176;i++){
        const RGB planks[]={0xa99579,0xa2907a,0xac9b86,0x877c6c,0x93816b};
        solid.box({-134.525+i*.55,-14.33,walkway},.54,1.91,.045,planks[(i*17+i/3)%5]);
    }
    constexpr Berth berths[]={
        {-128,-22.5,turn+.044,11.6,3.4,0xe4e2cc,0x196d83,Berth::Charter,"PIPER"},
        {-121,-24.8,-turn+.035,16.1,4.2,0x164256,0xcdb178,Berth::Crab,"COMET"},
        {-114,-22.8,-turn-.031,12.1,3.6,0xf2efd8,0xaf3d31,Berth::Salmon,"ANNA"},
        {-107,-23.1,turn-.028,13.3,3.3,0x267d86,0xe8debf,Berth::Salmon,"CARINA"},
        {-93,-22.8,-turn+.062,12.2,3.8,0xe8ece6,0x144278,Berth::Charter,"TESS"},
        {-86,-22.1,turn+.032,11.6,3.1,0xd9b553,0x324145,Berth::Salmon,"LOLA"},
        {-79,-24.6,-turn+.019,16.7,4.34,0x2e5751,0xecd18e,Berth::Crab,"ARIEL"},
        {-72,-22.6,-turn-.053,12.9,3.52,0xf5eddb,0x267590,Berth::Salmon,"LUCIA"},
        {-65,-23.9,turn-.025,14.5,4.08,0xf1ecdf,0xa44a3a,Berth::Charter,"DAWN"},
        {-58,-21.6,-turn+.041,10.4,3.02,0xa13c2c,0xf1e7d4,Berth::Salmon,"GAIL"},
        {-51,-23.2,-turn-.071,13.4,3.61,0xedeada,0x2f456a,Berth::Charter,"REMY"},
        {-36.75,-32.7,turn+.008,15.2,4.18,0x233d62,0xdd9b52,Berth::Crab,"SCOUT"}
    };
    for(int j=0;j<7;j++){
        const double x=-124.5+14*j;
        const double start=j==6?-24.13:-15.29;
        const double span=j==6?63.:16.8;
        solid.box({x,start-span*.5,walkway-.21},1.31,span,.42,0x94826c);
        for(int k:{-1,1})solid.box({x+k*.675,start-span*.5,walkway-.26},.084,span,.16,0x524b45);
        for(int i=0;i<=2;i++)piling(solid,{x,start-.35-i*8,waterline},j*3+i);
        solid.box({x,start-1.57,walkway+.48},.34,.34,.96,porcelain);
        solid.box({x,start-1.57,walkway+.92},.38,.38,.09,0x376781);
        glow.box({x,start-1.57,walkway+1.01},.285,.28,.10,0xffd69e);
    }
    int id=0;
    for(const auto& berth:berths){
        const double pier=berth.x> -40.?-40.5:-124.5+14*std::round((berth.x+124.5)/14.);
        vessel(solid,glow,panes,berth,id++,{pier,berth.y,walkway+.06},true,lettering);
    }
    // Across the fairway, larger boats lie alongside the eastern pier.
    for(int i=0;i<3;i++){
        const double y=-42.1-16.*i;
        solid.box({-51.5,y,walkway-.24},20.7,1.48,.48,0x827764);
        for(int j=0;j<3;j++)piling(solid,{-41.-10.*j,y,waterline},17+i+j);
        for(int k:{-1,1}){
            const Berth berth={-51.6,y+4.2*k,(k<0?pi:0.)+.025*i,15.3+1.1*k,4.26,
                i==1 && k<0?0x2e5b69u:0xe2dacaU,i%2?0x974235u:0x2d6173u,
                k<0?Berth::Crab:i%2?Berth::Salmon:Berth::Charter,""};
            vessel(solid,glow,panes,berth,id++,{-51.6,y,walkway+.06},false,lettering);
        }
    }
}
} // namespace bw

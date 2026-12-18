#pragma once
#include "WharfMap.h"
#include "WharfCraft.h"
#include "WharfFleet.h"
#include "WharfCanopy.h"
#include "WharfWheel.h"
#include "WharfBakery.h"
#include "WharfShops.h"
#include "WharfLagoon.h"

namespace bw::wharf {
// Local metres. Jefferson points east along X, Beach lies on the +Y side.
// Keep diffuse layers separate so static lighting and the live scene share
// exactly the same input triangles. Clear glass is not an occluder.
struct Scene {
    Mesh solid,glass,panes,hardware,street,paving,lamps,water,stems,leaves,fronds,printLayer;
    Mesh fittings,steam,warning,prints;
    size_t fittingsBegin=0;
    static constexpr RGB steel=0x433e5052, zinc=0x77858a, ochre=0xffda8f;
    void massing(){
        constexpr RGB finishes[]={0xcbbaac,0xad8874,0xbebbb3,0xafb7b6,0xd8c7a8,0xe1dcd1,0xb57f64,0x8a6c5b};
        for(auto& b:sfmap::buildings){
            if(b.id==1758){longshoreHall();continue;}
            if(b.id==90 || b.id==4142 || b.id==2712 || b.id==1560 || b.id==16823)continue;
            auto v=[](int i,double z){auto p=sfmap::points[i];return V(p.x,p.y,z);};
            const RGB paint=(b.id==164 || b.id==166)?0xbebbb3:finishes[b.id%8];
            const double h=b.height;
            for(int i=0;i<b.faces;i++){
                auto face=sfmap::triangles[b.roof+i];
                solid.tri(v(face[0],h),v(face[1],h),v(face[2],h),0x847e77);
            }
            for(int j=0;j<b.count;j++){
                int ia=b.first+j,ib=b.first+(j+1)%b.count;
                V a=v(ia,0),d=v(ib,0),axis=(d-a).unit(),out=axis.cross({0,0,1});
                double w=std::hypot(d.x-a.x,d.y-a.y);
                if(b.id==738)
                    solid.quad(v(ia,4.1),v(ib,4.1),v(ib,h),v(ia,h),paint);
                else solid.quad(a,d,v(ib,h),v(ia,h),paint);
                if(w<2.2)continue;
                V mid=(a+d)*.5;
                if(b.id==4566 || b.id==3475){
                    auto front=elevation(mid.x,mid.y,std::atan2(-axis.y,-axis.x));
                    if(b.id==4566)jeffersonBBQ(front,w,j);
                    else franciscan(front,w,j);
                    continue;
                }
                if(b.id==2276 && w>40. && (out.x>.97 || out.y<-.97))continue;
                if(b.id==3578 && (out.y<-.85 || out.x>.87) && w>15.){
                    columbusCorner(elevation(mid.x,mid.y,std::atan2(-axis.y,-axis.x)),w,h,out.y<-.85);
                    continue;
                }
                // These faces have their own reveals, parapets and glazing.
                if((b.id==267 && mid.x>-160. && mid.y>14. && w>60.) ||
                   (b.id==661 && mid.y<114.) || (b.id==738 && mid.y<112.) ||
                   (b.id==7083 && mid.y>94. && w>4.))continue;
                bool nearBlock=std::abs(mid.x)<209 && mid.y<148 && mid.y>-120;
                auto rect=[&](Mesh& m,double u,double z,double width,double height,double recess,RGB color){
                    V l=a+axis*(u-width*.5)+out*recess+V(0,0,z-height*.5),r=l+axis*width,t(0,0,height);
                    m.quad(l,r,r+t,l+t,color);
                };
                if(nearBlock){
                    solid.box(mid+V(0,0,h),w,.29,.32,0xb8b1a2,std::atan2(axis.y,axis.x));
                    if(b.id!=738)rect(solid,w*.5,.44,w,.87,.012,0x70675e);
                    rect(solid,w*.5,h-.43,w,.16,.02,0x72645b);
                }
                if(w<3. || h<3.4 || (!nearBlock && std::abs(mid.x)>320))continue;
                int floors=std::max(1,int(h/3.31)),bays=std::max(1,int(w/(3.25+.3*(b.id%5))));
                for(int f=0;f<floors;f++)for(int k=0;k<bays;k++){
                    if(!f && b.id==738)continue;
                    if((b.id==164 || b.id==166) && !f){
                        const double u=w*(k+.5)/bays;
                        rect(solid,u,2.784,w/bays*.853,4.898,.046,(k%5)?0x566469:0x8d887d);
                        for(int bar=1;bar<9;bar++)rect(solid,u,.419+bar*.496,w/bays*.829,.048,.091,0x787b78);
                        continue;
                    }
                    double u=w*(k+.5)/bays,z=(f+.5)*h/floors,W=w/bays*(f?.54:.77),H=std::min(2.62,h/floors*.60);
                    int seed=(b.id+17*k+31*f)%29;
                    // The top byte is free for glass. Store 5 variation
                    // bits and the UV corner in each vertex of the quad.
                    RGB hue=seed==3?0xc3a276:seed%4?0x485c62:0x2e4149;
                    rect(panes,u,z,W,H,.041,hue);
                    if(!nearBlock)continue;
                    const int corner[]={0,1,3,0,3,2};
                    for(int i=0;i<6;i++)
                        panes.data[panes.data.size()-6+i].rgb|=RGB(128+4*seed+corner[i])<<24;
                    // Built-up sills cast a narrow shadow along the return.
                    if(W>1.3 && h>5. && std::abs(mid.y)<123.){
                        solid.box(a+axis*u+out*.119+V(0,0,z-H*.5-.014),
                                  W+.228,.189,.103,0xc0b7a3,std::atan2(axis.y,axis.x));
                        for(double sign:{-1.,1.})
                            rect(solid,u+W*.5*sign,z,.094,H+.176,.072,0x3b3e3e);
                        rect(solid,u,z+H*.5,W+.155,.105,.075,0x3b3e3e);
                    }
                    rect(solid,u,z,W,.066,.056,steel);
                    rect(solid,u,z,.07,H,.056,steel);
                    rect(solid,u,z-H/2,W+.16,.095,.055,0xe3d7c0);
                    if(seed%3==1)rect(solid,u,z+H*.34,W,H*.32,.049,0x999589);
                    if(!f && k%3==0 && W>1.6){
                        rect(solid,u,z,.93,H,.065,0x283135);
                        rect(solid,u-.33,z,.052,.51,.069,0xc1b89f);
                    }
                }
            }
        }
    }
    #include "WharfSideStreets.inl"
    #include "WharfTaylor.inl"
    #include "WharfWestFronts.inl"
    #include "WharfLandingFacades.inl"
    void westShops(){
        taylorCorner();
        using Bay=jefferson::Bay;
        struct Front {double end,height; const char* title; RGB paint,trim; Bay::Use use;};
        // Approximate unit boundaries, west to east. Frontages follow
        // 4292, 18753, 3265 and 1538. Registration is a tenant lead only.
        const Front units[]={
            {-128,4.9,"SOCK HARBOR",0x284b5c,0xdfd3b9,Bay::Souvenir},
            {-119,5.1,"CLEOPATRA INK",0x31282a,0xbc956b,Bay::Lobby},
            {-112,4.8,"SUNGLASS SHACK",0x275760,0xd6cfc2,Bay::Souvenir},
            {-103,4.9,"CALIFORNIA SMILES",0x93452e,0xe2d4b3,Bay::Souvenir},
            {-98.67,5.2,"TOURS",0x214674,0xbdbbb7,Bay::Lobby},
            {-94,4.9,"SF PHONE SHOP",0x28373c,0xcabeb0,Bay::Souvenir},
            {-86,4.9,"SF VIBE CREAMERY",0xa85e66,0xf8e2c3,Bay::Candy},
            {-77,5.1,"PEARL FACTORY",0x2b544a,0xe6d9ab,Bay::Souvenir},
            {-64,9.1,"TEXTURES",0x493a2b,0xcdb590,Bay::Souvenir},
            {-54,9.1,"SUPREME CRAB",0x912e21,0xc7906e,Bay::Diner},
            {-42,12.1,"CAMERA HOUSE",0x302f31,0xcebda3,Bay::Souvenir},
            {-30,12.1,"Z FINE ART",0x25272b,0xe3d9c6,Bay::Lobby}
        };
        double a=-137.6;
        int j=0;
        for(auto& u:units){
            double w=u.end-a,h=u.height,dep=a>=-77?42.:16.;
            Bay bay{solid,lamps,glass,printLayer,{a+w/2,8.25,0},pi};
            bay.box(0,-(dep+3.4)*.5,h*.5,w,dep-3.4,h,u.trim);
            if(j!=11)bay.box(0,-1.7,(h+3.51)*.5,w,3.4,h-3.51,u.trim);
            for(double s:{-1.,1.})bay.box(s*(w*.5-.12),-1.65,1.81,.24,3.7,3.6,u.trim);
            bay.room(w-.47,u.use,u.trim,j);
            westFront(bay,w,h,u.title,u.paint,u.trim,j);
            ++j;a=u.end;
        }
        // Taylor seafood stalls. Keep a gap behind the south building for
        // Alioto's Plaza. Private interiors have simplified back walls.
        tarantinos();
        for(int i=2;i<4;i++){
            double x=-42.25+i*10.;
            Bay b{solid,lamps,glass,printLayer,{x,-9.25,0},0};
            b.box(0,-9.,3.1,10,11,6.2,0xd2b68b);
            b.box(0,-1.75,4.84,10,3.5,2.72,0xbfb7a8);
            b.room(9.99,i==2?Bay::Souvenir:Bay::Diner,0x725a44,i);
            if(i==2){
                b.marquee("SOUVENIRS",9.96,0x234651,0xffdfaa,false);
                for(int k=-2;k<=2;k++){
                    b.rect(panes,k*1.91,.022,5.33,1.71,1.18,0x32434c);
                    b.box(k*1.91,.079,5.321,.059,.142,1.219,0x394649);
                    b.box(k*1.91,.088,5.598,1.79,.144,.057,0x394649);
                }
                b.box(0,0,6.192,10,.8,.29,0x744336);
                b.canopy(0,9.87,1.082,0x254457);
            }else{
                b.box(0,.184,3.651,9.982,.516,.442,0xc7c6b6);
                for(int k=-2;k<=2;k++)b.box(1.953*k,.769,3.69,.127,1.448,.231,0xe5dfcf);
                b.box(0,1.013,3.44,9.976,1.173,.182,0xb8b4a7);
                b.box(0,1.48,3.639,10.02,.192,.424,0xd1d0c3);
                print::text(printLayer,b.pos(0,1.594,3.619),b.axis,"CRAB  &  LOBSTER  SANDWICHES",7.72,.231,0x234368,false,print::Gothic,.137);
            }
            for(double u:{-4.93,4.93})b.box(u,.022,1.806,.154,.214,3.612,0xbfb7a8);
        }
        solid.box({-12.25,-16.5,1.78},.16,14.5,3.56,0x907963);
        Bay counter{solid,lamps,glass,printLayer,{-7.25,-16.5,0},-turn};
        counter.box(0,-2.5,4.57,14.5,5,2.12,0xc9ae85);
        counter.box(0,.016,1.833,14.5,.036,3.512,0x213441);
        // The tiled south corner carries a small address plate.
        counter.box(-7.151,.397,1.789,.244,.793,3.34,0xe1dcd1);
        auto corner=elevation(-6.852,-9.252,0.);
        corner.box(0,.015,1.79,.794,.112,3.384,0x174069);
        corner.box(0,.086,2.204,.624,.062,1.255,0xf7ebcf);
        corner.lettering(solid,"2801",0,.134,2.644,.512,.147,0x264365);
        corner.lettering(solid,"TAYLOR",0,.134,2.492,.514,.074,0x264365);
        corner.lettering(solid,"FRESH",0,.134,1.935,.485,.094,0x882b20);
        corner.lettering(solid,"CRAB",0,.134,1.779,.494,.124,0x882b20);
        for(int k=0;k<3;k++)corner.box(0,.136,2.187+.059*k,.32+.06*k,.025,.019,0x2586a4);
        corner.box(0,.063,.35,.815,.187,.409,0x676e69);
        counter.box(0,.041,4.148,14.5,.148,1.589,0xc9b294);
        counter.box(2.402,.084,5.618,9.72,.277,.09,0x845038);
    }
    #include "WharfGrotto.inl"
    #include "WharfPlaza.inl"
    #include "WharfPromenade.inl"
    #include "WharfIntersections.inl"
    #include "WharfTransit.inl"
    #include "WharfStreetLife.inl"
    #include "WharfPostcards.inl"
    #include "WharfCastIron.inl"
    void streets(){
        // Jefferson's paver beds meet the asphalt return streets at the crosswalks.
        auto slab=[](Mesh& m,double x,double y,double r,double b,double z,RGB paint){
            m.quad({x,y,z},{r,y,z},{r,b,z},{x,b,z},paint);
        };
        // Underlay stops at the north seawall. Keep water out of the pavement.
        slab(water,-1300,-1300,1300,-11.5,-2.2,0x2d6873);
        for(double l:{-650.,-146.,0.,146.}){
            const double r=l<-146.?-146.:l<0.?0.:l<146.?146.:650.;
            slab(paving,l,-11.5,r,3.6,-.085,0xaca99e);
            slab(paving,l,3.6,r,beachPath::north,-.085,0xaca99e);
            slab(paving,l,beachPath::north,r,600,-.085,0xaca99e);
        }
        auto quay=[&](double x,double y,double r,double b){
            paving.box({(x+r)/2,(y+b)/2,-1.56},r-x,b-y,3.4,0xb6b1a1);
        };
        quay(-480,-191,-137,-11.5);quay(-49,-24,-32,-11.5);
        quay(-32,-45,-4.4,-11.5);
        quay(4.4,-45,236,-11.5);
        quay(-4.4,-45,4.4,-43.5);
        for(int i=0;i<10;i++)slab(street,-4.4,-43.5+3.2*i,4.4,-40.3+3.2*i,0,0x56585b);
        quay(-32,-96,240,-45);quay(-70,-265,42,-96);
        quay(-227,-274,-70,-96);quay(250,-160,465,-11.5);
        // Continuous caps prevent daylight cracks at shared edges.
        for(int i=-66;i<66;i++){
            double x=i*4.;
            const double l=wharfPath::north(x),r=wharfPath::north(x+4.);
            street.quad({x,l},{x+4,r},{x+4,-2.526},{x,-2.526},0x767475);
            slab(street,x,-2.526,x+4,wharfPath::south(x+2),0,0x817b73);
            slab(street,x,-2.543,x+4,-2.409,.008,0xe4ded1);
            slab(street,x,beachPath::north,x+4,beachPath::south,0,0x56585b);
            for(int sideIndex:{-1,1}){
                const bool north=sideIndex<0;
                if(north){
                    paving.quad({x,-11.5,.14},{x+4,-11.5,.14},{x+4,r,.14},{x,l,.14},0xc3bcae);
                    paving.quad({x,l,.14},{x+4,r,.14},{x+4,r,-.2},{x,l,-.2},0xb1a58e);
                }
                else paving.box({x+2,(116.4+beachPath::south)*.5,.028},4.,116.4-beachPath::south,.224,0xaaa69d);
            }
        }
        for(double a:{-146.,0.,146.}){
            for(int i=0;i<24;++i){
                // At Taylor, stagger the first row to the two different
                // paving widths. Do not overlap the roadbed in the crossing.
                double y=3.3+i*(beachPath::north-3.3)/24.;
                double endRow=y+(beachPath::north-3.3)/24.;
                if(i==0){
                    for(double left:{a-5.6,a})
                        slab(street,left,wharfPath::south(left+2.8),left+5.6,endRow,0,0x53575a);
                }else slab(street,a-5.6,y,a+5.6,endRow,0,0x53575a);
                if(i && i%2==0)slab(paving,a-.075,y+.4,a+.075,y+3,.009,0xd7b362);
            }
        }
        for(double x:{-146.,0.}){
            double l=x+5.6,r=x+140.4;
            const double south=wharfPath::south(l),dy=(beachPath::north-south)*.1;
            // Tessellate the grade so two opposite corners of a sloped
            // city block cannot lift a single diagonal over the pavement.
            for(int col=0;col<12;col++)for(int row=0;row<10;row++)
                slab(paving,l+(r-l)*col/12.,south+dy*row,l+(r-l)*(col+1)/12.,south+dy*(row+1),.14,0xbfb9ad);
            for(int j=0;j<77;j++){
                double a=l+j*(r-l)/77.;
                slab(paving,a,south+.01,a+.019,8.14,.145,0x867d70);
                slab(paving,a,96.,a+.019,beachPath::north,.145,0x867d70);
            }
            for(double y:{south+.11,beachPath::north-.11})paving.box({x+73,y,.072},r-l,.22,.145,0xd2c9b5);
            for(double u:{l+.09,r-.09})paving.box({u,(south+beachPath::north)*.5,.072},.18,beachPath::north-south,.145,0xcfc4b6);
            // Beach has two running lanes and an eastbound F-line against
            // the south curb. Break the white edge at the intersections.
            for(int j=0;j<14;j++){
                const double a=x+13.+9.*j,b=a+3.1;
                const double ya=beachPath::center(a),yb=beachPath::center(b);
                street.quad({a,ya-.062,.012},{b,yb-.062,.012},{b,yb+.062,.012},{a,ya+.062,.012},0xe5bc57);
            }
            for(int j=0;j<31;j++){
                const double a=x+11.+4.*j,v=beachPath::transitEdge;
                const bool opening=j<2 || j>=28;
                slab(street,a,v-.063,a+(opening?1.73:3.995),v+.063,.011,j%4?0xded9ce:0xd1cbc0);
            }
        }
        // Metered curb limits from SFMTA atn5-adnf, stalls interpolated.
        auto bays=[&](double a,double b,int count){
            constexpr double v=beachPath::parkingEdge;
            for(int j=0;j<=count;j++){
                const double u=a+(b-a)*j/count;
                slab(street,u-.059,v-.52,u+.059,v-.056,.011,0xe2ddd3);
                slab(street,u-(j?.32:.059),v-.056,u+(j<count?.32:.059),v+.056,.011,0xe2ddd3);
            }
        };
        bays(-132.2,-109.2,4);bays(-63.2,-14.1,7);bays(17.8,36.9,3);
        bays(51.8,69.9,3);bays(86.9,96.9,1);bays(103.9,110.9,1);bays(120.,126.,1);
        for(double x:{-153.35,153.35})paving.box({x,(beachPath::north+3.6)*.5,.035},3.5,beachPath::north-3.6,.21,0xbfb9ad);
        for(int i=-146;i<146;i++){
            // Alternate broad transverse bands of aggregate across the
            // vehicle lanes. Leave the intersections and trackbed plain.
            constexpr RGB shades[]={0x968f86,0x8b837a,0x99948c,0x867e73,0x8c877d,0x8f8980};
            if(std::abs(i+.5)>7.5 && std::abs(i+.5)<137.5){
                constexpr RGB lightBands[]={0xbab3a4,0xb5ae9f,0xc1b8aa,0xbcb6a9,0xb6afa2,0xbab5ae};
                for(int k=0;k<5;k++){
                    const double band=(wharfPath::south(i+.5)+2.405)/5.;
                    const double v=-2.405+k*band;
                    int index=(i*i+k*31+((i+150)*k)%17)%6;
                    slab(street,i+.006,v,i+.991,v+band-.01,.005,i%2?shades[index]:lightBands[index]);
                }
            }
            if(i%4==0)slab(paving,i,-11.48,i+.025,wharfPath::north(i)-.015,.147,0x756f60);
        }
        for(double x:{-146.,0.,146.}){
            for(double sign:{-1.,1.})for(int j=0;j<10;j++){
                double a=x+6.1*sign,b=wharfPath::north(a)+.067+j*(wharfPath::south(a)-wharfPath::north(a)-.571)/9.;
                slab(street,a-1.23,b,a+1.23,b+.39,.012,0xe0d9c9);
            }
            for(int j=0;j<11;j++){
                double u=x-5.16+j*.99;
                for(double y:{5.,beachPath::north-1.6})slab(street,u,y-1.32,u+.53,y+1.32,.011,0xd5d2c8);
            }
        }
        // Steel wheel flanges and grooved rails along the F line. The PCC
        // terminal diverges from the driving line at Jones Street.
        auto track=[&](V a,V b){
            V n=V(0,0,1).cross((b-a).unit());
            for(double sign:{-1.,1.}){
                auto strip=[&](double center,double w,double z,RGB col){
                    V l=n*(center-w*.5)+V(0,0,z),r=l+n*w;
                    hardware.quad(a+l,b+l,b+r,a+r,col);
                };
                strip(.718*sign,.217,.016,0x342f2c);
                strip(.754*sign,.073,.019,0x41b5afa4);
                strip(.663*sign,.017,.018,0x777e80);
            }
            hardware.pole(a+V(0,0,5.7),b+V(0,0,5.7),.016,0x382f26,5);
        };
        auto runRail=[&](V a,V b){
            const int count=int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/5.));
            for(int i=0;i<count;i++)track(a+(b-a)*(double(i)/count),a+(b-a)*(double(i+1)/count));
        };
        constexpr double railY=wharfPath::railAt(-135.);
        auto alignment=[](double x){
            auto ease=[](double t){
                double f=wharfPath::fractionAt(t);return f*f*(3.-2.*f);
            };
            return V(x,wharfPath::railAt(-40.)-2.86*ease((-x-48.)/40.)-1.68*ease((x+12.)/28.));
        };
        runRail(alignment(263),alignment(16));
        for(int x=16;x>-88;x-=2)track(alignment(x),alignment(x-2));
        runRail(alignment(-88),alignment(-135));
        V prev(-135,railY,0);
        for(int i=1;i<=18;i++){
            const double q=i*turn/18;
            V p(-135-14.6*std::sin(q),railY+14.6*(1-std::cos(q)),0);
            track(prev,p);prev=p;
        }
        constexpr double bendStart=beachPath::rail-14.6;
        runRail(prev,{-149.6,bendStart,0});prev={-149.6,bendStart,0};
        for(int i=1;i<=18;i++){
            const double q=i*turn/18;
            V p(-135-14.6*std::cos(q),bendStart+14.6*std::sin(q),0);
            track(prev,p);prev=p;
        }
        runRail(prev,{264,beachPath::rail,0});
        // Permanent sidewalk edge, track suspension, manholes and curb drains.
        for(int sign:{-1,1})for(int k=0;k<5;k++){
            double x=sign*(18+26*k);
            for(int flank:{-1,1}){
                double y=flank<0?wharfPath::overhead(x):wharfPath::post(x);
                catenaryPost(x,y,true);
                hardware.pole({x,y,6.31},{x,alignment(x).y,5.7},.018,steel,4);
                if(flank==1){
                    hardware.box({x,y+.105,3.21},.026,.61,1.53,k%2?0x23465b:0xa13023);
                    for(double a:{turn,-turn}){
                        auto flag=elevation(x,y+.105,a);
                        flag.lettering(solid,"FISHERMAN'S",0,.025,3.759,.555,.067,0xf9ddb7);
                        flag.lettering(solid,"WHARF",0,.025,3.605,.539,.112,0xf4dfb9);
                        flag.lettering(solid,"SAN FRANCISCO",0,.025,2.641,.546,.057,0xffecd0);
                        auto pt=[&](double u,double z){return flag.pos(u,.026,z);};
                        solid.tri(pt(-.228,3.032),pt(.176,3.032),pt(.121,2.933),0xe5c990);
                        solid.tri(pt(-.031,3.063),pt(-.031,3.491),pt(-.225,3.063),0xf5dfbe);
                        solid.tri(pt(0,3.059),pt(0,3.371),pt(.196,3.059),0xcb9e5e);
                        flag.rect(solid,0,.027,2.883,.487,.019,0xe8c595);
                    }
                }
                const double grate=flank<0?wharfPath::north(x)+.211:wharfPath::south(x)-.211;
                hardware.box({x,grate,.017},.78,.31,.028,0x514f48);
                for(int i=0;i<10;i++)hardware.box({x-.32+i*.071,grate,.033},.043,.26,.009,0x202324);
            }
            manhole(x,1.893+.26*std::cos(x),.24*x);
            for(int k2=0;k2<2;k2++){
                const double y=beachPath::signal(k2==1),u=beachPath::support(x,k2==1);
                catenaryPost(u,y,false);
                if((k%2)==k2)cobra({u,y,0},{0,k2?-1.:1.,0});
                hardware.pole({u,y,6.29},{x,beachPath::rail,5.7},.023,steel,4);
            }
        }
        for(double streetX:{-146.,0.,146.})for(double y:{20.6,52.8,87.53})
            manhole(streetX+1.02+.56*std::sin(y),y,y*.6);
        for(double x:{-126.4,-69.96,-44.8,18.2,43.6,77.76,113.4})
            manhole(x,103.47,x);
        serviceIron();
        for(double y:{19.,44.,69.,91.}){
            hardware.pole({-152.24,y,.14},{-152.24,y,6.14},.092,steel,8);
            cobra({-152.24,y,0},{1,0,0});
            hardware.pole({-152.24,y,5.78},{-149.6,y,5.7},.047,steel,5);
        }
    }
    #include "WharfJoinery.inl"
    void waterfront(){
        // Low timber handrail with silver cable infill overlooking the slips.
        hardware.box({-93,-11.43,-1.34},88,.29,2.98,0x777368);
        for(int i=0;i<=44;i++){
            double x=-137.+i*2.;
            hardware.box({x,-11.23,.735},.094,.12,1.19,steel);
            hardware.box({x,-11.23,.218},.16,.22,.155,0x575753);
            if(i==44)break;
            plank(elevation(x+1,-11.23,0),0,0,1.294,1.996,.16,.086,0,0x94684b);
            for(int j=0;j<7;j++){
                const V a(x+.047,-11.23,.34+j*.13),b=a+V(1.906);
                craft::rod(fittings,a,b,.007,0x56888b89,5);
                if(j%3==0)craft::rod(fittings,a,a+V(.076),.018,0x4c656666,7);
            }
        }
        for(int i=0;i<5;++i)quaySeat(elevation(-128.+16*i,-9.65,0));
        aliotosPlaza();dockPromenade();intersections();transport();curbPaint();
    }
    void build(){
        massing();streets();westShops();waterfront();sideStreets();streetLife();cardStand();
        for(const auto& car:wharfParking)
            forecourtCar(car.x,car.y,car.yaw,car.model,car.paint,true);
        wharfShops(solid,lamps,glass,printLayer,9.,135.6,9.);
        wharfBakery(solid,lamps,glass,printLayer,49.5,119.9,-11.5);
        wharfWheel(hardware,lamps,printLayer,wharfHelm::center.x,wharfHelm::center.y,wharfHelm::yaw);
        streetTrees(stems,leaves,fronds,hardware);
        // Water stays level. Quay furniture, tracks, openings and the
        // actual contact surfaces share one vertical coordinate system.
        for(auto* layer:{&solid,&glass,&panes,&hardware,&street,&paving,&lamps,&stems,&leaves,&fronds,&printLayer,&fittings,&steam,&warning,&prints})
            for(auto& vertex:layer->data){
                auto& p=vertex.pos;
                p.z+=float(wharfGrade(p.x,p.y));
            }
        for(auto& group:signalGlow)for(auto& layer:group)
            for(auto& vertex:layer.data){
                auto& p=vertex.pos;
                p.z+=float(wharfGrade(p.x,p.y));
            }
        wharfLagoon(hardware,lamps,panes,&printLayer);
        // Allow castings to occlude and receive the same bake as all other
        // street furniture. Split only after the lighting stream is read.
        fittingsBegin=hardware.data.size();
        hardware.data.insert(hardware.data.end(),fittings.data.begin(),fittings.data.end());
        fittings=Mesh{};
    }
};
}

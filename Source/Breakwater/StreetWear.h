#pragma once
#include "Street.h"
#include "RoadDetail.h"

namespace bw::weathering {
// Separate from the baked island. The high byte is an optional roughness
// override in Upload. Roadbed adds its own scan response on top of this.
constexpr RGB finish(RGB tint,int surface){return tint|(RGB(surface)<<24);}

struct Street {
    Mesh& bed;
    Mesh& solid;
    std::uint32_t state=0xab371803u;
    double random(){
        state^=state<<13;state^=state>>17;state^=state<<5;
        return (state&65535u)/65536.;
    }
    static V point(double s,double d,double z){
        const auto p=route(s,d);
        return {p.x,p.y,z};
    }

    // Weathering follows the surface already under it. Invert the upload's
    // sRGB conversion so the very edge of the wet area meets the dry scan.
    static RGB damp(double s,double d,double amount){
        const auto base=road::sample(s,d,route(s,d));
        auto channel=[&](double c){
            const double light=c*(1.-.52*amount)/(.86*255.);
            return RGB(255.*(1.055*std::pow(light,1./2.4)-.055)+.5);
        };
        return finish((channel(base.r)<<16)|(channel(base.g)<<8)|channel(base.b),
                      int(base.roughness*(1.-amount)+5.*amount));
    }
    void runoff(double start,double end,int sign,double width){
        // Broken tide lines around the low spots. Keep the paint, cracked
        // sealant and existing drainage grates above the film of moisture.
        const int count=int((end-start)*3.4);
        Vertex last[4]{};
        for(int i=0;i<=count;++i){
            const double t=double(i)/count,s=start+(end-start)*t;
            const double fade=road::smooth(std::min(t,1.-t)*6.);
            const double pool=road::mottling(s*.68,sign*2.3);
            const double w=width*(.09+fade*(.21+.98*pool+.29*random()));
            const double extent[]={w,w*.77,w*.42,0.};
            const double wet[]={0.,.53,.99,.92};
            Vertex row[4];
            for(int j=0;j<4;++j){
                double d=sign*(5.84-extent[j]);
                row[j]={point(s,d,.003),{0,0,1},damp(s,d,wet[j]*fade)};
                if(i && j){
                    auto a=last[j-1],b=row[j-1],c=row[j],e=last[j];
                    if(sign<0)std::swap(b,e);
                    bed.data.insert(bed.data.end(),{a,b,c,a,c,e});
                }
            }
            std::copy(row,row+4,last);
        }
    }
    // A tapered utility trench with a rough sawn perimeter and bleeding
    // black bitumen. Each row shares its edge, avoiding layers of decals.
    void trench(double x,double y,double metres,double width,double yaw){
        const V p(x,y,.0075),u(std::cos(yaw),std::sin(yaw)),v(-u.y,u.x);
        const int n=int(metres*6.);
        V last[6]{};
        for(int i=0;i<=n;++i){
            const double t=double(i)/n;
            double a=-width*.5+.052*(random()-.5),b=width*.5+.053*(random()-.5);
            const double offsets[]={a-.028-random()*.045,a,a+.088,b-.084,b,b+.021+.056*random()};
            V row[6];
            for(int j=0;j<6;++j){
                row[j]=p+u*(metres*t+.038*(random()-.5))+v*(offsets[j]+.035*std::sin(t*4.));
                if(i && j){
                    const bool edge=j==1 || j==5 || i==1 || i==n;
                    const RGB tone=edge?finish(random()<.63?0x353436:0x3f3d3c,44):
                                   j==3?finish(0x444548,87):finish(0x404043,79);
                    bed.quad(last[j-1],row[j-1],row[j],last[j],tone);
                }
            }
            std::copy(row,row+6,last);
        }
    }

    // A corner has spalled off one of the concrete pours. Start in the
    // transverse joint and trace a hairline out of the broken shoulder.
    // The stained aggregate, fracture and bright rim meet edge to edge.
    void brokenCorner(int panel,int sign){
        const double s=length*panel/240.+.008;
        const auto curb=route(s,sign*6.24);
        if(std::abs(curb.x-62.)<3.2 && curb.y>-10.)return;
        if(sign>0 && (approach(route(s-1.,7.)) || approach(route(s+1.,7.))))return;
        const double side=random()>.5?1.:-1.;
        const double reach=.52+.56*random(),drift=.17+.49*random();
        const double chips=.08+.119*random();
        const RGB stain=finish(0x938d7e,151),shadow=finish(0x514a42,122);
        const RGB lip=finish(0xb8aa94,194);
        V previous[5]{};
        for(int i=0;i<=6;i++){
            const double t=i/6.;
            double along=s+side*(drift*t+(i?.085*(random()-.5):0.));
            const double d=sign*(6.251+reach*t);
            const double width=.002+(.022+.018*random())*(1.-t)*(1.-t);
            const double scale=chips*(1.-t)*(1.-t)*(1.-t);
            const double left=width+.004+scale*(.29+.64*random());
            const double right=width+.005+scale*(.5+.7*random());
            // Stay below the leaf litter and above the poured slab.
            V row[]={point(along-left,d,.1213),point(along-width,d,.1217),
                     point(along,d,.1211),point(along+width,d,.1215),point(along+right,d,.1213)};
            if(i)for(int j=0;j<4;j++){
                V a=previous[j],b=previous[j+1],c=row[j+1],e=row[j];
                if(sign<0)std::swap(b,e);
                RGB tone=j==0?stain:j==1?shadow:j==2?finish(0x756b5b,157):lip;
                solid.quad(a,b,c,e,tone);
            }
            std::copy(row,row+5,previous);
        }
    }

    void lid(double x,double y,double yaw){
        // Concentric cross section of a heavy casting, from the recessed
        // face through a worn lip and pick groove into the asphalt collar.
        // At the twelve original street sockets the old grating tops at 15 mm.
        const V p(x,y),u(std::cos(yaw),std::sin(yaw)),v(-u.y,u.x);
        struct Ring{double r,z;RGB tone;};
        constexpr Ring rings[]={
            {.322,.0175,finish(0x383635,151)}, {.331,.021,finish(0x797268,96)},
            {.353,.021,finish(0x5c5851,118)}, {.364,.016,finish(0x302d29,133)},
            {.381,.016,finish(0x1b1918,190)}, {.395,.022,finish(0x5f5b55,118)},
            {.424,.022,finish(0x767168,97)}, {.438,.014,finish(0x433b35,157)},
            {.463,.009,finish(0x252327,161)}};
        auto ringPoint=[&](V dir,int i){return p+dir*rings[i].r+V(0,0,rings[i].z);};
        constexpr int n=28;
        V prev=u;
        const double first=.505+.073*random();
        double radiusA=first;
        for(int i=1;i<=n;++i){
            const double angle=2*pi*i/n;
            const V next=u*std::cos(angle)+v*std::sin(angle);
            solid.tri(p+V(0,0,.0175),ringPoint(prev,0),ringPoint(next,0),rings[0].tone);
            for(int j=1;j<9;++j){
                const RGB tint=j==6 && random()<.23?finish(0x5c4735,144):rings[j].tone;
                solid.quad(ringPoint(prev,j-1),ringPoint(prev,j),ringPoint(next,j),ringPoint(next,j-1),tint);
            }
            const double radiusB=i==n?first:.505+.073*random();
            bed.quad(ringPoint(prev,8),p+prev*radiusA+V(0,0,.0085),
                     p+next*radiusB+V(0,0,.0085),ringPoint(next,8),
                     finish(random()<.35?0x403e3a:0x3a3a38,69));
            radiusA=radiusB;
            prev=next;
        }
        // Alternating raised traction ribs. Opposing facets catch the light
        // differently as the camera crosses the utility cover.
        for(int i=-4;i<=4;++i)for(int j=-4;j<=4;++j){
            int d=i*i+j*j;
            if(d>17 || d<=4 || (!i && std::abs(j)==4))continue;
            const V a=p+u*(i*.068)+v*(j*.068)+V(0,0,.019);
            const double k=(i+j)%2?1.:-1.;
            const V sideAxis=(u+v*k)*.010,alongAxis=(v-u*k)*.022;
            const V high=a+V(0,0,.004);
            solid.tri(a-alongAxis,a+sideAxis,high+alongAxis,finish(0x6b675e,95));
            solid.tri(a-alongAxis,high+alongAxis,a-sideAxis,finish(0x534e48,133));
        }
        for(int sign:{-1,1}){
            const V a=p+v*(sign*.266)+V(0,0,.0195);
            solid.quad(a-u*.035-v*.018,a+u*.035-v*.018,a+u*.035+v*.018,a-u*.035+v*.018,
                       finish(0x121315,189));
        }
        // A four-point foundry mark in the otherwise plain central boss.
        for(V direction:{u,v,u*(-1),v*(-1)}){
            const V cross(-direction.y,direction.x);
            V a=p+V(0,0,.024),b=p+direction*.121+V(0,0,.019);
            solid.tri(a,a+(direction-cross)*.03,b,finish(0x817b6d,106));
            solid.tri(a,b,a+(direction+cross)*.03,finish(0x57534c,134));
        }
    }

    void drift(double s,int sign,int count){
        // Leaf fragments collect in eddies behind gratings and on the
        // pavement behind the curb. Ground each fold with a dark contact.
        static constexpr RGB colors[]={0x896134,0x9b7742,0x775030,0x625531,
                                       0x61523a,0xb08e4a,0x584930,0x827744};
        for(int i=0;i<count;++i){
            const double along=s+2.65*(random()-.5);
            const double distance=random();
            const bool onWalk=random()<.32;
            const double across=onWalk?6.41+.76*distance*distance:5.81-1.55*distance*distance*distance;
            if(approach(route(along,7.)))continue;
            // Stay clear of grates on the flat and bends.
            const double period=length/480.;
            if(!onWalk && across>5.45 && std::abs(std::remainder(along-period-.37,period*12.))<.60)continue;
            const auto p=route(along,sign*across);
            const double angle=p.yaw+pi*random();
            const V u(std::cos(angle),std::sin(angle)),v(-u.y,u.x);
            const bool fragment=i%3==0;
            const double size=fragment?.016+.017*random():.056+.068*random();
            const double halfWidth=size*(.16+.21*random());
            const V c(p.x,p.y,(onWalk?.122:.013)+.0013*random());
            const V a=c-u*size,b=c+u*size,e=c+v*halfWidth,f=c-v*halfWidth;
            solid.quad(a,f,b,e,onWalk?0x655d4d:0x262426);
            const V mid=c+V(0,0,.004+size*.06);
            const V root=a+V(0,0,.002),tip=b+V(0,0,.005+size*.18);
            const V left=f+V(0,0,.003),right=e+V(0,0,.004);
            RGB tone=colors[int(random()*8.)];
            if(fragment){
                solid.tri(root,left,mid,tone);
                solid.tri(root,mid,right,0x584e3d);
            }else{
                solid.tri(root,left,mid,tone);
                solid.tri(mid,left,tip,tone);
                solid.tri(root,mid,right,tone-0x0e0b09);
                solid.tri(mid,tip,right,tone-0x100f08);
            }
        }
    }
};
}

namespace bw {
inline void streetWear(Mesh& repairs,Mesh& castings){
    weathering::Street w{repairs,castings};
    // Existing sockets in boulevard(). Two additional service covers sit
    // on transverse repairs alongside the quay and market.
    for(double y:{0.,-100.})for(int i=0;i<6;++i)
        w.lid(-21.+30.5*i,y+(i%2?1.15:-3.95),pi*w.random());
    w.trench(-12.31,-5.24,6.82,1.16,1.536);
    w.lid(-12.10,.91,.27);
    w.trench(26.1,1.44,3.85,1.28,1.61);
    w.lid(26.01,3.58,-.92);
    w.trench(50.1,-3.65,5.69,.62,.016);
    w.trench(89.13,-95.12,8.71,.85,-1.645);
    w.trench(171.4,-57.,5.3,.69,1.487);
    w.trench(-50.3,-29.,3.45,.81,-.21);
    for(int sign:{-1,1}){
        for(int i=0;i<28;++i){
            double start=(i+.15*w.random())*length/28.;
            double end=start+6.+11.*w.random();
            w.runoff(start,end,sign,.49+.84*w.random());
        }
        for(int i=0;i<40;++i){
            double s=length*(i+.61*w.random())/40.;
            w.drift(s,sign,8+int(12*w.random()));
        }
    }
    for(double s:{1.4,15.,20.3,36.6,54.9,59.1,73.3,89.1,95.5,128.,142.,172.8})
        w.drift(s,1,21);
    for(int sign:{-1,1}){
        for(int panel=sign>0?2:4;panel<70;panel+=4+int(w.random()*3.))
            w.brokenCorner(panel,sign);
        for(int panel=sign>0?76:81;panel<240;panel+=16+int(w.random()*9.))
            w.brokenCorner(panel,sign);
    }
}
}

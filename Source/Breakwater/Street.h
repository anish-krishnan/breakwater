#pragma once
#include "Drive.h"
#include <vector>
namespace bw {
struct V {
    float x,y,z;
    V(double X=0,double Y=0,double Z=0):x(float(X)),y(float(Y)),z(float(Z)){}
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(double s)const{return {s*x,s*y,s*z};}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    V unit() const{return *this*(1./std::max(.00001,std::sqrt(double(x*x+y*y+z*z))));}
};
using RGB=std::uint32_t;
struct Vertex { V pos,n; RGB rgb; RGB irradiance=0xffffff; };
struct Mesh {
    std::vector<Vertex> data;
    void tri(V a,V b,V c,RGB col){
        V n=(b-a).cross(c-a).unit();
        for(auto p:{a,b,c}) data.push_back({p,n,col});
    }
    void quad(V a,V b,V c,V d,RGB col){tri(a,b,c,col);tri(a,c,d,col);}
    void box(V p,double l,double w,double h,RGB col,double rot=0){
        V u=V(std::cos(rot),std::sin(rot),0)*(l/2);
        V v=V(-std::sin(rot),std::cos(rot),0)*(w/2),z(0,0,h/2);
        V a=p-u-v,b=p+u-v,c=p+u+v,d=p-u+v;
        quad(a+z,b+z,c+z,d+z,col); quad(d-z,c-z,b-z,a-z,col);
        quad(a-z,b-z,b+z,a+z,col); quad(b-z,c-z,c+z,b+z,col);
        quad(c-z,d-z,d+z,c+z,col); quad(d-z,a-z,a+z,d+z,col);
    }
    void pole(V a,V b,double r,RGB col,int sides=8){
        V n=(b-a).unit(),u=n.cross(std::abs(n.z)<.9?V(0,0,1):V(1,0,0)).unit(),v=n.cross(u);
        auto ring=[&](int k){double t=2*pi*k/sides;return u*(r*std::cos(t))+v*(r*std::sin(t));};
        for(int i=0;i<sides;i++){
            V f=ring(i),g=ring(i+1);
            quad(a+f,a+g,b+g,b+f,col);tri(a,a+g,a+f,col);tri(b,b+f,b+g,col);
        }
    }
};
constexpr RGB dark=0x17212b,black=0x11161c,glass=0x324958,cream=0xffedcd,red=0xff3321;
inline Mesh coupe(RGB paint=0xe75b28){
    Mesh m;
    // Cross sections of the fenders, belt line and roof.
    struct Slice{double x,w,h,roof,rw;};
    Slice s[]={{-2.22,.88,.83,.88,.81},{-1.95,.98,.93,.98,.89},{-1.42,1.,.99,1.02,.9},
       {-.59,.95,.98,1.41,.72},{.35,.94,.96,1.39,.71},{1.08,.96,.91,.98,.88},
       {1.84,.97,.81,.86,.84},{2.24,.84,.65,.72,.79}};
    auto ring=[](Slice a,int i)->V{
        V points[]={{a.x,-a.w*.91,.23},{a.x,a.w*.91,.23},{a.x,a.w,.54},
        {a.x,a.w*.94,a.h},{a.x,a.rw,a.roof},{a.x,-a.rw,a.roof},{a.x,-a.w*.94,a.h},{a.x,-a.w,.54}};
        return points[i%8];
    };
    for(int i=0;i<7;i++) for(int j=0;j<8;j++){
        bool window=i>=2&&i<=4&&(j==3||j==5||(j==4&&i!=3));
        m.quad(ring(s[i],j),ring(s[i],j+1),ring(s[i+1],j+1),ring(s[i+1],j),window?glass:(j?paint:black));
    }
    for(int i:{0,7})for(int j=0;j<8;j++)
        m.tri({s[i].x,0,.5},ring(s[i],j+(i==0)),ring(s[i],j+(i!=0)),paint);
    m.box({-2.235,0,.696},.06,1.74,.175,black);
    m.box({-2.27,0,.72},.02,1.63,.034,red);
    m.box({-2.245,0,.345},.09,1.72,.16,dark);
    m.box({-2.255,0,.51},.035,.45,.145,cream);
    m.box({-2.28,0,.51},.014,.29,.04,glass);
    m.box({-2.12,0,.936},.16,1.79,.042,black);
    m.box({2.24,0,.365},.04,1.53,.19,black);
    for(int k:{-1,1}){
        for(double x:{-1.44,1.44}){
            auto wheel=[&](double y,double z,double r,RGB c){m.pole({x,k*y,.346},{x,k*z,.346},r,c,20);};
            wheel(.78,1.016,.342,black);wheel(1.016,1.024,.235,0x89949b);
            wheel(1.024,1.03,.183,dark);wheel(1.03,1.036,.072,0xadb5b6);
            for(int j=0;j<5;j++){double a=j*2*pi/5;m.pole({x,k*1.034,.346},{x+.214*std::cos(a),k*1.034,.346+.214*std::sin(a)},.019,0x9da4a6,4);}
        }
        m.box({-2.274,k*.6,.69},.026,.43,.078,red);
        m.box({2.232,k*.59,.605},.044,.43,.08,cream);
        m.box({0,k*.932,.222},2.21,.105,.084,black);
        m.box({.65,k*1.02,1.015},.19,.28,.106,paint);
        m.pole({-.53,k*.89,.98},{-.53,k*.71,1.39},.034,dark,5);
        m.pole({-2.31,k*.63,.29},{-2.2,k*.63,.29},.071,0xb3b4ac,10);
    }
    return m;
}
inline Mesh pedestrian(){
    Mesh m;
    m.box({0,0,1.13},.29,.42,.61,0xe2a44f);
    m.box({0,0,1.59},.245,.235,.29,0xb87853);m.box({-.016,0,1.74},.26,.25,.096,dark);
    for(int k:{-1,1}){
        m.pole({0,.105*k,.9},{.16*k,.12*k,.085},.086,dark);
        m.pole({0,.25*k,1.37},{-.12*k,.274*k,.82},.059,0xad7759);
        m.box({.16*k+.042,.12*k,.05},.255,.15,.1,cream);
    }
    return m;
}
constexpr RGB pavement=0x39424a;
// Batch concrete panels and joints with one material. Warm aggregate and greyer repairs.
constexpr RGB pours[]={0xbdb6a9,0xb7b2a9,0xb0aba0,0xb2afa6,0xb6b2a8,0xa39f98,0xb9b5ac,0xc0bbaf};
constexpr RGB joint=0x605b54;
inline Mesh bay(){
    Mesh m;
    // Independent, flat water plane for an animated normal material.
    m.quad({-1100,-1100,-1.525},{1100,-1100,-1.525},{1100,1100,-1.525},{-1100,1100,-1.525},0x2d6873);
    return m;
}

inline Mesh skyline(){
    Mesh m;
    // A seawall, low warehouses, and several rows of glass towers on the far shore.
    const RGB walls[]={0xb8b2a5,0x698088,0x97a9ac,0xc8b6a0,0x74868c};
    const RGB panes[]={0x354851,0x526368,0x4a585f,0x587078,0x485663};
    for(int sideSign:{-1,1}){
        double coast=60+sideSign*300;
        m.box({coast+sideSign*159,-35,-2},320,1010,7,0x58524a);
        for(int i=0;i<32;i++){
            double y=-500+i*31.,x=coast+sideSign*11;
            double h=3.5+(i*17)%7;
            m.box({x,y,h/2},21,30,h,walls[i%5]);
            m.box({x,y,h},22,31,.58,0x434445);
            for(int n=-2;n<=2;n++)m.box({x-sideSign*10.6,y+n*5,h*.62},.3,3.8,h*.39,panes[i%5]);
        }
        for(int i=0;i<58;i++){
            int row=i%3;
            double y=-515+i*17.6+std::sin(i*36.)*6;
            double x=coast+sideSign*(48.+row*66+(i*19)%21);
            double w=18+(i*11)%17,d=20+(i*13)%13;
            double height=17+row*13+std::pow(.5+.5*std::cos(i*23.2),2)*((row+1)*26);
            if(i==25 || i==39)height+=42;
            RGB wall=walls[(i+row)%5],pane=panes[i%5];
            m.box({x,y,height/2},d,w,height,pane);
            m.box({x,y,height},d+.78,w+.78,1.1,wall);
            m.box({x+1,y-2,height+2},d*.62,w*.5,4.5,wall);
            if(i%4==1)m.pole({x,y,height+3},{x,y,height+14},.24,dark,4);
            // Flush spandrels and mullions on the two most visible sides.
            double face=x-sideSign*(d*.5+.12);
            for(double z=3;z<height;z+=3.7){
                double band=i%3==1?.38:1.15;
                m.quad({face,y-w/2,z},{face,y+w/2,z},{face,y+w/2,z+band},{face,y-w/2,z+band},wall);
                if(i%3!=0){
                    double b=y+(y>0?-1:1)*(w/2+.08);
                    m.quad({x-d/2,b,z},{x+d/2,b,z},{x+d/2,b,z+band},{x-d/2,b,z+band},wall);
                }
            }
            for(int k=0;k<=8;k++){
                double yy=y+w*(k/8.-.5),width=(k%4==0?1.25:.27);
                m.quad({face,yy,1},{face,yy+width,1},{face,yy+width,height},{face,yy,height},wall);
            }
        }
    }
    return m;
}

struct Patron {Pose pose;double z;int style;};
inline std::vector<Patron>& patrons(){static std::vector<Patron> all;return all;}
inline void addPatron(double x,double y,double z,double yaw,int style){
    patrons().push_back({{x,y,yaw},z,style});
}
// Distribute the six outfits spatially, including the back row of a stall.
inline std::vector<int> patronLooks(){
    std::vector<int> looks;
    for(const auto& guest:patrons()){
        double separation=0;
        int best=0;
        for(int k=0;k<6;k++){
            int candidate=(guest.style+k)%6;
            double nearest=28.;
            for(size_t j=0;j<looks.size();j++)if(looks[j]==candidate){
                const auto& p=patrons()[j].pose;
                nearest=std::min(nearest,std::hypot(p.x-guest.pose.x,p.y-guest.pose.y));
            }
            if(nearest>separation){separation=nearest;best=candidate;}
        }
        looks.push_back(best);
    }
    return looks;
}
inline bool approach(Pose p){return p.y<-105. && driveway(p.x);}
inline void coconut(Mesh&,Mesh&,double,double,int,bool broadCrown=false);
namespace promenade {
    inline void fittings(Mesh&);
    inline void bench(Mesh&,double,int);
}
inline Mesh street(bool includePavement=true, bool includeWater=true,Mesh* bark=nullptr,Mesh* leaves=nullptr){
    Mesh m;
    m.box({60,-50,-.72},224,120,1.3,0x827969);
    if(includeWater) m.box({60,190,-1.65},1800,2400,.25,0x427d8a);
    // Continuous asphalt ribbon with separate dashed lane and solid edge markings.
    auto at=[](double d,double y,double h){auto p=route(d,y);return V(p.x,p.y,h);};
    auto strip=[&](double a,double b,double y,double w,double z,RGB color){
        m.quad(at(a,y-w,z),at(b,y-w,z),at(b,y+w,z),at(a,y+w,z),color);
    };
    for(int i=0;i<480;i++){
        double a=length*i/480,b=length*(i+1)/480;
        if(includePavement) strip(a,b,0,6,0,pavement);

        for(int k:{1,-1}){
            if(k>0 && approach(route((a+b)*.5,7.))){
                auto ramp=[&](double d,double offset,double h){return at(d,offset,h);};
                m.quad(ramp(a,5.99,.005),ramp(b,5.99,.005),ramp(b,7.2,.12),ramp(a,7.2,.12),0xbac0ba);
                strip(a,b,8.175,.975,.12,0xbac0ba);
                continue;
            }
            // Two rows of independently poured panels follow the curve.
            // The joints share edges with the panels to avoid decal flicker.
            for(int row=0;row<2;++row){
                const double lo=6.23+row*1.46,hi=lo+1.46;
                const unsigned id=unsigned(i/2+row*240+(k<0?480:0))*2654435761u;
                const RGB shade=pours[((id^(id>>15))*2246822519u)>>29];
                auto panel=[&](double start,double end,double left,double right,RGB hue){
                    strip(start,end,k*(left+right)*.5,(right-left)*.5,.12,hue);
                };
                const double cut=i%2?a:a+.016;
                if(cut>a)panel(a,cut,lo,hi,joint);
                panel(cut,b,lo+.014,hi,shade);
                panel(cut,b,lo,lo+.014,joint);
            }
            strip(a,b,k*6.115,.115,.135,i%7==0?0xbdb3a0:0xd1c8b3);
            const V lipA=at(a,k*6.23,.12),lipB=at(b,k*6.23,.12);
            const V lipZ(0,0,.015);
            if(k>0)m.quad(lipB,lipA,lipA+lipZ,lipB+lipZ,0x978e7e);
            else m.quad(lipA,lipB,lipB+lipZ,lipA+lipZ,0x978e7e);
            strip(a,b,k*5.92,.078,.006,0x514f48);
            if(i%12==1){
                strip(a,a+.74,k*5.74,.15,.017,dark);
                for(int q=0;q<9;q++)strip(a+q*.083,a+q*.083+.033,k*5.74,.138,.021,0x717579);
            }
            V lo=at(a,k*6.,0),hi=at(b,k*6.,0);
            if(k<0)std::swap(lo,hi);
            m.quad(lo,hi,hi+V(0,0,.135),lo+V(0,0,.135),0xa49886);
        }
    }

    // Pier, promenade rail and lane-side light fixtures.
    m.box({62,23,-.49},13,29,1.13,0x967861);
    for(int i=-30;i<150;i+=4){
        if(i>=54&&i<70) continue;
        m.box({double(i),9.3,.55},.11,.11,1.2,dark);
        for(double z:{.44,1.06})m.box({i+2.,9.3,z},4.05,.073,.071,glass);
    }
    // Pilings, cap rail and floating finger piers.
    for(int i=0;i<=6;i++)for(int sign:{-1,1}){
        double x=62+sign*6.35,y=10.+i*4.5;
        m.pole({x,y,-1.7},{x,y,.86},.21,0x503f35);
        m.pole({x,y,.8},{x,y,.96},.24,0xb9aea1);
        if(i<6)m.box({x,y+2.25,.77},.11,4.5,.105,0xa39781);
    }
    for(int i=0;i<6;i++){
        double x=12.+i*22;
        if(x>52 && x<72)continue;
        // Promenade bench supports, slats and metal arms.
        for(double dx:{-.85,.85}){
            m.box({x+dx,8.57,.4},.092,.52,.59,dark);
            m.box({x+dx,8.82,.76},.072,.084,.69,dark);
        }
        promenade::bench(m,x,i);
    }
    promenade::fittings(m);
    auto palm=[&](double x,double y,int j){coconut(bark?*bark:m,leaves?*leaves:m,x,y,j);};
    for(int j=-1;j<7;j++){
        double x=j*21+8;
        m.pole({x,-6.95,0},{x,-6.95,6.5},.078,glass);
        m.pole({x,-6.95,6.5},{x,-4.1,7.12},.069,dark);
        m.box({x,-4.03,7.1},.46,.94,.14,dark);m.box({x,-4.03,7},.42,.85,.075,0xfff5da);
        palm(x,8.17,j);
    }
    // Continue the promenade, curbs, bollards and lamps all the way round.
    for(int n=0;n<123;n++){
        double d=straight+(length-straight)*n/123.;
        double next=straight+(length-straight)*(n+1)/123.;
        if(n%6==2){
            Pose p=route(d,8.15);
            if(!approach(p))palm(p.x,p.y,n+9);
        }
        if(n%5==2){
            V a=at(d,-7.2,0),b=at(d,-7.2,6.3),c=at(d,-4.7,6.8);
            m.pole(a,b,.087,dark);m.pole(b,c,.083,dark);
            m.box(c,.72,.39,.17,dark,route(d).yaw);
            m.box(c-V(0,0,.1),.64,.31,.064,0xfff5da,route(d).yaw);
        }
        if(approach(route(d,8.99)) || approach(route(next,8.99)))continue;
        m.pole(at(d,8.99,.12),at(d,8.99,1.2),.066,dark,6);
        for(double z:{.47,.86,1.18})m.pole(at(d,8.99,z),at(next,8.99,z),.044,dark,5);
        if(n%3==0){
            V a=at(d,6.62,.12);
            m.pole(a,a+V(0,0,.86),.082,dark);
            m.pole(a+V(0,0,.71),a+V(0,0,.79),.085,cream);
        }
    }
    // Two small ferry terminals facing the short ends of the circuit.
    for(int k:{-1,1}){
        double x=60+k*94.;
        m.box({x,-50,4.35},14,50,8.85,0xb5a18c);
        m.box({x+k*6.99,-50,3.78},.3,48,6.66,glass);
        m.box({x+k*6.7,-50,7.42},6.7,52,.43,cream);
        m.box({x,-50,9.08},15,51,.71,0x426364);
        m.box({x,-50,10.22},8,44,2.12,glass);
        m.box({x,-50,11.48},9.8,46,.6,0x426364);
        for(int q=-6;q<=6;q++){
            m.box({x+k*7.23,-50.+q*4.,3.82},.53,.35,7.64,cream);
            m.box({x+k*9.62,-50.+q*4.,3.71},.25,.26,7.31,dark);
            m.box({x+k*8.36,-50.+q*4.,7.12},3,.165,.18,dark);
        }
    }
    // The retail blocks and occupied marina are separate, spatially culled meshes in Unreal.
    if(includeWater){
        auto distant=skyline();
        m.data.insert(m.data.end(),distant.data.begin(),distant.data.end());
    }
    return m;
}
}

#include "Canopy.h"
#include "Promenade.h"

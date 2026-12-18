#pragma once
#include "WharfCraft.h"
#include <array>

namespace bw::gulls {
// Western gulls along the quay. Metres, +X points along the bill.
// Each flight feather has separate upper and lower surfaces at its tip.
constexpr RGB pearl=0xd4d1c6,shade=0xafafa9,mantle=0x424c5a,
              primary=0x212933,tip=0xdedbd3,coral=0xc48d80;
struct Station {double x,z,width,depth;};
inline void loft(Mesh& m,std::initializer_list<Station> profile,RGB back,RGB breast,int n=12){
    // Longitudinal sections carry analytic ellipse normals on the sides,
    // blended with the longitudinal tangent at every station.
    auto vert=[&](const Station* q,int j,RGB color){
        const double a=j*2.*pi/n,cs=std::cos(a),sn=std::sin(a);
        auto point=[&](Station p){return V(p.x,p.width*cs,p.z+p.depth*sn);};
        V tangent=point(q+1==profile.end()?*q:*(q+1))-point(q==profile.begin()?*q:*(q-1));
        V around(0,-q->width*sn,q->depth*cs);
        return Vertex{point(*q),craft::normal(around.cross(tangent)),color};
    };
    for(int i=0;i<n;++i){
        for(auto q=profile.begin();q+1!=profile.end();++q){
            RGB color=std::sin((i+.5)*2.*pi/n)>.27?back:breast;
            auto a=vert(q,i,color),b=vert(q,i+1,color),c=vert(q+1,i+1,color),d=vert(q+1,i,color);
            m.data.insert(m.data.end(),{a,b,c,a,c,d});
        }
        for(auto q:{profile.begin(),profile.end()-1}){
            const bool start=q==profile.begin();
            craft::facet(m,{q->x,0,q->z},vert(q,start?i+1:i,back).pos,vert(q,start?i:i+1,back).pos,breast);
        }
    }
}
inline void feather(Mesh& m,V root,V end,V half,RGB face,RGB under,bool white=false){
    V delta=end-root,a=root+delta*.27+half,b=root+delta*.29-half;
    V c=root+delta*.887+half*.62,d=root+delta*.936-half*.47;
    V ridge=root+delta*.68+V(0,0,.006);
    if(half.cross(delta).z<0){std::swap(a,b);std::swap(c,d);}
    for(auto q:std::array<std::pair<V,V>,5>{{{root,a},{a,c},{c,end},{end,d},{d,b}}}){
        const bool mark=white && (q.first.x==end.x || q.second.x==end.x);
        craft::facet(m,ridge,q.first,q.second,mark?tip:face);
        craft::facet(m,ridge-V(0,0,.008),q.second,q.first,under);
    }
    craft::facet(m,ridge,b,root,face);
    craft::facet(m,ridge-V(0,0,.008),root,b,under);
}
inline Mesh head(){
    Mesh m;
    loft(m,{{-.067,.01,.006,.014},{-.059,.011,.031,.037},{-.039,.014,.046,.049},
            {-.012,.017,.05,.053},{.017,.017,.046,.05},{.039,.015,.038,.039},
            {.056,.014,.022,.026},{.061,.014,.01,.013}},tip,pearl,16);
    loft(m,{{.041,.011,.021,.019},{.063,.01,.016,.015},{.091,.008,.012,.013},
            {.107,.006,.011,.016},{.118,.003,.008,.012},{.127,-.004,.002,.003}},
         0xe3ad3e,0xbe781b,12);
    // The lower mandible stops short of the hooked upper tip.
    loft(m,{{.042,.001,.015,.008},{.069,-.003,.014,.007},{.092,-.003,.011,.006},
            {.104,-.005,.011,.008},{.114,-.004,.006,.004}},0xc98a25,0xe29e2e,9);
    for(int s:{-1,1}){
        // Feathered brow over an ochre orbital ring. Each eye aims
        // slightly forward and up, following the slope of the skull.
        const V axis=craft::normal({.30,double(s),.17}),eye(.019,.042*s,.025);
        craft::turn(m,eye,axis,12,{{-.005,.017,0xbebaae},{-.0005,.013,0x9b917f},{.0017,.0086}});
        craft::bend(m,{-.003,.047*s,.033},{.009,.052*s,.04},{.023,.044*s,.036},
                    {.041,.033*s,.025},.0036,0xd7d3c6,7,5);
        craft::turn(m,eye,axis,12,{{0,.009,0x974128},{.003,.008,0x28211d},{.004,.0067,0xceaa6d},
            {.005,.0046,0x13100d},{.006,.002,0x231f19},{.0061,0}});
        craft::rod(m,eye+axis*.005+V(.001,0,.002),eye+axis*.0064+V(.001,0,.002),.00125,tip,6);
        craft::rod(m,{.064,.016*s,.014},{.076,.014*s,.015},.0017,0x6e4b2f,5);
        craft::bend(m,{.048,.02*s,.005},{.081,.014*s,.001},{.105,.011*s,.006},{.121,.006*s,-.002},.00115,0x78431e,6,4);
        craft::rod(m,{.096,.007*s,-.005},{.108,.007*s,-.005},.0057,0xb23824,7);
    }
    return m;
}
inline Mesh body(bool airborne){
    Mesh m;
    loft(m,{{-.234,.258,.022,.012},{-.184,.25,.05,.029},{-.108,.234,.082,.06},
            {-.033,.224,.103,.086},{.039,.222,.106,.092},{.103,.241,.093,.089},
            {.136,.266,.073,.08},{.161,.291,.054,.062},{.179,.293,.024,.036}},mantle,pearl,16);
    // Carry the pale throat over the shoulder. A uniformly dark back
    // would show through the overlapping collar as a triangular mark.
    for(auto& v:m.data)if(v.rgb==mantle && v.pos.x>.036f)v.rgb=pearl;
    if(airborne){
        loft(m,{{.088,.257,.042,.063},{.145,.271,.066,.071},{.201,.282,.05,.051},{.235,.28,.024,.036}},tip,pearl,10);
        for(auto v:head().data){v.pos=v.pos+V(.214,0,.279);m.data.push_back(v);}
    }else{
        // Continue the breast toward the occiput with a taper. The
        // moving head overlaps this collar even at full neck rotation.
        struct Neck {double x,z,r;};
        const Neck rows[]={{.079,.218,.078},{.097,.243,.083},{.106,.269,.082},
            {.116,.298,.072},{.121,.324,.061},{.129,.351,.051},{.134,.369,.044},
            {.134,.389,.026},{.13,.397,.012}};
        auto sample=[&](int k,int j){
            auto a=rows[k];
            V dir=craft::radial(2*pi*j/16.);
            return Vertex{V(a.x,0,a.z)+dir*a.r,craft::normal(dir+V(0,0,.115*k-.26*dir.x)),k>5?tip:pearl};
        };
        for(int k=0;k<8;k++)for(int j=0;j<16;j++){
            auto a=sample(k,j),b=sample(k,j+1),c=sample(k+1,j+1),d=sample(k+1,j);
            m.data.insert(m.data.end(),{a,b,c,a,c,d});
            if(k==7)craft::facet(m,d.pos,c.pos,{.13,0,.398},tip);
        }
    }
    for(int j=-4;j<=4;++j){
        double a=j*(airborne?.085:.052);
        feather(m,{-.121,.012*j,.24},{-.337+.071*std::abs(a),a*.321,.254-.006*std::abs(j)},{0,.023,0},pearl,shade);
    }
    for(int s:{-1,1}){
        const V hip(-.006,.041*s,.155),knee(-.028+.006*s,.041*s,.094),foot(.003+.012*s,.044*s,.009);
        if(airborne){
            craft::rod(m,hip,{-.138,.041*s,.187},.011,coral,7);
            continue;
        }
        craft::rod(m,hip,knee,.0094,coral,9);
        const V leg=foot-knee;
        const double len=std::sqrt(craft::dot(leg,leg));
        craft::turn(m,knee,leg,9,{{-.012,.0062,0xb7796a},{-.004,.011,0xc98e7d},
            {.003,.0108,0xc48b7b},{.016,.0065,0xc6907e},{len-.016,.0068,0xc28277},
            {len-.005,.009,0xc8877c},{len+.002,.0083,0xab6b61},{len+.006,.002}});
        craft::bend(m,foot,foot+V(-.003,0,-.004),foot+V(-.007,0,-.006),
                    foot+V(-.012,0,-.007),.0026,0x906353,3,5);
        V prev;
        for(int j=-1;j<=1;j++){
            const V toe=foot+V(j?.05:.066,j*.033,-.006);
            const V finger=toe-foot;
            double length=std::sqrt(craft::dot(finger,finger));
            craft::turn(m,foot,finger,6,{{0,.004,coral},{length*.61,.0031,0xc18570},
                {length*.89,.0037,0xca8c7b},{length,.003,0x674837},{length+.005,.00048}});
            if(j>-1){
                const V mid=foot+((prev-foot)+finger)*.409+V(0,0,-.002);
                craft::facet(m,foot,prev,mid,0xca8e79);
                craft::facet(m,foot,mid,toe,0xcf927c);
            }
            prev=toe;
        }
        // Warm grey underfeathers bridge the transition to the leg.
        craft::turn(m,knee,hip-knee,9,{{.005,.009,shade},{.019,.015,pearl},{.051,.026,pearl},{.081,.034}});
        // Overlapping scapulars and dark primaries folded over the tail.
        // Rounded shoulders shelter the feather roots.
        const V center(-.024,s*.072,.261);
        craft::turn(m,center,{1.,0.,.13},12,{{-.168,.006,mantle},{-.127,.024,mantle},
            {-.046,.035,mantle},{.027,.038,mantle},{.081,.028,mantle},{.102,.019,mantle},{.112,0}});
        for(int i=0;i<9;i++){
            const double t=i/8.;
            feather(m,{.071-.034*t,(.066-.038*t)*s,.262+.033*t},
                {-.201-.157*t,(.077-.058*t)*s,.215+.083*t},
                {0,.018*s,.022},i>4?primary:i%3?mantle:0x535b63,0x323b43,i>4 && i%2);
        }
        // Overlapping greater and median coverts against the folded
        // wrist. Their tips are slightly lighter than the wing mantle.
        for(int j=0;j<11;j++){
            const double t=j*.1;
            const V root(.039-.116*t,s*(.089+.012*std::sin(t*pi)),.278+.012*t);
            const V end(-.024-.155*t,s*(.110-.035*t*t),.224+.019*t);
            feather(m,root,end,{.015,0,.009},j%3==0?0x555e69:0x485263,0x333e4c);
        }
        for(int j=0;j<6;j++){
            const double a=.17+j*.22;
            feather(m,{.06,.066*s,.258},{-.132-.077*std::sin(a),.092*std::cos(a)*s,.211+.097*std::sin(a)},
                {0,.024*s,.019},j%2?0x49525c:0x505865,mantle);
        }
    }
    return m;
}
// Humerus, wrist, then the separate fan of long flight feathers. A wrist
// rotates relative to its shoulder on the recovery stroke.
inline V shoulder(int s){return {.039,.063*s,.269};}
inline V wrist(int s){return {.021,.315*s,.04};}
inline Mesh wing(int s,bool hand){
    Mesh m;
    if(!hand){
        for(int j=0;j<11;j++){
            const double t=j*.1;
            feather(m,{.069+.021*t,.309*t*s,.039*t},{-.234+.078*t,.346*t*s,.031*t-.033},
                {0,.039*s,0},j%3?mantle:0x4b5461,shade,j%3==0);
        }
        craft::bend(m,{0,0,0},{.064,.097*s,.019},{.009,.189*s,.041},wrist(s),.017,mantle,7,7);
    }else{
        for(int j=0;j<10;j++){
            const double t=j/9.;
            feather(m,{.038,.009*t*s,.001},{-.161+.109*t,(.056+.262*t)*s,-.061-.017*t},
                {.037,(.01-.039*t)*s,0},j<3?mantle:primary,j<3?shade:0x54555a,j>4 && j%2);
        }
    }
    return m;
}
struct Perch {double x,y,z,yaw;};
inline constexpr Perch quay[]={{-31.77,-28.36,.868,.51},{-31.772,-29.73,.868,-.31},
    {-31.81,-37.52,.868,2.19},{-60.8,-11.23,1.337,.93},{-64.21,-11.23,1.337,2.65},
    {-105.71,-11.23,1.337,-.79},{-129.41,-11.23,1.337,.04}};
struct Flight {V center;double a,b,speed,phase;};
inline const Flight routes[]={{{-83.,-29.,8.1},47.,24.,.219,.45},{{-66.,-28.,9.8},42.,22.,.236,.7},
    {{-52.,-39.,6.8},27.,16.,-.29,2.14},{{-104.,-38.,12.4},38.,33.,.18,4.79},
    {{24.,-19.,15.8},47.,26.,-.191,2.61},{{38.,-26.,14.3},38.,20.,-.23,2.81}};
struct Pose {V center;double yaw,pitch,bank,arm,hand;};
inline Pose flight(const Flight& f,double time){
    const double a=f.phase+time*f.speed;
    const V offset(f.a*std::cos(a),f.b*std::sin(a),1.36*std::sin(2.*a));
    const V velocity=V(-f.a*std::sin(a),f.b*std::cos(a),2.72*std::cos(2.*a))*f.speed;
    double speed=std::hypot(velocity.x,velocity.y);
    const double bank=std::atan2(f.a*f.b*f.speed*f.speed*f.speed,9.81*speed);
    const double lift=limit((std::sin(time*.89+f.phase*3.)+.07)*2.,0.,1.);
    const double beat=15.41*time+f.phase*7.;
    return {f.center+offset,std::atan2(velocity.y,velocity.x),std::atan2(velocity.z,speed),bank,
            .12+lift*.47*std::sin(beat),-.23+lift*.43*std::sin(beat-1.28)};
}
}

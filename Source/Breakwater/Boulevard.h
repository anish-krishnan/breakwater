#pragma once
#include "Cargo.h"
#include "Street.h"

namespace bw {
inline auto streetTubes(Mesh& m){
    // Thin cable, tube and rim segments can share an uncapped cross section.
    return [&m](V a,V b,double radiusM,RGB rgb,int sides=5) {
        const V up(0,0,1),along(1,0,0);
        V n=(b-a).unit(),u=n.cross(std::abs(n.z)<.9?up:along).unit()*radiusM,v=n.cross(u);
        V last=u;
        for(int i=1;i<=sides;++i) {
            double t=i*2*pi/sides;
            V next=u*std::cos(t)+v*std::sin(t);
            m.quad(a+last,a+next,b+next,b+last,rgb);
            last=next;
        }
    };
}

// Curbside kit in metres. Keep the outer 90 cm of each walk for furniture.
inline void boulevard(Mesh& m, Mesh& glow) {
    constexpr RGB iron=0x283338, steel=0x859295, zinc=0xb6bdba, teal=0x005652;
    const V up(0,0,1), along(1,0,0), across(0,1,0);
    const auto tube=streetTubes(m);
    // Worn curb paint at the crossing and loading bays. Join the vertical
    // face to the crown with a small bevel catching the low sun. The broken
    // lower edge reveals the concrete. The two yard ramps stay unpainted.
    auto curb=[&](double x,double y,int side,int count,bool loading){
        constexpr RGB ochre[]={0xc28b41,0xc89149,0xa57a40,0xd39b51};
        constexpr RGB oxide[]={0xb74334,0x993831,0xa84236,0xbd4c3b};
        const V out=across*side;
        for(int j=0;j<count;++j){
            const V base(x+j*1.245,y+6.*side,0.);
            const RGB finish=(loading?ochre:oxide)[(j*3+j/3)%4];
            auto cut=[&](int k,int part){
                const int s=j*6+k;
                const V q=base+along*(.006+k*.205);
                if(part==0)return q-out*.008+up*(.013+.031*std::pow(std::sin(s*2.331),8));
                if(part==1)return q-out*.008+up*.127;
                if(part==2)return q+out*.005+up*.141;
                return q+out*(.211-.057*std::pow(std::cos(s*1.44),6))+up*.141;
            };
            auto paint=[&](int a,int b,int r){
                const V p=cut(a,r),q=cut(b,r),end=cut(b,r+1),start=cut(a,r+1);
                if(side>0)m.quad(p,q,end,start,finish);
                else m.quad(q,p,start,end,finish);
            };
            paint(0,6,1);
            for(int k=0;k<6;k++){
                if((j*6+k)%17!=5)paint(k,k+1,0);
                paint(k,k+1,2);
            }
        }
    };
    curb(-20.1,0,1,8,true);
    curb(16.,0,-1,6,true);
    curb(49.9,0,1,8,false);
    curb(64.1,0,-1,7,false);
    curb(98.2,0,-1,9,true);
    curb(122.3,-100,-1,7,true);
    curb(71.1,-100,1,8,false);
    curb(18.7,-100,-1,7,true);
    auto disc=[](Mesh& mesh,V p,V u,V v,double r,RGB rgb,int count=12) {
        V last=p+u*r;
        for(int i=1;i<=count;++i){
            double t=i*2*pi/count;
            V next=p+u*(r*std::cos(t))+v*(r*std::sin(t));
            mesh.tri(p,last,next,rgb);
            last=next;
        }
    };
    // Coastal route blades, with reflective keyline, stencil lettering and arrow.
    auto pierBlade=[&](V center,int dir,double s) {
        V r=across*dir,front=along*(-dir);
        m.box(center,.092,2.94*s,.76*s,zinc);
        V origin=center+front*.048;
        auto rect=[&](double x,double y,double w,double h,double depth,RGB rgb){
            V a=origin+(r*x+up*y)*s+front*depth;
            m.quad(a,a+up*(h*s),a+(r*w+up*h)*s,a+r*(w*s),rgb);
        };
        rect(-1.44,-.35,2.88,.70,0,teal);
        const int rows[][7]={
            {30,17,17,30,16,16,16},{14,4,4,4,4,4,14},{31,16,16,30,16,16,31},
            {30,17,17,30,20,18,17},{14,16,16,30,17,17,14}
        };
        for(int i=0;i<5;++i)for(int j=0;j<7;++j){
            int bits=rows[i][j];
            for(int c=0;c<5;){
                if(!(bits&(16>>c))){++c;continue;}
                int begin=c++;
                while(c<5 && (bits&(16>>c)))++c;
                rect(-1.30+i*.38+(i==4?.13:0)+begin*.061,(2.5-j)*.064,
                     .061*(c-begin),.064,.004,0xfff0cf);
            }
        }
        rect(1.00,-.225,.084,.31,.004,cream);
        V tip=origin+front*.004+up*(.24*s)+r*(1.042*s);
        m.tri(tip,tip+(r*.205-up*.22)*s,tip-(r*.205+up*.22)*s,cream);
    };
    // Overslung promenade sign. The crossing is further along the straight.
    const V sign(-5.5,6.54,.12);
    tube(sign,sign+up*5.86,.085,steel,8);
    m.box(sign+up*.16,.31,.31,.32,iron);
    for(double z:{5.12,5.64})tube(sign+up*z,sign+up*z-across*2.62,.051,steel);
    pierBlade(sign+up*5.38-across*1.53-along*.10,1,.96);
    // Back-to-back horizontal signals with hoods, suspended above the zebra.
    for(int dir:{-1,1}) {
        V p(62+dir*3.85,0,.12);
        for(int k:{-1,1}){
            V foot=p+across*(k*6.60);
            tube(foot,foot+up*6.95,.093,iron,8);
            m.pole(foot,foot+up*.54,.161,iron,8);
            m.pole(foot+up*.52,foot+up*.57,.17,steel,8);
            m.box(foot+up*2.61,.42,.43,.51,iron);
            m.box(foot+up*2.61-across*(k*.218),.34,.016,.42,black);
            glow.box(foot+up*2.59-across*(k*.23),.18,.015,.11,0xff5527);
            m.box(foot+up*1.14,.18,.23,.31,0xedad34);
            m.box(foot+up*6.94,.23,.23,.1,steel);
        }
        tube(p+V(0,-6.6,6.28),p+V(0,6.6,6.28),.104,iron,8);
        for(int sideDir:{-1,1}){
            V end=p+V(0,sideDir*6.6,6.91);
            tube(end,p+V(0,sideDir*3.4,6.28),.031,steel);
        }
        for(double offset:{1.02,4.34}){
            V c=p+V(0,dir*offset,5.67);
            tube(c,c+up*.61,.048,iron);
            m.box(c,.34,1.43,.56,iron);
            m.box(c-along*(dir*.176),.021,1.39,.52,0xe8a927);
            m.box(c-along*(dir*.197),.025,1.31,.44,0x262a2b);
            for(int lens=-1;lens<=1;++lens){
                V q=c+V(-dir*.213,lens*dir*.426,0);
                disc(m,q,across,up,.184,black);
                disc(lens==1?glow:m,q-along*(dir*.007),across,up,.144,
                     lens==1?0x39ffae:lens<0?0x791e17:0x63422a);
                V last=q+across*.178;
                for(int j=1;j<=6;++j){
                    V next=q+(across*std::cos(j*pi/6)+up*std::sin(j*pi/6))*.178;
                    m.quad(last,next,next-along*(dir*.245),last-along*(dir*.245),iron);
                    last=next;
                }
            }
        }
        // Truncated domes and panel joints at the landing.
        V base(62,dir*6.6,.142);
        m.box(base,3.22,.78,.014,0xc9933c);
        for(int a=-19;a<=19;a++)for(int b=-4;b<=4;b++){
            V q=base+V(a*.081,b*.081,.012);
            m.quad(q-V(.019,.019),q+V(.019,-.019),q+V(.019,.019),q+V(-.019,.019),0xf4c261);
        }
    }
    // Tensioned cable spans and dropped service leads at the pier crossing.
    for(int k:{-1,1})for(int wire=0;wire<2;++wire){
        auto point=[&](double u){
            return V(58.15+7.7*u,6.60*k,6.92-wire*.19-(1.21+wire*.56)*u*(1-u));
        };
        for(int j=0;j<9;++j)tube(point(j/9.),point((j+1)/9.),.019,iron,3);
    }
    // Printed sunset pennants, gently bowed away from each lamp standard.
    for(int i=-1;i<=6;i++){
        V mast(8+i*21,-6.95,4.32);
        for(double dz:{-.91,.91})tube(mast+up*dz,mast+up*dz+across*1.04,.032,steel);
        auto cloth=[&](double x,double z,double offset=0.){
            return mast+V(.14*(1-z*z/.84)+offset,.14+x,z);
        };
        RGB color=i%2?0xb94735:0x00666e;
        for(int j=0;j<8;++j){
            double z=-.91+j*.2275;
            m.quad(cloth(0,z),cloth(0,z+.2275),cloth(.84,z+.2275),cloth(.84,z),color);
        }
        // A striped setting sun and three crests below the horizon.
        for(int j=0;j<11;++j){
            double a=pi*j/11,b=pi*(j+1)/11;
            auto rim=[&](double t){return cloth(.42+.294*std::cos(t),.04+.294*std::sin(t),-.032);};
            m.tri(cloth(.42,.04,-.032),rim(b),rim(a),0xffbb5e);
        }
        for(int j=0;j<4;j++){
            double z=-.074-.115*j;
            m.quad(cloth(.092,z,-.018),cloth(.092,z+.057,-.018),cloth(.743,z+.105,-.018),cloth(.743,z+.054,-.018),0xffefcf);
        }
    }
    // Only the rack is anchored to the pavement. Each cycle has its own body.
    for(double x:{-14.65,26.35,87.35}){
        V a(x,-6.57,.124);
        for(int k:{-1,1})tube(a+along*(k*.31),a+along*(k*.31)+up*.83,.035,steel);
        tube(a+V(-.31,0,.83),a+V(.31,0,.83),.035,steel);
    }
    // Flush manhole rings with deeply cut slots.
    for(double y:{0.,-100.}){
        for(int i=0;i<6;++i){
            V c(-21.+30.5*i,y+(i%2?1.15:-3.95),.006);
            disc(m,c,along,across,.454,0x353433,20);
            disc(m,c+up*.003,along,across,.412,steel,20);
            disc(m,c+up*.006,along,across,.391,0x424549,20);
            for(int j=-4;j<=4;++j){
                double h=std::sqrt(.34*.34-j*j*.073*.073);
                V a=c+along*(j*.073)+up*.009;
                m.quad(a-across*h,a-across*h+along*.035,a+across*h+along*.035,a+across*h,iron);
            }
        }
    }
}

// Bottom-centred meshes and matching physics proxies, all in metres/kg.
struct StreetProp { Pose pose; double radius,mass; int kind; double ground; };
inline const std::vector<StreetProp>& streetObjects(){
    static const std::vector<StreetProp> objects=[]{
        std::vector<StreetProp> v;
        auto add=[&](double x,double y,double yaw,int kind,double r,double kg,double z=.12){
            v.push_back({{x,y,yaw},r,kg,kind,z});
        };
        int variant=0;
        auto pot=[&](double x,double y){
            add(x,y,.021*std::sin(x),variant++%3,.74,385);
        };
        for(double x:{-25.,-9.,6.,21.,41.,56.,76.,98.,123.,144.})pot(x,-6.63);
        for(double x:{-19.,-1.,20.,43.,74.,96.,117.,139.})pot(x,8.345);
        for(double x:{-17.,12.,33.,54.,87.,117.,141.})pot(x,-93.36);
        for(double x:{-21.,.5,31.,53.,70.,106.,137.})add(x,-6.59,.16*std::cos(x),3,.30,27);
        for(double x:{-16.,25.,86.})add(x,-6.53,.04*std::sin(x),x<0?4:5,.59,14);
        // Leave a full travel lane clear even at the narrow end of each taper.
        auto cone=[&](double x,double y){add(x,y,.37*std::cos(x*2),6,.223,4.3,0.);};
        auto gate=[&](double x,double y,double angle){add(x,y,angle,7,.57,18.,0.);};
        cone(-21.,5.49);cone(-18.,4.91);cone(-15.,4.27);
        gate(-12.8,4.91,1.36);cone(-9.17,4.19);cone(-5.15,4.26);
        gate(-2.45,4.93,-1.48);cone(.5,5.34);
        cone(96.,-5.43);cone(99.4,-4.73);gate(102.4,-4.98,1.52);
        cone(106.,-4.23);cone(110.,-4.3);gate(112.7,-4.90,-1.33);
        cone(115.3,-5.32);
        cone(130.2,-105.36);cone(127.,-104.65);cone(123.3,-104.21);
        gate(119.,-104.98,1.38);cone(115.,-105.46);
        // Groups off the two approach lanes leave room to turn between gates.
        for(auto p:{Pose{29.8,-123.2,.3},Pose{54.7,-112.2,-.2},Pose{88.6,-126.1,.08}}){
            add(p.x,p.y,p.yaw,9,.67,126);
            add(p.x+1.35,p.y-.22,p.yaw+.2,9,.67,101);
            for(int j=0;j<3;j++)add(p.x+.8*j,p.y+1.18-.11*j,p.yaw+j*1.46,8,.304,24.);
        }
        for(int j=0;j<4;j++)add(61.+.73*j,-122.3+.15*j,-.3+j*1.7,8,.304,24.);
        return v;
    }();
    return objects;
}

inline void streetObject(int kind,Mesh& m,Mesh& glow,int variation=0) {
    constexpr RGB iron=0x283338,steel=0x859295,zinc=0xb6bdba,teal=0x005652;
    const V up(0,0,1),along(1,0,0),across(0,1,0);
    const auto tube=streetTubes(m);
    if(kind>=8){cargo(m,kind,variation);return;}
    if(kind>=0 && kind<3){
        const V base;
        m.box(base+up*.211,1.82,.644,.42,0xb7aca0);
        m.box(base+up*.036,1.85,.663,.069,0x6c6357);
        m.box(base+up*.413,1.92,.722,.086,0xe2d3ba);
        m.box(base+up*.46,1.78,.59,.02,0x49382c);
        // Recessed weep holes and moulded channels on each pavement face.
        for(int k:{-1,1}){
            double y=k*.325;
            m.quad({-.91,y,.319},{-.91,y,.334},{.91,y,.334},{.91,y,.319},0x786e63);
            for(double x:{-.63,-.21,.21,.63}){
                m.quad({x-.042,y,.108},{x-.042,y,.137},{x+.042,y,.137},{x+.042,y,.108},0x554f45);
            }
        }
        // A staggered mixture of flowering fans, red ti plants and arching
        // fountain grasses. Placement is fixed per movable planter.
        flora::Random rng(variation*61+kind*407+17);
        auto grass=[&](V root,double size,int count,bool plumes){
            double phase=2*pi*rng.next();
            for(int i=0;i<count;i++){
                const double a=phase+i*2.39996+.23*rng.signedUnit();
                const V d(std::cos(a),std::sin(a),0),bend(-d.y,d.x,0);
                const double f=rng.next();
                const double span=size*(.35-.24*f);
                const double height=size*(.23+.32*f+.06*rng.signedUnit());
                const V toe=root+d*.03;
                const V eye=toe+d*(span*.39)+up*(height*.87);
                const V end=toe+d*span+up*(height-span*.32);
                const V width=bend*(size*(.013+.015*rng.next()));
                const RGB straw=flora::tint(i%6?0x769247:0xb1995c,.69+.45*rng.next());
                m.quad(toe-width,toe+width,eye+width*.58,eye-width*.58,flora::tint(straw,.79));
                m.tri(eye-width*.58,eye+width*.58,end,straw);
                if(plumes && i%7==0){
                    const V bud=toe+up*(size*(.56+.24*rng.next()))+d*span;
                    m.quad(toe-width*.15,toe+width*.15,bud+width*.08,bud-width*.08,0x899651);
                    const V tip=bud+d*(span*.34)+up*(size*.156);
                    const V mid=(bud+tip)*.5;
                    m.quad(bud,mid-width*.71,tip,mid+width*.71,0xd3ba83);
                }
            }
        };
        for(int k=-1;k<=1;k++){
            const V root=base+up*.47+along*(k*.54+.047*rng.signedUnit())+across*(.084*rng.signedUnit());
            const double scale=(.87+.24*rng.next())*(k?.84:1.08);
            if((kind==0 && k!=1) || (kind==2 && !k)){
                strelitzia(m,root,scale,37*variation+7*k+kind);
            }else if(kind==1 && k!=0){
                const V crown=root+up*(.27*scale);
                m.pole(root,crown,.019,0x785937,4);
                for(int i=0;i<13;i++){
                    const double a=i*2.39996+.31*rng.signedUnit();
                    const V d(std::cos(a),std::sin(a),0),fold(-d.y,d.x,0);
                    const double f=i/13.;
                    const double stretch=scale*(.44+.11*rng.next());
                    const RGB hue=i<5?0x572738:i<10?0x803447:0xb64b54;
                    flora::blade(m,crown+up*(.125*f),d*(stretch*(1.-.71*f)),
                                 up*(stretch*(1.39*f-.33)),fold,.047*scale,hue,
                                 scale*(.47-.28*f),.49*rng.signedUnit(),0);
                }
            }else grass(root,1.52*scale,47,true);
            for(double sign:{-1.,1.})
                grass(root+across*(sign*.168)+along*(.117*rng.signedUnit()),.57+.19*rng.next(),14,false);
        }
        // Low rosettes fill the gaps between taller clumps. The outer leaves
        // bend over the limestone lip, shading the transition to the mulch.
        for(int j=0;j<7;j++){
            V toe=base+up*.471+along*((j-3)*.254)+across*((j%2?-.16:.16)+.055*rng.signedUnit());
            const double size=.86+.35*rng.next(),phase=2.*pi*rng.next();
            const RGB hue=j%3?0x67813e:0x42734e;
            for(int i=0;i<8;i++){
                const double a=i*2.39996+phase;
                const V d(std::cos(a),std::sin(a),0),bend(-d.y,d.x,0);
                const double f=i/8.,height=size*(.079+.13*f);
                const double span=size*(.237-.11*f);
                const V middle=toe+d*(span*.53)+up*height;
                const V tip=toe+d*span+up*(height-.081*(1.-f));
                const V half=bend*(.037*size)+up*(.021*rng.signedUnit());
                const RGB leaf=flora::tint(hue,.81+.31*rng.next());
                m.tri(toe,middle-half,middle+half,flora::tint(leaf,.7));
                m.tri(tip,middle+half,middle-half,leaf);
            }
            if(j%3==0)for(int k=0;k<3;k++){
                const V bud=toe+up*(.16+.068*rng.next())+along*(.068*(k-1));
                m.tri(toe+along*.012,toe-along*.012,bud,0x879451);
                for(int i=0;i<4;i++){
                    const double a=turn*i+phase;
                    const V d(std::cos(a),std::sin(a),0),bend(-d.y,d.x,0);
                    const V rim=bud+d*.038+up*.026;
                    m.tri(bud,rim-bend*.019,rim+bend*.019,kind==1?0xffbc62:0xe4c4e4);
                }
            }
        }
    }else if(kind==3){
        const V foot;
        m.pole(foot,foot+up*.89,.27,iron,10);
        for(int j=0;j<10;++j){
            double t=2*pi*j/10;
            V q=foot+V(.261*std::cos(t),.261*std::sin(t),.41);
            m.box(q,.042,.096,.65,0x62736a,t);
        }
        m.pole(foot+up*.81,foot+up*.89,.304,zinc,10);
        m.pole(foot+up*.89,foot+up*.99,.274,teal,10);
        m.box(foot+V(0,.261,.925),.24,.033,.068,black);
        m.box(foot+V(0,-.261,.925),.24,.033,.068,black);
    }else if(kind==4 || kind==5){
        const V p(0,0,.006);
        for(int k:{-1,1}){
            V hub=p+V(.53*k,0,.339);
            V last=hub+along*.318;
            for(int i=1;i<=18;++i){
                double t=i*2*pi/18;
                V next=hub+(along*std::cos(t)+up*std::sin(t))*.318;
                tube(last,next,.027,black,4);
                m.tri(hub,next,next+up*.01+along*.006,zinc);
                last=next;
            }
        }
        RGB enamel=kind==4?0xe9ae47:0xb6432d;
        V a=p+V(-.53,0,.339),b=p+V(.53,0,.339),c=p+V(-.15,0,.846),
          d=p+V(.008,0,.303),e=p+V(.37,0,.765);
        tube(a,c,.023,enamel);tube(a,d,.021,iron);tube(c,d,.029,enamel);
        tube(b,e,.026,enamel);tube(d,e,.035,enamel);tube(c-up*.1,e,.025,enamel);
        tube(c,c+up*.134,.018,zinc);m.box(c+up*.157,.233,.131,.057,iron);
        tube(e,e+up*.25,.021,steel);tube(e+V(0,-.241,.25),e+V(0,.241,.25),.022,iron);
        m.pole(d-across*.05,d+across*.05,.093,iron);
        m.box(b+up*.362,.064,.085,.049,0xf9e7bc);
        m.box(a+up*.345,.064,.054,.037,0xad271c);
        for(int k:{-1,1}){
            V q=d+V(.13*k,.12*k,0);
            tube(d,q,.014,steel);
            m.box(q,.078,.113,.031,iron);
        }
    }else if(kind==6){
        // Rubber ballast base and a hollow, banded vinyl shell.
        m.box({0,0,.024},.412,.412,.048,0x24272b);
        m.box({0,0,.052},.378,.378,.022,0x383734);
        for(int i:{-1,1})for(int j:{-1,1}){
            V center(.154*i,.154*j,.064);
            m.pole(center,center+V(0,0,.005),.018,black,6);
        }
        const double levels[]={.063,.079,.302,.393,.524,.64,.687};
        const RGB bands[]={0xab3413,0xef571e,0xd9d3ba,0xff6821,0xeee9d3,0xe64c19};
        auto ring=[](double z,double a){
            const double r=(z<.075?.169:.162)-.171*z;
            return V(std::cos(a)*r,std::sin(a)*r,z);
        };
        for(int j=0;j<10;j++){
            const double a=2*pi*j/10,b=2*pi*(j+1)/10;
            for(int i=0;i<6;i++){
                const double h=levels[i],t=levels[i+1];
                m.quad(ring(h,a),ring(h,b),ring(t,b),ring(t,a),bands[i]);
            }
            auto top=[&](double t){return V(.031*std::cos(t),.031*std::sin(t),.687);};
            m.quad(top(a),ring(.687,a),ring(.687,b),top(b),0xff7629);
            m.tri({0,0,.631},top(a),top(b),0x3a2316);
        }
    }else if(kind==7){
        // Hinged A-frame, diagonal reflective strips and caged amber lamp.
        for(int k:{-1,1}){
            V foot(.494*k,0,.025);
            m.box(foot,.175,.708,.05,iron);
            for(int r:{-1,1}){
                const auto post=foot+across*(r*.274);
                tube(post,foot+up*.918,.046,zinc,4);
                m.box(post+up*.043,.104,.109,.07,0xd25219);
            }
            m.pole(foot+V(0,-.09,.89),foot+V(0,.09,.89),.043,iron);
        }
        for(double h:{.401,.762}){
            m.box({0,0,h},1.26,.074,.222,0xe6dfc9);
            m.box({0,0,h-.119},1.25,.076,.016,0x965132);
            for(int r:{-1,1})for(int j=0;j<5;j++){
                const double x=-.566+.24*j,y=r*.041;
                m.quad({x,y,h-.109},{x+.123,y,h-.109},{x+.23,y,h+.109},{x+.107,y,h+.109},0xe94f17);
            }
        }
        V lamp(-.49,0,1.081);
        m.box(lamp-up*.132,.153,.127,.143,0xe7a02e);
        m.pole(lamp-across*.056,lamp+across*.056,.113,iron,10);
        glow.pole(lamp-across*.066,lamp+across*.066,.09,0xff9419,10);
        for(double x:{-.068,0.,.068})m.box(lamp+along*x,.009,.154,.159,iron);
    }
}

// Painted surfaces are cut out of the geometry, so the road's own roughness,
// grain and reflections remain visible through every chip. All sections lie
// on one sheet 12 mm above asphalt, never coplanar with another paint pass.
inline void markings(Mesh& m){
    std::uint32_t state=0x95cd3187u;
    auto noise=[&](){
        state^=state<<13;state^=state>>17;state^=state<<5;
        return (state&0xffffu)/65536.;
    };
    auto color=[](double light,bool yellow){
        const double f=limit(light,.31,1.);
        return (RGB(f*(yellow?242:223))<<16)|(RGB(f*(yellow?182:219))<<8)|RGB(f*(yellow?67:199));
    };
    auto at=[](double s,double d,double z=.012){
        Pose p=route(s,d);
        return V(p.x,p.y,z);
    };
    struct Row { V left,right; RGB l,r; };
    auto bridge=[&](const Row& a,const Row& b){
        const V normal(0,0,1);
        m.data.insert(m.data.end(),{{a.left,normal,a.l},{b.left,normal,b.l},{b.right,normal,b.r},
                                    {a.left,normal,a.l},{b.right,normal,b.r},{a.right,normal,a.r}});
    };
    auto strand=[&](double from,double to,double halfWidth,double spacing,bool yellow,
                    double age,auto sample){
        // Smooth variation in the old topcoat, abrupt gaps along broken edges.
        auto line=[&](double s,double leftLoss,double rightLoss){
            double fade=.98-age*(.11+.36*noise());
            return Row{sample(s,(-1+leftLoss)*halfWidth),sample(s,(1-rightLoss)*halfWidth),
                       color(fade-age*.11*noise(),yellow),color(fade-age*.16*noise(),yellow)};
        };
        Row previous=line(from,.08,.09);
        double a=from;
        while(a<to){
            const double b=std::min(to,a+spacing*(.55+.89*noise()));
            const double t=(b-a);
            const double wear=noise();
            if(t<.001)break;
            const Row next=line(b,.17*noise(),.16*noise());
            if(wear<.07*age && t>.05){
                // A narrow shear crack all the way across the stripe.
                Row first=line(a+.35*t,.16,.03),second=line(a+.58*t,.13,.37);
                first.left=sample(a+.45*t,-.86*halfWidth);
                second.left=sample(a+.69*t,-.69*halfWidth);
                bridge(previous,first);
                bridge(second,next);
            }else if(wear<.51*age && t>.05){
                // Irregular notches terminate in a crisp point, not a
                // flat charcoal decal hiding the damp surface below.
                const double depth=.33+noise()*1.32;
                const double split=a+t*(.25+noise()*.51);
                const bool left=noise()<.5;
                Row leading=line(split-.14*t,.13,.16);
                Row chipped=line(split,left?depth:.04,left?.03:depth);
                Row trailing=line(split+.11*t,.08,.04);
                bridge(previous,leading);bridge(leading,chipped);
                bridge(chipped,trailing);bridge(trailing,next);
            }else bridge(previous,next);
            previous=next;
            a=b;
        }
    };
    // Both edge strips follow the analytic radius, with two aprons left
    // unpainted on the outer side of the back straight.
    auto shoulder=[&](int k,double a,double b){
        strand(a,b,.064,.72,false,.48,[&](double s,double w){
            double drift=.012*std::sin(s*.72)+.008*std::sin(s*2.6);
            return at(s,k*5.435+drift+w);
        });
    };
    shoulder(-1,0,length);
    const double rearStart=length*.5;
    shoulder(1,0,rearStart+62);
    shoulder(1,rearStart+78,rearStart+102);
    shoulder(1,rearStart+118,length);
    // A broken centre line, ending before the crossing. Broad, soft
    // colour changes mark sections repainted at different times.
    constexpr int count=70;
    const double period=length/count;
    for(int i=0;i<count;i++){
        double s=(i+.062)*period+.15*noise();
        if(s<96.4 && s+3.6>87.6)continue;
        double fade=.52+.31*std::cos(s*.091)+.16*noise();
        strand(s,s+3.04+noise()*.32,.073,.284,true,fade,[&](double d,double w){
            return at(d,w+.009*std::sin(d*1.4));
        });
        // Two sloping reflective faces, rubber mounting plate and crown.
        const double station=s+4.46;
        if(std::abs(station-92)<4.75)continue;
        for(int k:{-1,1}){
            auto q=[&](double x,double y,double z){return at(station+x,k*.136+y,z);};
            V a=q(-.062,-.047,.006),b=q(.062,-.047,.006),c=q(.062,.047,.006),d=q(-.062,.047,.006);
            V e=q(-.027,-.039,.022),f=q(.027,-.039,.022),g=q(.027,.039,.022),h=q(-.027,.039,.022);
            m.quad(a,b,f,e,0x655f56);m.quad(c,d,h,g,0x554d3d);
            m.quad(d,a,e,h,0xf9b844);m.quad(b,c,g,f,0xf2a832);
            m.quad(e,f,g,h,0xb6985c);
        }
    }
    // Ladder stripes fade most strongly in the worn wheel paths.
    for(int i=-5;i<=5;i++){
        const double y=i*.986+.013*noise();
        const double wear=std::min(std::abs(std::abs(y)-1.68),std::abs(std::abs(y)-3.38));
        const double age=.37+.59*std::exp(-wear*wear*3.);
        strand(60.32,63.68,.226,.097,false,age,[&](double x,double w){
            return V(x,y+w+.006*std::sin(x*2.1),.012);
        });
    }
    for(int k:{-1,1}){
        strand(.165,5.32,.196,.128,false,.89,[&](double y,double w){
            return V(62.-k*(3.11+w),y*k,.012);
        });
    }
    // Approach arrows. Split the stems and heads into the same chipped
    // surface as the crossing and leave enough space before the stop bar.
    auto arrow=[&](double x,double y,int direction,double wear){
        auto p=[&](double a,double b){return V(x+direction*a,y+direction*b,.012);};
        strand(-2.24,.47,.162,.145,false,wear,p);
        strand(.47,2.16,.717,.106,false,wear,[&](double a,double b){
            return p(a,b*(2.18-a)/1.71);
        });
    };
    arrow(44,2.56,1,.83);arrow(80,-2.56,-1,.71);
    arrow(98,-102.57,-1,.81);arrow(20,-97.48,1,.62);
    // Sealant around squared utility cuts. Broken internal seams let the
    // existing damp, aggregate material show through the resurfaced area.
    auto patch=[&](V p,double l,double w){
        V points[]={p,p+V(l,.035),p+V(l+.013,w),p+V(-.016,w)};
        for(int j=0;j<4;j++){
            const V a=points[j],b=points[(j+1)%4];
            const V inward=V(a.y-b.y,b.x-a.x).unit();
            V prev=a,inside=a+inward*.018;
            for(int i=1;i<=10;i++){
                const V q=a+(b-a)*(i*.1)+inward*(i==10?0.:.035*(noise()-.5));
                const V edge=q+inward*(.013+noise()*.035);
                if(noise()>.078)m.quad(prev,q,edge,inside,noise()>.4?0x27282a:0x373536);
                prev=q;inside=edge;
            }
        }
        for(int j=0;j<13;j++){
            V a=p+V(l*(.09+.74*noise()),w*(.12+.74*noise()));
            m.tri(a,a+V(.042+noise()*.095,.006),a+V(.033,.019),0x343537);
        }
    };
    patch({-11.64,4.51,.006},7.46,.677);
    patch({103.62,-5.18,.006},7.28,.66);
    patch({-26.27,-2.34,.006},2.38,1.27);
    patch({6.74,3.61,.006},3.82,1.23);
    patch({78.,1.08,.006},2.29,1.87);
    patch({118.21,-105.14,.006},5.44,.61);
    patch({58.89,-98.19,.006},2.56,1.94);
    // Narrow tar repairs left behind by differential settling.
    for(int i=0;i<28;i++){
        const double start=length*(i+noise()*.72)/28;
        if(std::abs(start-92)<7)continue;
        double y=(i%2?1:-1)*(1.+noise()*3.14);
        double s=start;
        V a=at(s,y,.005),b=at(s,y+.021,.005);
        for(int j=0;j<14;j++){
            s+=.063+.217*noise();
            y=limit(y+(noise()-.49)*.249,-4.99,4.99);
            V c=at(s,y,.005),d=at(s,y+.009+.039*noise(),.005);
            if(noise()>.16)m.quad(a,c,d,b,0x302f30);
            a=c;b=d;
        }
    }
}

}

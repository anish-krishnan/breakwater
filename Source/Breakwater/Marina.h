#pragma once
#include "Street.h"
#include "Frontages.h"

namespace bw {
constexpr int gondolaCount=24;
constexpr double wheelYaw=.33, wheelRadius=12.35;
inline V wheelHub(){return {92,26,15.45};}
inline double wheelPhase(double seconds){return std::fmod(seconds,132.)*(2*pi/132.);}
inline V gondolaPivot(int i,double seconds){
    const double a=i*2*pi/gondolaCount+wheelPhase(seconds);
    const double reach=wheelRadius*std::cos(a);
    return wheelHub()+V(-std::sin(wheelYaw)*reach,std::cos(wheelYaw)*reach,wheelRadius*std::sin(a));
}

namespace marinaDetail {
    constexpr RGB ivory=0xf5edda, steel=0x36505b, teak=0x986043, trim=0xd5d2bc,
                  sunset=0xee6946, petrol=0x115563, ink=0x172734, lamp=0xffc172;
    const V up(0,0,1);
    // Open-ended cross sections for continuous handrails, struts and ropes.
    inline void rod(Mesh& mesh,V a,V b,double r,RGB paint,int sides=4){
        V n=(b-a).unit(),u=n.cross(std::abs(n.z)<.9?V(0,0,1):V(1,0,0)).unit()*r,v=n.cross(u);
        V prev=u;
        for(int i=1;i<=sides;i++){
            double t=i*2*pi/sides;
            V p=u*std::cos(t)+v*std::sin(t);
            mesh.quad(a+prev,a+p,b+p,b+prev,paint);
            prev=p;
        }
    }
}

// Local +X is the axle. Apply the fixed yaw and a negative Unreal roll to
// rotate the truss from +Y toward +Z. The cabins share its yaw but stay level.
inline void wheelFrame(Mesh& m,Mesh& glow){
    using namespace marinaDetail;
    const V axis(1,0,0);
    auto rim=[](double phase,double r,double axial){
        return V(axial,r*std::cos(phase),r*std::sin(phase));
    };
    for(int k:{-1,1}){
        for(int i=0;i<48;i++){
            double a=i*pi/24,b=(i+1)*pi/24;
            double axial=k*1.63;
            V outer=rim(a,wheelRadius,axial),inner=rim(a,wheelRadius-.87,axial);
            rod(m,outer,rim(b,wheelRadius,axial),.14,ivory,6);
            rod(m,inner,rim(b,wheelRadius-.87,axial),.085,trim);
            rod(m,i%2?inner:outer,rim(b,i%2?wheelRadius:wheelRadius-.87,axial),.065,ivory);
            if(k<0){
                rod(glow,outer-axis*.14,rim(b-.006,wheelRadius,axial)-axis*.14,.063,i%6<3?0x3ceee4:0xff9669);
                rod(glow,inner-axis*.08,rim(b,wheelRadius-.87,axial)-axis*.08,.033,0xffdc9d);
            }
            if(i%2==0){
                for(int j:{-1,1})
                    rod(m,axis*(k*1.95),rim(a+j*pi/12,wheelRadius-.87,axial),.039,trim);
                rod(m,outer,inner,.09,ivory);
                if(k<0)rod(glow,rim(a,1.2,-2.06),rim(a,4.2+i%4,-1.99),.062,0xffca85);
            }
        }
    }
    m.pole(axis*(-2.93),axis*2.93,1.19,petrol,24);
    glow.pole(axis*(-3.03),axis*(-2.95),.96,lamp,24);
    m.pole(axis*(-3.08),axis*(-3.02),.76,petrol,24);
    for(int i=0;i<8;i++){
        V center=axis*(-3.10);
        double t=i*pi/4;
        glow.tri(center,rim(t+.19,i%2?.41:.72,-3.10),rim(t-.19,i%2?.41:.72,-3.10),ivory);
    }
}

inline void gondola(int i,Mesh& m,Mesh& glow,Mesh& panes){
    using namespace marinaDetail;
    const V axis(1,0,0),span(0,1,0),pivot,c(0,0,-1.42);
    RGB paint=i%3?petrol:sunset;
    rod(m,pivot-axis*1.73,pivot+axis*1.73,.115,steel);
    for(int k:{-1,1})rod(m,pivot+axis*(k*.31),c+axis*(k*1.07)+up*.82,.065,ink);
    m.box(c-up*.64,2.45,1.65,.47,paint);
    m.box(c-up*.89,2.24,1.54,.11,steel);
    panes.box(c+up*.15,2.39,1.59,1.13,0x44828b);
    m.box(c+up*.78,2.57,1.77,.14,ivory);
    glow.box(c-up*.42,2.46,1.66,.05,lamp);
    for(int k:{-1,1})for(int j:{-1,0,1})
        m.box(c+axis*(1.21*k)+span*(.79*j)+up*.15,.063,.058,1.14,ivory);
}

// Floating docks below the promenade, an observation wheel at the end of
// the boardwalk, and a pair of open air restaurants. All distances in metres.
inline void marina(Mesh& m, Mesh& glow, Mesh& panes){
    using namespace marinaDetail;
    auto deck=[&](double x,double y,double w,double d,double z){
        m.box({x,y,z-.2},w,d,.4,teak);
        int count=int(w/.31);
        for(int j=0;j<count;j++){
            double l=x-w*.5+j*w/count,r=l+w/count-.012;
            V a(l,y-d*.5,z+.005),b(r,y-d*.5,z+.005);
            RGB planks[]={0xb27a54,0xaa7150,0xb17a57,0xbc885c,0xa7714d};
            m.quad(a,b,b+V(0,d,0),a+V(0,d,0),planks[(j*13)%5]);
        }
        for(int k:{-1,1}){
            double edge=y+k*(d*.5-.23);
            m.box({x,edge,z-.47},w,.28,.28,0x503931);
            int bays=int(w/3.3);
            for(int i=0;i<=bays;i++){
                double xx=x+(w-.56)*(double(i)/bays-.5);
                m.pole({xx,edge,-1.78},{xx,edge,z+.56},.153,0x453e39,7);
                m.pole({xx,edge,z+.55},{xx,edge,z+.63},.168,trim,7);
            }
            if(z>0) m.box({x,edge,z+.59},w,.11,.08,teak);
        }
    };
    // The pier at x=62 feeds the lower boarding platform via this walkway.
    deck(83.75,26,30.5,11,.075);
    deck(40,14.9,31,9.8,.105);
    deck(125,15,22,10,.105);
    deck(6,10.95,31,1.9,-.59);
    deck(39,20.94,30,2.2,-.59);
    deck(125,21.1,32,2.2,-.59);

    // Facing the road, fixed ring buoys bring scale to the high rail above
    // the tide. The four tape bands and hanging grab line share one plane.
    auto lifering=[&](V p,V along,V toward,double r){
        auto circle=[&](double j){return along*std::cos(j*pi/12.)+up*std::sin(j*pi/12.);};
        m.box(p-toward*.093,.136,.29,.76,0x415357,std::atan2(toward.y,toward.x));
        for(int j=0;j<24;j++){
            V a=circle(j),b=circle(j+1);
            RGB band=(j+1)%6<2?ivory:0xe35a29;
            rod(m,p+a*r,p+b*r,.091,band,5);
            if(!(j%2)){
                V v=p+a*(r+.078),w=p+circle(j+2)*(r+.078);
                V l=p+circle(j+1)*(r+(j%6==2?.154:.115))-up*.022;
                rod(m,v,l,.013,trim,3);rod(m,l,w,.013,trim,3);
            }
        }
    };
    for(double x:{9.,52.,84.,111.})lifering({x,9.202,1.07},{1,0,0},{0,-1,0},.295);

    // A service pontoon on one headland and the fishermen's landing on the
    // other. Pile guides allow the decks to slide vertically with the tide.
    for(int sign:{-1,1}){
        double mid=sign>0?-59.4:-37.7;
        V along(0,sign,0),out(sign,0,0),root(60+sign*121.,mid,0);
        auto p=[&](double s,double v,double z){return root+along*s+out*v+up*z;};
        auto box=[&](double s,double v,double z,double w,double d,double h,RGB color){
            m.box(p(s,v,z),d,w,h,color);
        };
        box(0,3.81,-.972,23.7,3.13,.53,0x806a51);
        box(0,3.81,-1.309,23.4,2.81,.385,0x323b3c);
        for(int j=0;j<77;j++){
            RGB c[]={0x967861,0x976447,0x815739,0x80523a,0x905641};
            double s=-11.79+j*.307;
            m.quad(p(s,2.22,-.697),p(s,5.392,-.697),p(s+.295,5.392,-.697),p(s+.295,2.22,-.697),c[(j*3+j/6)%5]);
        }
        for(double d:{2.165,5.445}){
            box(0,d,-.88,23.83,.176,.32,0x503d34);
            box(0,d,-.802,23.83,.203,.103,ink);
            for(int n=-2;n<=2;n++){
                double s=n*5.65;
                V b=p(s,d,-1.79);
                rod(m,b,p(s,d,1.19),.189,0x584d42,7);
                rod(m,b,p(s,d,-.781+.07*n),.196,0x344642,7);
                rod(m,p(s,d,-.54),p(s,d,-.378),.221,0x938e7d,7);
                m.pole(p(s,d,1.12),p(s,d,1.239),.203,trim,7);
                if(n%2){
                    rod(m,p(s,d,.635),p(s,d,.713),.196,0xb6b3a1,7);
                    box(s,d,.898,.493,.446,.22,steel);
                    glow.box(p(s,d,.916),.46,.499,.085,lamp);
                }
            }
        }
        for(int k:{-1,1}){
            double end=k*10.21;
            box(end,3.03,-.148,.366,.35,1.13,ivory);
            box(end,3.03,.416,.393,.393,.145,0x39545b);
            glow.box(p(end,3.03,.354),.41,.41,.049,0xffefc9);
            box(end,2.845,.097,.217,.033,.167,ink);
            for(double d:{-.09,.09})rod(m,p(end+d,2.831,-.24),p(end+d,2.732,-.24),.051,0x53595d,6);
            // Ladder goes past the waterline. Hoop rails stand clear of the deck.
            for(double dx:{-.325,.325}){
                V q=p(k*9.23+dx,5.19,-.73);
                rod(m,q,q+up*.75,.049,trim);
                rod(m,q+up*.75,q+up*.88+out*.246,.049,trim);
                rod(m,q+up*.88+out*.246,q+up*.75+out*.52,.049,trim);
                rod(m,q+up*.75+out*.52,q-up*1.55+out*.52,.049,trim);
            }
            for(int j=0;j<5;j++)box(k*9.23,5.71,-.123-j*.311,.65,.156,.054,0xb6aea1);
            lifering(p(k*10.13,-.077,.99),along,out*(-1.),.286);
        }
        // Narrow gangway and mooring cleats.
        for(int k:{-1,1}){
            V q=p(-6.4+k*.716,.12,.147),b=p(-6.4+k*.716,3.92,-.65);
            rod(m,q,b,.104,steel);
            rod(m,q+up*.91,b+up*.91,.049,trim);
            for(int j=0;j<=3;j++)rod(m,q+(b-q)*(j/3.),q+(b-q)*(j/3.)+up*.91,.044,steel);
        }
        for(int j=0;j<15;j++)box(-6.4,.25+j*.256,.104-j*.053,1.44,.27,.087,0x967861);
        for(double d:{-7.48,-3.89,4.3,7.941}){
            rod(m,p(d,5.156,-.71),p(d,5.156,-.49),.054,steel);
            rod(m,p(d-.193,5.156,-.51),p(d+.193,5.156,-.51),.051,trim);
        }

        // Open work launch and wheelhouse. Chine, rubbing strakes, outboard,
        // towing bitt and A-frame derrick have different silhouettes at each berth.
        auto craft=[&](double a,double t,double z){
            return p(a,7.77+t,-1.525+z);
        };
        auto cabin=[&](Mesh& mesh,double a,double t,double z,double l,double w,double h,RGB col){
            mesh.box(craft(a,t,z),w,l,h,col);
        };
        RGB finish=sign>0?0x235e65:0xc76438;
        for(int k:{-1,1}){
            auto section=[&](int i,double z){
                const double width[]={1.44,1.72,1.86,1.77,1.51,.94,.023};
                const double station[]={-5.7,-4.4,-2,1.8,3.7,4.91,6.2};
                const double freeboard[]={1.04,1.04,1.12,1.18,1.36,1.51,1.86};
                return craft(station[i]-(i==6?.49:0.)*(1.-z),width[i]*k*(.827+.173*z),-.26+(freeboard[i]+.26)*z);
            };
            for(int j=0;j<6;j++){
                auto band=[&](double a,double b,RGB color){
                    m.quad(section(j,a),section(j,b),section(j+1,b),section(j+1,a),color);
                };
                band(0,.412,0x403932);band(.412,.49,0xdaaf74);band(.49,.942,finish);band(.942,1.,ink);
                V a=section(j,1),b=section(j+1,1);
                rod(m,a,b,.079,trim);
                rod(m,a,a+up*.58,.04,trim);
                rod(m,a+up*.58,b+up*.58,.034,trim);
                m.quad(a,b,b-out*(k*.26),a-out*(k*.26),0x745f46);
                if(j>=3){
                    V q=section(j,1)-out*(k*.26),r=section(j+1,1)-out*(k*.26);
                    if(j==5)r=b;
                    m.quad(q,r,p((r-root).y*sign,7.77,r.z),p((q-root).y*sign,7.77,q.z),0x867760);
                }
            }
            for(int j=0;j<3;j++){
                V center=craft(-3.6+j*1.73,k*1.91,.594);
                for(int l=0;l<10;l++){
                    auto tire=[&](int t){return center+along*(.26*std::cos(t*pi/5.))+up*(.26*std::sin(t*pi/5.));};
                    rod(m,tire(l),tire(l+1),.101,0x24292d,4);
                }
                rod(m,center+up*.24,center+up*.63-out*(k*.27),.024,0xbaa789);
            }
            rod(m,craft(-4.39,k*1.4,1),craft(-4.78,k*.84,3.63),.074,0xd4ba7b);
            rod(m,craft(-3.12,k*1.42,1.13),craft(-4.78,k*.84,3.63),.046,0x966d59);
            V line=craft(k*4.5,-1.27,k>0?1.49:1.03);
            V mooring=p(k<0?-7.48:7.941,5.156,-.51);
            V fall=(line+mooring)*.5-up*.217;
            rod(m,line,fall,.039,trim);rod(m,fall,mooring,.039,trim);
            for(double t:{1.,1.79,2.58})cabin(panes,t,k*1.279,2.16,.68,.068,.87,glass);
        }
        cabin(m,-5.67,0,.445,.19,2.75,1.18,finish);
        cabin(m,-5.96,0,.736,.58,.734,1.17,ink);
        cabin(m,-5.98,0,1.34,.615,.76,.089,0x887666);
        cabin(m,-.913,0,.715,8.8,3.05,.29,0x7a715e);
        cabin(m,1.79,0,1.812,2.7,2.483,1.98,0xd3cfb8);
        cabin(m,1.68,0,2.81,3.61,2.93,.193,finish);
        cabin(m,1.68,0,2.964,3.596,2.93,.102,ivory);
        for(int k:{-1,1})for(double a:{.41,3.17})
            cabin(panes,a,k*.583,2.15,.083,1.02,.894,glass);
        rod(m,craft(-4.78,-.88,3.63),craft(-4.78,.88,3.63),.099,0xc59042);
        rod(m,craft(-4.78,.34,3.63),craft(-4.78,.34,2.13),.038,ink);
        rod(m,craft(1.81,0,2.99),craft(1.51,0,5.21),.072,steel);
        for(int k:{-1,1}){
            rod(m,craft(1.74,0,3.41),craft(1.74,k*1.04,3.41),.05,steel);
            glow.box(craft(1.74,k*1.04,3.49),.2,.141,.14,k>0?0xe15135:0x6fe195);
        }
        glow.pole(craft(1.51,0,5.21),craft(1.51,0,5.37),.11,lamp,5);
        for(int j=0;j<3;j++)for(int i=0;i<(j==1?2:1);i++){
            V pos=craft(-.44-j*1.04,-.49,1.094+i*.501);
            m.box(pos,1.013,.91,.45,j==2?0x356378:0xa86335);
            for(int k=-1;k<=1;k++)m.box(pos+V(0,0,k*.174),1.048,.952,.035,trim);
        }
    }

    // A-frames and boarding platform stay fixed as the wheel turns.
    const V hub=wheelHub(),axis(std::cos(wheelYaw),std::sin(wheelYaw),0),span(-axis.y,axis.x,0);
    for(int k:{-1,1}){
        V p=hub+axis*(k*2.55);
        for(int j:{-1,1}){
            V foot=p+span*(j*3.5)+axis*(k*.85)-up*(hub.z-.28);
            m.box(foot,1.85,1.6,.51,steel,wheelYaw);
            rod(m,foot,p,.42,ivory,7);
            if(k<0)rod(glow,foot-axis*.395,p-axis*.395,.053,lamp);
        }
    }
    // Boarding gate, turnstiles and a ventilated shade canopy.
    m.box({91,26,.39},4.8,7,.63,steel);
    for(int i=0;i<4;i++) m.box({87.3+i*.35,26,.18+.075*i},.35,5,.18+i*.15,trim);
    for(int k:{-1,1}){
        m.box({87,26+k*2.4,.96},.48,1,1.06,petrol);
        for(int i=0;i<4;i++)m.box({76.+i*3.1,26+k*3.,1.98},.15,.15,3.81,ivory);
    }
    for(int i=0;i<32;i++)m.box({75.3+.344*i,26,3.91},.24,7.15,.15,teak);
    for(int k:{-1,1})m.box({80.64,26+k*3.,3.78},11.1,.18,.18,steel);

    // A continuous chine and flared topsides, stepped aft decks, wraparound
    // wheelhouse glazing and guard rails. The bow follows the +X axis.
    auto yacht=[&](double x,double y,double scale,RGB paint){
        auto at=[&](double a,double b,double h){return V(x+a*scale,y+b*scale,-1.525+h*scale);};
        auto block=[&](Mesh& mesh,double a,double b,double h,double l,double w,double d,RGB color){
            mesh.box(at(a,b,h),l*scale,w*scale,d*scale,color);
        };
        struct Station{double x,w,lift;};
        Station hull[]={{-11,1.93,0},{-9.3,2.38,.02},{-5.5,2.55,.05},{.8,2.55,.12},{4.2,2.39,.26},
                        {6.8,1.88,.43},{9,.97,.7},{11,.015,.91}};
        auto point=[&](int i,int k,double h){
            auto s=hull[i];
            return at(s.x-(i==7?.7:0)*(1-h),k*s.w*(.88+.12*h),-.26+1.89*h+h*s.lift);
        };
        for(int k:{-1,1}){
            for(int i=0;i<7;i++){
                auto skin=[&](double a,double b,RGB c){
                    V l=point(i,k,a),r=point(i+1,k,a),p=point(i+1,k,b),q=point(i,k,b);
                    auto flat=[&](int j,double h){
                        const V dx=point(std::min(7,j+1),k,h)-point(std::max(0,j-1),k,h);
                        const V dz=point(j,k,1)-point(j,k,0);
                        return dz.cross(dx).unit()*k;
                    };
                    Vertex v0{l,flat(i,a),c},v1{r,flat(i+1,a),c};
                    Vertex v2{p,flat(i+1,b),c},v3{q,flat(i,b),c};
                    if(k>0)m.data.insert(m.data.end(),{v0,v3,v2,v0,v2,v1});
                    else m.data.insert(m.data.end(),{v0,v1,v2,v0,v2,v3});
                };
                skin(0,.32,ink);skin(.32,.37,ivory);skin(.37,.875,paint);skin(.875,.93,steel);skin(.93,1,ivory);
                V l=point(i,k,1),r=point(i+1,k,1),top=up*(.82*scale);
                if(k>0)m.quad(point(i,0,1),point(i+1,0,1),r,l,teak);
                else m.quad(l,r,point(i+1,0,1),point(i,0,1),teak);
                rod(m,l+top,r+top,.038*scale,trim);
                rod(m,l+top*.48,r+top*.48,.017*scale,trim);
                rod(m,l,r,.056*scale,trim);
                rod(m,l,l+top,.029*scale,trim);
                if(i<6)rod(m,(l+r)*.5,(l+r)*.5+top,.029*scale,trim);
            }
            // Graduated hull ports and a recessed finned intake.
            for(int j=0;j<5;j++){
                double center=-5.51+j*1.507;
                double wide=(paint==ivory?.215:.591)-.047*std::abs(j-2);
                auto port=[&](int l){
                    double t=l*pi/6;
                    return at(center+wide*std::cos(t),k*2.515,1.03+.169*std::sin(t));
                };
                for(int l=0;l<12;l++){
                    V a=port(l),b=port(l+1);
                    panes.tri(at(center,k*2.515,1.03),a,b,0x1e323e);
                    rod(m,a,b,.016*scale,trim,3);
                }
            }
            for(int j=0;j<7;j++){
                rod(m,at(-7.83+.143*j,k*(2.358+.009*j),.973),
                      at(-7.54+.143*j,k*(2.413+.008*j),1.403),.053*scale,ink,4);
            }
            for(int j=0;j<3;j++){
                double a=-6+j*4.;
                rod(m,at(a,k*2.55,1.7),at(a,k*2.68,1),.023*scale,steel);
                m.pole(at(a,k*2.68,.35),at(a,k*2.68,1.19),.177*scale,ivory,8);
                for(double h:{.36,1.12})m.pole(at(a,k*2.68,h),at(a,k*2.68,h+.064),.182*scale,ink,8);
            }
            rod(m,at(-8,k*1.96,1.61),at(-6.5,k*1.94,3.71),.095*scale,ivory);
            // Stern boarding steps, a sun pad and polished grab rails.
            for(int j=0;j<4;j++)
                block(m,-11.14+j*.38,k*1.38,.65+j*.315,.45,.73,.105,teak);
            rod(m,at(-11.4,k*1.84,.81),at(-9.45,k*1.84,2.35),.052*scale,trim);
            block(m,-9.66,k*.495,1.84,1.21,.923,.29,ivory);
            block(m,-9.68,k*.49,2.,1.24,.94,.048,0xdac3a3);
            block(m,7.55,k*.52,2.33,1.89,.971,.21,ivory);
            block(m,6.83,k*.52,2.53,.38,.969,.19,0xe5c28a);
            // Sloping superstructure and eyebrow roof.
            V a=at(-6.5,k*2.02,2.26),b=at(5.8,k*2.02,2.26);
            V c=at(3.99,k*1.87,3.68),d=at(-6.22,k*1.87,3.68);
            if(k<0) panes.quad(a,b,c,d,0x325465);else panes.quad(d,c,b,a,0x325465);
            for(int j=0;j<=5;j++)rod(m,a+(b-a)*(j*.2),d+(c-d)*(j*.2),.053*scale,trim);
            rod(m,a,b,.074*scale,ink);
            rod(m,d,c,.071*scale,ink);
            rod(m,at(-8.13,k*2.06,1.71),at(-4.91,k*1.95,3.69),.149*scale,ivory);
            rod(m,at(-7.68,k*2.06,1.76),at(-4.53,k*1.95,3.69),.058*scale,trim);
            rod(glow,at(-5.36,k*2.102,2.13),at(4.67,k*2.102,2.13),.021*scale,lamp);
            block(glow,3.26,k*1.9,3.95,.28,.18,.132,k>0?0x5fefa8:0xff4e32);
        }
        m.quad(point(0,1,0),point(0,-1,0),point(0,-1,1),point(0,1,1),paint);
        panes.quad(at(-6.5,2.02,2.26),at(-6.5,-2.02,2.26),at(-6.22,-1.87,3.68),at(-6.22,1.87,3.68),ink);
        panes.quad(at(5.8,-2.02,2.26),at(5.8,2.02,2.26),at(3.99,1.87,3.68),at(3.99,-1.87,3.68),ink);
        block(m,-11.53,0,.39,1.1,3.46,.18,teak);
        block(m,-.3,0,1.95,12.65,4.18,.68,ivory);
        // Elliptical corners on the flybridge. The pilothouse gets a swept
        // windscreen, fine divisions, contrasting soffits and curved visor.
        auto ring=[&](int j,double mid,double half,double beam,double z){
            double t=j*pi/12;
            auto rounded=[](double f){return std::copysign(std::pow(std::abs(f),.49),f);};
            return at(mid+half*rounded(std::cos(t)),beam*rounded(std::sin(t)),z);
        };
        auto belt=[&](Mesh& mesh,double a,double b,double d,double h,double end,double len,double width,double top,RGB color,bool cap){
            for(int j=0;j<24;j++){
                V l=ring(j,a,b,d,h),r=ring(j+1,a,b,d,h);
                V q=ring(j,end,len,width,top),p=ring(j+1,end,len,width,top);
                mesh.quad(l,r,p,q,color);
                if(cap){
                    mesh.tri(at(a,0,h),r,l,color);
                    mesh.tri(at(end,0,top),q,p,color);
                }else if(j%2==0)rod(m,l,q,.047*scale,trim);
            }
        };
        belt(m,-1.95,6.43,2.06,3.66,-1.87,6.54,2.19,3.91,ivory,true);
        belt(m,-1.12,4.78,1.83,3.91,-1.15,4.62,1.76,4.29,ivory,true);
        if(paint==ivory){
            // The day boat carries an open helm with a tinted spray screen
            // under a dark bimini. Keep air between the windscreen and canvas.
            for(int j=-6;j<6;j++){
                V a=ring(j,-.89,3.95,1.67,4.28),b=ring(j+1,-.89,3.95,1.67,4.28);
                V c=ring(j+1,-1.21,3.65,1.55,4.89),d=ring(j,-1.21,3.65,1.55,4.89);
                panes.quad(a,b,c,d,0x4a6571);
                rod(m,d,c,.029*scale,trim);
            }
            for(int k:{-1,1}){
                rod(m,at(1.61,k*1.72,4.27),at(.93,k*1.49,5.73),.051*scale,trim);
                rod(m,at(-3.81,k*1.72,4.27),at(-3.4,k*1.49,5.73),.051*scale,trim);
                block(m,-.535,k*.717,4.624,.658,.7,.117,0xb4886d);
                block(m,-.836,k*.717,4.877,.103,.7,.516,0xc5af93);
                block(m,-.535,k*.717,4.465,.226,.223,.351,steel);
            }
            block(m,.874,0,4.555,.81,2.77,.541,ivory);
            belt(m,-1.29,2.87,1.745,5.665,-1.3,2.91,1.765,5.763,0x28525e,true);
        }else{
            bool longhouse=paint==ink;
            double beam=longhouse?4.06:2.99;
            belt(panes,-.64,3.77,1.70,4.29,-1.23,beam,1.55,5.29,0x324859,false);
            belt(m,-1.14,beam+.56,1.77,5.29,-1.36,beam+.42,1.70,5.47,ivory,true);
            belt(m,-1.43,beam-.26,1.37,5.47,-1.61,beam-.52,1.22,5.54,ink,true);
            for(int k:{-1,1}){
                double x0=longhouse?-3.74:-.12;
                double r=longhouse?.453:.343;
                // Radome, equator trim and stainless stanchion.
                m.pole(at(x0,k*.83,5.5),at(x0,k*.83,5.88),.153*scale,trim,8);
                auto face=[&](int j,double lat){
                    const double angle=j*pi/6.;
                    return at(x0+r*std::cos(angle)*std::cos(lat),
                              k*.83+r*std::sin(angle)*std::cos(lat),6.05+r*std::sin(lat));
                };
                for(int j=0;j<12;j++){
                    for(int row=-2;row<3;row++){
                        double a=row*pi/8,b=(row+1)*pi/8;
                        m.quad(face(j,a),face(j+1,a),face(j+1,b),face(j,b),row<0?0xd9d4c9:0xedeadf);
                    }
                    m.tri(face(j,3*pi/8),face(j+1,3*pi/8),at(x0,k*.83,6.05+r),ivory);
                    rod(m,face(j,0),face(j+1,0),.015*scale,steel,3);
                }
            }
        }
        // Aft cockpit with slatted deck, recessed louvres, folding shade
        // and transom name. The port and starboard stairs flank the cabin.
        for(int j=0;j<9;j++){
            double u=-11.98+j*.113;
            block(m,u,0,.486,.106,3.433,.035,0x976447);
        }
        block(m,-11.023,0,1.152,.053,1.991,.735,paint==ivory?0x1e454c:paint);
        for(int k:{-1,1}){
            for(int j=0;j<8;j++)
                block(m,-6.632,k*1.574,1.72+j*.066,.047,.631,.035,0x3c4542);
            rod(m,at(-10.1,k*1.821,1.716),at(-10.77,k*1.779,3.69),.043*scale,trim);
            for(int j=0;j<2;j++){
                double u=-9.27+j*.638;
                block(m,u,k*1.534,1.832,.581,.485,.431,ivory);
                block(m,u,k*1.53,2.096,.58,.48,.135,0xc19462);
            }
        }
        if(paint!=ink){
            for(int j=0;j<9;j++){
                double a=-1.86+j*.4133;
                auto fabric=[&](int u,double v){
                    return at(-10.83+2.69*u,v,3.69+.151*u+.154*(1.-v*v*.29));
                };
                m.quad(fabric(0,a),fabric(1,a),fabric(1,a+.4133),fabric(0,a+.4133),
                       paint==ivory?0x28525e:0xd8b991);
                rod(m,fabric(0,a),fabric(0,a+.4133),.035*scale,trim);
            }
        }else{
            rod(m,at(-10.77,-1.779,3.69),at(-10.77,1.779,3.69),.049*scale,trim);
            // Inflatable tender secured transversely on lifting chocks.
            for(int k:{-1,1}){
                block(m,-11.76,k*.98,.636,.872,.119,.287,steel);
                rod(m,at(-11.77+.473*k,-1.73,.948),at(-11.77+.473*k,1.275,.948),.213*scale,0x99a19b,8);
                rod(m,at(-11.77+.473*k,1.275,.948),at(-11.77,1.82,1.084),.213*scale,0x99a19b,8);
                block(m,-11.77,k*.636,.958,.862,.192,.077,0xc48a61);
            }
            block(m,-11.77,0,.887,.802,3.15,.09,ivory);
            block(m,-11.77,-1.52,.989,.93,.14,.346,0x66685f);
            block(m,-11.77,-1.74,1.064,.337,.39,.721,ink);
        }
        const char* name=paint==ivory?"IVY":paint==ink?"TIDE":"MIST";
        const int n=paint==ivory?3:4;
        for(int j=0;j<n;j++)
            port_arch::letter(m,at(-11.061,(j-(n-1)*.5)*.339,1.28),V(0,1,0),.286*scale,name[j],0xf1d4a0);
        for(int k:{-1,1}){
            rod(m,at(-3.14,k*1.49,4.33),at(-2.36,k*1.32,5.34),.11*scale,ivory);
            rod(m,at(-1.11,k*.92,5.43),at(-2.44,k*.48,6.65),.141*scale,ivory);
            rod(m,at(-2.41,k*.49,6.58),at(-2.65,k*.49,7.85),.023*scale,ink);
            rod(m,at(-3.49,k*1.63,3.97),at(-4.8,k*1.63,4.69),.041*scale,trim);
            rod(m,at(-4.8,k*1.63,4.69),at(-6.72,k*1.63,4.69),.041*scale,trim);
            rod(m,at(-6.72,k*1.63,4.69),at(-6.72,k*1.63,3.84),.044*scale,trim);
        }
        rod(m,at(-2.44,0,6.61),at(-2.71,0,7.98),.067*scale,steel);
        block(m,-2.44,0,6.63,.55,1.82,.19,ivory);
        block(m,-2.58,0,7.11,.168,2.39,.113,ivory);

        glow.pole(at(-2.71,0,7.95),at(-2.71,0,8.15),.098*scale,lamp,6);
        m.tri(at(-2.71,0,7.86),at(-4.12,-.32,7.44),at(-2.65,0,7.29),sunset);
        for(int k:{-1,1}){
            V p=at(k*8.,k>0?-1.42:-2.46,k>0?2.16:1.72),q(x+k*10*scale,y-4.39*scale,-.48);
            V sag=(p+q)*.5-up*.22;
            rod(m,p,sag,.036,ivory);rod(m,sag,q,.036,ivory);
            m.pole(q-up*.14,q+up*.17,.108,steel,8);
            m.pole(q+up*.14,q+up*.19,.169,trim,8);
        }
    };
    yacht(6,16,1.035,petrol);
    yacht(37,25.7,.94,ivory);
    yacht(125,27,1.26,ink);

    auto patron=[](double x,double y,double yawRad,int style){
        bw::addPatron(x,y,.115,yawRad,style);
    };
    auto table=[&](V p,RGB color,int style){
        const double phase=.64*style;
        const bool furled=style==8 || style==5;
        const double radiusV=1.78+.115*std::sin(phase);
        const double peak=3.24+.132*std::cos(phase);
        // Twelve stitched gores. Sag the canvas between ribs and cut a
        // shallow scallop into the bound valance. Folded canopies retain
        // their alternating pleats under the tie.
        const int sections=furled?24:48;
        auto canopy=[&](int index,double t){
            double a=2*pi*index/sections+phase;
            if(furled){
                double fold=index%2;
                double r=(.282-.113*fold)*t;
                return p+V(r*std::cos(a),r*std::sin(a),peak-(1.51+.117*fold)*t);
            }
            double sag=std::sin(pi*(index%4)/4.);
            double r=(radiusV-.047*sag)*t;
            double h=peak-.715*std::pow(t,.664)-.061*sag*std::sin(t*1.916);
            return p+V(r*std::cos(a),r*std::sin(a),h);
        };
        m.pole(p,p+up*peak,.046,teak,6);
        m.pole(p+up*(peak-.04),p+up*(peak+.088),.075,trim,8);
        m.pole(p+up*.916,p+up*1.02,.638,0x976447,24);
        m.pole(p+up*.935,p+up*.967,.643,0x7d5032,24);
        rod(m,p+up*.094,p+up*.916,.095,ink,8);
        m.pole(p,p+up*.103,.409,steel,12);
        const RGB cloth=style==6||style==9?0xce9d69:style==11?0x28686c:color;
        for(int j=0;j<sections;j++){
            const int pitch=sections/12;
            RGB paint=(style%3 && (j/pitch)%2)?port_arch::linen:0xe0000000u|cloth;
            V a=canopy(j,1.),b=canopy(j+1,1.);
            V c=canopy(j,.47),d=canopy(j+1,.47);
            auto drop=[&](int i){return up*(.125+.059*std::sin(pi*(i%pitch)/pitch));};
            V low=a-drop(j),lower=b-drop(j+1);
            m.tri(p+up*peak,c,d,paint);
            m.quad(c,a,b,d,paint);
            m.quad(a,low,lower,b,paint);
            m.quad(low,low-up*.027,lower-up*.027,lower,port_arch::piping);
            if(!furled && j%pitch==0){
                rod(m,p+up*(peak-1.13),c-up*.04,.022,teak,3);
                rod(m,c-up*.04,a-up*.027,.018,teak,3);
            }
        }
        if(furled)rod(m,p+up*(peak-1.18),p+up*(peak-1.08),.226,ivory,12);
        for(int k:{-1,1}){
            V s=p+V(.085*std::sin(1.5*style),k*(.968+.055*std::sin(.82*style)),0);
            m.box(s+up*.51,.52,.49,.082,teak);
            m.box(s+up*.575,.5,.472,.068,color==petrol?0xe0baa475:0xe0486563);
            m.box(s+up*.988+V(0,k*.25,0),.52,.064,.077,teak);
            for(int j=-2;j<=2;j++)
                m.box(s+up*.786+V(j*.095,k*.21,0),.076,.052,.341,0x976447);
            for(int j:{-1,1}){
                rod(m,s+V(j*.21,-k*.16,.49),s+V(j*.23,k*.219,0),.038,steel);
                rod(m,s+V(j*.21,-k*.224,0),s+V(j*.23,k*.246,1.02),.038,steel);
            }
            if((k+style)%4){
                V drink=p+V(.215,k*.347,1.023);
                m.pole(drink,drink+up*.186,.055,style%2?0x568789:0xc68a52,6);
                rod(m,drink+up*.169,drink+up*.19,.058,ivory,6);
                rod(m,drink+up*.166,drink+up*.306+V(-.061,.012,0),.011,trim);
                m.pole(p+V(-.112,k*.34,1.021),p+V(-.112,k*.34,1.056),.158,ivory,9);
            }
        }
        if(style%4!=0)patron(p.x-.86,p.y+.08,-.17,style);
        if(style%3!=0)patron(p.x+.92,p.y-.06,pi+.14,style+1);
    };
    auto terrace=[&](double x,int count,RGB theme){
        // Catenary string lights along the outside rail.
        for(int i=0;i<=count;i++){
            V p(x+4.55*i,10.54,.102);
            m.pole(p,p+up*4.25,.055,steel,5);
            if(i==count)break;
            table(p+V(2.275,2.38,.009),theme,i+count);
            auto cable=[&](int j){double s=j/7.;return p+V(4.55*s,0,4.19-1.82*s*(1-s));};
            for(int j=0;j<7;j++){
                V a=cable(j);
                rod(m,a,cable(j+1),.018,ink,3);
                rod(m,a,a-up*.14,.032,steel,3);
                // The opal diffusers and ferrules are supplied by facadeDetail.
            }
        }
        double mid=x+count*2.275;
        // Clerestory over the bar, stacked bottle shelves and louvred fascia.
        int width=count*4;
        m.box({mid,18.78,1.59},width,.21,3,theme);
        m.box({mid,16.38,.626},width,.83,1.04,theme);
        m.box({mid,16.35,1.17},width+.15,.98,.112,ivory);
        m.box({mid,17.17,3.31},width+.55,3.96,.19,0x815739);
        // Slatted soffit and end grain under the overhang.
        for(int j=0;j<16;j++){
            double y=15.243+j*.244;
            V a(mid-.5*width-.238,y,3.201),b=a+V(width+.476,0,0);
            m.quad(a,a+V(0,.225,0),b+V(0,.225,0),b,j%3?0x905641:0x976447);
        }
        glow.box({mid,15.18,3.25},width+.6,.045,.087,lamp);
        for(int i=0;i<5;i++)
            m.box({mid,15.24,3.36+.116*i},width+.55,.108,.072,theme);
        // Powder-coated blade sign in the sight line along the quayside.
        double xx0=x-.095;
        V flag(xx0,9.97,3.12);
        rod(m,{xx0,10.54,4.26},{xx0,9.439,4.26},.051,steel);
        rod(m,{xx0,10.54,3.65},{xx0,9.94,4.26},.044,steel);
        m.box(flag,.156,.79,2.17,ink);
        for(int k:{-1,1}){
            V s=flag+V(.09*k,0,0);
            for(int i=-1;i<=1;i++)
                port_arch::letter(glow,s-up*(i*.592),V(0,-k,0),.445,"BAR"[i+1],0xffd398);
            for(int j:{-1,1}){
                m.box(s+V(0,j*.359,0),.035,.041,2.11,theme);
                glow.box(s+V(0,0,.996*j),.034,.72,.042,lamp);
            }
        }
        // Core of the blade is directly under the steel bracket.
        for(int k:{-1,1})rod(m,flag+V(0,.27*k,1.11),flag+V(0,.27*k,1.153),.047,steel);
        // Dark gaps in the vertical timber slats remain readable at distance.
        m.box({mid,15.94,.572},width,.044,.91,ink);
        for(int j=0;j<width*5;j++){
            double u=mid-width*.5+j*.2;
            V a(u,15.912,.18),b(u+.176,15.912,.18);
            V h(0,0,.871);
            m.quad(a,b,b+h,a+h,j%3==1?0x80523a:0x976447);
            m.quad(b,b+V(.021,.014,0),b+h+V(.021,.014,0),b+h,0x563b34);
        }
        m.box({mid,15.895,.187},width,.132,.115,0x44352d);
        m.box({mid,15.9,1.047},width,.123,.094,0x905641);
        auto sign=[&](double u,const char* text,int n){
            V center(u,15.12,3.68),right(-1,0,0);
            // Stepped brass frame with a dark inner reveal, rolled corners
            // and enamel fasteners. The glow is confined to the letter faces.
            double widthSign=n*.48+.53;
            m.box(center,widthSign,.177,.958,0x1c393b);
            for(int k:{-1,1}){
                m.box(center+up*(k*.443),widthSign+.04,.208,.069,0xb08a61);
                m.box(center+up*(k*.391),widthSign,.19,.022,0x695345);
                V end=center+right*(k*(widthSign*.5-.017));
                m.box(end,.068,.207,.864,0xb08a61);
                for(int t:{-1,1}){
                    V bolt=end+V(k*.103,-.085,t*.323);
                    m.pole(bolt,bolt+V(0,-.023,0),.031,0xcdac7d,6);
                }
            }
            for(int j=0;j<n;j++)
                port_arch::letter(glow,center+right*((j-.5*(n-1))*.48)+V(0,-.108,0),right,.541,text[j],0xe9bd8c);
        };
        if(theme==petrol)sign(mid,"REEF",4);
        else sign(mid,"SALT MARKET",11);
        for(int i=0;i<count;i++){
            double xx=mid-width*.5+4*i;
            // Bell-shaded pendants with a warm diffuser, chalk specials and a till.
            V light(xx+1.18,15.78,2.514);
            rod(m,light,light+up*.742,.014,ink);
            for(int j=0;j<8;j++){
                auto rim=[&](int l,double d,double h){return light+V(d*std::cos(l*pi/4),d*std::sin(l*pi/4),h);};
                m.quad(rim(j,.247,0),rim(j+1,.247,0),rim(j+1,.102,.249),rim(j,.102,.249),0x906447);
            }
            glow.pole(light-up*.028,light,.223,0xf3c782,7);
            if(!(i%2)){
                V note(xx+2.866,16.245,2.517);
                m.box(note,.954,.096,1.289,0x976447);
                // Suspend the chalkboard from a pair of leather straps.
                // Its menu lettering is batched with the facade hardware.
                for(int k:{-1,1}){
                    V strap=note+V(.306*k,-.056,.627);
                    m.box(strap,.057,.021,.217,0x734430);
                    m.pole(strap,strap+V(0,-.017,0),.019,0xc29361,6);
                }
                m.box({xx+2.433,16.152,1.309},.42,.375,.152,0x344b4b);
                m.box({xx+2.433,16.217,1.522},.4,.073,.305,ink);
            }
        }
        for(int i=0;i<=count;i++){
            double xx=mid-width*.5+i*4.;
            m.box({xx,16.6,1.68},.15,.15,3.17,teak);
            if(i==count)break;
            panes.box({xx+2,18.64,1.97},3.53,.084,1.87,0x374f55);
            for(int k=0;k<2;k++){
                m.box({xx+2,18.44,1.52+k*.54},3.68,.46,.09,teak);
                glow.box({xx+2,18.23,1.47+k*.54},3.62,.072,.037,lamp);
                for(int j=0;j<9;j++){
                    if((j+i+k)%7==2)continue;
                    double edge=xx+.46+j*.359+.059*std::sin(i*1.7+j*13.);
                    double z=1.566+k*.54;
                    double h=.18+.028*((i+j*3+k)%4);
                    RGB bottles[]={0x537b63,0xa65c35,0x2e555d,0x683e34,0x9b774c};
                    RGB finish=bottles[(i+j*2+k)%5];
                    V foot(edge,18.333,z);
                    if(j%3==2){
                        m.box(foot+up*(h*.5),.139,.137,h,finish);
                        m.box(foot+up*(h+.05),.073,.067,.103,finish);
                    }else{
                        rod(m,foot,foot+up*h,.071,finish,5);
                        rod(m,foot+up*h,foot+up*(h+.114),.037,finish,5);
                    }
                    V left=foot+V(-.052,-.074,.051),right=left+V(.104,0,0);
                    m.quad(left,right,right+up*.086,left+up*.086,0xebd3a5);
                }
            }
            if(i%2)patron(xx+1.75,15.36,turn,i+2);
            if(i%3==0)patron(xx+2.12,17.35,-turn,i);
        }
    };
    terrace(26.2,6,0xb95237);
    terrace(115.9,4,petrol);
}
}

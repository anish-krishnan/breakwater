#pragma once
#include "Commuter.h"
#include "WharfDrivers.h"

namespace bw::wharf::fleet {
using motorcoach::Body;
using motorcoach::Coach;
using motorcoach::alloy;
using motorcoach::satin;
using motorcoach::trim;
using motorcoach::blend;
using motorcoach::sq;
using motorcoach::ice;
using motorcoach::indicator;
constexpr RGB glazing=0x6a222e36u; // Exact tag in the baked pane buffer.
constexpr RGB vulcanite=0x15191c,vent=0x0e1318,opal=0xe1e4de,crystal=0x7d98a3,berry=0x801224;

inline Body parked(int id){
    constexpr Body mix[]={Body::Estate,Body::Trail,Body::Electric,Body::Sport,Body::Saloon,
        Body::Hatch,Body::Van,Body::Saloon,Body::Estate,Body::Sport,Body::Hatch,
        Body::Trail,Body::Van,Body::Electric,Body::Hatch,Body::Saloon,Body::Estate};
    return mix[id%(sizeof(mix)/sizeof(mix[0]))];
}
inline bool tall(Body b){return b==Body::Estate || b==Body::Trail || b==Body::Van;}

// Same wheel axis as the sports chassis (outward -Y). The static fleet
// uses these profiles turned onto the two sides of the baked car.
inline Mesh rim(Body b,bool fixed=false){
    Mesh m;
    const bool work=b==Body::Van,offroad=b==Body::Trail,aero=b==Body::Electric;
    const bool fork=b==Body::Sport||b==Body::Estate;
    const RGB face=offroad?0x64696b:aero?0xc8c9c6:0xadadb0;
    const RGB darkMetal=offroad?0x262a2c:0x41454a;
    const int n=fixed?20:32;
    auto point=[](double a,double r,double d){return V(std::cos(a)*r,d,std::sin(a)*r);};
    auto turnBand=[&](double r0,double y0,double r1,double y1,RGB color,double lower=0.,double upper=0.){
        auto edge=[&](double t,double r,double depth,double curve){
            V normal=curve==0.?point(t,y1-y0,r0-r1):point(t,std::sin(curve),-std::cos(curve));
            return Vertex{point(t,r,depth),normal.unit(),color};
        };
        for(int i=0;i<n;i++){
            const double a=i*2.*pi/n,h=(i+1)*2.*pi/n;
            auto p=edge(a,r0,y0,lower),q=edge(a,r1,y1,upper);
            auto u=edge(h,r1,y1,upper),v=edge(h,r0,y0,lower);
            m.data.insert(m.data.end(),{p,q,u,p,u,v});
        }
    };
    // Return lip, ventilated disk, turned outer flange and rolled hub.
    if(fixed){
        // A closed, recessed brake disk behind the spokes.
        turnBand(.061,.026,.225,.026,0x595955);
        turnBand(.225,.026,.258,-.047,darkMetal);
        turnBand(.258,-.047,.275,-.042,face);
        turnBand(.032,-.048,.077,-.037,work?face:darkMetal);
        turnBand(.077,-.037,.072,.026,vulcanite);
    }else{
        turnBand(.048,.033,.191,.033,0x666565);
        turnBand(.191,.033,.247,.033,vent);
        turnBand(.247,.033,.256,-.045,darkMetal);
        turnBand(.256,-.045,.266,-.056,face);
        turnBand(.266,-.056,.275,-.042,darkMetal);
        turnBand(.032,-.048,.074,-.037,work?face:darkMetal);
        turnBand(.074,-.037,.079,.034,vulcanite);
    }
    for(int i=0;i<n;i++){
        const double a=i*2.*pi/n,h=(i+1)*2.*pi/n;
        m.tri({0,-.053,0},point(a,.032,-.048),point(h,.032,-.048),vulcanite);
        const auto hole=point(a,.171,fixed?.024:.032);
        m.tri(hole+V(.005,0,0),hole+V(-.004,0,.005),hole+V(-.004,0,-.005),vent);
    }
    // Section widths and offsets are angular. The faces flare towards
    // the edge on aero wheels and fork into a Y on the performance rim.
    auto blade=[&](double a,double h,double r,double outer,double w,double t,RGB color){
        const V u=point(a-w,r,-.047),v=point(h-t,outer,-.051);
        const V p=point(a+w,r,-.047),q=point(h+t,outer,-.051);
        const V drop(0,.017,0);
        m.quad(u,v,q,p,color);
        m.quad(p,q,q+drop,p+drop,darkMetal);
        m.quad(v,u,u+drop,v+drop,darkMetal);
        if(!work){
            const V r1=point(a-w+.049,r,-.05),r2=point(h-t+.037,outer,-.054);
            m.quad(u,v,r2,r1,satin);
        }
    };
    const int spokes=work?12:offroad?6:aero?5:fork?5:b==Body::Hatch?7:10;
    for(int i=0;i<spokes;i++){
        const double a=i*2.*pi/spokes;
        if(fork){
            blade(a,a+.049,.054,.149,.367,.14,darkMetal);
            for(int s:{-1,1})blade(a+.051+.053*s,a+.038+.222*s,.14,.259,.09,.058,face);
        }else if(aero)blade(a,a+.255,.055,.261,.478,.514,darkMetal);
        else blade(a,a+(work?.0:.102),.056,.259,work?.261:.245,work?.168:offroad?.246:.081,face);
    }
    for(int i=0;i<5;i++){
        const auto bolt=point((i+.5)*2.*pi/5.,.047,-.052);
        for(int j=0;j<6;j++){
            auto corner=[&](int k){return bolt+point(k*pi/3.,.009,0.);};
            m.tri(bolt+V(0,-.004,0),corner(j),corner(j+1),work?vent:satin);
        }
    }
    if(fixed){
        // Vehicle-specific sidewall, tread and bead, in template units.
        // A 0.899 radial scale produces the 353 mm tire on the ground.
        turnBand(.272,-.042,.326,-.071,0x202124,-.61,-.008);
        turnBand(.326,-.071,.379,-.04,0x1d1f21,-.008,.921);
        turnBand(.379,-.04,.393,-.009,vulcanite,.921,1.566);
        turnBand(.393,-.009,.393,.219,0x121417,1.566,1.572);
        turnBand(.393,.219,.15,.237,vent,1.572,3.039);
    }
    return m;
}

struct Fittings {
    Coach& c;
    int identity;

    // The rear and front are laid out in signed fractions of each bumper.
    // Metal trim, light guides and red reflectors all deform with the shell.
    void band(Mesh& m,int end,double a,double b,double z0,double z1,double thickness,double depth,RGB color,int segments=6){
        c.skin(m,segments,1,a<b?end:-end,color,[&](double u,double v){
            const double y=blend(a,b,u);
            // Tuck the ends into the bumper rather than leaving the
            // oblique edges of a lens hanging outside the body.
            const double d=depth*(1.-.81*motorcoach::ease((std::abs(y)-.774)/.221));
            return c.endPoint(end,y,blend(z0,z1,u)+(v-.5)*thickness,d);
        });
    }
    // A rounded grille rolls back into the skin, then forward and
    // inward to the dark intake. The slats follow its actual curvature.
    void port(double lo,double hi,double left,double right,RGB finish){
        auto point=[&](double t,double v,double inset,double d){
            const double u=t*(1.-inset/left),y=std::abs(u);
            const double curl=.032*std::pow(y,8.);
            const double z=blend(lo+inset+curl,hi-inset-curl,v);
            return c.endPoint(1,u*blend(left,right,v),z,d);
        };
        // All three horizontal layers use the same ten spans.
        motorcoach::skin(c.shell,10,3,1,vent,[&](double u,double v){
            return point(2.*u-1.,v,.014,.018);
        });
        for(int k:{-1,1}){
            auto draw=[&](int n,int winding,auto at){
                motorcoach::skin(c.shell,n,1,winding,trim,[&](double u,double v){
                    return at(u,blend(-.004,.004,v),blend(-.013,.028,v));});
                motorcoach::skin(c.shell,n,1,winding,finish,[&](double u,double v){
                    return at(u,blend(.004,.015,v),blend(.028,.018,v));});
            };
            draw(10,-k,[&](double u,double i,double d){return point(2.*u-1.,k>0?1.:0.,i,d);});
            draw(3,k,[&](double u,double i,double d){return point(k,u,i,d);});
        }
    }
    // Projector bowl with rubber return through the surrounding lamp,
    // polished reflector, light pipe, rolled lip and coated centre.
    void projector(double t,double z,double radius,bool halo){
        const int n=halo?24:14;
        auto circle=[&](int i,double r,double d){
            const double a=i*2.*pi/n;
            return c.endPoint(1,t+r*radius*std::cos(a),z+r*radius*std::sin(a),d);
        };
        const double radii[]={1.,.976,.824,.691,.548,.296};
        const double relief[]={halo?-.026:.014,.026,.035,.035,.029,.035};
        const RGB colors[]={vulcanite,alloy,halo?ice:satin,trim,crystal};
        for(int j=0;j<n;j++){
            for(int i=0;i<5;i++){
                auto p=[&](int k,int l){return circle(k,radii[l],relief[l]);};
                Mesh& m=halo && i==2?c.running:c.shell;
                m.quad(p(j,i),p(j+1,i),p(j+1,i+1),p(j,i+1),colors[i]);
            }
            c.shell.tri(c.endPoint(1,t,z,.037),circle(j,.296,.035),circle(j+1,.296,.035),0x263441);
        }
    }
    void lampHousing(int k,double t,double z,double width,double depth,double lift){
        auto pos=[&](double u,double v,double d){
            const double rise=.5*depth*(1.-.277*sq(u)-.169*std::pow(u,8));
            return c.endPoint(1,k*(t+u*width*.5),z+rise*v+u*lift+.008*sq(u),d);
        };
        // Returns at all four edges of the chamber. The outer lens
        // shares the cabin glazing pass, so no extra draw is needed.
        for(int j:{-1,1}){
            motorcoach::skin(c.shell,8,1,-k*j,vulcanite,[&](double u,double v){
                return pos(2.*u-1.,j*(1.067-.067*v),blend(-.014,.041,v));});
            motorcoach::skin(c.shell,8,1,-k*j,alloy,[&](double u,double v){
                return pos(2.*u-1.,j*(1.-.168*v),blend(.041,.019,v));});
            motorcoach::skin(c.shell,2,1,k*j,trim,[&](double u,double v){
                return pos(j*(1.011-.011*v),2.*u-1.,blend(-.027,.041,v));});
        }
        motorcoach::skin(c.shell,8,2,k,0x18242e,[&](double u,double v){
            return pos(2.*u-1.,(2.*v-1.)*.84,.018);});
        motorcoach::skin(c.windows,8,2,k,glass,[&](double u,double v){
            return pos(2.*u-1.,2.*v-1.,.042+.006*(1.-sq(2.*v-1.)));});
        motorcoach::skin(c.running,8,1,-k,ice,[&](double u,double v){
            return pos(1.926*u-.967,.796-.147*v,.037);});
        motorcoach::skin(c.running,2,1,k,indicator,[&](double u,double v){
            return pos(.694+.255*u,-.546+.887*v,.029);});
    }
    // Fictional registrations. Both plates share a serial, complete with
    // stamped border, screws, renewal tabs and a tiny header in red ink.
    void plate(int e,double z){
        auto surface=[&](double h,double v,double w,double d,double lift,RGB color){
            auto p=[&](int sx,int sy){
                return c.endPoint(e,-e*(h+sx*.5*w),z+v+sy*.5*d,lift);
            };
            c.shell.quad(p(-1,-1),p(-1,1),p(1,1),p(1,-1),color);
        };
        // A short stand-off under the registration frame closes the
        // silhouette when looking sideways across the front apron.
        for(int k:{-1,1}){
            c.skin(c.shell,4,1,-k*e,trim,[&](double u,double v){
                return c.endPoint(e,blend(-.1795,.1795,u),z+.093*k,blend(-.027,.046,v));});
            c.skin(c.shell,1,2,-k*e,trim,[&](double u,double v){
                return c.endPoint(e,.1795*k,z+blend(-.093,.093,v),blend(-.027,.046,u));});
        }
        surface(0.,0.,.359,.186,.046,vulcanite);
        surface(0.,0.,.325,.167,.051,alloy);
        surface(0.,0.,.311,.154,.054,0xe2e2d7);
        surface(-.127,.056,.032,.018,.056,0x3f6690);
        surface(.127,.056,.032,.018,.056,identity%2?0xe8a91f:0xa6483f);
        for(int s:{-1,1})surface(.093*s,.056,.011,.01,.059,alloy);
        // Connected pen strokes across the centre of the header.
        constexpr double path[]={.049,.064,.062,.052,.048,.059,.048,.053,.069,.051,
                                 .062,.051,.061,.052,.058,.053,.062,.053,.06,.048,.052};
        auto pen=[&](int j,double v){
            return c.endPoint(e,-e*((j-10)*.008+.19*(path[j]-.053)),z+path[j]+v,.058);
        };
        for(int j=0;j<20;++j)
            c.shell.quad(pen(j,0.),pen(j,.004),pen(j+1,.004),pen(j+1,0.),0xa73732);
        // Seven-segment numerals and a small subset of cast letters.
        constexpr int glyphs[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f,
                                0x77,0x39,0x79,0x76,0x38,0x73,0x3e};
        unsigned code=c.paint^unsigned(identity*641);
        for(int j=0;j<7;j++){
            code=code*1664525u+1013904223u;
            const int mask=glyphs[(j>0&&j<4)?10+(code>>19)%7:(code>>19)%10];
            for(int k=0;k<7;k++)if(mask&(1<<k)){
                const bool bar=k==0||k==3||k==6;
                const double h=(j-3.)*.039+(bar?0.:(k==1||k==2?.013:-.013));
                const double v=-.012+(bar?(k==0?.034:k==3?-.034:0.):(k==1||k==5?.017:-.017));
                surface(h,v,bar?.028:.007,bar?.007:.034,.058,0x192f52);
            }
        }
    }
    void nose(){
        const bool trail=c.model==Body::Trail,delivery=c.model==Body::Van;
        const bool electric=c.model==Body::Electric,sport=c.model==Body::Sport;
        const bool shortCar=c.model==Body::Hatch;
        const double top=c.belt(c.nose())-.041,base=c.skirt()+.112;
        const double intake=base+(c.utility()?.151:.104);
        if(!electric){
            const double lower=trail?.449:delivery?.459:sport?.521:.415;
            const double upper=trail?.486:delivery?.475:sport?.332:.459;
            const double bottom=sport?base-.022:shortCar?base-.016:intake;
            const double high=top-.023;
            port(bottom,high,lower,upper,trail||c.model==Body::Saloon?satin:alloy);
            if(trail || c.model==Body::Saloon || c.model==Body::Estate){
                const int ribs=trail?4:7;
                for(int i=-ribs;i<=ribs;i++){
                    const double t=double(i)/(ribs+.984);
                    for(int j:{0,1}){
                        const double w=trail?.014:.007;
                        motorcoach::skin(c.shell,1,3,1,j?alloy:satin,[&](double u,double v){
                            const double z=blend(bottom+.026,high-.025,v);
                            return c.endPoint(1,t*blend(lower,upper,v)+w*(j+u-1.),z,.032-.006*std::abs(j+u-1.));
                        });
                    }
                }
            }else{
                const int bars=delivery?6:4;
                for(int j=0;j<bars;j++){
                    const double p=(j+.5)/bars,h=blend(bottom+.024,high-.024,p);
                    const double width=blend(lower,upper,p)-.028;
                    band(c.shell,1,-width,width,h,h,.013,.031,j==bars-1?satin:0x3a444a,14);
                }
            }
        }else{
            band(c.shell,1,-.435,.435,top-.081,top-.081,.029,.012,trim,16);
            band(c.running,1,-.436,.436,top-.077,top-.077,.009,.019,ice,16);
        }
        if(!sport&&!shortCar)port(base-.046,intake-.026,.601,.569,alloy);
        for(int k:{-1,1}){
            const double z=top-(trail?.171:delivery?.127:c.low()?.098:.117);
            if(trail){
                projector(k*.726,z,.144,true);
                band(c.running,1,.878*k,.918*k,z-.012,z+.005,.046,.012,indicator,3);
            }else{
                const double mid=c.low()?.682:.722,w=c.low()?.497:.402;
                const double h=delivery?.196:c.low()?.136:.154;
                lampHousing(k,mid,z,w,h,delivery?.007:c.low()?.024:.014);
                if(c.model==Body::Estate || electric){
                    for(int j=0;j<4;j++){
                        const double a=mid-.136+.059*j,y=z-.015+.004*j;
                        band(c.shell,1,k*a,k*(a+.025),y-.018,y+.021,.037,.031,crystal,2);
                    }
                }else{
                    const double r=delivery?.063:sport?.045:.049;
                    projector(k*(mid-.091),z-.009,r,false);
                    projector(k*(mid+.046),z,r*.92,false);
                }
            }
            const double u=sport?.634:shortCar?.555:.675;
            // Flared outer brake ducts. The sill rolls into each inlet.
            motorcoach::skin(c.shell,6,4,k,vent,[&](double x,double h){
                const double y=blend(u,.908,x);
                const double z=base+.061+.017*x+(.141-.071*sq(2.*x-1.))*(h-.5);
                const double d=(h==0.||h==1.||x==0.||x==1.)?-.009:.019;
                return c.endPoint(1,k*y,z,d);
            });
            for(int j=0;j<3;j++){
                const double h=base+.031+.031*j;
                band(c.shell,1,k*(u+.032),k*.87,h,h+.015,.012,.023,j==2?alloy:trim,8);
            }
            if(c.utility())band(c.running,1,k*.717,k*.856,base+.059,base+.068,.018,.027,ice,5);
        }
        if(c.model==Body::Saloon || c.model==Body::Estate || trail || delivery){
            const auto emblem=c.endPoint(1,0.,top-.116,.048);
            c.shell.pole(emblem-V(.033,0,0),emblem,.055,satin,14);
            c.shell.pole(emblem,emblem+V(.006,0,0),.046,trim,14);
            for(int d:{-1,1})band(c.shell,1,0,d*.034,top-.108,top-.133,.012,.056,opal,1);
        }
        plate(1,base+(c.utility()?.094:electric?.089:.113));
    }
    void tail(){
        const bool delivery=c.model==Body::Van,electric=c.model==Body::Electric;
        const double lamp=c.belt(c.back())-.148,skid=c.skirt()+.114;
        if(c.utility()){
            // Seamed cargo doors or a single liftgate with a black inset.
            for(int k:{-1,1}){
                c.skin(c.shell,1,9,k,trim,[&](double u,double v){
                    return c.wind(-1,k*(.87+.011*u),.011+.931*v,.011);
                });
                const double center=lamp-.101;
                band(c.shell,-1,k*.687,k*.923,center,center,.427,.017,vulcanite,4);
                band(c.shell,-1,k*.707,k*.906,center,center,.389,.029,berry,4);
                for(int i=0;i<6;i++){
                    const double z=center-.149+.059*i;
                    const auto tint=i==2?ice:i==3?indicator:red;
                    band(tint==ice?c.shell:c.running,-1,k*.728,k*.887,z,z,.036,.043,tint,4);
                }
                // Hatched backup lens with dark ribs and raised reflectors.
                band(c.shell,-1,k*.539,k*.892,skid+.032,skid+.039,.126,.039,trim,5);
                band(c.shell,-1,k*.621,k*.824,skid+.047,skid+.053,.039,.051,berry,4);
            }
            if(delivery){
                c.skin(c.shell,1,9,-1,trim,[&](double u,double v){return c.wind(-1,.179+.008*u,v,.016);});
                band(c.shell,-1,.18,.191,lamp-.173,lamp-.173,.581,.02,trim,1);
                band(c.shell,-1,.243,.429,lamp-.067,lamp-.067,.062,.037,trim,3);
                for(int k:{-1,1})for(double h:{.153,.811})
                    c.shell.box(c.wind(-1,k*.944,h,.028),.064,.098,.068,alloy);
            }else band(c.shell,-1,-.497,.497,lamp,lamp,.071,.022,trim,8);
        }else{
            if(electric||c.tall){
                band(c.shell,-1,-.423,.423,lamp+.036,lamp+.036,.097,.021,trim,10);
                band(c.running,-1,-.431,.431,lamp+.062,lamp+.062,.017,.035,red,10);
            }else{
                band(c.shell,-1,-.418,.418,lamp+.016,lamp+.016,.021,.032,satin,10);
            }
            for(int k:{-1,1}){
                const bool sport=c.model==Body::Sport;
                const double t0=c.shortTail()?.638:.364;
                const double dz=sport?.071:c.tall?.022:.033;
                band(c.shell,-1,k*t0,k*.991,lamp,lamp+dz,.141,.024,trim);
                band(c.shell,-1,k*(t0+.015),k*.975,lamp,lamp+dz,.111,.028,berry);
                const int count=electric?15:c.shortTail()?6:11;
                for(int i=0;i<count;i++){
                    const double a=(i+.053)/count,b=(i+.947)/count;
                    const double first=blend(t0+.017,.958,a),last=blend(t0+.017,.958,b);
                    const double z=lamp+.04;
                    band(c.running,-1,k*first,k*last,z+dz*a,z+dz*b,electric?.016:.024,.036,red,1);
                    if(!electric)band(c.running,-1,k*first,k*last,z-.069+dz*a,z-.069+dz*b,.019,.036,red,1);
                }
                band(c.running,-1,k*.742,k*.937,lamp+dz*.58,lamp+dz*.87,.027,.04,indicator,4);
                band(c.shell,-1,k*(t0+.023),k*(t0+.171),lamp,lamp+.011,.029,.04,opal,3);
                band(c.shell,-1,k*.447,k*.458,lamp-.173,lamp-.173,.184,.021,trim,1);
                band(c.shell,-1,k*.578,k*.853,skid+.056,skid+.08,.056,.028,berry,4);
                if(!electric){
                    const V tip=c.endPoint(-1,k*.706,skid-.039,.079);
                    c.shell.pole(tip+V(.103,0,0),tip,.058,satin,10);
                    c.shell.pole(tip,tip-V(.006,0,0),.046,vent,10);
                }
            }
        }
        for(int k:{-1,1}){
            c.skin(c.shell,8,1,-k,berry,[&](double u,double v){
                const double x=c.back()+.022+.39*u;
                return c.sidePoint(x,lamp+.027+.054*u+(v-.5)*.103*(1.-.84*u),k,.012);
            });
            c.skin(c.running,8,1,-k,red,[&](double u,double v){
                const double x=c.back()+.024+.319*u;
                return c.sidePoint(x,lamp+.041+.042*u+.012*v,k,.018);
            });
            band(c.shell,-1,k*.043,k*.927,skid-.007,skid+.015,.021,.041,alloy);
        }
        const double registration=lamp-(delivery?.294:.174);
        band(c.shell,-1,-.301,.301,registration,registration,.213,.019,trim,8);
        band(c.shell,-1,-.182,.182,registration+.109,registration+.109,.021,.039,alloy);
        plate(-1,registration);
    }
    // Headrests with rounded shoulders, posts, and a seat back that
    // narrows and leans aft, leaving clear glass between the seat rows.
    void seat(int k,bool rear,double h,RGB color){
        const double x=rear?-.938:-.192,y=k*.392,base=rear?.93:.884;
        const double top=(rear?1.067:1.114)+h*.82;
        auto soft=[](double q){return std::copysign(std::pow(std::abs(q),.61),q);};
        auto ring=[&](int i,double w,double r,double dx,double z){
            const double a=(i+.5)*pi*.25;
            return V(x+dx+r*soft(std::cos(a)),y+w*soft(std::sin(a)),z);
        };
        for(int i=0;i<8;i++){
            const auto fabric=(i==1 || i==5 || i==6 || i==2)?trim:color;
            auto backrest=[&](int j,double t){
                return ring(j,.251-.058*t,.081,-.071*t,blend(base,top,t));};
            c.shell.quad(backrest(i,0.),backrest(i+1,0.),backrest(i+1,1.),backrest(i,1.),fabric);
            c.shell.tri(backrest(i,1.),backrest(i+1,1.),{x-.072,y,top+.024},color);
            auto p=[&](int j,double t){
                return ring(j,.142-.029*t,.066-.009*t,-.075-.019*t,top+.041+.132*t);};
            c.shell.quad(p(i,0.),p(i+1,0.),p(i+1,1.),p(i,1.),color);
            c.shell.tri(p(i,1.),p(i+1,1.),{x-.094,y,top+.187},color);
            c.shell.tri(p(i+1,0.),p(i,0.),{x-.075,y,top+.041},trim);
        }
        for(int d:{-1,1})c.shell.box({x-.072,y+d*.082,top+.03},.014,.013,.062,alloy);
    }
    void trimCabin(){
        const double h=motorcoach::cabinRise(c.model,c.tall,c.curbside);
        const RGB upholstery=identity%3==2?0x604a3b:identity%3==1?0x3c4147:0x2a2926;
        // Sun visors, interior rear-view mirror, dash binnacle, seat seams.
        // Keep dark trim separate from the body paint at bake time.
        V foot=c.wind(1,0,.879,-.016),mirror=foot-V(.122,0,.061);
        c.shell.pole(foot,mirror,.018,trim,5);
        c.shell.box(mirror,.048,.245,.072,trim);
        c.shell.box(mirror-V(.027,0,0),.011,.226,.056,alloy);
        c.shell.box({.552,-.363,1.019+h*.63},.137,.382,.077,trim);
        c.shell.box({.473,-.363,1.009+h*.63},.033,.29,.053,0x13191f);
        for(int k:{-1,1}){
            c.shell.box(c.wind(1,.578*k,.937,-.087),.119,.32,.035,upholstery);
            seat(k,false,h,upholstery);
            if(c.model!=Body::Van && c.model!=Body::Sport)seat(k,true,h,upholstery);
            if(c.model==Body::Van){
                // Stamped flank and sliding track on the delivery van.
                for(double v:{.13,.871})
                    c.skin(c.shell,9,1,-k,alloy,[&](double u,double t){
                        return c.flank(k,blend(-1.888,-.447,u),v+.014*t,.011);
                    });
                for(double x:{-1.895,-.447})
                    c.skin(c.shell,1,7,-k,alloy,[&](double u,double t){
                        return c.flank(k,x+.012*u,.13+.754*t,.011);
                    });
                c.skin(c.shell,9,1,-k,trim,[&](double u,double v){
                    return c.sidePoint(-1.884+1.336*u,.809+.036*v,k,.024);
                });
            }
            if(c.model==Body::Trail){
                c.shell.box({.033,k*1.014,.224},1.74,.111,.054,vulcanite);
                for(int j=0;j<8;j++)c.shell.box({-.701+j*.193,k*1.016,.253},.094,.078,.009,alloy);
            }
        }
        if(c.model==Body::Van)c.shell.box({-.492,0,1.425},.118,1.574,.804,0x33383b);
        else{
            const V anchor=c.roof(.118,0,-.009);
            for(int k:{-1,1}){
                const V a=anchor+V(-.08,k*.029,.001),b=anchor+V(.109,k*.012,.012);
                const V p=anchor+V(-.061,k*.008,.087),q=anchor+V(-.028,k*.007,.076);
                c.shell.quad(a,k>0?p:b,q,k>0?b:p,c.low()?trim:c.paint);
            }
            c.shell.quad(anchor+V(-.08,-.029,.001),anchor+V(-.061,-.008,.087),
                         anchor+V(-.061,.008,.087),anchor+V(-.08,.029,.001),trim);
        }
    }
};
inline void assemble(Body body,int identity,RGB paint,Mesh& shell,Mesh& windows,Mesh& lights,
                     Mesh* driver=nullptr,bool taxi=false,bool surf=false){
    Coach c{tall(body),paint,shell,windows,lights,driver==nullptr,body};
    const bool coupe=body==Body::Sport;
    c.body(coupe);
    c.greenhouse();
    c.cabin(coupe);
    if(taxi)c.cabSign();
    if(surf)c.surfRack();
    Fittings trimSet{c,identity};
    trimSet.nose();
    trimSet.tail();
    trimSet.trimCabin();
    c.shade();
    if(driver)*driver=driverPortrait(c.tall,identity,false);
}
} // namespace bw::wharf::fleet

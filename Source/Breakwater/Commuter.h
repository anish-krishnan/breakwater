#pragma once
#include "Street.h"
#include "Crush.h"

namespace bw {
namespace motorcoach {
constexpr RGB satin=0xb6c0c5,alloy=0x58646f,leather=0x241f20,
              lens=0x710f1c,trim=0x171c22,ice=0xfff5da,amber=0xf4c584;
// The four lamp groups share one section. Store drive intensity in UV0.y
// so the amber indicators can flash independently of brake and running lamps.
constexpr RGB indicator=0xff7608,stop=0xff2213;
inline double intensity(RGB group,bool braking,bool hazard,bool occupied=true){
    if(!occupied)return .015;
    if(group==indicator)return hazard?14.:.015;
    if(group==stop)return braking?13.:.035;
    if(group==red)return braking?12.:1.15;
    return group==amber?1.35:2.7;
}
inline double blend(double a,double b,double t){return a+(b-a)*t;}
inline double ease(double t){t=limit(t,0.,1.);return t*t*(3.-2.*t);}
inline double sq(double x){return x*x;}

// A smooth reflection should follow the pressed metal even after a dent.
// Transport a pair of in-plane directions through the same displacement
// field, rather than calculating a new flat normal for each triangle.
inline V bentNormal(V p,V n,V bent,const double* damage,const PanelDamage& map){
    if(p.x==bent.x && p.y==bent.y && p.z==bent.z)return n;
    const V t=n.cross(std::abs(n.z)<.9?V(0,0,1):V(1,0,0)).unit();
    const V u=crush(p+t*.003,damage,&map)-bent;
    const V v=crush(p+n.cross(t)*.003,damage,&map)-bent;
    const V result=u.unit().cross(v.unit()).unit();
    return result.x*result.x+result.y*result.y+result.z*result.z>.99?result:n;
}

// Smooth the stamped panels with shared finite-difference normals. Each
// boundary is a separate patch so panel edges can hold their own highlights.
template<class Point>
inline void skin(Mesh& out,int nx,int ny,int winding,RGB tint,Point point){
    std::vector<Vertex> field;
    field.reserve((nx+1)*(ny+1));
    for(int i=0;i<=nx;i++)for(int j=0;j<=ny;j++)
        field.push_back({point(double(i)/nx,double(j)/ny),{},tint});
    auto at=[&](int i,int j)->Vertex&{return field[i*(ny+1)+j];};
    for(int i=0;i<=nx;i++)for(int j=0;j<=ny;j++){
        V u=at(std::min(i+1,nx),j).pos-at(std::max(0,i-1),j).pos;
        V v=at(i,std::min(j+1,ny)).pos-at(i,std::max(0,j-1)).pos;
        at(i,j).n=(u.unit().cross(v.unit())*winding).unit();
    }
    for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
        Vertex a=at(i,j),b=at(i+1,j),c=at(i+1,j+1),d=at(i,j+1);
        if(winding<0)std::swap(b,d);
        out.data.insert(out.data.end(),{a,b,c,a,c,d});
    }
}

inline void cushion(Mesh& m,V center,V radii,RGB color,int segments=10){
    auto p=[&](double u,double v){
        double t=2*pi*u,h=(v-.5)*3.05;
        return center+V(radii.x*std::cos(h)*std::cos(t),radii.y*std::cos(h)*std::sin(t),radii.z*std::sin(h));
    };
    skin(m,segments,4,1,color,p);
    for(double v:{0.,1.})for(int i=0;i<segments;i++){
        V a=p(double(i)/segments,v),b=p(double(i+1)/segments,v);
        if(v==0)std::swap(a,b);
        V n(0,0,v==0?-1.:1.);
        for(auto point:{V(center.x,center.y,a.z),a,b})m.data.push_back({point,n,color});
    }
}

// Both seated figures use the same topology, including the hair behind the
// shoulders. Keep their range at the end of the existing trim section so
// stepping out needs neither another draw call nor a component rebuild.
inline Mesh occupant(bool tall,bool player){
    Mesh figure;
    const double h=tall?.155:0.;
    constexpr RGB skinTone=0x97664c,hair=0x251e20;
    const RGB jacket=player?0xaa2941:0x364554;
    const V head(.007,-.367,1.193+h*.87);
    cushion(figure,head,{.103,.084,.129},skinTone);
    cushion(figure,head+V(-.019,0,.051),{.104,.091,.094},hair);
    cushion(figure,head+V(-.068,0,player?-.059:.013),
            {.066,.098,player?.157:.081},hair,7);
    cushion(figure,{-.019,-.366,.975+h*.8},{.161,.234,.229},jacket,8);
    for(int j:{-1,1}){
        V shoulder(-.012,-.366+j*.195,1.045+h*.8);
        V elbow(.134,-.366+j*.201,.925+h*.8);
        V hand(.357,-.366+j*.154,1.009+h*.8);
        figure.pole(shoulder,elbow,.057,jacket,6);
        figure.pole(elbow,hand,.042,player?jacket:skinTone,6);
        cushion(figure,hand,{.039,.028,.05},skinTone,6);
    }
    return figure;
}

// Optional die and greenhouse measurements for the Wharf fleet. The
// original Harbor series and rival shells keep their original tooling.
enum class Body { Harbor, Saloon, Sport, Electric, Hatch, Estate, Trail, Van };
// A high-roof van has a raised driving position. Keep the wheel,
// console, driver and seat on the same riser through a seat exchange.
// Empty kerbside bodies keep the existing stowed steering position.
inline double cabinRise(Body body,bool tall,bool curbside){
    return body==Body::Van && !curbside?.372:tall?.155:0.;
}
struct Coach {
    bool tall;
    RGB paint;
    Mesh& shell;
    Mesh& windows;
    Mesh& running;
    // Keep the entire wheel-arch profile on stationary curbside cars.
    // Reduce only the smooth patch interiors and secondary trim.
    bool curbside=false;
    Body model=Body::Harbor;
    bool utility()const{return model==Body::Van || model==Body::Trail;}
    bool low()const{return model==Body::Electric || model==Body::Sport;}
    bool shortTail()const{return model==Body::Hatch || utility();}
    template<class Point> void skin(Mesh& m,int nx,int ny,int winding,RGB tint,Point point) const {
        if(curbside){
            if(nx>=5 && nx<=20)nx=(nx+1)/2;
            if(ny>=5)ny=(ny+1)/2;
        }
        motorcoach::skin(m,nx,ny,winding,tint,point);
    }
    double back()const{return model==Body::Hatch?-2.202:tall?-2.244:-2.332;}
    double nose()const{return model==Body::Hatch?2.173:tall?2.292:2.254;}
    double skirt()const{return tall?.206:.157;}
    double arch()const{return tall?.426:.401;}
    double peak()const{
        switch(model){
            case Body::Van:return 1.938;
            case Body::Trail:return 1.766;
            case Body::Hatch:return 1.541;
            case Body::Sport:return 1.409;
            case Body::Electric:return 1.478;
            default:return tall?1.646:1.452;
        }
    }
    double width(double x)const{
        // Broad hips taper into the two bumpers.
        double d=std::min(std::abs(x+1.292),std::abs(x-1.35));
        return .993+(tall?.017:0.)+.036*std::exp(-sq(d/.56))-.073*ease((std::abs(x)-1.7)/.64);
    }
    double belt(double x)const{
        const double front=ease((x-1.35)/.94),tail=ease((-x-1.94)/.42);
        if(utility())return 1.066-.012*x-.041*front-.021*tail;
        if(low())return .938-.037*x-.131*front-.073*tail;
        return (tall?1.047:.937)-.031*x-.092*front-.037*tail;
    }
    double waist(double x,double z)const{
        double d=belt(x)-z;
        // Smooth the press line below the upper shoulder. The narrow
        // legacy highlight was subpixel at the parked-car mesh density.
        if(model!=Body::Harbor)
            return width(x)*(.922+.078*ease(d/.176)-.026*ease((d-.228)/.317)
                   -.056*ease((d-.411)/.394)+.006*std::exp(-sq((d-.215)/.093)));
        return width(x)*(.922+.078*ease(d/.17)-.025*ease((d-.21)/.24)
               -.05*ease((d-.52)/.31)+.009*std::exp(-sq((d-.215)/.039)));
    }
    double roundEnd(double x,double q)const{
        double f=ease((std::abs(x)-1.77)/.49);
        if(model!=Body::Harbor)
            return x-std::copysign(f*(.071*q*q+(utility()?.079:.119)*sq(q*q*q)),x);
        return x-std::copysign(f*(.035*q*q+(utility()?.091:.166)*sq(q*q*q)),x);
    }
    double bumper(double x,double z)const{
        if(model!=Body::Harbor){
            const double draw=.061*ease((skirt()+.143-z)/.153)+.029*ease((z-belt(x)+.114)/.114);
            const double bead=.018*std::exp(-sq((z-skirt()-.237)/.141));
            return (x<0?-1.:1.)*ease((std::abs(x)-1.89)/.352)*(bead-draw);
        }
        double taper=.064*ease((skirt()+.228-z)/.228)+.025*ease((z-belt(x)+.153)/.153);
        double rib=.021*std::exp(-sq((z-skirt()-.242)/.103));
        return (x<0?-1.:1.)*ease((std::abs(x)-1.89)/.352)*(rib-taper);
    }
    V sidePoint(double x,double z,int k,double offset=0.)const{
        return {roundEnd(x,1.)+bumper(x,z),k*(waist(x,z)+offset),z};
    }
    V deck(double x,double t,double lift=0.)const{
        // Stamp the creases into the bonnet itself. A raised patch over
        // the base surface produced two competing reflections at dusk.
        const double shoulder=.023*ease((x-1.04)/.34)*ease((2.17-x)/.37)
                              *std::exp(-sq((std::abs(t)-.75)/.112));
        double z=belt(x)+.055*(1.-t*t)+shoulder+lift;
        return {roundEnd(x,t)+bumper(x,z),width(x)*.922*t,z};
    }
    V endPoint(int k,double t,double z,double depth=0.)const{
        const double x=k>0?nose():back();
        return {roundEnd(x,t)+bumper(x,z)+k*depth,waist(x,std::min(z,belt(x)))*t,z};
    }
    // Carry the same normal across the shoulder and the panel returns.
    // A fixed derivative in X and Z keeps the moving arch boundary from
    // breaking up reflections on an otherwise continuous stamped panel.
    V coachNormal(double x,double z,int k)const{
        const V u=sidePoint(x+.009,z,k)-sidePoint(x-.009,z,k);
        const V v=sidePoint(x,z+.009,k)-sidePoint(x,z-.009,k);
        const double top=ease((z-belt(x)+.083)/.082);
        const double corner=x>0?ease((x-nose()+.114)/.114):-ease((back()-x+.114)/.114);
        return (v.cross(u).unit()*k+V(corner*.638,0,top*.863)).unit();
    }
    // Lower section including real cut-through wheel arches and return lips.
    void body(bool coupe=false){
        const double r=arch();
        std::vector<double> xx{back(),-2.15,-1.95};
        for(double axle:{-1.292,1.35}){
            xx.push_back(axle-r-.021);
            for(int j=0;j<=16;j++)xx.push_back(axle-r*std::cos(j*pi/16.));
            xx.push_back(axle+r+.021);
            if(axle<0)for(int j=-4;j<=4;j++)xx.push_back(j*.177);
        }
        xx.insert(xx.end(),{1.95,2.09,nose()});
        if(model!=Body::Harbor){
            xx[1]=back()+.134;
            xx.insert(xx.begin()+1,back()+.06);
            xx.insert(xx.end()-1,nose()-.054);
        }
        auto at=[&](double u){return xx[size_t(std::round(u*(xx.size()-1)))];};
        int count=int(xx.size())-1;
        auto floorHeight=[&](double x){
            double d=std::min(std::abs(x+1.292),std::abs(x-1.35));
            return d>r+1e-5?skirt():.353+std::sqrt(std::max(0.,r*r-d*d));
        };
        for(int k:{-1,1}){
            if(model==Body::Harbor){
                skin(shell,count,8,-k,paint,[&](double u,double v){
                    double x=at(u);
                    return sidePoint(x,blend(floorHeight(x),belt(x),1.-std::pow(1.-v,1.48)),k);
                });
            }else{
                // Matching seven longitudinal rows at both returns.
                auto column=[&](double x,int level){
                    constexpr double v[]={0,.127,.292,.507,.722,.831,.927,1.};
                    const double z=blend(floorHeight(x),belt(x),v[level]);
                    return Vertex{sidePoint(x,z,k),coachNormal(x,z,k),paint};
                };
                for(int i=0;i<count;i++)for(int j=0;j<7;j++){
                    const double x0=xx[i+(k>0)],x1=xx[i+(k<0)];
                    auto a=column(x0,j),b=column(x1,j),c=column(x1,j+1),d=column(x0,j+1);
                    shell.data.insert(shell.data.end(),{a,b,c,a,c,d});
                }
            }
            skin(shell,count,1,k,trim,[&](double u,double v){
                double x=at(u);
                return sidePoint(x,floorHeight(x),k,-.297*v);
            });
            for(double axle:{-1.292,1.35}){
                // The original wheel well was open to the far side of the
                // car. Close the upper crescent behind each tire.
                for(int j=0;j<16;j++){
                    auto archPoint=[&](int i){
                        const double a=i*pi/16.;
                        return V(axle-k*r*std::cos(a),k*.671,.353+r*std::sin(a));
                    };
                    shell.tri({axle,k*.671,.353},archPoint(j),archPoint(j+1),black);
                }
                motorcoach::skin(shell,16,2,-k,tall?trim:paint,[&](double u,double v){
                    double a=u*pi,rr=r+v*(tall?.053:.032);
                    return sidePoint(axle-rr*std::cos(a),.353+rr*std::sin(a),k,.009+.011*std::sin(pi*v));
                });
                for(int dir:{-1,1}){
                    double x=axle+dir*r;
                    skin(shell,1,2,-k*dir,tall?trim:paint,[&](double u,double v){
                        return sidePoint(x+dir*(u*(tall?.053:.032)+.021*(1.-v)),blend(skirt(),.353,v),k,.011);
                    });
                }
                if(model==Body::Harbor)shell.pole({axle,k*.58,.353},{axle,k*.715,.353},.315,black,16);
                else shell.box({axle,k*.628,.33},.609,.11,.398,black);
            }
            shell.box({.028,k*.936,skirt()+.027},1.792,.106,.086,tall?trim:paint);
            shell.box({.028,k*.992,skirt()+.043},1.72,.015,.022,tall?alloy:satin);
            // Scribed door shut lines, handles and the lower door swage.
            for(int j=0;j<3;j++){
                if(coupe && j==1)continue;
                double x=j==0?-.86:j==1?-.19:.839;
                motorcoach::skin(shell,1,14,-k,black,[&](double u,double v){
                    double d=x+(j==0?-.284*ease((v-.48)*2.):j==2?-.07*sq(1.-v):.019*(1.-v));
                    if(model==Body::Harbor)return sidePoint(d+.008*u,blend(skirt()+.102,belt(d)-.004,v),k,.014);
                    return sidePoint(d+.009*u,blend(skirt()+.102,belt(d)-.004,v),k,.012);
                });
            }
            for(double x:{-.959,-.046}){
                if(coupe && x<-.5)continue;
                if(coupe)x=-.68;
                double z=belt(x)-.125;
                V p=sidePoint(x,z,k,.006);
                if(model==Body::Harbor){
                    cushion(shell,p,{.119,.025,.032},trim,8);
                    cushion(shell,p+V(0,.023*k,.008),{.106,.029,.019},satin,8);
                }else{
                    // A return at each end anchors the pull. The dark
                    // hand recess is pressed against the door stamping.
                    motorcoach::skin(shell,6,1,-k,trim,[&](double u,double v){
                        double r=2.*u-1.;
                        return sidePoint(x+.114*r,z+(v-.5)*(.049-.028*sq(r)),k,.009);
                    });
                    motorcoach::skin(shell,6,3,-k,satin,[&](double u,double v){
                        double r=2.*u-1.;
                        return sidePoint(x+.097*r,z+.007+(v-.5)*.027,k,.005+(.029+.009*std::sin(v*pi))*(1.-sq(sq(r))));
                    });
                }
            }
            skin(shell,11,1,-k,alloy,[&](double u,double v){
                return sidePoint(-.78+1.62*u,skirt()+.107+.021*std::sin(pi*u)+.008*v,k,.012);
            });
        }
        shell.box({-.012,0,skirt()+.042},3.946,1.429,.113,black);
        if(model==Body::Harbor)skin(shell,count,8,1,paint,[&](double u,double v){return deck(at(u),v*2.-1.);});
        else{
            // Finish the last 54 mm of both deck ends with a rolled
            // normal. Additional transverse lines around each corner
            // anchor the headlamp and fender trim.
            auto top=[&](double x,double t){
                const V dx=deck(x+.013,t)-deck(x-.013,t),dy=deck(x,t+.017)-deck(x,t-.017);
                V n=dx.cross(dy).unit();
                if(std::abs(t)>.999)n=coachNormal(x,belt(x),t>0?1:-1);
                else if(x==back() || x==nose())n=(n+V(x<0?-1.:1.,.352*t,0)).unit();
                return Vertex{deck(x,t),n,paint};
            };
            constexpr double lines[]={-1.,-.855,-.734,-.492,0.,.492,.734,.855,1.};
            for(int i=0;i<count;i++)for(int j=0;j<8;j++){
                // The continuous dark shelf closes this space. Omit
                // the metal beneath the parcel shelf and dashboard.
                if(j>=2 && j<6 && xx[i]>endX(-1,0.)+.025 && xx[i+1]<endX(1,0.)-.025)continue;
                auto a=top(xx[i],lines[j]),b=top(xx[i+1],lines[j]);
                auto c=top(xx[i+1],lines[j+1]),d=top(xx[i],lines[j+1]);
                shell.data.insert(shell.data.end(),{a,b,c,a,c,d});
            }
            for(int k:{-1,1}){
                const double x=k>0?nose():back();
                constexpr double levels[]={0,.127,.292,.507,.722,.831,.927,1.};
                auto face=[&](int i,int j){
                    const double f=(i%3)/3.,a=lines[i/3],b=lines[std::min(i/3+1,8)];
                    const double t=blend(a,b,f),z=blend(skirt(),belt(x)+.055*(1.-t*t),levels[j]);
                    if(j==7){
                        auto p=top(x,a),q=top(x,b);
                        return Vertex{p.pos*(1.-f)+q.pos*f,(p.n*(1.-f)+q.n*f).unit(),paint};
                    }
                    V u=endPoint(k,t+.012,z)-endPoint(k,t-.012,z);
                    V v=endPoint(k,t,z+.012)-endPoint(k,t,z-.012);
                    V n=u.cross(v).unit()*k;
                    if(std::abs(t)>.999)n=coachNormal(x,z,t>0?1:-1);
                    return Vertex{endPoint(k,t,z),n,paint};
                };
                for(int i=0;i<24;i++)for(int j=0;j<7;j++){
                    int p=i+(k<0),q=i+(k>0);
                    auto a=face(p,j),b=face(q,j),c=face(q,j+1),d=face(p,j+1);
                    shell.data.insert(shell.data.end(),{a,b,c,a,c,d});
                }
            }
        }
        for(int k:{-1,1}){
            double x=k>0?nose():back();
            // The upper edge meets the eight spans of the deck exactly.
            // Sampling the analytic curve independently left fine gaps
            // near the highly curved rear corners in the chase camera.
            if(model==Body::Harbor)skin(shell,16,9,k,paint,[&](double u,double v){
                double t=u*2.-1.;
                if(v==1.){
                    constexpr double samples=4.;
                    const double a=std::floor(t*samples)/samples,b=std::ceil(t*samples)/samples;
                    return (deck(x,a)+deck(x,b))*.5;
                }
                return endPoint(k,t,blend(skirt(),belt(x)+.055*(1.-t*t),v));
            });
            // Folded sill under each bumper.
            skin(shell,20,2,k,trim,[&](double u,double v){
                return endPoint(k,2.*u-1.,skirt()+.089*v,.016+.013*std::sin(pi*v));
            });
        }
        for(int k:{-1,1}){
            skin(shell,11,1,k,trim,[&](double u,double v){
                return deck(1.044+1.101*u,k*(.802+.048*u+.008*v),.007);
            });
        }
    }
    // Greenhouse. Both windscreens bow outward and follow the roof crown.
    double endX(int k,double v)const{
        double a=k>0?1.082:(tall?-2.08:-1.79);
        double b=k>0?(tall?.349:.211):(tall?-1.656:-.936);
        if(model==Body::Van){a=k>0?1.395:-2.115;b=k>0?.787:-2.009;}
        if(model==Body::Trail){a=k>0?.965:-2.094;b=k>0?.512:-1.92;}
        if(model==Body::Hatch){a=k>0?1.216:-2.058;b=k>0?.272:-1.547;}
        if(model==Body::Sport){a=k>0?.975:-1.861;b=k>0?.106:-.951;}
        if(model==Body::Electric){a=k>0?1.382:-2.005;b=k>0?.086:-.926;}
        return blend(a,b,v)+k*(utility()?.023:.047)*std::sin(pi*v);
    }
    double cabinWidth(int k,double v)const{
        return blend(k>0?.829:.842,utility()?.793:tall?.687:.64,v)+.031*std::sin(pi*v);
    }
    V wind(int k,double t,double v,double extra=0.)const{
        double y=t*cabinWidth(k,v);
        double x=endX(k,v)+k*(.106-.071*v)*(1.-sq(t));
        double z0=belt(x)+.055*(1.-sq(y/(.922*width(x))));
        return {x+k*extra,y,blend(z0-.001,peak()-.043*sq(t)-.044,v)};
    }
    V roof(double u,double t,double lift=0.)const{
        return wind(-1,t,1.)*(1.-u)+wind(1,t,1.)*u+V(0,0,.044*std::sin(u*pi)+lift);
    }
    V flank(int k,double x,double v,double extra=0.)const{
        double u=(x-endX(-1,v))/(endX(1,v)-endX(-1,v));
        V p=wind(-1,k,v)*(1.-u)+wind(1,k,v)*u;
        p.y+=float(k*(extra+.021*std::sin(pi*u)*std::sin(pi*v)));
        p.z+=float(v*.044*std::sin(pi*u));
        return p;
    }
    void greenhouse(){
        skin(shell,8,10,1,low()?trim:paint,[&](double u,double t){return roof(u,2.*t-1.);});
        for(int k:{-1,1}){
            auto pane=[&](Mesh& m,double t0,double t1,double v0,double v1,int w,int h,RGB tint){
                skin(m,w,h,k,tint,[&](double u,double v){return wind(k,blend(t0,t1,u),blend(v0,v1,v));});
            };
            pane(shell,-1,1,0,.057,12,1,black);
            pane(shell,-1,1,.927,1.,12,1,paint);
            if(k<0 && model==Body::Van)pane(shell,-.93,.93,.057,.927,12,7,paint);
            else pane(windows,-.93,.93,.057,.927,12,7,glass);
            for(int a:{-1,1}){
                pane(shell,a<0?-1.:.93,a<0?-.93:1.,.057,.927,2,7,paint);
                skin(shell,1,7,k,black,[&](double u,double v){
                    return wind(k,(a<0?-.93:.914)+.016*u,.057+.87*v,.002);
                });
            }
            // At the rear, slender amber defroster traces sit behind the glass.
            if(k<0 && model!=Body::Van)for(int i=0;i<7;i++)
                skin(shell,10,1,k,alloy,[&](double u,double v){
                    return wind(k,-.8+1.6*u,.183+.091*i+.003*v,-.004);
                });
            const double endRear=shortTail()?.111:tall?.154:.143;
            auto edge=[&](int col,double v){
                const double dx=endX(1,v)-endX(-1,v);
                switch(col){
                    case 0:return endX(-1,v);
                    case 1:return endX(-1,v)+endRear*dx;
                    case 2:return tall?-1.238:model==Body::Hatch?-1.055+.127*v:-.711+.159*v;
                    case 3:return tall?-1.166:model==Body::Hatch?-1.003+.127*v:-.682+.159*v;
                    case 4:return model==Body::Sport?-.435-.026*v:-.24-.078*v;
                    case 5:return model==Body::Sport?-.356-.026*v:-.125-.078*v;
                    case 6:return endX(1,v)-.079;
                    default:return endX(1,v);
                }
            };
            for(int i=0;i<7;i++){
                auto strip=[&](Mesh& m,double v0,double v1,RGB tint,int segments){
                    skin(m,3,segments,-k,tint,[&](double u,double a){
                        double v=blend(v0,v1,a);
                        double x=blend(edge(i,v),edge(i+1,v),u);
                        return flank(k,x,v);
                    });
                };
                if(model==Body::Van && i<4){strip(shell,0.,1.,paint,6);continue;}
                strip(shell,0,.076,paint,1);
                strip(shell,.076,.099,satin,1);
                strip(shell,.099,.119,trim,1);
                strip(shell,.902,.939,trim,1);
                strip(shell,.939,1.,paint,1);
                if(i%2)strip(windows,.119,.902,glass,6);
                else strip(shell,.119,.902,(i==0 || i==6)?paint:trim,6);
            }
            // A silvered, convex face sits inside a swept rubber gasket.
            const V root=flank(k,.798,.127),mirror(.695,k*1.046,tall?1.151:1.031);
            shell.pole(root,mirror,.031,trim,6);
            struct Ring{double x,w,h; RGB color;};
            const Ring rings[]={{-.067,0,0,alloy},{-.061,.119,.051,trim},
                {-.071,.128,.062,trim},{-.058,.142,.07,trim},{-.021,.146,.073,paint},
                {.056,.117,.061,paint},{.095,0,0,paint}};
            auto edgePoint=[&](int ring,int index){
                auto curve=[](double t){return std::copysign(std::pow(std::abs(t),.72),t);};
                double a=index*pi/8.;
                const auto& r=rings[ring];
                const double y=r.w*curve(std::cos(a));
                return mirror+V(r.x-.18*y,k*y,r.h*curve(std::sin(a))+.08*y);
            };
            for(int j=0;j<16;j++)for(int b=0;b<6;b++){
                const int a=k>0?j:j+1,c=k>0?j+1:j;
                const V p=edgePoint(b,a),q=edgePoint(b,c),r=edgePoint(b+1,c),s=edgePoint(b+1,a);
                if(model==Body::Harbor || b<3){
                    if(b)shell.tri(p,q,r,rings[b].color);
                    if(b<5)shell.tri(p,r,s,rings[b].color);
                }else{
                    auto point=[&](V pt,int row){
                        V d=pt-mirror;
                        const V n=row==6?V(1.,.121*k,0.).unit():V((d.x+.036)*8.,d.y*6.,d.z*19.).unit();
                        return Vertex{pt,n,rings[b].color};
                    };
                    auto l=point(p,b),u=point(q,b),v=point(r,b+1);
                    shell.data.insert(shell.data.end(),{l,u,v});
                    if(b<5)shell.data.insert(shell.data.end(),{l,v,point(s,b+1)});
                }
            }
            if(tall && model!=Body::Van){
                if(model==Body::Harbor)skin(shell,9,3,k,alloy,[&](double u,double v){
                    return roof(.054+.89*u,k*(.843+.064*v),.045-.016*std::abs(v-.5));
                });
                else skin(shell,9,4,k,alloy,[&](double u,double v){
                    const double t=2.*v-1.;
                    return roof(.054+.89*u,k*(.875+.037*t),.052-.038*sq(t));
                });
                for(double u:{.093,.86})shell.box(roof(u,k*.873,.018),.132,.066,.053,trim);
            }
        }
        if(model==Body::Van){
            skin(running,6,1,-1,stop,[&](double u,double v){return wind(-1,.385*u-.1925,.906+.038*v,.009);});
        }else if(tall || model==Body::Hatch){
            // Curved overhang, with a separate centre stop light below the lip.
            for(int j=0;j<12;j++){
                auto edgePoint=[&](int i,double u){
                    const double t=(i-6)/6.;
                    return roof(.064,t)+V(-.323*u,0.,-.037*u*u);
                };
                const V a=edgePoint(j,0),b=edgePoint(j,1);
                const V c=edgePoint(j+1,1),d=edgePoint(j+1,0);
                const V drop(0,0,.044);
                shell.quad(a,d,c,b,paint);
                shell.quad(a-drop,b-drop,c-drop,d-drop,trim);
                shell.quad(b,c,c-drop,b-drop,paint);
                if(!j)shell.quad(a,b,b-drop,a-drop,trim);
                if(j==11)shell.quad(c,d,d-drop,c-drop,trim);
                if(j>=4 && j<8){
                    const V bias(-.005,0,-.017);
                    running.quad(b+bias,c+bias,c+bias-drop*.48,b+bias-drop*.48,stop);
                }
            }
            shell.pole(wind(-1,-.28,.194,.023),wind(-1,.51,.114,.023),.014,trim,5);
        }else{
            skin(windows,6,8,1,glass,[&](double u,double v){return roof(.266+.541*u,1.42*v-.71,.008);});
            if(low()){
                skin(running,6,1,-1,stop,[&](double u,double v){return wind(-1,.446*u-.223,.835+.042*v,.006);});
            }else{
                shell.box({-1.607,0,1.101},.154,.442,.064,trim);
                running.box({-1.687,0,1.113},.012,.375,.024,stop);
            }
        }
        if(model==Body::Harbor)cushion(shell,roof(.13,0,.026),{.097,.023,.058},paint,8);
        for(int k:{-1,1}){
            V a=wind(1,k*.41,.077,.013),b=wind(1,k*.41-.166,.169,.023);
            shell.pole(a,b,.012,trim,5);
            shell.pole(wind(1,k*.41-.4,.137,.015),wind(1,k*.41+.197,.173,.013),.012,trim,5);
        }
    }
    // Longboard carried fin up and tail forward on the crossover rails.
    // Keep hardware in the metal batch and all resin and webbing in trim.
    void surfRack(){
        constexpr RGB linen=0xeee2c1,stringer=0x9f6636,strap=0x222632;
        const RGB resin=(paint&255)>0x40?0x107f83:0xe29132;
        constexpr double center=-.54,half=1.34;
        auto breadth=[](double t){return .285*std::sqrt(1.-(t<0?.988:.84)*t*t);};
        auto rocker=[](double t){return 1.744+(t<0?.097:.062)*sq(sq(t));};
        auto point=[&](double t,double s,bool top){
            return V(center+half*t,breadth(t)*s,rocker(t)+(top?.068-.021*s*s:0.));
        };
        constexpr double cuts[]={-1.,-.966,-.86,-.68,-.43,0.,.43,.73,.915,1.};
        constexpr double lines[]={-1.,-.037,.037,1.};
        for(int j=0;j<9;j++){
            const double a=cuts[j],b=cuts[j+1];
            for(int side:{-1,1}){
                const double t=side<0?a:b,u=side<0?b:a;
                shell.quad(point(t,side,false),point(u,side,false),point(u,side,true),point(t,side,true),resin);
            }
            shell.quad(point(a,1,false),point(b,1,false),point(b,-1,false),point(a,-1,false),linen);
            for(int k=0;k<3;k++){
                const double y=lines[k],z=lines[k+1];
                const RGB tint=k==1?stringer:(j==1 || j>=7?resin:linen);
                shell.quad(point(a,y,true),point(b,y,true),point(b,z,true),point(a,z,true),tint);
            }
        }
        for(int side:{-1,1}){
            for(int j=0;j<3;j++){
                const double a=side*lines[j],b=side*lines[j+1];
                shell.quad(point(side,a,false),point(side,b,false),point(side,b,true),point(side,a,true),resin);
            }
            const double t=.43*side,x=center+half*t;
            shell.box({x,0,rocker(t)-.032},.105,1.488,.066,alloy);
            for(int k:{-1,1}){
                const auto anchor=roof(side<0?.274:.835,.873*k,.04);
                // The bar and roof rail close the two ends of the mount.
                for(int n=0;n<4;n++){
                    auto corner=[&](int j,double z){return V(x+(j%4==0 || j%4==3?-.051:.051),
                        anchor.y+(j%4<2?-.045:.045),z);};
                    shell.quad(corner(n,anchor.z),corner(n+1,anchor.z),corner(n+1,1.704),corner(n,1.704),trim);
                }
                // Wrap a narrow tie-down around both rails of the board.
                const V crest(x,0,rocker(t)+.071);
                const V edge(x,k*breadth(t),rocker(t)+.052);
                const V buckle(x,k*.326,1.735),dx(.019*k,0,0);
                shell.quad(crest-dx,crest+dx,edge+dx,edge-dx,strap);
                shell.quad(edge-dx,edge+dx,buckle+dx,buckle-dx,strap);
                const V catchEdge(x,k*.315,1.768);
                shell.quad(catchEdge-dx,catchEdge+dx,buckle+dx,buckle-dx,satin);
            }
        }
        // Swept central fin with a sealed leading edge.
        const V fin[]={{.311,0,1.81},{.595,0,1.83},{.646,0,1.948},{.771,0,2.044},{.638,0,2.013}};
        const V dy(0,.009,0);
        for(int i=0;i<5;i++){
            const auto a=fin[i],b=fin[(i+1)%5];
            shell.quad(a+dy,b+dy,b-dy,a-dy,resin);
            if(i>0 && i<4){
                shell.tri(fin[0]-dy,a-dy,b-dy,trim);
                shell.tri(fin[0]+dy,b+dy,a+dy,trim);
            }
        }
    }

    // Two harbour cabs share the ordinary sedan. Seat, lamps, trim and
    // paint stay in their original batches, including after a car swap.
    void cabSign(){
        constexpr RGB ink=0x0d2637,sunflower=0xf6b335;
        const double x=-.39,z=peak()+.012;
        shell.box({x,0,z-.003},.294,.744,.078,ink);
        shell.box({x,0,z+.208},.151,.613,.016,ink);
        // The illuminated lens narrows towards a short top cap. Inset
        // lettering reads correctly to both oncoming and following cars.
        constexpr int glyphs[4][5]={{7,2,2,2,2},{2,5,7,5,5},{5,5,2,5,5},{7,2,2,2,7}};
        for(int k:{-1,1}){
            auto face=[&](double y,double h,double bias=0.){
                return V(x+k*(.134-.060*h+bias),y,z+.035+.166*h);
            };
            auto rectangle=[&](Mesh& m,double a,double b,double low,double high,double bias,RGB tint){
                m.quad(face(k*a,low,bias),face(k*b,low,bias),face(k*b,high,bias),face(k*a,high,bias),tint);
            };
            running.quad(face(-k*.355,0),face(k*.355,0),face(k*.306,1),face(-k*.306,1),amber);
            for(int letter=0;letter<4;++letter)for(int row=0;row<5;++row)for(int col=0;col<3;++col){
                const int bits=glyphs[letter][row];
                if(!(bits&(4>>col)))continue;
                const double y=(7.5-4.*letter-col)*.030;
                const int begin=col;
                while(col<2 && (bits&(2>>col)))++col;
                rectangle(shell,y-.030*(col-begin+1),y,.14+(4-row)*.144,.14+(5-row)*.144,.002,ink);
            }
            auto side=[&](int dir,double h){
                return V(x+dir*(.134-.060*h),k*(.355-.049*h),z+.035+.166*h);
            };
            shell.quad(side(k,0),side(-k,0),side(-k,1),side(k,1),ink);
            // Keep the centre shut line clear and stop at both arch lips.
            for(int panel=0;panel<2;++panel){
                const int tiles=panel?10:6;
                const double left=panel?-.156:-.846,right=panel?.783:-.206;
                for(int j=0;j<tiles;++j)for(int row=0;row<2;++row){
                    auto patch=[&](int u,int v){
                        const double station=blend(left,right,double(j+u)/tiles);
                        return sidePoint(station,belt(station)-.473+.078*(row+v),k,.009);
                    };
                    const int first=k>0?1:0;
                    shell.quad(patch(first,0),patch(1-first,0),patch(1-first,1),patch(first,1),
                               (row+j)%2?sunflower:ink);
                }
            }
        }
    }
    void cabin(bool coupe=false){
        const double h=cabinRise(model,tall,curbside);
        // Cap the painted sill under the transparent canopy with a dark
        // parcel shelf and dash. Follow its exact lower frame at each end.
        skin(shell,11,8,1,trim,[&](double u,double v){
            double t=1.956*v-.978;
            V p=wind(-1,t,0.)*(1.-u)+wind(1,t,0.)*u;
            p.z=float(belt(p.x)+.055*(1.-sq(p.y/(width(p.x)*.922)))+.009);
            return p;
        });
        shell.box({.752,0,.851+h*.67},.412,1.566,.142,trim);
        shell.box({-.802,0,.917+h*.65},.313,1.488,.126,leather);
        for(int k:{-1,1}){
            // Head restraints and rolled seat shoulders frame the front seats.
            if(model==Body::Harbor)for(int row=0;row<(coupe?1:2);row++){
                double x=row?-.946:-.231;
                double y=k*.392;
                cushion(shell,{x,y,.962+h*.7},{.106,.259,.245},leather,8);
                cushion(shell,{x-.023,y,1.163+h*.8},{.089,.151,.102},trim,8);
            }
        }
        auto steering=[&](int j){
            double a=j*pi/6.;
            return V(.36-.041*std::sin(a),-.366+.17*std::cos(a),.963+h*.8+.164*std::sin(a));
        };
        // One continuous rim, without caps at every join.
        auto rim=[&](int j,int k){
            const double a=j*pi/6.,v=k*turn;
            return steering(j)+V(.015*std::cos(v),.015*std::sin(v)*std::cos(a),
                                  .015*std::sin(v)*std::sin(a));
        };
        for(int j=0;j<12;j++)for(int k=0;k<4;k++)
            shell.quad(rim(j,k),rim(j+1,k),rim(j+1,k+1),rim(j,k+1),trim);
    }

    void frontAndBack(){
        // Parametric appliques wrap around the rounded ends of the body.
        auto patch=[&](Mesh& target,int k,double a,double b,double low,double high,double depth,RGB color,int n){
            skin(target,n,high-low>.081?2:1,k,color,[&](double u,double v){return endPoint(k,blend(a,b,u),blend(low,high,v),depth);});
        };
        const double bottom=skirt()+.114,top=belt(nose())-.064;
        const double rearZ=belt(back())-.139;
        for(int i=0;i<2;i++){
            const double z0=i && !tall?bottom+.123:bottom;
            const double z1=i?top-.013:bottom+.115;
            if(tall && !i)continue;
            // Recessed grille with a polished surround and deep horizontal vanes.
            for(int layer=0;layer<2;layer++){
                skin(shell,12,3,1,layer?black:alloy,[&](double u,double v){
                    double w=i?blend(tall?.427:.359,.468,v):blend(.698,.626,v);
                    double z=blend(z0,z1,v)+.009*layer*(1.-2.*v);
                    return endPoint(1,(2.*u-1.)*(w-.014*layer),z,.011+.006*layer);
                });
            }
            const int count=i?(tall?7:4):2;
            for(int j=0;j<count;j++){
                double f=(j+.5)/count,z=blend(z0,z1,f);
                double w=(i?blend(tall?.427:.359,.468,f):blend(.698,.626,f))-.027;
                patch(shell,1,-w,w,z,z+.012,.026,j==count-1?satin:alloy,10);
            }
        }
        for(int k:{-1,1}){
            auto lensBand=[&](Mesh& target,int end,double a,double b,double z,double thickness,double slope,double bias,double depth,RGB tint){
                skin(target,8,1,k*end,tint,[&](double u,double v){
                    double t=blend(a,b,u);
                    return endPoint(end,k*t,z+slope*u+.027*sq(u)+bias*v+(v-.5)*thickness*(1.-.39*u),depth);
                });
            };
            // Projector pods behind a bent white blade and vertical corner marker.
            lensBand(shell,1,.438,.987,top-.087,.151,-.009,.013,.02,black);
            lensBand(shell,1,.482,.959,top-.084,.096,-.008,0,.027,alloy);
            for(double t:{.561,.71,.831}){
                V p=endPoint(1,k*t,top-.094,.037);
                shell.pole(p-V(.014,0,0),p+V(.012,0,0),.045,trim,10);
                shell.pole(p+V(.013,0,0),p+V(.017,0,0),.031,satin,10);
            }
            lensBand(running,1,.465,.962,top-.037,.019,-.001,0,.036,ice);
            if(tall)lensBand(running,1,.464,.525,top-.145,.023,.074,.012,.042,ice);
            else lensBand(running,1,.893,.961,top-.144,.025,.074,.012,.042,ice);
            patch(running,1,k<0?-.988:.965,k<0?-.965:.988,top-.118,top-.057,.04,amber,2);
            lensBand(running,1,.772,.964,top-.113,.027,.002,.001,.045,indicator);
            // Lower corner air guides and fog lights.
            double t0=tall?.56:.746,t1=.924;
            patch(shell,1,k<0?-t1:t0,k<0?-t0:t1,bottom,bottom+.139,.018,trim,7);
            for(int j=0;j<3;j++){
                double z=bottom+.024+.038*j;
                patch(shell,1,k<0?-.889:t0+.024,k<0?-t0-.024:.889,z,z+.014,.03,alloy,5);
            }
            // Rear clusters sit above a recessed plate and paired lower reflectors.
            lensBand(shell,-1,.318,.998,rearZ,.165,.006,.023,.014,trim);
            lensBand(shell,-1,.343,.994,rearZ,.147,.006,.023,.022,0x3f710f1c);
            // Optical blades follow the liftgate stamping. The crossover
            // uses vertical stop elements, the sedan a canted twin row.
            const int count=tall?13:10;
            for(int j=0;j<count;j++){
                auto cell=[&](double base,double height,double slope,RGB color){
                    skin(running,1,1,-k,color,[&](double u,double v){
                        const double t=(j+.045+.91*u)/count;
                        const double x=.361+.585*t+slope*(v-.5);
                        const double z=rearZ+.027*t*t+base+(v-.5)*height*(1.-.29*t);
                        return endPoint(-1,k*x,z,.034+.006*(1.-v));
                    });
                };
                cell(.046,tall?.041:.025,tall?.002:.018,red);
                cell(-.029,.018,tall?.002:-.012,red);
            }
            lensBand(shell,-1,.406,.677,rearZ+.001,.031,-.023,0,.032,satin);
            lensBand(running,-1,.687,.925,rearZ+.002,.027,.002,.001,.038,indicator);
            patch(running,-1,k<0?-.97:.932,k<0?-.932:.97,rearZ-.004,rearZ+.092,.034,red,2);
            // Tuck the outlets into a curved lower valance, with a thin
            // brushed edge and a recessed reflector surround.
            for(int layer=0;layer<2;layer++)
                skin(shell,10,2,-k,layer?alloy:trim,[&](double u,double v){
                    const double z=skirt()+.121+.041*ease((u-.53)*3.)-.061*ease((u-.89)*9.);
                    return endPoint(-1,k*u*.97,layer?z+.009*v:blend(skirt(),z,v),layer?.038:.029);
                });
            skin(shell,6,2,-k,trim,[&](double u,double v){
                return endPoint(-1,k*(.651+.27*u),bottom+.026+.069*v,.026);
            });
            patch(shell,-1,k<0?-.899:.673,k<0?-.673:.899,bottom+.044,bottom+.079,.04,0x3f710f1c,6);
            for(double t:{.32,.78}){
                const V socket=endPoint(-1,k*t,skirt()+.269,.015);
                shell.pole(socket+V(.009,0,0),socket,.015,trim,7);
                shell.pole(socket,socket-V(.003,0,0),.011,paint,7);
            }
            // Rear quarter and nose side repeaters. Follow the waist curvature.
            for(int e:{-1,1}){
                double x0=e<0?back()+.01:1.861,x1=e<0?-1.812:nose()-.01;
                skin(shell,7,2,-k,e<0?lens:alloy,[&](double u,double v){
                    double z=e<0?rearZ+.014+.055*u:top-.041-.013*u;
                    return sidePoint(blend(x0,x1,u),z+(v-.5)*.081*(e<0?1.-.91*u:.16+.8*u),k,.013);
                });
                skin(running,7,1,-k,e<0?red:amber,[&](double u,double v){
                    double z=e<0?rearZ+.028+.043*u:top-.04-.013*u;
                    return sidePoint(blend(x0,x1,u),z+(v-.5)*.012,k,.019);
                });
            }
            // Hatch cut lines and a lower valance follow the bumper roll.
            skin(shell,1,5,-k,trim,[&](double u,double v){
                return endPoint(-1,k*(.561+.07*v+.008*u),rearZ-.297+.204*v,.011);
            });
            patch(shell,-1,k<0?-.568:0.,k<0?0.:.568,rearZ-.299,rearZ-.292,.012,trim,7);
            V p=endPoint(-1,.68*k,skirt()+.04,.067);
            shell.pole(p+V(.11,0,0),p,.059,satin,14);
            shell.pole(p,p-V(.006,0,0),.047,black,14);
        }
        skin(shell,14,2,-1,alloy,[&](double u,double v){
            return endPoint(-1,(2.*u-1.)*blend(.576,.537,v),skirt()+.027+.044*v,.058);
        });
        if(tall)patch(running,-1,-.356,.356,rearZ+.044,rearZ+.063,.028,red,9);
        else patch(shell,-1,-.36,.36,rearZ+.053,rearZ+.073,.028,satin,9);
        // Small, unbranded inset medallions.
        for(int e:{-1,1}){
            V c=endPoint(e,0,e>0?top-.121:rearZ,.057);
            shell.pole(c-V(e*.039,0,0),c,.055,satin,8);
            shell.pole(c,c+V(e*.004,0,0),.039,trim,8);
        }
        // Fictional state plate with registration strokes, rim and mounting recess.
        double h=rearZ-.194;
        patch(shell,-1,-.294,.294,h-.097,h+.097,.011,trim,8);
        patch(shell,-1,-.199,.199,h-.079,h+.079,.024,black,6);
        patch(shell,-1,-.179,.179,h-.069,h+.069,.031,0xe8e6d1,6);
        patch(shell,-1,-.179,.179,h+.044,h+.068,.037,0x25758a,6);
        patch(shell,-1,.118,.171,h+.048,h+.065,.042,0xd97927,1);
        for(int sign:{-1,1})for(double dz:{-.045,.031}){
            V screw=endPoint(-1,sign*.16,h+dz,.044);
            shell.pole(screw+V(.012,0,0),screw,.005,alloy,6);
        }
        constexpr int glyphs[]={0x6f,0x76,0x66,0x3f,0x7d,0x5b,0x07};
        for(int j=0;j<6;j++){
            double y=(j-2.5)*.045;
            int mask=glyphs[(j+(paint%7))%7];
            for(int q=0;q<7;q++)if(mask&(1<<q)){
                bool bar=q==0 || q==3 || q==6;
                double dy=bar?0.:(q==1 || q==2?.012:-.012);
                double dz=bar?(q==0?.032:q==3?-.032:0.):(q==1 || q==5?.016:-.016);
                double w=bar?.013:.0034,r=bar?.0034:.016;
                patch(shell,-1,y+dy-w,y+dy+w,h-.01+dz-r,h-.01+dz+r,.041,0x273947,1);
            }
        }
    }

    // Vertex irradiance is consumed by the existing enamel material.
    // Restrict the soft occlusion to painted faces in the wheel returns,
    // rocker and recess below the glass. Never change the paint ID used
    // to split the painted triangles from the trim.
    void shade(){
        for(auto& point:shell.data){
            if(point.rgb!=paint)continue;
            const V p=point.pos;
            const double axle=std::min(std::abs(p.x-1.35),std::abs(p.x+1.292));
            const double gap=std::hypot(axle,p.z-.353)-arch();
            const double archShadow=std::exp(-sq(gap/.083))*ease((std::abs(p.y)-.75)/.18);
            const double road=1.-ease((p.z-skirt())/.38);
            const double beltShadow=std::exp(-sq((p.z-belt(p.x))/.036))
                                  *ease((1.36-std::abs(p.x+.29))/.24);
            const double shade=1.-.21*archShadow-.33*road-.18*beltShadow;
            point.irradiance=RGB(255.*shade+.5)*0x010101u;
        }
    }
};
} // namespace motorcoach

// Body coordinates use metres, X forward, Z up. The existing wheel components
// share the 2.642 m axle spacing and a 353 mm rolling radius with both shells.
inline void commuter(int style,RGB paint,Mesh& solid,Mesh& panes,Mesh& lamps,Mesh* seat=nullptr,bool taxi=false,bool surf=false){
    motorcoach::Coach c{style==1,paint,solid,panes,lamps};
    c.body();
    c.greenhouse();
    if(taxi)c.cabSign();
    if(surf && c.tall)c.surfRack();
    c.cabin();
    c.frontAndBack();
    c.shade();
    auto seated=motorcoach::occupant(c.tall,false);
    if(seat)*seat=std::move(seated);
    else solid.data.insert(solid.data.end(),seated.data.begin(),seated.data.end());
}
}

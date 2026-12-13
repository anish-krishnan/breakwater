#pragma once
#include "Street.h"

namespace bw::finish {

// Embedded in the same deformation section as the lamps, so the mirror
// boot stays on the door even when a side panel is pushed in. Positions
// include the 13 cm suspension mounting offset. Vertex high byte controls
// material roughness in M_Quay.
inline void mirrors(Mesh& m){
    constexpr RGB gasket=0xa3191c20,carbon=0x431f2329,lip=0x3130353c;
    constexpr RGB amber=0x45e98e38,chrome=0x34adbac0,silvered=0x12576771;
    for(int s:{1,-1}){
        auto p=[&](double x,double y,double z){return V(x,s*y,z);};
        auto quad=[&](V a,V b,V c,V d,RGB tint){
            if(s>0)m.quad(a,b,c,d,tint);else m.quad(d,c,b,a,tint);
        };
        // The shoulder passes through (46.8,85.5,86.9) cm on each side.
        // Sink the flared rubber base into the stamped panel, and taper
        // the stalk into the underside of the shell.
        struct Mount{double x,y,z,rx,r;};
        constexpr Mount mounts[]={
            {.468,.847,.843,.070,.032},{.469,.883,.883,.059,.024},
            {.467,.896,.892,.044,.019},{.448,.947,.922,.035,.014},
            {.434,.992,.946,.038,.016},{.432,1.018,.968,.046,.021}};
        auto boot=[&](int i,double t){
            const auto& a=mounts[i];
            return p(a.x+a.rx*std::cos(t),a.y-.595*a.r*std::sin(t),a.z+.804*a.r*std::sin(t));
        };
        for(int i=0;i<5;++i)for(int k=0;k<12;++k){
            const double a=k*2*pi/12,b=(k+1)*2*pi/12;
            quad(boot(i,a),boot(i+1,a),boot(i+1,b),boot(i,b),i==0?gasket:i==1?lip:carbon);
        }

        // A recessed, slightly convex, silvered face, followed by the bezel
        // and a swept teardrop housing. Tilt the glass toward the driver.
        struct Profile{double x,y,width,height,drop;};
        constexpr Profile rings[]={
            {.348,1.078,.048,.024,0.},{.351,1.078,.091,.044,0.},
            {.344,1.078,.095,.047,0.},{.346,1.078,.103,.053,0.},
            {.360,1.078,.107,.057,0.},{.407,1.077,.109,.061,0.},
            {.443,1.072,.101,.054,-.001},{.475,1.061,.083,.040,-.004},
            {.489,1.055,.054,.024,-.008},{.495,1.048,.024,.010,-.010}};
        auto shell=[&](int i,double a){
            const auto& q=rings[i];
            auto curve=[](double x){return std::copysign(std::pow(std::abs(x),.69),x);};
            const double dy=curve(std::cos(a))*q.width;
            const double dz=curve(std::sin(a))*q.height;
            return p(q.x-.185*dy,q.y+dy,.985+q.drop+dz+.086*dy);
        };
        constexpr int n=24;
        for(int k=0;k<n;++k){
            const double a=k*2*pi/n,b=(k+1)*2*pi/n;
            auto close=[&](int i,V point,bool front,RGB tint){
                V u=shell(i,a),v=shell(i,b);
                if(front!=(s>0))std::swap(u,v);
                m.tri(point,u,v,tint);
            };
            close(0,p(.347,1.078,.985),false,silvered);
            close(9,p(.496,1.048,.975),true,carbon);
            for(int i=0;i<9;++i){
                const RGB tint=i==0?silvered:i==1?gasket:i==2?lip:carbon;
                const V u=shell(i,a),v=shell(i,b),w=shell(i+1,b),x=shell(i+1,a);
                // The indicator is inset flush into the outer corner, with
                // a slim top reflector. It never floats above the shell.
                if(k==n-1 && i>=4 && i<=7){
                    const V q=u+(v-u)*.60,r=x+(w-x)*.60;
                    const V h=u+(v-u)*.88,j=x+(w-x)*.88;
                    quad(u,q,r,x,carbon);
                    quad(q,h,j,r,amber);
                    quad(h,v,w,j,chrome);
                }else quad(u,v,w,x,tint);
            }
        }
    }
}

// The shallow light pockets wrap from the nose into the front fenders.
// A cubic approximation of their centreline (maximum fit error 2 mm)
// lets the diffuser and all 22 individual cells share the same curvature.
inline void runningLights(Mesh& m){
    for(int s:{1,-1}){
        auto rail=[&](double t,double lift,double height){
            const double x=1.894+.3534*t-.00784*t*t-.06146*t*t*t;
            const double y=.9466-.0141*t-.28704*t*t+.0987*t*t*t;
            const V normal=V(.0141+.57408*t-.2961*t*t,s*(.3534-.01568*t-.18438*t*t)).unit();
            return V(x,s*y,.556-.024*t+height)+normal*lift;
        };
        auto strip=[&](double a,double b,double r,double lift,RGB color){
            if(s<0)std::swap(a,b);
            m.quad(rail(a,lift,-r),rail(a,lift,r),rail(b,lift,r),rail(b,lift,-r),color);
        };
        constexpr int n=22;
        for(int i=0;i<n;++i){
            const double a=.036+.943*i/n,b=.036+.943*(i+1)/n;
            // Sink the housing into the transparent carrier so the
            // recessed edges stay closed even at a grazing angle.
            strip(a,b,.008,.0034,0x49333739);
            strip(a,b,.0053,.0045,0x3f918e81);
            strip(a+.0017,b-.0017,.0043,.0053,0xfff5da);
            for(int sign:{-1,1}){
                V u=rail(a,.0034,sign*.008),v=rail(b,.0034,sign*.008);
                V w=rail(b,-.004,sign*.008),x=rail(a,-.004,sign*.008);
                if(sign==s)m.quad(u,v,w,x,0x66232729);
                else m.quad(x,w,v,u,0x66232729);
            }
        }
    }
}

// The outer face of the existing wheel points down its local Y axis.
// A separate turned surface in the gap behind the split spokes lets the
// machined tracks and staggered ventilation holes turn with wheel spin.
// Only the player wheels get this extra close-range detail.
inline void rotors(Mesh& face){
    constexpr RGB hub=0x353738,groove=0x454643,drill=0x151719;
    auto point=[](double t,double r,double y){return V(r*std::cos(t),y,r*std::sin(t));};
    struct Band{double r,y;RGB rgb;};
    constexpr Band rings[]={
        {.068,-.013,hub},{.098,-.013,0x8d8b82},{.106,-.006,groove},
        {.120,-.006,0x97968f},{.139,-.006,0x8c8a84},{.166,-.006,0x97968e},
        {.184,-.006,0x878780},{.194,-.006,groove},{.198,-.006,0xa4a29c},
        {.201,-.002,hub},{.201,.032,hub}};
    for(int k=0;k<40;++k){
        const double a=2*pi*k/40,b=2*pi*(k+1)/40;
        auto curve=[&](int i,double t){return point(t,rings[i].r,rings[i].y);};
        for(int i=0;i<10;++i)
            face.quad(curve(i,a),curve(i+1,a),curve(i+1,b),curve(i,b),rings[i].rgb);
        // Cross-drilled rows terminate short of both retaining edges.
        for(int j=0;j<3;++j){
            const V center=point(a+j*.049,.177-j*.022,-.0076);
            V l(.004,0,0),h(0,0,.004);
            face.quad(center+l,center+h,center-l,center-h,drill);
        }
    }
    // Hexagonal hardware on the rotor bell.
    for(int k=0;k<10;++k){
        const V center=point(k*pi/5.,.088,-.013);
        face.pole(center,center+V(0,-.004,0),.0052,0x978f82,6);
    }
}
}

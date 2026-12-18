#pragma once
#include "Commuter.h"
#include "WharfCraft.h"

namespace bw::wharf::fleet {
using motorcoach::Body;
// Persistent identities. Seat height, tire centres, flashers and damage
// surfaces must survive a change of driver. Leave the Harbor cars alone.
inline Body moving(int id){
    switch(id){
        case 1:case 12:return Body::Van;
        case 4:case 9:case 16:return Body::Trail;
        case 5:case 8:case 13:return Body::Estate;
        case 2:case 14:return Body::Electric;
        case 3:case 15:return Body::Sport;
        case 6:case 7:return Body::Hatch;
        default:return Body::Saloon;
    }
}
// Seated portraits occupy the end of the car's existing trim buffer. The
// two states of a given car must produce exactly the same vertex count.
// All dimensions are local metres. The head looks down +X.
inline Mesh driverPortrait(bool tall,int identity,bool player){
    Mesh m;
    struct Finish {RGB skin,hair,coat,shirt;};
    constexpr Finish looks[]={
        {0xbb7657,0x22191a,0x982c38,0xe9dcc4},
        {0xe3a37a,0x48302a,0x304258,0xd4c8b3},
        {0x91573d,0x211d1d,0xb9b19c,0x273845},
        {0xc1825d,0x1e1b19,0x305b59,0xd7d3cb},
        {0xefbe94,0xa26942,0x624957,0xede6d6},
        {0x84513c,0x21181b,0x934135,0x2b2c2b},
        {0xd59870,0x665044,0x394454,0xe8dcc6},
        {0xcb8e6b,0x2b2521,0x93704f,0xe9d4b7},
        {0xf1bb99,0xaea89c,0x3c4b63,0xc6cacf}
    };
    const int style=player?0:1+(identity-1)%8;
    const auto look=looks[style];
    const bool longer=player || style==3 || style==4 || style==7;
    const bool beard=(identity%4)==2;
    const double h=motorcoach::cabinRise(moving(identity),tall,false), shoulder=.8*h;
    const double width=longer?.97:style%2?1.058:1.016;
    auto shade=[](RGB rgb,double factor){
        RGB out=0;
        for(int i:{0,8,16})out|=RGB(std::min(255.,factor*((rgb>>i)&255)))<<i;
        return out;
    };
    const double angle=player?0.:.056*((identity*2)%5-2)+.052*((identity*3)%4);
    const V eyes(.018,-.366,1.193+.88*h+(style%3-1)*.011);
    auto face=[&](double x,double y,double z){
        y*=width;
        return eyes+V(x*std::cos(angle)-y*std::sin(angle),x*std::sin(angle)+y*std::cos(angle),z);
    };
    auto patch=[&](int s,V a,V b,V c,V d,RGB col){
        if(s<0)std::swap(b,d);
        craft::patch(m,a,b,c,d,col);
    };
    // Hollow of the eye, cheekbone, cupid's bow, jaw and chin. A
    // compressed cosine broadens the cheek beside the nose.
    struct Row {double z,centre,depth,breadth;};
    constexpr Row levels[]={{-.108,.047,.029,.027},{-.099,.028,.061,.046},
        {-.073,.009,.087,.068},{-.054,.006,.09,.073},
        {-.033,.001,.094,.079},{-.017,.001,.096,.083},{.004,.000,.091,.082},
        {.022,.001,.097,.081},{.053,-.003,.095,.079},{.093,-.012,.077,.065}};
    auto skin=[&](double u,double v){
        const double t=(u-.5)*2.*pi;
        const auto& r=levels[int(std::round(v*9.))];
        const double x=std::cos(t),y=std::sin(t);
        return face(r.centre+r.depth*(x>0?std::pow(x,.68):x),r.breadth*y,r.z);
    };
    motorcoach::skin(m,16,9,1,look.skin,skin);
    // Shade the lower beard directly in the chin rows. Duplicating the
    // surface here would leave two competing cheek contours at distance.
    if(beard && !player){
        const RGB stubble=shade(look.hair,1.24);
        for(int i=0;i<16;i++)for(int j=0;j<2;j++)for(int q=0;q<6;++q)
            m.data[(i*9+j)*6+q].rgb=stubble;
    }
    for(int i=0;i<16;++i)
        craft::facet(m,face(.043,0,-.113),skin((i+1)/16.,0),skin(i/16.,0),beard && !player?look.hair:look.skin);
    // Swept hairline around the temples and a tapered low nape. Hidden
    // short or long growth uses the same profile intervals.
    motorcoach::skin(m,16,5,1,look.hair,[&](double u,double fraction){
        const double v=std::max(0.,(fraction-.2)*1.25);
        const double t=(u-.5)*2.*pi,c=std::cos(t),s=std::sin(t);
        const double fringe=.067-.011*s+.009*std::sin(t*3+style);
        const double root=fringe-(longer?.226:.127)*motorcoach::ease((.77-c)/1.28);
        const double round=fraction==0.?.748:1.-.869*std::pow(v,3.45);
        const double spread=longer?.104:.092;
        const double crown=1.-motorcoach::sq(1.-v);
        return face(-.012+.121*c*round+(longer?-.01*(1.-v):0.),
                    spread*s*round+.014*v, motorcoach::blend(root,.132+.005*(style%3),crown)+(fraction==0.?.006:0.));
    });
    motorcoach::cushion(m,face(-.009,.014,.126),{.047,.042,.016},look.hair,6);
    const RGB crease=shade(look.skin,.6),lip=shade(look.skin,.74);
    for(int s:{-1,1}){
        motorcoach::cushion(m,face(-.005,s*.081,-.012),{.016,.011,.027},shade(look.skin,.887),6);
        const double drop=longer?.082:.032;
        motorcoach::cushion(m,face(.014,s*(longer?.087:.078),longer?.001:.036),
                            {longer?.039:.025,longer?.024:.012,drop},look.hair,6);
        // Tapered bridge and nostril return.
        patch(-s,face(.094,0,.019),face(.092,.011*s,.011),
              face(.103,.015*s,-.025),face(.121,0,-.026),look.skin);
        patch(-s,face(.121,0,-.026),face(.103,.015*s,-.025),
              face(.094,.016*s,-.034),face(.101,0,-.037),crease);
        // Curved almond lid with limbal ring and pupil. Darker arcs above
        // the eyelids are still readable through the tinted windshield.
        for(int j=0;j<4;j++){
            auto line=[&](int index,double z,double x){
                const double d=index*.5-1.,y=.032+.0165*d;
                return face(.094-7.*y*y+x,y*s,z+.0011*d);
            };
            auto arch=[](int i){return 1.-motorcoach::sq(i*.5-1.);};
            const double a=arch(j),b=arch(j+1);
            patch(s,line(j,-.002-.004*a,.002),line(j+1,-.002-.004*b,.002),
                  line(j+1,.001+.004*b,.002),line(j,.001+.004*a,.002),0xcabcb1);
            patch(s,line(j,.001+.004*a,.003),line(j+1,.001+.004*b,.003),
                  line(j+1,.004+.005*b,.003),line(j,.004+.005*a,.003),0x36201d);
            patch(s,line(j,.015+.003*a,.011),line(j+1,.015+.003*b,.011),
                  line(j+1,.021+.003*b,.011),line(j,.021+.003*a,.011),shade(look.hair,.76));
        }
        for(int i=0;i<8;++i){
            auto iris=[&](int j){
                const double a=j*pi*.25,y=.032+.006*std::cos(a);
                return face(.101-7.*y*y,s*y,.0055*std::sin(a));
            };
            craft::facet(m,face(.094,.032*s,0.),iris(i+(s<0)),iris(i+(s>0)),0x251b18);
        }
        craft::facet(m,face(.096,.032*s-.002,.001),face(.096,.032*s,.001),face(.096,.032*s-.001,.003),0xe6d5c7);
        patch(s,face(.099,0,-.062),face(.094,.023*s,-.056),
              face(.094,.022*s,-.053),face(.1,0,-.054),lip);
        patch(s,face(.099,0,-.057),face(.094,.024*s,-.057),
              face(.094,.024*s,-.054),face(.101,0,-.053),0x653735);
        if(identity%3==1 || identity%5==0){
            // The player stows the sunglasses on the neckline.
            auto lens=[&](double x,double y,double z){
                return player?V(.097+x*.38,-.366+s*y,.995+shoulder+z):face(x,y*s,z);
            };
            for(int j=0;j<10;j++){
                auto oval=[&](int i,double f){
                    const double t=i*pi*.2;
                    const double y=.041+.034*std::cos(t)*f;
                    return lens(.115-.342*y,y,.002+.022*std::sin(t)*f);
                };
                patch(s,oval(j,1.),oval(j+1,1.),oval(j+1,.85),oval(j,.85),0x171617);
                auto a=oval(j,.85),b=oval(j+1,.85);
                if(s<0)std::swap(a,b);
                craft::facet(m,lens(.102,.041,.002),a,b,j<5?0x46515a:0x171b22);
            }
            patch(s,lens(.088,.072,.005),lens(.006,.088,.004),
                  lens(.006,.088,.011),lens(.088,.072,.012),0x242224);
            patch(s,lens(.116,0,.004),lens(.112,.011,.004),
                  lens(.112,.011,.01),lens(.116,0,.01),0x292524);
        }
    }
    // Rolled collar and curved shoulders. Keep the seated arms aligned
    // to the steering rim for either wheel height.
    craft::turn(m,eyes-V(.008,0,.171),{0,0,1},10,
                {{0,.065,shade(look.skin,.73)},{.099,.052,look.skin},{.107,.054}});
    constexpr Row jacket[]={{.764,-.034,.148,.172},{.937,-.031,.152,.215},
        {1.021,-.041,.136,.234},{1.057,-.035,.105,.188},{1.086,-.016,.078,.081}};
    auto torso=[&](double u,double v){
        const auto& r=jacket[int(std::round(v*4.))];
        return V(r.centre+r.depth*std::cos(2*pi*u),-.366+r.breadth*std::sin(2*pi*u),r.z+shoulder);
    };
    motorcoach::skin(m,12,4,1,look.coat,torso);
    craft::turn(m,{-.011,-.366,1.071+shoulder},{0,0,1},10,{{0,.078,look.shirt},{.022,.074,look.shirt},{.024,.048}});
    for(int s:{-1,1}){
        const V upper(-.006,-.366+s*.188,1.021+shoulder),elbow(.146,-.366+s*.209,.931+shoulder);
        const V grip(.349,-.366+s*.162,1.013+shoulder);
        craft::turn(m,upper,elbow-upper,7,{{-.044,.051,look.coat},{.04,.072,look.coat},{.199,.053,look.coat},{.21,0}});
        craft::turn(m,elbow,grip-elbow,7,{{-.015,.053,look.coat},{.158,.043,look.shirt},{.171,.041,look.skin},{.213,.032}});
        motorcoach::cushion(m,grip,{.044,.034,.047},look.skin,6);
        motorcoach::cushion(m,grip+V(-.005,-s*.022,.017),{.034,.017,.021},look.skin,5);
    }
    // Shoulder restraint crosses the jacket from the left B-pillar.
    const V belt[]={{-.12,-.731,1.141},{.054,-.568,1.061},{.102,-.491,1.021},
                    {.127,-.423,.977},{.132,-.279,.902},{.116,-.178,.821}};
    for(int i=0;i<5;++i){
        V p=belt[i]+V(0,0,shoulder),q=belt[i+1]+V(0,0,shoulder),w(0,.012,.018);
        craft::patch(m,p-w,q-w,q+w,p+w,0x28292b);
    }
    return m;
}
}

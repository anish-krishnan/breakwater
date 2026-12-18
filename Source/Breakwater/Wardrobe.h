#pragma once
#include "Life.h"
#include "WharfVisitors.h"
#include "Expression.h"

namespace bw::wardrobe {
inline constexpr int portraits=6,castCount=10;
// The first eight walkers supply the detailed face cameras and driver.
// Keep these unchanged, along with all the original district's outfits.
// Additional models are used only on ordinary walking and guest tracks.
inline int districtLook(int index,int original,bool wharf){
    if(!wharf)return original;
    if(index<Drive::walkerTotal){
        switch(index){
            case 11:case 13:case 34:case 36:return 6;
            case 9:case 12:case 22:case 30:return 7;
            case 8:case 26:case 29:case 35:return 8;
            default:return original;
        }
    }
    const int guest=index-Drive::walkerTotal;
    return guest<visitors::count?visitors::places[guest].look:original;
}
// All fitted meshes have a 1.81 m crown in bind space. Scale
// height about the sole plane and breadth across the shoulders, keeping
// the along-path stride at its physical length. The driver stays at 1:1.
struct Fit { double breadth,height; };
inline Fit fit(int scan,int outfit,bool wharf=true){
    constexpr double base[castCount]={.926,1.014,.984,.946,1.003,.934,1.002,.962,.993,.911};
    // Stand the first server tall enough to work over the fixed counter.
    const double height=wharf && scan==3 && outfit==50?1.025:base[scan]+.009*((outfit*7+scan)%9-4);
    return {.972+.012*((outfit*11+scan)%7),height};
}

inline V eyeCentre(int id){
    const auto& eyes=face::cast[visitors::places[id].look];
    return {.105,.0005*(eyes.left+eyes.right),.0005*(eyes.zLeft+eyes.zRight)};
}
// For reading, tilt the head enough to keep the top third of the screen
// in view with a relaxed downward gaze. Account for the eyes describing
// an arc around the neck as the head bows. The wrist pose stays untouched.
inline V screen(const visitors::Gesture& g){
    return g.prop+g.item.z*.032;
}
inline double readingPitch(const visitors::Gesture& g,int id){
    if(g.reading<=0.)return g.pitch;
    const V neck(.005,0,1.49),to=screen(g)-neck,eye=eyeCentre(id)-neck;
    const double distance=std::hypot(to.x,to.y,to.z);
    // In the plane perpendicular to a ten-degree downward sightline.
    const double rise=.984*eye.z+.179*eye.x;
    const double level=std::atan2(to.z,std::hypot(to.x,to.y));
    const double pitch=level+.18-std::asin(limit(rise/distance,0.,.86));
    return g.pitch+g.reading*limit(pitch-g.pitch,-.217,.09);
}

// Table guests have a seated hip rather than a standing one, and
// instances have independent stature and overall scale. Use the actual
// placement frame for a conversation, including when the player says hi.
struct GuestFrame {
    V origin,size;
    life::Basis frame;
    explicit GuestFrame(int id){
        const auto& c=visitors::places[id];
        const auto body=fit(c.look,16+id);
        size=V(1.,body.breadth,body.height)*(.957+.014*((16+id)%7));
        origin={c.x,c.y,wharfGround(c.x,c.y)};
        if(c.seat!=visitors::Seat::None)
            origin.z-=size.z*visitors::Chair::lower(c.look,size.z,c.seat==visitors::Seat::Quay);
        frame=life::yaw(c.yaw);
    }
    V point(V p)const{return origin+frame.apply({p.x*size.x,p.y*size.y,p.z*size.z});}
    V local(V p)const{
        const auto q=frame.inverse().apply(p-origin);
        return {q.x/size.x,q.y/size.y,q.z/size.z};
    }
};
inline V partnerEyes(int id){
    const auto& site=visitors::places[id];
    const int mate=site.customer>=0?site.customer:site.partner;
    if(mate<0)return {};
    return GuestFrame(id).local(GuestFrame(mate).point(eyeCentre(mate)));
}

// The material already masks on the original albedo. These secondary
// masks were fitted from the body-space and UV samples of each scan.
// A single chest band missed the tops of collars and recoloured wrists.
struct Dye { RGB color; double strength; };
inline Dye dye(int scan,int outfit,V p,bool driver,bool wharf=true){
    constexpr RGB colors[]={0x1e5348,0x903520,0xb8905b,0x1b2d49,0x475230,
        0x713042,0x375e7b,0x3a3441,0x96795a,0x424e54,0x729087,0x702a19,0x948e81};
    constexpr int n=int(sizeof(colors)/sizeof(colors[0]));
    RGB ink=driver?0xaa2941:colors[(outfit*7+scan*3)%n];
    if(!driver && outfit<6 && outfit!=1)return {ink,0.};
    const double side=std::abs(p.y);
    const auto fade=[](double start,double end,double x){return life::smooth((x-start)/(end-start));};
    double mask=0.;
    switch(scan){
        case 0:{
            // The clasped hands lie well forward of the skirt.
            const double hand=fade(.141,.182,p.x)*(1.-fade(.986,1.04,p.z));
            const double neck=(1.-fade(.068,.095,side))*fade(1.468,1.504,p.z);
            mask=fade(.957,1.04,p.z)*(1.-hand)*(1.-neck)*(1.-fade(1.522,1.545,p.z));
            break;
        }
        case 1:
            mask=fade(.92,.975,p.z)*(1.-fade(1.536,1.564,p.z));
            break;
        case 2:
            mask=fade(.813,.866,p.z)*(1.-fade(1.586,1.612,p.z));
            break;
        case 3:{
            if(wharf && outfit==50)ink=0x5a82b1;
            // The long red cuffs finish at the wrist. Leave palm and
            // collarbone neutral, including when the hand waves.
            const double collar=std::max(fade(.034,.069,side),1.-fade(-.064,.004,p.x));
            mask=fade(.903,.942,p.z)*(1.-fade(1.48+.034*collar,1.503+.043*collar,p.z));
            break;
        }
        case 4:
            // Black hoodie with pale denim. The material mask isolates
            // this scan's jeans, not its sweatshirt. Preserve white shoes.
            mask=fade(.12,.18,p.z)*(1.-fade(.904,.937,p.z));
            ink=(outfit%3==0)?0x4c6b88:(outfit%3==1)?0x393d41:0xa0aab2;
            break;
        case 5:
            mask=fade(.832,.89,p.z)*(1.-fade(1.562,1.587,p.z));
            break;
        case 6:case 8:
            if(scan==8 && p.z>.881){
                // Local looks at the lagoon, ship's wheel, and fishing fleet.
                // The teal-keyed material only lifts the knit above the belt.
                switch(outfit){
                    case 26:ink=0xe7bb72;break;
                    case 33:ink=0x7e9bbf;break;
                    case 39:ink=0xc9463a;break;
                    case 49:ink=0x67724c;break;
                    case 51:ink=0x55708e;break;
                    case 29:ink=0x465684;break;
                    default:ink=outfit%2?0x97677c:0x4ca0ad;break;
                }
                // The rear of the knit rises 5 cm higher than its front.
                // Chroma gating keeps the exposed neck clear of the dye.
                const double rear=1.-fade(.013,.069,p.x);
                mask=fade(.887,.94,p.z)*(1.-fade(1.526+.047*rear,1.546+.043*rear,p.z));
                break;
            }
            // Chinos and denim. Keep dye off the dangling hands.
            mask=fade(.166,.217,p.z)*(1.-fade(.825,.866,p.z))*(1.-fade(.143,.171,side)*fade(.696,.731,p.z));
            ink=outfit%3==0?0x3e4b55:outfit%3==1?0xb2a486:0x526444;
            mask*=scan==6?.58:.74;
            break;
        case 7:
            // The atlas mask keys only the green shirt.
            if(outfit==17)ink=0xd87e4d;  // seafood counter
            if(outfit==35)ink=0xa96387;  // Beach stop
            mask=fade(.976,1.016,p.z)*(1.-fade(1.504,1.531,p.z));
            break;
        case 9:break; // Sweater, silver hair and clasped hands left intact.
    }
    return {ink,mask*(driver?.83:scan==4?.87:.966)};
}

// Project an 80 cm pattern piece onto the shirt in bind space. The
// front and back panels share the shoulder seam. Tuck the weave into
// the armpits and pull the sleeve grain forward around the elbow.
struct Pattern { double u,v,weight; };
inline Pattern pattern(V p,int scan){
    const auto fade=[](double from,double to,double z){return life::smooth((z-from)/(to-from));};
    const double side=std::abs(p.y);
    const double sleeve=scan==2?fade(.142,.173,side):fade(.145,.187,side);
    const double cuff=scan==2?1.235+.036*fade(.192,.271,side):scan==1?1.019:.937;
    const double hem=scan==0 || scan==7?.993:.916;
    double lower=hem+(cuff-hem)*sleeve,coverage=1.;
    if(scan==1)lower=1.034-.04*fade(-.116,.095,p.x)+.024*fade(.076,.131,side);
    if(scan==2){
        // This shirt has bare forearms folded across its placket. Their
        // fingertips cross the midline, well inside the sleeve cut.
        const double wrist=.159-.059*fade(.078,.15,side)-.137*fade(.14,.17,side);
        const double palm=fade(wrist-.02,wrist,p.x);
        const double start=.998+.47*side;
        const double clasp=fade(start-.012,start,p.z)*(1.-fade(1.174,1.202,p.z));
        coverage-=palm*clasp;
    }
    const double opening=scan==3?1.457:scan==0 || scan==7 || scan==5?1.422:1.49;
    const double upper=opening+std::max(fade(.064,.13,side),1.-fade(-.11,.0,p.x))*(1.512-opening);
    const double body=coverage*fade(lower,lower+.048,p.z)*(1.-fade(upper,upper+.046,p.z));
    const double shift=std::copysign(.21*sleeve,p.y)*p.x;
    const double grain=p.y+shift+.003*std::sin(p.z*29.+p.x*7.);
    const double fall=.013*sleeve+.036*std::abs(p.x)+.006*std::sin(17.*p.y+6.*p.z);
    return {.5+grain*1.25,(1.58-p.z+fall)*1.25,body};
}

// Both cuts need a continuous projection over the back and temples.
// The dark one extends below the shoulders. The silver ends sit at the
// nape. Stretch a quiet strip of the shared fabric sample along the fall
// of the hair, away from the stitched yoke and sleeve seams.
inline Pattern locks(V p,int scan){
    const double x=p.x,y=p.y,z=p.z;
    const double back=life::smooth((-.027-x)/.037);
    const double flank=life::smooth((std::abs(y)-.033)/.04);
    const double scalp=life::smooth((z-1.678)/.053);
    const double sideHair=flank*life::smooth((z-1.44)/.075);
    const double ends=scan==9?life::smooth((z-1.416)/.051):life::smooth((z-1.019)/.038);
    double weight=ends*std::max({back,sideHair,scalp});
    if(scan==6){
        const double beard=life::smooth((x-.019)/.037)*life::smooth((z-1.53)/.041)*
                           (1.-life::smooth((z-1.626)/.031));
        const double fade=life::smooth((z-1.609)/.062);
        const double sideburn=flank*life::smooth((.077-x)/.026);
        weight=std::max({beard,fade*std::max(back,sideburn),life::smooth((z-1.716)/.038)});
    }
    const double curl=.009*std::sin(z*34.+y*16.)+.0037*std::sin(z*52.-x*27.);
    // Follow the scalp around the sides, rather than folding the
    // projection over the temple. Blend back to the lateral axis at
    // the frontal part, where atan2 jumps from +pi to -pi. Widen the
    // crown transition and resolve finer fibres at the long dark nape.
    const double angle=std::atan2(y,.023-x);
    // Leave the exposed silver wave cylindrical over the ear. A
    // transition here curls the neighbouring fibres into a closed loop.
    const double temple=scan==9?life::smooth((std::abs(angle)-2.23)/.91):
                                life::smooth((std::abs(angle)-1.68)/1.46);
    const double flow=.077*angle*(1.-temple)+(scan==9?2.54:1.49)*y*temple;
    const double crown=life::smooth((z-1.707)/.093);
    const double sweep=scan==6?1.61*y+.43*x+.43*curl:
        (scan==7?2.20:1.29)*((1.-crown)*flow+.92*crown*y+.61*curl);
    return {.5+sweep,.461+.096*(z-1.58)+.058*x,weight};
}

// The scan's clasp meets the waistband. Ease the outer knuckles forward
// without moving the fabric on the other side of the welded seam.
inline V clasp(V p){
    const double side=std::abs(p.y);
    const double edge=.113-.053*life::smooth((side-.045)/.096);
    const double palm=life::smooth((p.x-edge)/.044)*life::smooth((p.z-.963)/.041)*
                      (1.-life::smooth((p.z-1.06)/.083));
    return p+V(.024,0,.012)*palm;
}
inline Mesh watch(){
    Mesh m;
    constexpr RGB leather=0xa0442c22,casework=0x638c704d,dial=0x3a27343c;
    const V centre(.129,.098,1.088);
    const auto axis=V(-.61,.84,.48).unit();
    const auto across=axis.cross({.78,.55,.41}).unit();
    const auto up=across.cross(axis);
    auto rim=[&](int k,double offset){
        const double t=2.*pi*k/20.;
        return centre+axis*offset+up*(.033*std::cos(t))+across*(.031*std::sin(t));
    };
    for(int i=0;i<20;++i)
        m.quad(rim(i,-.011),rim(i+1,-.011),rim(i+1,.011),rim(i,.011),leather);
    const auto face=centre+up*.035;
    m.pole(face-up*.006,face+up*.003,.018,casework,16);
    m.pole(face+up*.003,face+up*.005,.014,dial,14);
    for(auto direction:{axis*.011,across*.008}){
        const auto start=face+up*.0055;
        const auto side=up.cross(direction).unit()*.001;
        m.quad(start-side,start+direction-side,start+direction+side,start+side,0x70ddc095);
    }
    return m;
}

enum class Item { None, WatchCap, BallCap, Daypack, Shades };
// Unreal composes a child rotation and a non-uniform parent scale as
// one transform. Put the rotation centre inside each accessory so that
// the tiny residual shear is proportional to hat size, not body height.
inline V centre(Item item,int scan,bool watch){
    if(watch)return {.129,.098,1.088};
    if(item==Item::Shades)return {.10,0.,1.676};
    if(item==Item::Daypack)return {-.114,0.,1.312};
    return {scan==8?.052:scan==1?.025:.016,0.,1.74};
}
inline Item choose(int scan,int outfit){
    // Short-haired heads have enough clearance to turn under a fitted
    // brim. The pack templates fit the two hoodies and the long sleeves.
    if(scan==6)return Item::Shades;
    if(scan==8 && (outfit==26 || outfit==51))return Item::BallCap;
    if(scan==8 && outfit==39)return Item::WatchCap;
    if(scan==1 || scan==2){
        if(outfit%7==0 && outfit>0)return Item::WatchCap;
        if(outfit%8==3 || outfit==37)return Item::BallCap;
        if(scan==1 && outfit%5==2)return Item::Daypack;
    }
    if((scan==4 && outfit%4==1) || (scan==5 && outfit%5==0))return Item::Daypack;
    return Item::None;
}
inline Mesh headwear(int scan,int outfit,bool brim){
    Mesh m;
    const double x=scan==8?.052:scan==1?.025:.016;
    const double w=scan==1?.088:.096;
    constexpr RGB navy=0x25323d,cloud=0xbeb49e;
    const RGB main=scan==8 && !brim?0x243454:brim?(outfit%2?navy:0x6d3426):(outfit%2?0x6f3c22:0x394238);
    if(!brim){
        // Rolled rib-knit cuff, sloping up above the eyebrow. Break the
        // highlight over each raised wale without adding another material.
        const RGB rib=scan==8?0x465877:outfit%2?0x8c5531:0x52604b;
        const RGB fold=scan==8?0x121e39:outfit%2?0x482712:0x222c25;
        life::loft(m,16,{{1.711,x,0,.113,w+.001,fold},{1.747,x-.003,0,.114,w+.002,main},
            {1.789,x-.007,0,.109,w-.003,main},{1.822,x-.011,0,.084,w-.022,main},
            {1.842,x-.018,0,.049,.044,main},{1.849,x-.028,0,.019,.016,main}});
        struct Row {double z,r;RGB color;};
        const Row cuff[]={{1.689,-.005,fold},{1.684,.002,main},{1.691,.008,rib},
                          {1.737,.007,rib},{1.745,-.002,fold}};
        constexpr int segments=46;
        auto stitch=[&](int i,int row){
            const auto layer=cuff[row];
            const double t=i*2.*pi/segments;
            const double edge=life::smooth((layer.z-1.681)/.013);
            const double r=layer.r+(i%2?.0016:-.0016)*edge;
            const double dip=.008*std::cos(t+.24)+.0018*std::sin(3.*t-.66)+(scan==2?.007:0.);
            // Roll the cuff up on the bald scan. Its eyebrows are high
            // and a level band obscures the eyes when reading a screen.
            const double lift=scan==8?life::smooth(.57+.67*std::cos(t))*(row<2?.006:.015):0.;
            const V p{x+(.114+r)*std::cos(t),(w+r-.001)*std::sin(t),layer.z+dip+lift};
            const double slope=i%2?.24:-.24;
            const V n{std::cos(t+slope),std::sin(t+slope),
                      row==0?-1.81:row==1?-.62:row==4?1.3:.07};
            return Vertex{p,n.unit(),i%2?layer.color:row==0 || row==4?fold:main};
        };
        for(int k=0;k<segments;k++)for(int row=0;row<4;row++){
            const auto a=stitch(k,row),b=stitch(k+1,row),c=stitch(k+1,row+1),d=stitch(k,row+1);
            m.data.insert(m.data.end(),{a,b,c,a,c,d});
        }
        const double label=scan==8?1.733:1.718;
        m.box({x+.117,-.032,label},.006,.033,.024,cloud,-.31);
        m.box({x+.121,-.033,label+.003},.003,.021,.004,main,-.31);
        m.box({x+.121,-.033,label-.003},.004,.014,.003,fold,-.31);
        return m;
    }
    const double top=1.836;
    life::loft(m,20,{
        {1.698,x,0,.112,w,main},{1.714,x,0,.114,w+.002,main},
        {1.756,x-.004,0,.111,w+.001,main},{1.788,x-.006,0,.105,w-.004,main},
        {1.811,x-.006,0,.087,w-.018,main},{top-.008,x-.006,0,.042,.034,main},
        {top,x-.006,0,.015,.013,main}
    });
    {
        life::loft(m,8,{{top-.003,x-.006,0,.009,.009,navy},{top+.004,x-.006,0,.007,.007,navy}});
        // Curved visor, anchored at the temples. A dark underside
        // and contrasting edge keep the thickness visible in backlight.
        auto point=[&](int i,bool out,bool bottom){
            const double t=(i-7.)/7.;
            return V(x+(out?(scan==8?.172:.182)-.102*t*t:.076),.084*t,
                1.713-.027*t*t-(out?.015*(1.-t*t):0.)-(bottom?.005:0.));
        };
        for(int i=0;i<14;i++){
            auto a=point(i,false,false),b=point(i,true,false),c=point(i+1,true,false),d=point(i+1,false,false);
            auto e=point(i,false,true),f=point(i,true,true),g=point(i+1,true,true),h=point(i+1,false,true);
            m.quad(a,b,c,d,main);m.quad(f,e,h,g,navy);
            m.quad(b,f,g,c,0x8b806c);
        }
        // Six narrow felled seams follow the crown into the top button.
        // A wraparound lower band carries the sliding tab and brass clasp.
        const RGB seam=outfit%2?0x414d59:0x804430;
        constexpr double rings[][4]={{1.71,0.,.115,.003},{1.756,-.004,.112,.002},
            {1.788,-.006,.106,-.003},{1.811,-.006,.088,-.017},
            {1.828,-.006,.043,-.053},{1.836,-.006,.015,-.074}};
        for(int i=0;i<6;i++){
            auto panel=[&](int j,double side){
                const auto& ring=rings[j];
                const double a=pi*(i+.5)/3.+side*.0012/ring[2];
                return V(x+ring[1]+ring[2]*std::cos(a),(w+ring[3])*std::sin(a),ring[0]);
            };
            for(int k=0;k<5;k++)m.quad(panel(k,-1),panel(k,1),panel(k+1,1),panel(k+1,-1),seam);
        }
        auto strap=[&](int i,double z){
            const double t=pi+(i-8)*.123;
            return V(x+.115*std::cos(t),(w+.004)*std::sin(t),z);
        };
        for(int i=0;i<16;i++)
            m.quad(strap(i,1.699),strap(i+1,1.699),strap(i+1,1.713),strap(i,1.713),seam);
        m.box({x-.116,.017,1.706},.006,.016,.018,0x997a50);
        m.box({x-.119,.017,1.706},.002,.009,.011,main);
        // Small embroidered patch, free of branding.
        m.box({x+.112,0.,1.751},.004,.035,.024,cloud);
        m.box({x+.115,0.,1.753},.002,.023,.008,main);
    }
    return m;
}

// Dark lenses for the salt-and-pepper knitwear model. Fit a curved
// acetate rim to its scanned bridge, then run the temples above the ears.
// The fourth byte is surface roughness for M_Quay.
inline Mesh sunglasses(){
    Mesh m;
    constexpr RGB rim=0x581f1915,lens=0x2a26313b,pin=0x63917b57;
    constexpr double profile[][2]={
        {-26,18},{-11,21},{15,21},{29,18},{33,13},{30,-6},
        {24,-16},{16,-21},{-12,-21},{-21,-16},{-28,-3},{-30,10}
    };
    m.box({.149,0.,1.688},.009,.024,.007,rim);
    for(double s:{-1.,1.}){
        auto frame=[&](int i,double mult,double dx){
            const double y=.0385+profile[i][0]*mult*.001;
            const double z=1.676+profile[i][1]*mult*.001;
            return V(.153+dx-3.8*y*y,s*y,z);
        };
        auto index=[&](int i){return (s<0?i:12-i)%12;};
        const V middle(.15,s*.0385,1.676);
        for(int i=0;i<12;i++){
            const int j=index(i),k=index(i+1);
            const auto a=frame(j,1.,0.),b=frame(k,1.,0.);
            const auto c=frame(k,.85,-.001),d=frame(j,.85,-.001);
            const auto e=frame(j,1.,-.007),f=frame(k,1.,-.007);
            m.quad(a,b,c,d,rim);
            m.quad(e,f,b,a,rim);
            m.tri(middle,d,c,lens);
            m.tri(middle,f,e,lens);
        }
        m.box({.128,s*.070,1.689},.019,.011,.01,rim);
        m.box({.138,s*.071,1.689},.003,.005,.004,pin);
        m.box({.071,s*.079,1.689},.122,.008,.009,rim,-.134*s);
        m.box({.017,s*.083,1.683},.021,.009,.017,rim,.3*s);
    }
    return m;
}

inline Mesh pack(int scan,int outfit){
    Mesh m;
    constexpr RGB base=0x22292d,zip=0x191d21,tape=0x363d40;
    constexpr RGB shell[]={0x273e4b,0x7e4931,0x524939,0x2c4741,0x633336};
    const RGB fabric=shell[outfit%5];
    // Padded shell, storm flap, front pocket and sewn tag. Leave the
    // bottom above the belt to clear the pelvis as the torso twists.
    life::loft(m,14,{
        {1.043,-.195,0,.061,.103,base},{1.066,-.201,0,.091,.135,base},
        {1.112,-.209,0,.106,.151,base},{1.137,-.209,0,.108,.153,fabric},
        {1.361,-.207,0,.101,.147,fabric},{1.427,-.199,0,.088,.126,fabric},
        {1.46,-.189,0,.054,.078,fabric},{1.467,-.187,0,.029,.049,zip}
    });
    life::loft(m,12,{
        {1.091,-.283,0,.034,.088,fabric},{1.115,-.284,0,.055,.117,fabric},
        {1.25,-.285,0,.054,.114,fabric},{1.256,-.285,0,.055,.113,zip},
        {1.264,-.285,0,.054,.112,zip},{1.29,-.283,0,.039,.085,fabric}
    });
    m.box({-.341,0,1.19},.007,.063,.033,0xb2a18a);
    m.box({-.346,0,1.19},.004,.042,.012,base);
    m.box({-.337,.044,1.239},.009,.009,.046,0xa09e91,-.3);
    for(double s:{-1.,1.}){
        // Sewn webbing follows a profile taken at each shoulder.
        auto profile=[&](double shirt,double heavy,double light){
            return scan==1?shirt:scan==4?heavy:light;
        };
        const V path[]={{-.187,s*.091,1.433},{-.11,s*.111,profile(1.486,1.516,1.516)},
            {-.04,s*.113,profile(1.535,1.56,1.558)},{.022,s*.11,profile(1.512,1.529,1.51)},
            {profile(.065,.074,.059),s*.108,1.469},{profile(.099,.11,.099),s*.114,1.398},
            {profile(.121,.134,.14),s*.115,1.312},{profile(.115,.136,.146),s*.111,1.21},
            {profile(.099,.119,.117),s*.138,1.143},{-.11,s*.159,1.114},{-.191,s*.135,1.118}};
        V left{},right{},under{};
        for(int i=0;i<=10;i++){
            const double w=i<8?.024:.014;
            const V axis=(path[std::min(10,i+1)]-path[std::max(0,i-1)]).unit();
            const V n=axis.cross({0,1,0}).unit();
            const V width=n.cross(axis)*w;
            const V a=path[i]-width,b=path[i]+width,c=path[i]-n*.017;
            if(i){
                m.quad(left,a,b,right,i==8?base:tape);
                m.quad(left,under,c,a,zip);
                m.quad(b,c,under,right,zip);
            }
            left=a;right=b;under=c;
        }
        m.box(path[6],.023,.057,.026,base);
    }
    return m;
}
}

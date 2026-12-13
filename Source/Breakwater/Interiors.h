#pragma once
#include "Street.h"

namespace bw::port_arch {
// Packed roughness selects a satin or linen surface, separate from stucco.
inline bool isTextile(RGB hue){
    return (hue>>24)==0xe0 || (hue>>24)==0xe1 || hue==0xdde9d2b8;
}
constexpr RGB linen=0xe0faf1e6, piping=0xe1f4eadd;
constexpr RGB textiles[]={0xe0537776,0xe09b5039,0xe0b58e55,0xe0405d72};

// Tufted cushion with a hem, pinched corners and continuous normals. Circles
// raised to a fractional power round the corners of each horizontal band.
inline void pillow(Mesh& m,V base,V a,V b,V c,RGB tint,int segments=12){
    struct Surface{V p,n;};
    auto band=[&](int j,int layer){
        double t=(j+.5)*2*pi/segments;
        double u=std::cos(t),v=std::sin(t);
        double dx=std::copysign(std::pow(std::abs(u),.46),u);
        double dy=std::copysign(std::pow(std::abs(v),.51),v);
        double r=layer==0?.69:layer==1?.98:layer==2?1.:.77;
        double lift=layer==0?-.85:layer==1?-.19:layer==2?.02:.84;
        V n=(a.unit()*(u*u*u)+b.unit()*(v*v*v)).unit();
        const V z=c.unit();
        n=(n+z*(layer==0?-3.:layer==1?-.41:layer==2?.31:3.3)).unit();
        return Surface{base+a*(dx*r)+b*(dy*r)+c*(lift-.19*std::abs(dx*dy)),n};
    };
    auto face=[&](Surface x,Surface y,Surface z,RGB col){
        for(auto pt:{x,y,z})m.data.push_back({pt.p,pt.n,col});
    };
    for(int j=0;j<segments;j++){
        Surface l=band(j,0),r=band(j+1,0);
        face(r,l,{base-c,c.unit()*-1.},tint);
        for(int k=1;k<=3;k++){
            Surface s=band(j+1,k),t=band(j,k);
            RGB colour=k==2?piping:tint;
            face(l,r,s,colour);face(l,s,t,colour);
            l=t;r=s;
        }
        face(l,r,{base+c,c.unit()},tint);
    }
}

// Coordinates are relative to the window centre. The opaque shell is also
// used by the light baker. Only the optional outer sheet is drawn separately.
inline void room(Mesh& m, Mesh& glow, Mesh* glasswork, V centre, double sign,
                 double width, double height, int serial, RGB trim, RGB frame) {
    const double w=width*.5,h=height*.5;
    const V axis(sign,0,0),out(0,sign,0),up(0,0,1);
    auto p=[&](double x,double y,double z){return centre+axis*x+out*y+up*z;};
    auto panel=[&](Mesh& dest,double x,double y,double z,double sx,double sz,RGB ink){
        dest.quad(p(x-sx*.5,y,z-sz*.5),p(x-sx*.5,y,z+sz*.5),
                  p(x+sx*.5,y,z+sz*.5),p(x+sx*.5,y,z-sz*.5),ink);
    };
    auto box=[&](double x,double y,double z,double sx,double sy,double sz,RGB ink){
        m.box(p(x,y,z),sx,sy,sz,ink);
    };
    constexpr RGB oak=0x906447,walnut=0x563b34,brass=0xb38953,iron=0x313036;
    const RGB fabric=textiles[serial%4];
    const bool suite=width>2.7;
    const bool study=!suite && serial%3==0;
    const int hand=(serial%2?1:-1);
    // Split the jambs, head, sill and back wall so nearby fixtures can
    // illuminate a small region without flattening the entire wall.
    const double jamb=suite?.043:.112,bead=suite?.028:.046;
    for(int k:{-1,1}){
        panel(m,0,.042,k*(h+.0475),width+2*jamb,.095,trim);
        panel(m,k*(w+jamb*.5),.042,0,jamb,height,trim);
        panel(m,0,.047,k*(h+.0215),width+2*bead,.043,iron);
        panel(m,k*(w+bead*.5),.047,0,bead,height,iron);
        for(int j=0;j<3;j++){
            const double a=.047-j*.88,b=a-.88;
            for(int i=0;i<2;i++){
                double x=w*(i-1),z=h*(i-1);
                V s=p(k*w,a,z),t=p(x,a,k*h);
                V across=out*(b-a);
                if(k==1){
                    m.quad(s,s+across,s+across+up*h,s+up*h,frame);
                    m.quad(t,t+axis*w,t+axis*w+across,t+across,0xddd0b8);
                }else{
                    m.quad(s,s+up*h,s+across+up*h,s+across,frame);
                    m.quad(t,t+across,t+axis*w+across,t+axis*w,oak);
                }
            }
        }
    }
    if(glasswork)panel(*glasswork,0,.053,0,width,height,0x91b3bc);
    for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++)
        panel(m,x*width/3,-2.593,z*height/3,width/3,height/3,
              study?0x8b958f:serial%3==1?0xc4a07c:0xd3ba97);

    // Linen folds stand in separate planes from the reveal and glazing.
    // A narrow return hides the track from viewers looking up from the street.
    const int folds=2+serial%3;
    for(int k:{-1,1}){
        const double step=w*(k==hand?.095:.053);
        for(int j=0;j<folds*2;j++){
            auto seam=[&](int index,double z){
                const double x=k*(w-.012-index*step*.5*(1.-.043*std::sin(z*3.)));
                return p(x,-.153-.072*(index%2),z);
            };
            V a=seam(j,-h+.012),b=seam(j+1,-h+.012),c=seam(j+1,h),d=seam(j,h);
            if(k==1)m.quad(a,b,c,d,j%2?0xd1b491:0xf6e5c5);
            else m.quad(b,a,d,c,j%2?0xbca687:0xf3dec1);
        }
    }
    box(0,-.135,h-.048,width,.248,.096,walnut);
    // Recessed face behind a picture rail, with a framed coastal print.
    double artX=-hand*w*.26,artZ=.165*h;
    panel(m,artX,-2.56,artZ,w*.96,.77*h,walnut);
    panel(m,artX,-2.548,artZ,w*.88,.672*h,0xe3d8bc);
    panel(m,artX,-2.537,artZ,w*.745,.537*h,fabric);
    panel(m,artX,-2.524,artZ-.105*h,w*.745,.188*h,0x2e5258);
    for(int j=0;j<3;j++)
        panel(m,artX-.09*w,-2.51,artZ-.052*h*j,.23*w-.042*w*j,.019,0xf1b97c);
    // Low furniture also casts silhouettes onto bright wall washes.
    if(suite){
        box(0,-2.472,-h+.578,width*.85,.127,1.156,walnut);
        box(0,-1.573,-h+.235,1.591,1.873,.47,oak);
        box(0,-1.563,-h+.539,1.628,1.879,.164,0xdde9d2b8);
        // Fold the mattress cover over three edges, allowing the blanket to
        // lie on top with a narrow contrast stripe, slightly off square.
        constexpr double cols[]={-.902,-.855,-.771,-.421,-.113,.283,.712,.841,.895};
        constexpr double drop[]={-.314,-.056,0,0,0,0,0,-.053,-.296};
        constexpr double rows[]={-2.393,-1.754,-1.644,-1.186,-1.14,-.821,-.783,-.651,-.587,-.548};
        auto duvet=[&](int i,int j){
            double a=cols[i],b=rows[j];
            double ripple=.012*std::sin(11*a+4*b+serial)+.009*std::sin(6*a-8*b);
            double rise=j==1?.053:j==8?-.067:j==9?-.322:0;
            return p(a+.01*std::cos(5*b+serial),b+.014*a,-h+.697+drop[i]+rise+ripple);
        };
        for(int j=0;j<9;j++)for(int i=0;i<8;i++){
            RGB color=j==4?fabric:j==3 || j==5?0xdde9d2b8:linen;
            m.quad(duvet(i,j),duvet(i+1,j),duvet(i+1,j+1),duvet(i,j+1),color);
        }
        for(int k:{-1,1}){
            V normal=(up*.93+out*.37).unit();
            pillow(m,p(k*.403,-2.123,-h+.828),axis*.378+out*(k*.024),
                    (out*.93-up*.37)*.251,normal*.13,linen);
            if(k==hand){
                // Floating drawer with a pair of hardbacks and a reading light.
                const double u=k*1.198;
                box(u,-2.138,-h+.507,.481,.471,.193,walnut);
                box(u,-1.895,-h+.497,.161,.02,.022,brass);
                for(int j=0;j<2;j++)
                    box(u+.018*j,-2.043,-h+.629+.05*j,.233,.156,.05,j?0xeacda1:0x295955);
                box(u,-2.311,-h+.773,.037,.032,.348,brass);
                glow.pole(p(u,-2.278,-h+.887),p(u,-2.278,-h+1.068),.124,0xdc9856,8);
            }
        }
    }else{
        box(0,-2.156,-h+.356,width*.83,.565,.711,walnut);
        box(0,-2.148,-h+.738,width*.88,.664,.058,oak);
        for(int k:{-1,1}){
            panel(m,k*w*.402,-1.861,-h+.39,w*.764,.589,study?oak:fabric);
            panel(m,k*w*.174,-1.845,-h+.49,.046,.128,brass);
        }
        for(int k=0;k<3;k++)box(-hand*w*.44,-2.16,-h+.801+.064*k,
                                  .418-.038*k,.28,.064,k%2?0xeee2c9:fabric);
    }
    // Suspended linen drum with a brighter recessed diffuser and bronze rim.
    // The lower face matters most from the driver's low viewing angle.
    const double x=hand*w*.38,y=-.79-(serial%3)*.268,z=h*.277,r=study?.193:.244;
    box(x,y,(z+h)*.5,.018,.018,h-z,iron);
    const int sides=suite?16:12;
    const double upperR=r*(serial%3==0?.92:.66);
    box(x,y,h-.034,.122,.122,.068,iron);
    auto ring=[&](int k,double radius,double dz){
        const double angle=k*2*pi/sides;
        return p(x+radius*std::cos(angle),y+radius*std::sin(angle),z+dz);
    };
    for(int k=0;k<sides;k++){
        m.quad(ring(k,upperR,.277),ring(k+1,upperR,.277),ring(k+1,upperR,.289),ring(k,upperR,.289),brass);
        glow.quad(ring(k,r,0),ring(k+1,r,0),ring(k+1,upperR,.277),ring(k,upperR,.277),
                  study?0xc4b596:serial%3?0xe9aa69:0xf4c48a);
        m.quad(ring(k,r,-.026),ring(k+1,r,-.026),ring(k+1,r,0),ring(k,r,0),brass);
        glow.tri(p(x,y,-.024+z),ring(k+1,r,-.024),ring(k,r,-.024),0xffeab4);
    }
}
} // namespace bw::port_arch

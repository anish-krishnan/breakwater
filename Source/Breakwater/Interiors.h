#pragma once
#include "Street.h"

namespace bw::port_arch {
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
    const RGB textiles[]={0x527572,0x994633,0xb8904f,0x4a596a};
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
        box(0,-1.573,-h+.235,1.631,1.873,.47,oak);
        box(0,-1.563,-h+.567,1.712,1.909,.214,0xeee2c9);
        // A woven runner drapes down both sides. The cushions are pinched
        // at the gusset and swell towards the centre, with a slight lean.
        box(0,-.929,-h+.686,1.731,.467,.027,fabric);
        for(int k:{-1,1}){
            V a0=p(k*.8655,-1.1625,-h+.686),b0=a0+out*.467;
            if(k<0)std::swap(a0,b0);
            m.quad(a0-up*.255,b0-up*.255,b0,a0,fabric);
            const V centreP=p(k*.403,-2.165,-h+.803);
            auto skin=[&](int j,double side){
                const double a=pi*(j+.5)/4.;
                const double dx=std::clamp(1.28*std::cos(a),-1.,1.);
                const double dy=std::clamp(1.28*std::sin(a),-1.,1.);
                return centreP+axis*(dx*.382)+out*(dy*.206-.018*k*dx)
                       +up*(.026*side-.064*dy-.014*std::abs(dx*dy));
            };
            for(int j=0;j<8;++j){
                V a=skin(j,-1.),b=skin(j+1,-1.),c=skin(j+1,1.),d=skin(j,1.);
                m.quad(a,b,c,d,0xd7c6aa);
                m.tri(d,c,centreP+up*.147,0xf8ecda);
                m.tri(b,a,centreP-up*.126,0xd7c6aa);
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
    auto ring=[&](int k,double radius,double dz){
        return p(x+radius*std::cos(pi*k/4),y+radius*std::sin(pi*k/4),z+dz);
    };
    for(int k=0;k<8;k++){
        glow.quad(ring(k,r,0),ring(k+1,r,0),ring(k+1,r*.71,.277),ring(k,r*.71,.277),
                  study?0xc4b596:serial%3?0xe9aa69:0xf4c48a);
        m.quad(ring(k,r,-.026),ring(k+1,r,-.026),ring(k+1,r,0),ring(k,r,0),brass);
        glow.tri(p(x,y,-.024+z),ring(k+1,r,-.024),ring(k,r,-.024),0xffeab4);
    }
}
} // namespace bw::port_arch

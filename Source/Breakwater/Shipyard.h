#pragma once
#include "Frontages.h"
#include "Riprap.h"

namespace bw::shipyard {
// Outward-facing sheet, u along the wall, v up. The port's north-facing
// elevations run west to east. Projected masonry and wood use the same
// scan keys as the boulevard.
inline void sheet(Mesh& m,V p,V u,V v,RGB tint){
    m.quad(p,p+v,p+u+v,p+u,tint);
}

// Worn turning circle and delivery spurs coming in from the two gates.
// Wet ballast at the low edge gathers below rust-stained scuppers.
inline RGB grit(double x,double y){
    const double noise=.41*std::cos(x*.42+y*.61)+.37*std::sin(x*1.88-y*1.02)+.22*std::sin(y*2.54+x*.38);
    const double lane=std::hypot(std::max(0.,std::abs(x-60.)-10.),y+109.)-10.;
    auto rut=[](double offset){
        double d=std::abs(offset)-.83;
        return std::exp(-d*d*6.8);
    };
    const double wear=rut(lane+.22*noise)*(1.+.24*noise);
    double spur=std::abs(x-60.)-20.+.51*std::sin(y*.49)+.18*noise;
    const double tracks=std::max(wear,rut(spur)*limit((y+127.)*.24,0.,.84));
    const double trough=-y-127.+noise;
    const double wet=limit(trough*.39,0.,1.);
    const double drain=std::remainder(x-31.,14.);
    double wash=std::exp(-.29*drain*drain-.19*(trough-.31)*(trough-.31));
    const double edge=std::max({25.-x,x-95.,y+109.,-130.-y});
    double dust=limit(1.+edge*.78+.32*noise,0.,1.);
    if(y>-111. && driveway(x))dust=0.;
    const double value=limit(226.+29*noise-58*tracks-52*wet-61*wash+17*dust,104.,243.);
    return (RGB(value+6+6*dust)<<16)|(RGB(value-11*wash)<<8)|RGB(value-9-25*wash-10*dust);
}

// Two flush loading pads on the crane and workshop side. The iron trench
// drains and chipped exclusion hatching stay below the dynamic skid marks.
inline void loading(Mesh& m){
    const V east(1,0,0),north(0,1,0);
    auto strip=[&](double x,double y,double z,double w,double h,RGB tint){
        V p(x,y,z);
        m.quad(p,p+east*w,p+east*w+north*h,p+north*h,tint);
    };
    constexpr RGB oxide=0x8d5837,iron=0x414449,voids=0x1c2424,paint=0xe4b04c;
    for(double x:{31.,45.,59.,73.,87.}){
        strip(x-1.41,-128.54,.126,2.82,.67,oxide);
        strip(x-1.35,-128.49,.129,2.7,.57,voids);
        for(int j=0;j<25;j++){
            double dx=x-1.339+j*.109;
            strip(dx,-128.485,.133,.064,.56,j%7?0x737472:oxide);
        }
        for(double dx:{-1.355,-.471,.411,1.294})
            strip(x+dx,-128.51,.137,.065,.61,iron);
        strip(x-1.38,-128.24,.137,2.76,.054,iron);
    }
    for(double x:{40.,80.}){
        // A filled joint bed beneath individual worn slabs. The short
        // splinters extend the paint past the broken edge of each stripe.
        strip(x-7.02,-127.31,.125,14.04,3.42,iron);
        for(int j=0;j<7;j++){
            double left=x-6.99+2.*j;
            strip(left,-127.29,.129,1.976,3.38,j%3?0x978e7e:0xbdb3a0);
            for(double dy:{-127.24,-124.12})
                strip(left+.064,dy,.134,j%3?1.886:1.527,.135,j%2?paint:0xc69144);
        }
        for(int i=0;i<16;i++){
            double start=x-6.89+.755*i;
            V a(start,-127.076,.135),b=a+V(2.32,2.89,0),w(.205,0,0);
            V cut=(b-a)*(.18+.11*((i*5)%7));
            V p=a+cut,q=p+(b-a)*(.013+.015*(i%5));
            RGB faded=i%3?0xd19d47:0xb28a4c;
            m.quad(a,a+w,p+w,p,faded);
            m.quad(q,q+w,b+w,b,faded);
            m.tri(p,p+w*.66,q+w*.34,paint);
        }
    }
}

// Exterior gable returns. The outermost side is visible all the way across
// the yard. Break the 16 m run into structural bays on a brick plinth.
inline void elevation(Mesh& m,Mesh& panes,Mesh& glow,V corner,int side,double h){
    constexpr RGB zinc=0x87958e,iron=0x344446;
    const V out(side,0,0),along(0,-side,0),up(0,0,1);
    auto at=[&](double u,double z,double d=0.){return corner+along*u+up*z+out*d;};
    auto plate=[&](Mesh& dest,double u,double z,double w,double ht,double d,RGB color){
        sheet(dest,at(u,z,d),along*w,up*ht,color);
    };
    plate(m,0,.11,16,.41,.04,0x978e7e);
    plate(m,0,.52,16,1.85,.025,0x936458);
    m.box(at(8,2.38,.066),.205,16,.113,0xbdb3a0);
    m.box(at(8,h-.055,.129),.274,16,.237,iron);
    m.box(at(8,h+.047,.133),.315,16,.056,zinc);
    for(int bay=0;bay<4;bay++){
        const double u=4.*bay;
        // Trapezoidal folds in the salvaged sheet metal catch a different
        // glint on either side. One sheet can be newer than its neighbour.
        for(int j=0;j<12;j++){
            const double s=u+j/3.;
            constexpr RGB finish[]={0x4c716f,0x537876,0x517472,0x668783,0x517472};
            RGB paint=finish[(bay*3+j/4)%5];
            double start=2.43;
            for(double end:{3.67,h-.16}){
                V lift=up*(end-start);
                V a=at(s,start,.042),b=at(s+.046,start,.099);
                V c=at(s+.124,start,.099),d=at(s+.17,start,.042);
                sheet(m,a,b-a,lift,0x405f61);
                sheet(m,b,c-b,lift,paint);
                sheet(m,c,d-c,lift,paint);
                sheet(m,d,at(s+1./3.,start,.042)-d,lift,paint);
                start=5.24;
            }
            // Spalled zinc along the cut edges and tapering rust wash below.
            if((j+3*bay)%7<3){
                V lip=at(s+.085,3.66,.105);
                m.tri(lip+along*.027,lip-up*(.087+.047*((j*7+bay)%9)),lip-along*.03,0x956346);
            }
        }
        // Wire glass between steel bars. The deep sill casts a real shadow
        // across the lower band. Patch two lights with opaque board.
        plate(m,u,3.67,4,1.57,.05,iron);
        for(int k=0;k<5;k++)for(int r=0;r<2;r++){
            int key=bay*10+k*2+r;
            bool warm=key==2 || key==3 || key==23;
            bool board=key==17 || key==36;
            plate(warm?glow:board?m:panes,u+.19+k*.738,3.762+r*.734,.687,.681,.081,
                  warm?0xbb8855:board?0x815739:key%3?0x516973:0x647879);
        }
        for(double z:{3.68,5.24})m.box(at(u+2,z,.128),.235,3.92,.10,zinc);
        for(double offset:{.121,3.878})plate(m,u+offset,3.70,.069,1.49,.089,zinc);
    }
    for(int j=0;j<=4;j++){
        V base=at(.106+j*3.947,0,.123);
        m.box(base+up*(.5*h),.17,.193,h,iron);
        m.box(base+up*(.5*h)+out*.09,.043,.218,h,0x77827a);
        m.box(base+up*.58,.295,.342,.923,0x978e7e);
        if(j!=0 && j!=4)continue;
        V foot=base+along*(j?-.285:.285)+out*.09+up*.36;
        m.pole(foot,foot+up*(h-.4),.088,zinc,7);
        for(double z:{.37,2.15,4.58})
            m.pole(foot+up*z,foot+up*(z+.084),.11,iron,7);
    }
    // A narrow maintenance door on the walk around the dock, raised over
    // the tide mark. The lintel carries a projecting drip hood.
    m.box(at(5.73,.182,.35),.787,1.85,.154,0x978e7e);
    m.box(at(5.73,1.315,.074),.146,1.36,2.146,iron);
    m.box(at(5.73,2.465,.384),.927,1.68,.105,zinc);
    plate(m,5.137,.265,1.164,2.017,.168,0x386160);
    plate(panes,5.299,1.32,.843,.756,.185,0x345059);
    for(int i=0;i<4;i++)plate(m,5.249,1.369+i*.217,.946,.029,.199,iron);
    m.box(at(6.114,1.159,.214),.084,.264,.044,zinc);
    // Ladder over the eaves. The returns bridge the gap between the
    // stiles and pitched roof, and terminate on the curved sheet.
    for(double u:{12.844,13.438}){
        V foot=at(u,.49,.473);
        m.pole(foot,at(u,h+1.019,.473),.039,zinc,5);
        for(double z:{.69,2.19,3.54,h-.379})
            m.pole(at(u,z,.024),at(u,z,.473),.033,iron,4);
        m.pole(at(u,h+1.019,.473),at(u,h+1.019,-.344),.039,zinc,5);
        m.pole(at(u,h+1.019,-.344),at(u,h+.802,-.344),.039,zinc,5);
    }
    for(int j=0;j<20;j++){
        double z=.532+(h-.41)*j/19.;
        m.box(at(13.141,z,.473),.056,.585,.054,0x929992);
    }
    // Armoured conduit, switch cabinet, two enamel doors and a vent grille.
    V service=at(9.12,1.48,.168);
    m.box(service,.31,1.41,1.186,iron);
    for(int k=0;k<2;k++){
        double u=8.464+k*.679;
        plate(m,u,.936,.639,1.098,.336,k?0x80938b:0x96a09a);
        for(int vent=0;vent<4;vent++)plate(m,u+.089,1.71+.057*vent,.461,.028,.344,iron);
        plate(m,u+.086,1.294,.057,.173,.344,iron);
        m.pole(at(u+.316,.22,.186),at(u+.316,.93,.186),.042,zinc,5);
    }
}

// A launch hauled out on cribbing. Narrowing the bow separately at the
// keel and gunwale gives it both flare and a raked stem in the open bay.
inline void slipway(Mesh& m,V origin){
    const V up(0,0,1),east(1,0,0);
    constexpr RGB colors[]={0x8c4131,0xb75536,0xeac68b,0x176169,0x226871,0xe9d7b9,0x976447};
    constexpr double beam[]={0,.61,.92,.945,.993,1.,1.01,.96};
    constexpr double level[]={.65,.879,1.186,1.255,1.695,1.99,2.069,2.127};
    for(int k:{1,-1}){
        auto hull=[&](int i,int j){
            double t=i/10.,z=level[j];
            double width=1.47*(.024+1.-std::pow(1.-t,3)-.266*t*t*t);
            return origin+V(k*beam[j]*width,-.51-t*6.23+(z-2.13)*.42*(1.-t),
                            z+.43*(1.-t)*(1.-t));
        };
        for(int i=0;i<10;i++){
            for(int j=0;j<7;j++){
                int a=k>0?i+1:i,b=k>0?i:i+1;
                m.quad(hull(a,j),hull(b,j),hull(b,j+1),hull(a,j+1),colors[j]);
            }
            V a=hull(i,7),b=hull(i+1,7);
            a.x=origin.x;b.x=origin.x;
            if(k<0)m.quad(a,hull(i,7),hull(i+1,7),b,0x815739);
            else m.quad(b,hull(i+1,7),hull(i,7),a,0x815739);
        }
        if(k<0)continue;
        for(int j=0;j<7;j++){
            V a=hull(0,j),b=hull(0,j+1),c=a-east*(2.*(a.x-origin.x)),d=b-east*(2.*(b.x-origin.x));
            // Cap the stem. The keel converges at a single point.
            if(j==0)m.tri(a,d,b,colors[j]);
            else m.quad(c,d,b,a,colors[j]);
        }
    }
    for(double y:{-2.3,-5.4}){
        V foot=origin+V(0,y,.28);
        m.box(foot,3.68,.35,.283,0x815739);
        m.box(foot+up*.356,.53,.35,y>-3.?.696:.426,0x976447);
        for(int side:{-1,1})
            m.pole(foot+east*(side*1.66),foot+east*(side*.85)+up*.753,.105,0x976447,4);
    }
}

// Raised louvred roof monitors vent the sheds. Mushroom cowls on the
// outer bays, where the stacks silhouette against the city.
inline void exhaust(Mesh& m,V base,int index){
    const V up(0,0,1);
    constexpr RGB iron=0x313d41,cap=0xa4a79d;
    m.box(base,2.44,8.71,.52,iron);
    for(int j=0;j<4;j++)m.box(base+up*(.31+.155*j),2.518,8.78,.076,0x788682);
    m.box(base+up*.55,2.29,8.56,.672,iron);
    m.box(base+up*.913,2.74,9.02,.165,cap);
    for(int j=-2;j<=2;j++)m.box(base+V(0,2.143*j,.46),2.571,.082,.774,iron);
    if(index==1)return;
    for(int j=0;j<=index/2;j++){
        V stack=base+V(index?2.075:-2.075,1.055+j*1.73,-.58);
        double height=2.31+.55*j-.47*index;
        m.pole(stack,stack+up*height,.225,0x738180,10);
        m.pole(stack+up*(height-.408),stack+up*(height-.266),.278,cap,10);
        m.pole(stack+up*(height-.243),stack+up*height,.254,iron,10);
        m.pole(stack+up*height,stack+up*(height+.084),.425,cap,10);
        for(int k=0;k<10;k++){
            auto ring=[&](int i){return stack+V(.425*std::cos(i*pi/5),.425*std::sin(i*pi/5),height+.084);};
            m.tri(ring(k),ring(k+1),stack+up*(height+.272),cap);
        }
    }
}

inline void hall(Mesh& m,Mesh& glow,Mesh& panes,int index){
    const double x=30.5+index*10.,y=-134.-.38*index,h=5.8+index*.25;
    const V up(0,0,1),east(1,0,0),north(0,1,0),base(x,y,0);
    constexpr RGB iron=0x313d41,oxide=0x9e5136,zinc=0x88938e,bone=0xd4c7aa,yellow=0xe4a73d;
    constexpr RGB colors[]={0x46726f,0x9b503b,0x537877};
    const RGB tin=colors[index];
    auto at=[&](double dx,double dy,double z){return base+V(dx,dy,z);};
    auto bar=[&](V a,V b,double r,RGB tint){
        V d=(b-a).unit(),u=d.cross(std::abs(d.y)<.91?north:east).unit()*r;
        for(int i=0;i<4;i++){
            V v=d.cross(u);
            m.quad(a+u,a+v,b+v,b+u,tint);
            u=v;
        }
    };
    auto panel=[&](Mesh& dest,double dx,double dy,double z,double w,double height,RGB tint){
        sheet(dest,at(dx-w*.5,dy,z),east*w,up*height,tint);
    };

    // The deep openings show the end frames, a receding run of shop lights
    // and tooling. No opaque surface across the two raised shutters.
    m.box(at(0,-15.88,h*.5),9.89,.24,h,0x4d5352);
    m.box(at(0,-8,4.985),9.89,15.89,.145,0x505855);
    m.box(at(0,-.145,(4.39+h)*.5),9.93,.29,h-4.39,tin);
    for(int side:{-1,1}){
        m.box(at(side*4.81,-8,h*.5),.255,16,h,0x605e57);
        m.box(at(side*4.115,-.205,2.21),1.363,.41,4.42,0xb7785b);
        if(index==0)continue;
        for(int frame=0;frame<4;frame++){
            V foot=at(side*4.427,-1.92-frame*4.12,.112);
            m.box(foot+up*2.4,.319,.269,4.8,iron);
            bar(foot+up*3.42,foot+up*4.75-east*(1.36*side),.132,iron);
            m.box(foot+up*1.09,.38,.331,2.18,yellow);
            if(side==1){
                m.box(foot+V(-4.427,0,4.564),9.01,.31,.304,iron);
                m.box(foot+V(-4.427,0,4.329),4.31,.37,.197,zinc);
                glow.quad(foot+V(-6.41,-.141,4.226),foot+V(-6.41,.141,4.226),
                          foot+V(-2.45,.141,4.226),foot+V(-2.45,-.141,4.226),0xffeab4);
            }
        }
        for(int tier=0;tier<3;tier++){
            V center=at(side*3.36,-4.23,.36+tier*1.064);
            m.box(center,1.51,4.93,.14,0x815739);
            for(int j=0;j<4;j++){
                double ht=.357+.13*((j+tier+index)%4);
                m.box(center+V(0,1.66-j*1.126,.071+ht*.5),1.162,.966,ht,(j+tier)%2?oxide:tin);
            }
        }
    }
    if(index==1)slipway(m,base);
    if(index==0)elevation(m,panes,glow,at(-4.94,-16,0),-1,h);
    if(index==2)elevation(m,panes,glow,at(4.94,0,0),1,h);

    // Offset the seam from the sheet along the ellipse normal. The front
    // soffit has a formed edge, with a deeper return than the roof ribs.
    auto arc=[&](int j,double dy,double r=0.){
        double a=pi*j/20;
        return at((4.99+r)*std::cos(a),dy,h+(2.8+r)*std::sin(a));
    };
    for(int j=0;j<20;j++){
        V a=arc(j,.354),b=arc(j+1,.354);
        m.quad(a,b,b-north*16.55,a-north*16.55,j%5?0x758380:0x6e7c79);
        m.tri(at(0,0,h),arc(j+1,0),arc(j,0),tin);
        m.tri(at(0,-16,h),arc(j,-16),arc(j+1,-16),tin);
        m.quad(arc(j,.354,-.084),arc(j,0,-.084),arc(j+1,0,-.084),arc(j+1,.354,-.084),iron);
        bar(a,b,.115,bone);
        for(int seam=1;seam<=7;seam++){
            double d=.38-2.055*seam;
            m.quad(arc(j,d),arc(j+1,d),arc(j+1,d-.063,.076),arc(j,d-.063,.076),0x3a4b4b);
            m.quad(arc(j,d-.063,.076),arc(j+1,d-.063,.076),arc(j+1,d-.129),arc(j,d-.129),zinc);
        }
    }
    exhaust(m,at(0,-8.,h+2.761),index);

    // Channel guides and folded galvanised slats with deep, narrow joints.
    const int ribs=index==0?20:index==1?3:10;
    for(int j=0;j<ribs;j++){
        double z=4.39-.213*j;
        panel(m,0,.066,z-.191,6.828,.191,j%7?0x89918b:0x7a8680);
        V a=at(-3.414,.066,z-.191);
        sheet(m,a+V(0,-.042,-.022),east*6.828,V(0,.042,.022),iron);
        sheet(m,a+V(0,-.042,-.022),east*6.828,north*.042,iron);
    }
    m.box(at(0,.059,4.39-.213*ribs),6.859,.172,.108,iron);
    for(int side:{-1,1}){
        for(double dx:{3.475,4.825}){
            m.box(at(side*dx,.097,h*.5),.179,.221,h,bone);
            m.box(at(side*dx,.115,.469),.31,.289,.827,0x978e7e);
            m.box(at(side*dx,.127,4.352),.281,.265,.291,iron);
        }
        V foot=at(side*3.713,.88,.11);
        m.pole(foot,foot+up*1.11,.121,yellow);
        m.pole(foot+up*.62,foot+up*.84,.13,iron);
        bar(at(side*3.4,.1,3.63),at(side*3.4,1.48,4.53),.062,iron);
        m.box(at(side*4.143,.093,2.661),.499,.203,.777,iron);
        panel(glow,side*4.143,.199,2.377,.37,.576,0xe0a963);
        for(int j=0;j<3;j++)panel(m,side*4.143,.211,2.451+.18*j,.498,.037,iron);
    }
    m.box(at(0,.85,4.53),8.1,1.77,.107,iron);
    m.box(at(0,1.718,4.498),8.171,.082,.187,zinc);
    glow.box(at(0,1.37,4.46),3.1,.14,.044,0xffdcaa);
    panel(m,0,.084,4.598,8.936,1.041,iron);
    for(int j=-5;j<=5;j++){
        bool warm=j==-4+index || j==4-index;
        panel(warm?glow:panes,j*.802,.127,4.68,.731,.887,warm?0xc38a53:0x516b74);
    }
    for(double z:{4.645,5.135,5.579})m.box(at(0,.137,z),8.88,.116,.057,zinc);

    // Faded enamel fascia, supported on channels with two bent-neck lamps.
    const char* name=index==0?"FERRIES":index==1?"SHIPYARD":"REPAIRS";
    int count=index==1?8:7;
    m.box(at(0,.169,h+.954),7.31,.337,1.296,iron);
    for(int k:{-1,1}){
        panel(m,0,.35,h+.932+.576*k,7.165,.039,0xb39b72);
        V bracket=at(k*2.46,.013,h+1.824);
        bar(bracket,bracket+north*.922,.044,iron);
        m.pole(bracket+north*.922-up*.172,bracket+north*.922,.177,iron,7);
        glow.pole(bracket+north*.922-up*.189,bracket+north*.922-up*.17,.148,0xffd395,7);
    }
    for(int j=0;j<count;j++)
        port_arch::letter(index==1?glow:m,at((j-.5*(count-1))*.783,.365,h+.952),
                          east,.812,name[j],index==1?0xf3ae60:0xf0dfba);
}
} // namespace bw::shipyard

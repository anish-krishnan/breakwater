#pragma once
#include "Frontages.h"

namespace bw {
// Salt-air repair yard on the south quay. Every obstacle stands beyond
// the drivable perimeter. +Y is the landward side of the dock.
inline void apron(Mesh& m,Mesh& glow,Mesh& panes,Mesh& gravel){
    constexpr RGB iron=0x2a3939, oxide=0xa5452b, steel=0x75868a, sand=0xd6c299,
                  yellow=0xe7a537, teal=0x176260, pine=0x755744, lamp=0xffac51;
    const V up(0,0,1),east(1,0,0),north(0,1,0);
    auto rod=[&](V a,V b,double r,RGB c){
        V d=(b-a).unit(),u=d.cross(std::abs(d.z)<.88?up:east).unit()*r,v=d.cross(u);
        for(V p:{u,v,u*(-1),v*(-1)}){
            V q=d.cross(p);
            m.quad(a+p,a+q,b+q,b+p,c);
        }
    };
    auto label=[&](V p,const char* word,double size,RGB tint,Mesh& dest){
        int n=0;while(word[n])++n;
        for(int i=0;i<n;++i)
            port_arch::letter(dest,p+east*((i-.5*(n-1))*size*.87),east,size,word[i],tint);
    };
    m.box({60,-119.94,-.91},71.4,22.02,2.02,0x796f61);
    // Compressed wheel paths arc away from the gates. Wind-blown grit and
    // salt collect near the seawall. Vertex tints modulate the gravel scan.
    constexpr int nx=168,ny=52;
    auto ground=[](int i,int j){return V(24.4+71.2*i/nx,-130.6+21.61*j/ny,.12);};
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)
        gravel.quad(ground(i,j),ground(i+1,j),ground(i+1,j+1),ground(i,j+1),0xffffff);
    for(auto& v:gravel.data){
        const double x=v.pos.x,y=v.pos.y;
        const double dx=std::max(0.,std::abs(x-60.)-10.);
        const double lane=std::hypot(dx,y+109.)-10.;
        const double noise=.41*std::cos(x*.42+y*.61)+.37*std::sin(x*1.88-y*1.02)+.22*std::sin(y*2.54+x*.38);
        const double path=std::abs(lane+.23*noise)-.83;
        const double tracks=std::exp(-path*path*4.)*(1.+.32*noise);
        const double damp=limit((-y-127.+1.2*noise)*.34,0.,1.);
        const double value=limit(234.+24*noise-39*tracks-58*damp,120.,250.);
        v.rgb=(RGB(value+4)<<16)|(RGB(value)<<8)|RGB(value-8);
    }

    // Precast tide barriers with a wide foot, battered face, worn cap,
    // expansion joints, weep holes and inset staggered reflectors.
    auto barrier=[&](V a,V b,int count){
        V stepAlong=(b-a)*(1./count),u=stepAlong.unit(),out=up.cross(u);
        for(int i=0;i<count;i++){
            V start=a+out*.01+stepAlong*i+u*.008,end=start+stepAlong-u*.016;
            const V section[]={up*.10,up*.32,out*.162+up*.58,out*.215+up*.94,
                               out*.45+up*.94,out*.53+up*.10};
            const RGB tint[]={0x928779,0xa79e91,0xb0a89b,0xbdb59e,0x9a9989};
            for(int j=0;j<5;++j){
                V f=section[j],g=section[j+1];
                m.quad(start+f,end+f,end+g,start+g,tint[j]);
                if(j){
                    m.tri(start+section[0],start+f,start+g,tint[0]);
                    m.tri(end+section[0],end+g,end+f,tint[0]);
                }
            }
            V center=(start+end)*.5;
            for(int k:{-1,1}){
                V p=center+u*(.52*k)-out*.004+up*.17;
                m.quad(p-u*.115,p+u*.115,p+u*.115+up*.075,p-u*.115+up*.075,iron);
            }
            for(int j=0;j<4;++j){
                V p=center+u*((j-2)*.19)+out*.169+up*.68;
                V top=p+u*.10+up*.18+out*.026;
                m.quad(p,p+u*.193,top+u*.193,top,j%2?iron:yellow);
            }
            if(i%3==0)glow.box(center+out*.335+up*.965,.104,.104,.062,lamp);
        }
    };
    barrier({25,-109,0},{32,-109,0},3);
    barrier({48,-109,0},{72,-109,0},9);
    barrier({88,-109,0},{95,-109,0},3);
    barrier({95,-109,0},{95,-130,0},8);
    barrier({95,-130,0},{25,-130,0},27);
    barrier({25,-130,0},{25,-109,0},8);
    for(double x:{31.68,48.32,71.68,88.32}){
        V p(x,-108.72,.94);
        m.pole(p,p+up*.82,.077,yellow,8);
        m.pole(p+up*.37,p+up*.64,.081,iron,8);
        glow.pole(p+up*.82,p+up*.96,.074,lamp,8);
    }

    // Three ribbed barrel vaults, stepped out to sea. Exposed weathered
    // framing, transoms and differently opened roller shutters.
    m.box({41,-142,-.87},33,22.5,1.95,0x766d63);
    for(int bayIndex=0;bayIndex<3;bayIndex++){
        const double x=30.5+bayIndex*10.,y=-134.-.38*bayIndex,h=5.8+bayIndex*.25;
        const RGB tin[]={0x477673,0xa45537,0x567b7d};
        const RGB trim=tin[bayIndex];
        m.box({x,y-8,h*.5},9.95,16,h,trim);
        auto arcPoint=[&](int j,double depth){
            double angle=pi*j/20;
            return V(x+5.05*std::cos(angle),y+depth,h+2.8*std::sin(angle));
        };
        for(int j=0;j<20;j++){
            V a=arcPoint(j,.42),b=arcPoint(j+1,.42);
            m.quad(a,b,b-north*16.6,a-north*16.6,j%4?steel:0x64767a);
            m.tri({x,y,h},b-north*.42,a-north*.42,trim);
            rod(a,b,.123,sand);
            for(double d:{4.,8.,12.,16.})rod(a-north*d,b-north*d,.055,iron);
        }
        m.box({x,y+.063,2.22},7.1,.1,4.41,0x181e21);
        const int ribs=bayIndex==1?5:20-bayIndex*4;
        for(int j=0;j<ribs;j++){
            const double z=4.27-.21*j;
            m.box({x,y+.132,z},6.76,.07,.202,j%7?0x838c85:0x717971);
            if(j%3==1)m.box({x,y+.176,z-.063},6.72,.023,.031,iron);
        }
        for(int k:{-1,1}){
            for(double dx:{3.49,4.86})m.box({x+k*dx,y+.146,h/2},.173,.26,h,sand);
            for(int j=0;j<6;j++){
                V p(x+k*(3.66+.206*j),y+.02,.1);
                m.box(p+up*2.8,.053,.075,5.57,j%4?iron:oxide);
            }
            V foot(x+3.71*k,y+.88,.11);
            m.pole(foot,foot+up*1.11,.121,yellow);
            m.pole(foot+up*.62,foot+up*.84,.13,iron);
            rod({x+k*3.4,y+.1,3.63},{x+k*3.4,y+1.48,4.53},.062,iron);
        }
        m.box({x,y+.85,4.53},8.1,1.77,.107,iron);
        glow.box({x,y+1.37,4.46},3.1,.14,.044,0xffdcaa);
        for(int j=-5;j<=5;++j){
            V p(x+j*.802,y+.13,5.16);
            m.box(p,.808,.16,.97,iron);
            (j==-4||j==2?glow:panes).box(p+north*.083,.73,.047,.815,j==-4||j==2?0xe38b3d:0x526d74);
            m.box(p+north*.124,.748,.037,.053,steel);
        }
        m.box({x,y+.27,h+1},7.58,.18,1.35,iron);
        label({x,y+.374,h+1},bayIndex==0?"FERRIES":bayIndex==1?"SHIPYARD":"REPAIRS",
              .89,bayIndex==1?0xffbc61:cream,bayIndex==1?glow:m);
        for(int j=0;j<10;j++){
            double xx=x-3.75+j*.84;
            m.box({xx,y+.017,h+.12},.061,.053,.5+.49*std::sin(j*44.),oxide);
        }
    }
    // Lobster pots and fish totes stacked on pallets in front of the doors.
    for(int i=0;i<9;++i){
        double x=26.2+(i/3)*10+(i%3)*1.23;
        V p(x,-131.51,.12);
        m.box(p+up*.08,1.17,.92,.16,pine);
        for(int j=0;j<=i%4;j++){
            V c=p+up*(.43+.53*j);
            m.box(c,1.09,.84,.49,(i+j)%3?teal:oxide);
            m.box(c+up*.225,1.15,.9,.067,sand);
            for(int slot=-3;slot<=3;slot++)
                m.box(c+north*.423+east*(slot*.137),.076,.026,.28,iron);
        }
    }

    // Dockside derrick with outriggers, lattice jib, hoist block and wire stays.
    const V base(81,-135,.11);
    m.box({81,-135,-.89},13.4,9,1.99,0x64605b);
    for(int k:{-1,1})for(int j:{-1,1}){
        V foot=base+V(k*3.4,j*3.3,0);
        m.box(foot+up*.43,1.04,1.04,.86,iron);
        rod(foot,base+V(k*1.1,j*1.1,6),.38,oxide);
    }
    m.pole(base+up*5.68,base+up*6.47,2.47,iron,16);
    m.box(base+up*6.65,7.8,4.7,.43,yellow);
    m.box(base+V(2.6,0,7.71),2.52,4.28,1.86,oxide);
    m.box(base+V(-1,1.49,7.43),2.44,1.61,1.13,yellow);
    panes.box(base+V(-1,1.49,8.55),2.37,1.58,1.2,0x36555b);
    m.box(base+V(-1,1.49,9.21),2.61,1.82,.15,iron);
    for(double dx:{-2.17,-1.,.17})m.box(base+V(dx,2.29,8.55),.07,.062,1.2,sand);
    V tip;
    for(int k:{-1,1}){
        V nose=base+V(-2.,.87*k,7.2),tail=base+V(3.34,.87*k,8.58);
        V mast=base+V(.87,.87*k,13.5);
        rod(nose,mast,.18,oxide);rod(mast,tail,.18,oxide);
        for(int j=0;j<12;j++){
            V a=nose+V(-1.32*j,0,.91*j),b=a+V(-1.32,0,.91);
            V high(.75,0,1.12);
            rod(a,b,.13,yellow);rod(a+high,b+high,.13,yellow);
            rod(a+high*(j%2),b+high*(1-j%2),.088,oxide);
            if(k==1)rod(a,a-north*1.74,.082,iron);
            tip=b;
        }
        rod(tip,mast,.052,iron);
        rod(tip,tail,.037,iron);
        rod(tip,tip-north*(.87*k)+V(0,.18*k,-12),.038,iron);
    }
    tip=tip-north*.87;
    m.box(tip,.7,2.15,.66,oxide);
    glow.box(tip+up*.43,.32,.34,.23,red);
    m.box(tip-up*12,.54,.52,.82,yellow);
    m.box(tip-up*12,.57,.54,.27,iron);
    for(int k:{-1,1})rod(tip-up*12.32,tip+V(1.4*k,0,-14.),.031,iron);
    m.box(tip-up*14.69,3.1,1.72,1.42,teal);
    for(int j=-4;j<=4;++j)m.box(tip+V(j*.337,.863,-14.69),.091,.082,1.34,iron);

    // Fender posts, hemp lines and pier lights outline the open water.
    for(int i=0;i<=13;++i){
        V a(25.+i*5.32,-130.82,0);
        m.pole(a-up*1.73,a+up*1.44,.173,pine,7);
        m.pole(a+up*1.39,a+up*1.53,.202,sand,7);
        if(i%5==1){
            rod(a,a+up*6.3,.12,iron);
            m.box(a+up*6.2,.75,.46,.34,iron);
            glow.box(a+up*6.01,.68,.44,.082,0xffcb7f);
        }
        if(i<13)for(int j=0;j<6;++j){
            auto rope=[&](double t){return a+V(5.32*t,0,1.28-1.65*t*(1-t));};
            rod(rope(j/6.),rope((j+1)/6.),.027,sand);
        }
    }
}
}

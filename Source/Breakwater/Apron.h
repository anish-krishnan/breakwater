#pragma once
#include "Shipyard.h"

namespace bw {
// Salt-air repair yard on the south quay. Every obstacle stands beyond
// the drivable perimeter. +Y is the landward side of the dock.
inline void apron(Mesh& m,Mesh& glow,Mesh& panes,Mesh& gravel){
    constexpr RGB iron=0x2a3939, oxide=0xa5452b, sand=0xd6c299,
                  yellow=0xe7a537, teal=0x176260, pine=0x755744, lamp=0xffac51;
    const V up(0,0,1),east(1,0,0),north(0,1,0);
    auto rod=[&](V a,V b,double r,RGB c){
        V d=(b-a).unit(),u=d.cross(std::abs(d.z)<.88?up:east).unit()*r,v=d.cross(u);
        for(V p:{u,v,u*(-1),v*(-1)}){
            V q=d.cross(p);
            m.quad(a+p,a+q,b+q,b+p,c);
        }
    };
    m.box({60,-119.94,-.91},71.4,22.02,2.02,0x796f61);
    // Compressed wheel paths arc away from the gates. Wind-blown grit and
    // salt collect near the seawall. Vertex tints modulate the gravel scan.
    constexpr int nx=168,ny=52;
    auto ground=[](int i,int j){return V(24.4+71.2*i/nx,-130.6+21.61*j/ny,.12);};
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)
        gravel.quad(ground(i,j),ground(i+1,j),ground(i+1,j+1),ground(i,j+1),0xffffff);
    for(auto& v:gravel.data)v.rgb=shipyard::grit(v.pos.x,v.pos.y);
    shipyard::loading(m);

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
    for(int bayIndex=0;bayIndex<3;bayIndex++)shipyard::hall(m,glow,panes,bayIndex);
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
    // A short offshore freight box. Slings terminate on all four corner
    // castings. Put the door hardware on the end facing the east gate.
    const V load=tip-up*14.69;
    m.box(load,3.08,1.62,1.36,teal);
    for(int k:{-1,1}){
        V face=load+north*(k*.815);
        for(int j=0;j<11;j++){
            V a=face+east*(k*(.251*j-1.376))-up*.636;
            V b=a+east*(.042*k)+north*(.058*k),c=b+east*(.112*k);
            shipyard::sheet(m,a,b-a,up*1.272,0x16494a);
            shipyard::sheet(m,b,c-b,up*1.272,j==7?0x317373:0x286964);
            shipyard::sheet(m,c,east*(.041*k)-north*(.058*k),up*1.272,0x16494a);
        }
        for(int j:{-1,1}){
            V corner=load+V(1.471*j,.794*k,0);
            m.box(corner,.141,.167,1.408,0x275652);
            rod(tip-up*12.32,corner+up*.735,.031,iron);
            for(int end:{-1,1})
                m.box(corner+up*(end*.657),.179,.192,.149,0x917853);
            m.box(face+up*(.64*j),2.812,.119,.139,0x245351);
        }
        V door=load+V(1.554,.351*k,0);
        m.box(door,.041,.677,1.35,0x387971);
        for(int j:{-1,1}){
            V lock=door+north*(.213*j)+east*.049;
            rod(lock-up*.623,lock+up*.623,.026,0xb4b3a0);
            m.box(lock+up*(.56*j),.087,.617,.069,0x275652);
            m.box(lock+east*.033-up*.153,.028,.23,.044,iron);
        }
    }
    V plate=load+V(.861,.884,.322);
    m.box(plate,.781,.032,.359,0xd5ccb1);
    for(int i=0;i<3;i++)
        m.box(plate+V(i?.073:0,.022,.099-i*.091),i?.467:.599,.019,i?.033:.061,iron);
    for(int j=0;j<3;j++){
        V a=load+V(-1.311+j*.166,.884,.227);
        shipyard::sheet(m,a,east*.096,up*.224+east*.123,yellow);
    }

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

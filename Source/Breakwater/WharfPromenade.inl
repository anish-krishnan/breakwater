#include "WharfHutSign.inl"
#include "WharfHutPatio.inl"
// SWL 301, DataSF 16823. Fit the regular octagon to the 2023 USGS
// ground and roof returns. These put the eave just shy of 4 m, upper
// glazing at 5.7 to 7.8 m and the roof cap at about 9.5 m. The ordering
// window faces diagonally toward Taylor. Keep all dining bays exterior.
void chowderHut(){
    constexpr RGB metal=0x343431,wood=0x503831,copper=0x5d6968;
    const V center(25.52,-59.39,0);
    for(int i=0;i<8;i++){
        const double theta=.206+(i-1)*pi*.25;
        const V axis(std::cos(theta),std::sin(theta)),normal(-axis.y,axis.x);
        const V base=center+normal*7.81;
        const auto bay=elevation(base.x,base.y,theta);
        auto p=[&](double u,double r,double z){return center+(normal+axis*(.414213562373*u))*r+V(0,0,z);};
        auto profile=[&](double r,double z,double rr,double h,RGB rgb){
            solid.quad(p(-1,r,z),p(1,r,z),p(1,rr,h),p(-1,rr,h),rgb);
        };
        profile(7.81,.115,7.81,3.571,wood);
        profile(7.81,3.571,8.537,3.531,metal);
        profile(8.537,3.531,8.543,3.726,0x4b4845);
        profile(8.543,3.726,8.683,3.851,metal);
        profile(8.683,3.851,8.683,3.973,0x323738);
        profile(8.683,3.973,8.53,4.038,copper);
        profile(4.51,5.723,4.51,5.884,0x323c39);
        profile(4.51,5.884,4.401,5.907,0x5c645f);
        profile(4.401,5.907,4.401,7.529,0x393330);
        profile(4.401,7.529,4.697,7.639,metal);
        profile(4.697,7.639,4.851,7.804,0x4a4743);
        profile(4.851,7.804,4.851,7.988,metal);
        profile(4.851,7.988,1.523,9.343,copper);
        profile(1.523,9.343,.753,9.38,0x6b7771);
        solid.tri(p(-1,.753,9.38),p(1,.753,9.38),center+V(0,0,9.405),0x4d5251);
        for(int j=0;j<10;j++){
            const double u=-1.+j*.2;
            const RGB tint[]={0x445855,0x475957,0x465c57,0x435857};
            solid.quad(p(u,8.53,4.038),p(u+.2,8.53,4.038),p(u+.2,4.51,5.723),p(u,4.51,5.723),tint[(j+i)%4]);
            const V a=p(u,8.544,4.051),b=p(u,4.512,5.729);
            const V riser(0,0,.052);
            solid.quad(a,b,b+riser,a+riser,0x273836);
            solid.quad(a+riser,b+riser,b+riser+axis*.026,a+riser+axis*.026,0x677371);
            const V c=p(u,4.849,7.989),d=p(u,1.513,9.341);
            solid.quad(c,d,d+riser,c+riser,0x384643);
        }
        // Recess the steel clerestory below the rolled fascia and divide
        // it into three framed sash units instead of a solid metal band.
        const V ring=center+normal*4.401;
        auto clerestory=elevation(ring.x,ring.y,theta);
        for(int j=-1;j<=1;j++){
            double x=1.202*j;
            clerestory.rect(panes,x,.018,6.695,1.128,1.494,(j+i)%4?0x433f3c:0x302c29);
            clerestory.rect(solid,x,.031,6.683,.038,1.528,metal);
            clerestory.rect(solid,x,.043,6.692,1.124,.054,0x61574a);
            clerestory.box(x-.601,.065,6.713,.104,.141,1.624,metal);
        }
        clerestory.box(1.797,.046,6.713,.117,.157,1.63,metal);
        // Rope-wrapped posts at each corner, with a masonry footing.
        const V post=bay.pos(-3.235,.146,0);
        hardware.pole(post+V(0,0,.145),post+V(0,0,3.469),.503,0xc6b9a2,10);
        hardware.pole(post+V(0,0,.135),post+V(0,0,.376),.581,0x746962,10);
        if(i<=5){
            hardware.pole(post+V(0,0,.376),post+V(0,0,2.886),.556,0x916c4a,10);
            // Closely spaced wraps along the portion facing the promenade.
            for(int j=0;j<22;j++){
                const double z=.421+j*.113;
                auto rope=[&](int k){
                    double a=k*pi*.2-.38;
                    return post+(bay.axis*std::cos(a)+bay.face*std::sin(a))*.281+V(0,0,z+.011*k);
                };
                for(int k=0;k<7;k++){
                    auto a=rope(k),b=rope(k+1);
                    solid.quad(a,b,b+V(0,0,.043),a+V(0,0,.043),j%4?0xb5946f:0xa88460);
                }
            }
        }
        if(i==2 || i==6){
            auto support=bay;
            support.centre=support.centre+normal*.431+V(0,0,.151);
            chowderSign(support,i==6);
            hutCounter(bay,i==2,i==6);
        }else if(i==0 || i==5){
            bay.box(0,.051,1.835,6.267,.102,3.372,0xb0a48e);
            for(int j=-2;j<=2;j++)
                bay.rect(solid,j*1.261,.112,1.832,.023,3.318,0x8c816e);
            for(int s:{-1,1}){
                double x=s*1.411;
                bay.box(x,.137,1.361,1.372,.171,2.463,wood);
                bay.rect(solid,x,.241,1.33,1.177,2.267,0x544c43);
                bay.box(x+.421,.287,1.267,.065,.081,.491,zinc);
                bay.rect(solid,x,.277,1.844,.398,.398,0x2d4157);
                bay.lettering(solid,s<0?"MEN":"WOMEN",x,.287,1.849,.367,.082,0xf4eacb);
            }
            bay.box(0,.158,2.864,3.161,.204,.501,wood);
            bay.lettering(solid,"RESTROOMS",0,.281,2.872,2.739,.263,0xf8ebcb);
        }else{
            hutCounter(bay,false,false);
            for(int j=-1;j<=1;j++)bay.rect(glass,j*1.392,.512,1.73,1.394,1.043,0x8fa6a2);
            for(int j=0;j<=3;j++)bay.box((j-1.5)*1.392,.529,1.733,.067,.078,1.12,metal);
        }
        if(i!=0){
            hutAwning(bay,i);
            hutPatio(bay,i);
        }
        if(i==1){
            bay.box(0,.955,3.921,5.77,.024,.611,0xe0225d90);
            bay.lettering(solid,"HAPPY HOUR",-.941,.991,3.93,3.107,.393,0xfff4dc);
            bay.lettering(solid,"WEEKDAYS",1.672,.991,3.911,1.932,.244,0xfff4dc);
        }
    }
}
#include "WharfPierPortals.inl"
void pierShed(bool east){
    const V mid=east?V(3.95,-113.85):V(-94.,-133.95);
    const double theta=east?.1897:.1932;
    const auto b=elevation(mid.x,mid.y,theta);
    shedPortal(b,east);
    constexpr RGB sash=0x4c5a5d;
    const V axis=east?V(-.658,-.753):V(-.666,-.746);
    const V across(-axis.y,axis.x);
    for(int k=0;k<15;k++){
        V a=mid+axis*(21.+9.68*k)+V(0,0,9.79);
        hardware.box(a,9.722,7.161,1.053,sash,std::atan2(axis.y,axis.x));
        for(int j:{-1,1}){
            const V u=a+V(0,0,1.612),v=a+across*(4.136*j)+V(0,0,.46);
            solid.quad(u,v,v+axis*9.681,u+axis*9.681,0x7f7770);
        }
    }
    if(east)return;
    // Industrial staging on the apron, seen across the rigging.
    for(int j=-4;j<=4;j++){
        double u=6.431*j;
        if(std::abs(j)<2)continue;
        auto boxcar=elevation(b.pos(u,6.81,0).x,b.pos(u,6.81,0).y,theta);
        boxcar.box(0,0,1.44,6.019,2.42,2.611,j%2?0xb7b1a5:0x445868);
        for(int i=-9;i<=9;i++)boxcar.box(i*.301,1.215,1.426,.073,.073,2.387,j%2?0x918d87:0x344352);
    }
}
#include "WharfPierApron.inl"
void dockPromenade(){
    shedApproach();shedGuard();
    chowderHut();
    pierShed(true);pierShed(false);
    // Taylor/Jefferson multi-use apron in its ordinary parking configuration.
    // The pavement and the three tall palms are outside of the stalls.
    lot(26.7,-25.11,28.30,11.142,1,10);
    lot(75.18,-43.16,50.98,14.21,2,18);
    lot(157.44,-31.26,53.218,24.89,3,19);
    for(int i=0;i<13;++i){
        double x=10.4+i*2.83;
        hardware.pole({x,-18.53,.14},{x,-18.53,.98},.081,steel,7);
        hardware.pole({x,-18.53,.83},{x,-18.53,.896},.085,0xd1c4a8,7);
        if(i%4==1)plazaPot(x,-19.406,.926,i);
    }
    auto entry=elevation(8.721,-22.948,.941);
    for(int i:{-1,1})entry.box(i*.639,0,1.73,.081,.083,3.18,steel);
    entry.box(0,0,2.351,1.416,.127,2.053,0x193854);
    entry.lettering(solid,"P",0,.089,2.771,1.014,.839,0xf2e4cd);
    entry.lettering(solid,"PARKING",0,.089,2.015,1.275,.205,0xf2e4cd);
    entry.lettering(solid,"ENTER",0,.09,1.675,1.122,.193,0xf1c066);
    // Seven timber pergolas and three container kiosks on the Little
    // Embarcadero. Approximate placement from the promenade description.
    constexpr RGB teak=0x94684b,teal=0x176376,ivory=0xffeacf;
    for(int j=0;j<7;j++){
        const double x=51.+33.71*j,y=-61.8+.071*(x-51.);
        auto b=elevation(x,y,.174);
        for(int sign:{-1,1}){
            for(double sideSign:{-1.,1.}){
                b.box(sign*3.81,sideSign*1.691,1.726,.241,.241,3.173,teak);
                b.box(sign*3.81,sideSign*1.691,.511,.269,.27,.734,steel);
            }
            b.box(0,sign*1.675,3.351,8.683,.262,.339,teak);
            b.box(sign*3.825,0,3.316,.254,4.79,.268,teak);
            V p=b.pos(sign*4.817,1.612,0);
            plazaPot(p.x,p.y,1.202,j);
        }
        for(int i=-9;i<=9;i++)b.box(i*.472,0,3.629,.152,4.628,.227,teak);
        for(int i=-1;i<=1;i++){
            b.box(i*2.404,.76,.422,1.972,.831,.568,0x607f7e);
            b.box(i*2.404,.773,.73,2.033,.849,.116,teak);
        }
    }
    for(int i=0;i<3;i++){
        auto b=elevation(i==0?64.:i==1?164.:266.,i==0?-58.:i==1?-48.: -17.,.174);
        b.box(0,0,1.516,6.329,2.38,2.744,teal);
        b.box(0,0,2.99,6.58,2.591,.181,0x27515c);
        b.box(0,1.414,2.441,4.876,.974,.148,ivory);
        b.rect(panes,0,1.201,1.679,4.414,1.278,0x28414b);
        b.lettering(solid,i==2?"WELCOME CENTER":"FISHERMAN'S WHARF",0,1.215,2.691,5.56,.286,ivory);
        for(int j=-10;j<=10;j++)b.box(j*.285,1.217,.574,.088,.056,.787,0x255066);
    }
    auto tickets=elevation(201.,-13.68,.516);
    tickets.box(0,0,1.91,8.22,3.71,3.55,0x234758);
    for(int i=-2;i<=2;i++){
        tickets.rect(panes,i*1.367,1.871,1.896,1.258,1.157,0x456171);
        tickets.box(i*1.367,1.93,1.305,1.323,.441,.087,ivory);
    }
    tickets.lettering(solid,"SKYSTAR",0,1.911,3.046,6.972,.787,ivory);
    auto west=elevation(201.,-13.68,.516+turn);
    west.rect(panes,0,4.121,1.911,2.847,1.343,0x2e3d43);
    west.box(0,4.332,1.244,2.981,.526,.117,ivory);
    west.lettering(solid,"TICKETS",0,4.134,3.056,3.184,.385,ivory);
    for(int i=-4;i<=4;i++)west.box(i*.377,4.65,3.644,.377,1.048,.167,i%2?0x8e2424:ivory);
    for(int i=-4;i<=4;i++)tickets.box(i*.931,2.37,3.82,.931,2.746,.186,i%2?0x8e2424:ivory);
}

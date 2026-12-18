// Included in wharf::Scene. Lengths in metres from Taylor/Jefferson.
// These are hand-modelled street elevations. DataSF constrains footprints,
// not the widths of individual businesses or their exact sign treatments.
using Elevation=jefferson::Bay;
Elevation elevation(double x,double y,double angle){
    return {solid,lamps,glass,printLayer,{x,y,0},angle};
}
void shopLight(const Elevation& bay,double u,double depth,double h){
    auto start=bay.pos(u,depth,h);
    auto end=bay.pos(u,depth+.56,h+.17);
    const V down(0,0,-.029);
    hardware.quad(start-down,end-down,end+down,start+down,0x38342e);
    hardware.quad(start-bay.axis*.021,start+bay.axis*.021,end+bay.axis*.021,end-bay.axis*.021,steel);
    hardware.quad(end-bay.axis*.021,end+bay.axis*.021,end+bay.axis*.021+down*4,end-bay.axis*.021+down*4,steel);
    for(int i=0;i<8;i++){
        auto round=[&](int j,double r,double z){
            return end+V(r*std::cos(j*pi*.25),r*std::sin(j*pi*.25),z);
        };
        hardware.quad(round(i,.139,-.208),round(i+1,.139,-.208),round(i+1,.02,-.103),round(i,.02,-.103),0x4f4840);
        lamps.tri(round(i+1,.13,-.209),round(i,.13,-.209),end-V(0,0,.222),0xffe0ac);
    }
}
#include "WharfRetail.inl"
#include "WharfCafeSigns.inl"
void streetDisplay(const Elevation& b,double w,const char* title,const char* sub,RGB panel,
                   RGB trim,RGB letteringColor,int variant,bool shade=false){
    const RGB metal=0x5233393b;
    const std::string_view brand(title);
    const bool arcade=(b.centre.x< -9. && b.centre.x> -10. && b.centre.y>50.) ||
                      (b.centre.x> -26. && b.centre.x< -10. && b.centre.y>93.);
    const bool shut=brand=="COLD STONE";
    const double offset=b.centre.x>150.?-.417:0.;
    b.box(0,offset-.08,1.995,w,.16,3.72,trim);

    const int count=std::max(3,int(w/1.72));
    const double spacing=(w-.36)/count;
    const int door=1+variant%(count-2);
    for(int i=0;i<count;i++){
        const double x=(i-(count-1)*.5)*spacing;
        const bool entry=i==door;
        b.rect(panes,x,.138,2.736,spacing-.044,.421,(i+variant)%4?0x314148:0x46585d);
        b.box(x-spacing*.5,.203,1.573,.065,.105,2.81,metal);
        b.box(x,.21,2.48,spacing,.09,.068,metal);
        b.rect(solid,x,.177,2.893,spacing-.063,.038,0x7a796f);
        if(entry){
            b.rect(panes,x,.162,1.341,spacing-.06,2.269,0x32454a);
            b.box(x,.168,.157,spacing,.395,.047,0x929595);
            b.box(x,.208,.269,spacing,.111,.194,metal);
            b.box(x,.241,2.385,spacing,.082,.083,metal);
            b.box(x,.245,1.48,.071,.08,2.33,metal);
            for(double shift:{-.097,.097})b.box(x+shift,.324,1.27,.032,.055,.59,0xab9672);
            b.rect(solid,x+spacing*.25,.239,1.78,.35,.23,panel);
            b.lettering(printLayer,shut?"CLOSED":"PULL",x+spacing*.25,.255,1.775,.287,.081,0xfff4ca);
            b.rect(solid,x-spacing*.271,.23,1.558,.203,.281,0xdedacf);
            for(int j=0;j<5;j++)b.rect(solid,x-spacing*.271,.243,1.643-j*.037,.136-.026*(j%2),.011,metal);
        }else{
            b.box(x,.111,.377,spacing,.257,.476,metal);
            b.box(x,.137,.634,spacing,.281,.073,0x939088);
            b.rect(solid,x,.251,.269,spacing-.063,.071,0x262825);
            // One primary menu next to the entry, never several duplicates
            // in adjacent panes. Keep the corner for a lit display.
            retailCase(b,x,spacing-.064,variant*7+i+9,title,sub,panel,letteringColor,
                       i==(variant%2?door-1:door+1),i==0 || i+1==count);
        }
    }
    b.box(w*.5-.18,.203,1.573,.069,.105,2.81,metal);
    for(double s:{-1.,1.}){
        b.box(s*(w*.5-.077),.103,1.689,.158,.34,3.11,trim);
        b.box(s*(w*.5-.077),.152,.405,.179,.37,.536,0x948b79);
    }
    b.box(0,.14,3.437,w,.442,.986,panel);
    for(double z:{2.971,3.92})b.box(0,.155,z,w+.052,.49,.079,metal);
    const bool type=brand=="Darren's Cafe" || brand=="KAYMA" || brand=="GoCar Tours";
    const auto face=type?print::Book:brand=="BIG BUS TOURS"?print::Slab:
                    brand=="WOK EXPRESS"?print::Block:brand=="THE BAKED BEAR"?print::Round:
                    brand=="LATTE EXPRESS"?print::Gothic:
                    brand=="SUNGLASSES" || brand=="JEWELRY" || shut?print::Serif:print::Sans;
    const double cap=arcade?.419:type?.614:brand.size()>15?.458:.512;
    if(arcade){
        // Shop names live on the continuous arcade fascia. At the
        // windows below, a narrow vent and address mark the entrance.
        const char* address=shut?"2737":brand=="Darren's Cafe"?"2731":
            brand=="SUNGLASSES"?"2715":"2711";
        for(int j=0;j<4;j++)b.rect(solid,0,.377,3.234+j*.096,w-.354,.043,0x202c31);
        if(b.yaw<0.)b.lettering(solid,address,(door-(count-1)*.5)*spacing,.189,2.706,.653,.139,0xefe2cb);
        if(brand=="Darren's Cafe" && b.yaw<0.)breakfastBlade(b);
    }else if(brand=="CHENNAI KINGS"){
        chennaiLightbox(b,w);
    }else if(brand=="DENNY'S"){
        print::text(printLayer,b.pos(0,.407,3.472),b.axis,"BREAKFAST     LUNCH     DINNER",w-.86,.267,
                    letteringColor,false,print::Serif,.17);
    }else{
        print::text(printLayer,b.pos(0,.407,3.472),b.axis,title,w-.671,cap,letteringColor,
                    brand=="7-ELEVEN" || brand=="enterprise",face,.058);
    }
    if(shade && brand!="Darren's Cafe" && brand!="CHENNAI KINGS"){
        const double reach=arcade?.841:1.22;
        const RGB fabric=0xe0000000|(panel&0xffffff);
        const bool stripe=type || brand=="THE BAKED BEAR" || brand=="LATTE EXPRESS";
        for(int i=-1;i<=1;i++){
            double x=i*w*.327,span=w*.32;
            V p=b.pos(x-span*.5,.29,2.94),q=p+b.axis*span;
            V a=b.pos(x-span*.5,reach,2.54),d=a+b.axis*span;
            if(stripe){
                for(int k=0;k<13;k++){
                    V s=b.axis*(span/13.);
                    solid.quad(p+s*k,p+s*(k+1),a+s*(k+1),a+s*k,k%2?0xe0e3d6b5:fabric);
                }
            }else solid.quad(p,q,d,a,fabric);
            for(int sign:{-1,1})solid.tri(sign>0?q:p,sign>0?d:a,(sign>0?q:p)-V(0,0,.423),fabric);
            b.box(x,reach,2.459,span,.043,.165,fabric);
            b.rect(solid,x,reach+.028,2.397,span,.022,0xe0d2c6b1);
            if(i==0 || !arcade)b.lettering(solid,arcade?"BREAKFAST & LUNCH":sub,x,reach+.039,2.455,span*.81,.10,letteringColor);
            hardware.pole(p-V(0,0,.66),a,.019,metal,5);
            hardware.pole(q-V(0,0,.66),d,.019,metal,5);
        }
    }
    if(!arcade)for(int i=0;i<3;i++)shopLight(b,(i-1)*w*.325,.33,3.89);
}
void inn(){
    // Wharf Inn, 2601 Mason. Two open galleries, painted balusters, a
    // covered drive-in gate and a projecting blade on the Mason Street wing.
    constexpr RGB blue=0x164586,rail=0xd2aa42,wall=0xe1dcd1,doors=0x436497,
        redwood=0x984137,soffit=0xc9c7b9,blacktop=0x494c4b;
    auto wing=[&](const Elevation& b,double width,int rooms,bool main){
        const double unit=width/rooms;
        b.box(0,-6.56,5.946,width,9.2,6.02,wall);
        b.box(0,-6.66,1.5,width,.21,2.97,0x474440);
        b.box(0,-1.,8.99,width+.268,2.742,.282,blue);
        b.box(0,-5.1,9.047,width+.25,10.53,.218,0x817e70);
        b.box(0,-4.2,.146,width,9.07,.043,blacktop);
        for(int s:{-1,1})b.box((width*.5-.091)*s,-5.6,4.49,.19,10.8,8.96,wall);
        for(int level=0;level<2;level++){
            double z=2.965+2.97*level;
            b.box(0,-.95,z,width,2.34,.205,soffit);
            b.box(0,.211,z+.08,width,.106,.117,wall);
            b.box(0,.127,z+1.051,width,.081,.07,rail);
            b.box(0,.127,z+.184,width,.064,.059,rail);
            for(int j=0;j<rooms;j++){
                const double x=(j-(rooms-1)*.5)*unit;
                const double entry=x+unit*.315;
                b.box(entry,-1.91,z+1.201,1.03,.116,2.245,0xebe5cb);
                b.rect(solid,entry,-1.842,z+1.19,.934,2.132,doors);
                b.box(entry-.337,-1.816,z+1.065,.081,.087,.185,0xb9a983);
                b.rect(solid,entry,-1.831,z+1.923,.171,.083,0xd9d8bd);
                b.rect(solid,x-.136*unit,-1.899,z+1.376,unit*.558,1.812,0x393a3c);
                for(int k:{-1,1}){
                    const double u=x-.136*unit+unit*.137*k;
                    b.rect(solid,u,-1.874,z+1.379,unit*.26,1.71,(j+k)%3==0?0x4d5159:0xd0c8b2);
                    for(int p=-2;p<=2;p++)b.rect(solid,u+p*unit*.044,-1.872,z+1.379,.035,1.68,0x8e8577);
                    b.rect(glass,u,-1.861,z+1.379,unit*.265,1.735,0x9aa8b5);
                }
                b.box(x+unit*.167,-1.789,z+1.79,.104,.097,.314,blue);
                b.rect(lamps,x+unit*.167,-1.726,z+1.79,.071,.24,0xffd98c);
                for(int p=0;p<19;p++){
                    const double u=x+unit*(double(p)/19.-.5);
                    if(!p)b.box(u,.127,z+.612,.054,.047,.884,rail);
                    else{
                        b.rect(solid,u,.141,z+.612,.02,.884,rail);
                        solid.quad(b.pos(u,.109,z+.17),b.pos(u,.109,z+1.054),
                                   b.pos(u,.143,z+1.054),b.pos(u,.143,z+.17),rail);
                    }
                }
                if(!level){
                    auto pillar=b.pos(x-unit*.47,-.294,.153);
                    solid.pole(pillar,pillar+V(0,0,2.78),.158,wall,10);
                    solid.pole(pillar,pillar+V(0,0,.53),.159,blue,10);
                    b.box(x-unit*.47,-3.19,.178,.077,5.44,.011,0xe0dccc);
                    b.box(x,-2.154,2.835,1.41,.112,.052,0x5f625e);
                    b.rect(lamps,x,-2.075,2.827,1.264,.022,0xf4e3ca);
                }
            }
        }
        if(!main)return;
        b.box(-9.6,-.88,1.58,12.,2.46,2.85,0x3b3430);
        for(int i=0;i<34;i++)b.box(-9.6,.357,.21+.077*i,11.88,.044,.016,0x594a41);
        b.box(-9.6,.654,2.96,12.23,1.57,.48,wall);
        b.lettering(solid,"WELCOME   TO   THE   WHARF",-9.6,1.458,3.006,8.69,.25,0x22272c);
        b.lettering(solid,"PLEASE PULL FORWARD  -  DO NOT BLOCK DRIVEWAY",-9.6,1.459,2.795,7.32,.083,0x362d27);
        for(int k=-5;k<=5;k++)b.box(-8.+k*.35,.413,5.848,.163,.7,5.55,redwood);
        auto blade=elevation(b.centre.x+2.39,b.centre.y+8.,0.);
        blade.box(0,0,6.45,3.26,.459,2.47,blue);
        for(int s:{-1,1}){
            auto f=elevation(blade.centre.x,blade.centre.y,s<0?pi:0.);
            for(int j=0;j<3;j++)print::text(printLayer,f.pos(0,.253,7.12-.661*j),f.axis,
                  j==0?"THE":j==1?"WHARF":"INN",2.91,.524,0xf8e8bb,true,print::Serif);
            for(int sign:{-1,1})f.box(0,.247,6.45+sign*1.127,3.11,.041,.034,0xb59351);
        }
    };
    wing(elevation(134.42,72.47,-turn),41.22,10,true);
    wing(elevation(105.48,69.13,0.),21.45,5,false);
    // Continue the roof returns around the courtyard, leaving a true void
    // beneath the upper rooms where the open parking bays are visible.
    solid.box({116.51,55.92,5.97},14.10,8.6,6.04,wall);
    solid.box({116.51,55.92,9.02},14.25,8.7,.22,blue);
    auto south=elevation(127.18,93.21,0);
    south.box(0,-.48,5.891,14.64,1.02,6.11,wall);
    south.box(0,.077,8.992,14.82,.3,.27,blue);
    for(int j=-1;j<=1;j++)for(int f:{0,1}){
        south.box(j*4.,.069,4.58+f*2.88,2.81,.187,1.72,0x5b6574);
        south.rect(panes,j*4.,.171,4.58+f*2.88,2.64,1.59,0x32444c);
        south.box(j*4.,.19,4.58+f*2.88,.058,.127,1.63,0xd3cbb8);
    }
    south.box(0,-2.,1.5,14.5,.22,2.99,0x222528);
    for(int j=-4;j<=4;j++)south.box(j*1.73,-.34,1.45,.20,.31,2.86,blue);
}
void beachGarage(){
    // 350 Beach. Five visible decks above one underground level. Width and
    // depth of 1560 come from the DataSF footprint. Full-height ramps stay
    // behind the street parapets, outside the playable space.
    auto front=elevation(71.37,91.73,0.);
    constexpr RGB concrete=0xbebbb3,cap=0xe1dcd1,shadow=0x2a3032;
    constexpr double width=41.37;
    front.box(0,-20.16,6.03,width,39.88,11.88,shadow);
    front.box(0,-18.,12.18,width+.16,36.76,.31,0x85827b);
    for(double sideOffset:{-20.46,20.46})front.box(sideOffset,-19.94,6.164,.53,39.89,12.31,concrete);
    for(int f=0;f<4;f++){
        const double z=3.39+f*2.64;
        front.box(0,.044,z,width,.518,.871,concrete);
        front.box(0,.023,z+.425,width+.11,.661,.084,cap);
        front.box(0,.054,z-.447,width,.545,.111,0x827f75);
        for(int i=-3;i<=3;i++){
            const double x=i*5.855;
            front.box(x,.115,z+.807,.461,.57,2.70,cap);
            if(f==3)front.box(x,.115,z+1.656,.57,.615,.122,concrete);
            if(i==3 || f==3)continue;
            for(int j:{0,1})front.box(x+2.92,.071,z+.61+j*.232,5.83,.049,.029,0x45474a);
            for(int j:{1,2,3})front.box(x+1.462*j,.074,z+.645,.043,.074,.438,0x6a6861);
            front.rect(lamps,x+2.78,-.178,z+1.81,1.32,.048,0xadc5cd);
            front.box(x+2.37,-.103,z+.86,.088,.103,1.25,0x6a6861);
        }
    }
    for(int i=-3;i<=3;i++)front.box(i*5.855,.142,1.57,.618,.53,2.96,concrete);
    for(int i=0;i<2;i++){
        const double x=2.925-i*5.85;
        front.box(x,.42,2.942,5.35,.269,.478,0x404848);
        front.lettering(lamps,i?"EXIT":"ENTER",x,.567,2.92,3.89,.27,i?0xff5946:0xc5ec92);
        for(double edge:{-2.175,2.175}){
            const V p=front.pos(x+edge,1.27,.14);
            hardware.pole(p,p+V(0,0,.932),.091,0xe3b54f,8);
            hardware.pole(p+V(0,0,.69),p+V(0,0,.78),.094,0xeeede6,8);
        }
        front.box(x+1.75,.84,.739,.433,.37,1.21,0xae4c32);
        front.box(x,.87,1.183,3.65,.123,.09,0xeae3d5);
        for(int j=-3;j<=3;j++)front.box(x+j*.498,.941,1.185,.17,.025,.094,0xcf523d);
    }
    front.box(0,.486,3.899,15.42,.512,1.26,0x263647);
    print::text(printLayer,front.pos(0,.768,3.923),front.axis,"PUBLIC PARKING",14.02,.861,0xfffbec,true,print::Sans,.129);
    for(int k=-2;k<=2;k++)shopLight(front,k*3.37,.62,4.56);
    auto enterprise=elevation(84.43,92.12,0.);
    streetDisplay(enterprise,13.89,"enterprise","RENT-A-CAR",0x253033,0xbebbb3,0xffffff,4);
    enterprise.box(-4.29,.39,3.45,1.07,.052,.812,0x22634c);
    enterprise.lettering(lamps,"e",-4.29,.438,3.49,.831,.717,0xfffbed);
    front.box(-12.93,.113,1.54,13.68,.536,2.891,concrete);
    for(int i=-2;i<3;i++){
        front.rect(panes,-12.93+i*2.41,.393,1.66,2.27,1.86,0x303e43);
        front.box(-12.93+i*2.41,.405,1.66,.053,.096,1.89,0x858c8c);
    }
    front.lettering(solid,"350",-12.93,.35,3.432,2.44,.483,0x292b2b);
}
#include "WharfZephyr.inl"
void masonStreet(){
    // The retail strip below Hotel Zephyr faces west across Mason.
    struct Unit{double y,width;const char *name,*product;RGB hue,metal;bool canopy;};
    const Unit strip[]={
        {18.15,18.51,"BIG BUS TOURS","SAN FRANCISCO",0x7b2822,0xd2bd8a,false},
        {32.17,9.45,"KRISPY KRUNCHY CHICKEN","CHICKEN",0x9c3423,0x413e33,true},
        {43.62,13.43,"7-ELEVEN","COFFEE   SNACKS",0x225848,0xd8d5bc,false},
        {55.82,10.92,"KAYMA","ALGERIAN EATERY",0x254745,0xb8844d,true}};
    for(int i=0;i<4;i++){
        const Unit& u=strip[i];
        auto b=elevation(154.52,u.y,turn);
        streetDisplay(b,u.width,u.name,u.product,u.hue,u.metal,0xffecce,i,u.canopy);
        if(i==2){
            for(double z:{2.916,3.964}){
                b.box(0,.403,z,u.width,.076,.124,0xc03d26);
                b.box(0,.399,z+.102,u.width,.081,.079,0xf28830);
            }
            b.rect(solid,1.88,.26,1.57,1.37,1.59,0xe5e4d8);
            b.lettering(solid,"FRESH",1.88,.276,1.729,1.18,.27,0x165643);
            b.lettering(solid,"COFFEE",1.88,.276,1.394,1.23,.24,0xb62f1c);
        }
    }
    zephyrWalk();
}
#include "WharfLots.inl"
#include "WharfBeachFront.inl"
#include "WharfBeachCorners.inl"
#include "WharfBeachDetails.inl"
void sideStreets(){
    anchorLanding();
    altonFront();
    altonJonesEntry();
    taylorSouth();
    beachArcade();
    taylorArcade();
    inn();
    beachGarage();
    masonStreet();
    returnShops();
    jonesCorner();
    jonesServices();
    lot(106.71,82.46,25.01,24.77,3,8);
    for(int i:{0,2,4,5,6,9})parked(131.24,54.46+i*4.117,.173,i%2?0.:pi,i+2,i%3?0x4d949595:0x3b335671);
}

#pragma once
#include "Frontages.h"
#include "WharfCraft.h"
#include "WharfType.h"

namespace bw::jefferson {
// North-facing retail bays. Local horizontal coordinates run left to right
// from the sidewalk, and depth is positive toward the pedestrian.
constexpr RGB brass=0xc59655, iron=0x303a3e, frame=0x233137, light=0xffdda2,
              stone=0xe3d5bb, grout=0xb6a587, shadow=0x2e2121, creamPaint=0xffefcf;
struct Bay {
    Mesh& wall;
    Mesh& lit;
    Mesh& glazing;
    Mesh& printLayer;
    V centre;
    double yaw;
    V axis,face;
    Bay(Mesh& m, Mesh& lamps, Mesh& windows, Mesh& words, V c, double rotation)
        : wall(m),lit(lamps),glazing(windows),printLayer(words),centre(c),yaw(rotation),
          axis(std::cos(yaw),std::sin(yaw),0),face(-axis.y,axis.x,0) {}
    V pos(double u,double v,double z) const { return centre+axis*u+face*v+V(0,0,z); }
    void box(double u,double v,double z,double w,double d,double h,RGB ink) const {
        wall.box(pos(u,v,z),w,d,h,ink,yaw);
    }
    void rect(Mesh& dest,double u,double v,double z,double w,double h,RGB ink) const {
        dest.quad(pos(u-w*.5,v,z-h*.5),pos(u-w*.5,v,z+h*.5),
                  pos(u+w*.5,v,z+h*.5),pos(u+w*.5,v,z-h*.5),ink);
    }
    void lettering(Mesh& dest,const char* words,double u,double v,double z,
                   double maxWidth,double cap,RGB ink) const {
        wharf::print::label(printLayer,pos(u,v,z),axis,words,maxWidth,cap,ink,&dest==&lit);
    }
    // Elliptical brick and metal arch, with relief under the soffit.
    void arch(double u,double v,double spring,double w,double rise,double band,RGB ink) const {
        auto curve=[&](int i,double d,double depth){
            const double a=i*pi/20.;
            return pos(u+(.5*w+d)*std::cos(a),depth,spring+(rise+d)*std::sin(a));
        };
        for(int i=0;i<20;++i){
            V a=curve(i,0,v),b=curve(i+1,0,v);
            wall.quad(a,b,curve(i+1,band,v),curve(i,band,v),ink);
            wall.quad(b,a,curve(i,0,v-.16),curve(i+1,0,v-.16),ink);
            wall.quad(curve(i,band,v),curve(i+1,band,v),curve(i+1,band,v-.16),curve(i,band,v-.16),ink);
        }
    }
    // A recessed retail room with a door, light coves and a merchandise
    // display. All objects sit behind the outer transmissive pane.
    enum Use { Diner, Candy, Souvenir, Closed, Lobby };
    #include "WharfDisplays.inl"
    void room(double width,Use use,RGB trim,int seed) const {
        const double edge=width*.5,door=std::min(2.4,width*.37);
        const bool shut=use==Closed;
        box(0,-1.66,.155,width,3.32,.045,0x80695a);
        box(0,-1.66,3.60,width,3.32,.17,0x564137);
        for(int sign:{-1,1})box(sign*(edge-.09),-1.63,1.87,.18,3.26,3.46,trim);
        rect(wall,0,-3.23,1.85,width,3.4,shut?0x2d3134:0x5b392d);
        // Fixed lights above the entrance and a recessed pair of doors.
        const double gate=(seed%2?.18:-.18)*(width-door);
        doorway(gate,door,seed,use);
        rect(glazing,gate,-.37,1.395,door,2.43,0x90a7a9);
        for(int i=-1;i<=1;++i)box(gate+i*door*.5,-.33,1.40,.055,.095,2.5,iron);
        for(int sign:{-1,1}){
            box(gate+sign*.092,-.25,1.29,.034,.062,.66,brass);
            const double x1=gate+sign*door*.5,x2=sign*(edge-.09),w=std::abs(x2-x1),mid=(x1+x2)*.5;
            rect(glazing,mid,-.077,1.49,w,2.26,0x86a5ad);
            box(mid,-.095,.25,w,.21,.21,trim);
            box(mid,-.045,.38,w,.19,.06,brass);
            box(x1,-.16,1.42,.095,.45,2.54,frame);
            int panes=1+int(w/1.55);
            for(int j=1;j<panes;++j)box(x1+sign*w*j/panes,-.053,1.5,.049,.093,2.31,iron);
            if(shut)continue;
            if(use==Souvenir || use==Candy){
                display(mid,w,seed,use,sign);
            }else if(use==Diner){
                for(int j=0;j<int(w/1.65);++j){
                    const double x=x1+sign*(j+.5)*w/int(w/1.65);
                    box(x,-1.17,.95,1.16,.72,.074,0xca9961);
                    box(x,-1.17,.56,.13,.15,.74,frame);
                    const RGB seat=seed%2?0xe075302b:0xe0434539;
                    for(int k:{-1,1}){
                        box(x+.72*k,-1.14,.74,.16,.91,1.04,seat);
                        rect(wall,x+.579*k,-.711,.553,.353,.122,seat);
                        rect(wall,x+.727*k,-.675,1.192,.137,.029,0x452627);
                    }
                    const double drop=2.384+.104*((j+seed)%3);
                    rect(wall,x,-1.16,(drop+3.5)*.5,.019,3.561-drop,iron);
                    box(x,-1.16,drop,.324,.31,.18,brass);
                    rect(lit,x,-.997,drop-.065,.316,.061,light);
                    box(x+.135,-1.312,1.071,.109,.139,.179,0xcbbfa5);
                    rect(wall,x-.056,-1.288,1.052,.081,.122,0x962c25);
                    rect(wall,x-.056,-1.281,1.136,.046,.046,creamPaint);
                }
            }
        }
        rect(glazing,0,-.055,3.07,width-.18,.86,0x829ca4);
        for(int j=1;j<width/1.4;++j)box(j*1.4-edge,-.017,3.06,.044,.065,.91,iron);
        box(0,-.03,2.63,width,.15,.104,trim);
        if(shut){
            rect(wall,0,-.57,1.875,width-.24,3.45,0x515451);
            for(int j=0;j<32;++j)rect(wall,0,-.551,.26+.102*j,width-.24,.018,iron);
            rect(wall,gate,-.52,1.61,.51,.64,0xe8dfc5);
            lettering(wall,"CLOSED",gate,-.512,1.64,.45,.08,0x4b392a);
        }else{
            rect(lit,0,-2.85,3.24,width-.6,.05,light);
            if(use==Diner || use==Lobby)serviceWall(width,use,seed);
        }
    }
    void marquee(const char* name,double width,RGB paint,RGB text,bool bulbs) const {
        const double v=bulbs?1.46:.38;
        box(0,.5*v,4.065,width,v,.97,paint);
        rect(wall,0,v+.003,4.45,width,.041,flora::tint(paint,.64));
        rect(wall,0,v+.003,3.672,width,.023,flora::tint(paint,.53));
        for(int j:{-1,1}){
            box(0,.5*v,4.065+.476*j,width+.10,v+.12,.091,brass);
            if(bulbs){
                int n=int(width/.25);
                for(int k=0;k<n;++k)rect(lit,width*((k+.5)/n-.5),v+.066,4.065+j*.477,.067,.067,light);
            }
        }
        lettering(wall,name,.018,v+.019,4.039,width-.44,.637,flora::tint(paint,.46));
        lettering(lit,name,0,v+.065,4.066,width-.44,.637,text);
    }
    // Pitched canvas awning with folded hems, alternating faded stripes
    // and end brackets. Woven material ID keeps specular response soft.
    void canopy(double u,double width,double reach,RGB paint) const {
        const int n=2*int(width/.73)+1;
        valance(u,width,reach,paint,n);
        for(int k:{-1,1}){
            double x=u+k*(width*.5-.056);
            wall.pole(pos(x,.04,2.43),pos(x,reach-.056,2.866),.027,iron,4);
        }
    }
    #include "WharfSabella.inl"
    #include "WharfWaxMuseum.inl"
    #include "WharfJeffersonSigns.inl"
};
} // namespace bw::jefferson

namespace bw {
inline void wharfShops(Mesh& solid,Mesh& glow,Mesh& glassMesh,Mesh& printLayer,double west,double east,double frontage) {
    using namespace jefferson;
    // 2010 DataSF footprint IDs 2275, 11006, 7275, 893 and 11770, in
    // west-to-east order. The elevations and tenant divisions are estimates.
    const double scale=(east-west)/126.6;
    auto X=[&](double station){return west+station*scale;};
    auto north=[&](double station,double setback=0.){
        return Bay(solid,glow,glassMesh,printLayer,{X(station),frontage+setback,0},pi);
    };
    auto shell=[&](double start,double end,double setback,double depth,double height,RGB paint,bool dining=false){
        const double width=(end-start)*scale,mid=(start+end)*.5;
        auto b=north(mid,setback);
        // Leave two shallow, connected bays behind the restaurant's windows.
        const double rearHeight=dining && start==0?6.602:height;
        const double clerestory=dining?6.602:height;
        b.box(0,-(depth+3.4)*.5,rearHeight*.5,width,depth-3.4,rearHeight,paint);
        b.box(0,-1.70,(clerestory+3.5)*.5,width,3.4,clerestory-3.5,paint);
        b.box(0,-depth*.5,height+.04,width,depth,.08,0x605a54);
        for(int j:{-1,1})b.box(j*(.5*width-.10),-depth*.5,height+.185,.20,depth,.34,paint);
        // Rooftop enclosures and louvres appear above lower adjacent roofs.
        for(int i=0;i<int(width/7);++i) {
            const double x=(i+.5-.5*int(width/7))*5.3;
            const double y=-5.5-(i%3)*3.4,h=.94+.33*(i%4);
            b.box(x,y,height+h*.5,2.84,2.62,h,0x8b8880);
            b.box(x,y,height+h,2.93,2.71,.105,0xa5a6a2);
            for(int k=0;k<6;++k)b.rect(solid,x,y+1.322,height+h-.16-.091*k,2.27,.041,0x41484a);
        }
    };
    constexpr RGB apple=0xa42c24, terra=0xa0593c, champagne=0xeab776, fir=0x215150;
    // Taylor intersection. Sweep a rounded corner from the restaurant's
    // Taylor elevation to its Jefferson windows. The museum is shuttered.
    shell(3,27.3,0,41.75,12.56,0xb09676,true);
    shell(0,3,3.,38.75,12.56,0xb09676,true);
    auto restaurant=north(15.15);
    restaurant.arcades(24.3*scale,6,apple,3.37);
    restaurant.box(-12.15*scale+.063,-1.706,9.517,.126,3.412,6.043,0x8c3229);
    Bay taylor(solid,glow,glassMesh,printLayer,{west,frontage+22.375,0},turn);
    taylor.arcades(38.75,9,apple,2.94*scale);
    taylor.box(19.29,-1.5*scale,9.565,.199,3.*scale,6.01,0x8c3229);
    taylor.box(0,-.034,3.3,38.75,.098,6.60,0x7b392f);
    for(int i=0;i<8;++i){
        double x=(i-3.5)*4.75;
        taylor.rect(solid,x,.049,2.82,4.27,4.66,0x2e393d);
        taylor.rect(glassMesh,x,.088,2.82,4.27,4.66,0x8aa0a5);
        for(int j=-1;j<=1;++j)taylor.box(x+1.08*j,.10,2.8,.07,.14,4.7,iron);
        taylor.box(x,.18,4.,4.32,.32,.19,apple);
        taylor.box(x,.14,1.,4.32,.26,.095,iron);
    }
    wharf::print::relief(printLayer,taylor.pos(-10.72,.238,5.836),taylor.axis,"Applebee's",9.87,.889,0xfff3e4,true,wharf::print::Book,-.038,.072);
    wharf::print::relief(printLayer,restaurant.pos(5.073,.421,6.67),restaurant.axis,"Applebee's",8.358,.84,0xfff2df,true,wharf::print::Book,-.039,.118);
    restaurant.orchardBadge(.984,.421,6.793,.917);
    taylor.orchardBadge(-15.279,.238,5.881,.875);
    taylor.lettering(solid,"2770",-7.13,.213,3.566,1.095,.261,brass);
    // Framed display boards and a timber door on the Taylor side.
    for(int i=0;i<3;++i){
        const double u=-12.48+i*1.50;
        taylor.box(u,.27,2.57,1.38,.21,2.30,iron);
        taylor.rect(solid,u,.39,2.57,1.25,2.13,i==1?0x5a2521:0x3e4443);
        taylor.grillBoard(u,i);
    }
    for(int j:{-1,1}){
        const double x=-7.13+.578*j;
        taylor.box(x,.227,1.56,1.15,.17,2.86,0x583127);
        taylor.rect(solid,x,.323,1.87,.92,1.95,frame);
        taylor.rect(glassMesh,x,.345,1.87,.884,1.89,0x9aabb1);
        taylor.box(x-.46*j,.394,1.44,.08,.12,.59,brass);
    }
    V centre(X(3),frontage+3.,0);
    auto bend=[&](int i,double d,double z){
        const double a=i*pi/24;
        return centre+V(-(3.*scale+d)*std::cos(a),-(3.+d)*std::sin(a),z);
    };
    for(int i=0;i<12;++i){
        auto strip=[&](Mesh& dest,double start,double finish,double d,RGB col){
            dest.quad(bend(i,d,start),bend(i+1,d,start),bend(i+1,d,finish),bend(i,d,finish),col);
        };
        strip(solid,0,6.787,0,apple);
        strip(solid,9.602,12.65,0,apple);
        solid.tri(centre+V(0,0,6.586),bend(i,0,6.586),bend(i+1,0,6.586),0x604231);
        strip(solid,.37,3.42,.024,frame);
        strip(glassMesh,.37,3.42,.063,0x86a5ad);
        strip(glassMesh,6.78,9.63,.063,0x86a5ad);
        for(double z:{.33,3.51,6.52,9.69,12.42})strip(solid,z,z+.17,.23,stone);
        solid.pole(bend(i,.095,.31),bend(i,.095,3.51),.045,iron,4);
        solid.pole(bend(i,.095,6.75),bend(i,.095,9.70),.045,iron,4);
        solid.tri(centre+V(0,0,12.63),bend(i,0,12.63),bend(i+1,0,12.63),0x635752);
    }
    // Quarter-turn frame for the corner blade, tangent to the curved masonry.
    Bay brand(solid,glow,glassMesh,printLayer,bend(6,.14,0),pi*.75);
    // Broad white mixed-case letters hang across the red corner arch.
    for(int k=-2;k<=2;k++)brand.box(k*.873,-.338,10.787,.072,1.122,.793,0x562823);
    brand.box(0,.242,10.747,4.534,.11,.176,iron);
    wharf::print::relief(printLayer,brand.pos(0,.351,10.793),brand.axis,"Applebee's",4.901,.697,0xfff7ee,true,wharf::print::Book,-.046,.113);
    brand.box(0,.106,5.185,3.982,.253,.731,0x70251f);
    wharf::print::text(printLayer,brand.pos(0,.253,5.196),brand.axis,"GRILL + BAR",3.518,.304,creamPaint,true,wharf::print::Grotesk,.096);
    auto gifts=north(8.1);
    gifts.room(10.2*scale,Bay::Souvenir,0x783c2a,4);
    gifts.marquee("WHARF CENTRAL",10.1*scale,0x393c33,champagne,false);
    gifts.canopy(0,9.92*scale,1.06,0x863c31);
    gifts.box(0,.048,5.35,10.15*scale,.17,1.44,0x714238);
    gifts.lettering(solid,"SOUVENIRS AND SPORTSWEAR",-.53,.152,5.35,8.61*scale,.39,0xffdfa2);
    for(int i=0;i<4;++i){
        const double x=(i-1.5)*2.29*scale;
        solid.pole(gifts.pos(x,.15,5.99),gifts.pos(x,.76,6.13),.025,iron,5);
        solid.pole(gifts.pos(x,.76,6.13),gifts.pos(x,.82,5.90),.025,iron,5);
        solid.pole(gifts.pos(x,.82,5.94),gifts.pos(x,.84,5.818),.14,iron,8);
        gifts.rect(glow,x,.984,5.819,.18,.04,light);
    }
    auto museum=north(20.25);
    museum.room(14.10*scale,Bay::Closed,apple,2);
    // Ripley's closed on 1 Dec 2026. Permit 202611120688 authorizes
    // removal of the signs. Treat an unlettered fascia as an inference.
    museum.box(0,.21,4.95,14.1*scale,.52,2.78,0x912928);
    museum.box(0,.54,4.89,13.8*scale,.18,2.26,0x632826);
    for(int j=-10;j<=10;j++){
        museum.box(j*.637*scale,.643,4.89,.019,.018,2.21,0x431e22);
        for(double z:{4.19,5.61})museum.box(j*.637*scale,.662,z,.033,.07,.048,iron);
    }
    museum.lettering(solid,"175",0,.673,3.973,.941,.244,champagne);
    for(int j=0;j<3;++j){
        const double u=(j-1)*4.66*scale;
        museum.arch(u,.41,2.50,4.06*scale,.838,.25,apple);
        for(int k:{-1,1})museum.box(u+k*(2.03*scale+.13),.145,1.31,.26,.53,2.35,apple);
    }
    auto lobby=north(28.5,2.97);
    lobby.room(2.4*scale,Bay::Lobby,iron,0);
    lobby.box(0,-1.8,6.3,2.4*scale,3.6,5.52,terra);
    lobby.marquee("ENTRY",2.4*scale,iron,stone,false);

    // Pacific Fair and the open passage between 165 and 155.
    shell(29.7,38.,0,41.5,7.38,0xd9c5a4);
    auto arcade=north(33.85);
    arcade.room(8.3*scale,Bay::Lobby,fir,1);
    arcade.marquee("PACIFIC FAIR SHOPS",8.23*scale,fir,light,false);
    arcade.canopy(0,8.19*scale,1.38,fir);
    arcade.box(0,.09,7.32,8.55*scale,.61,.37,stone);
    arcade.box(0,.06,6.98,8.43*scale,.38,.095,brass);
    for(int i=-2;i<=2;++i){
        double x=i*1.55*scale;
        arcade.rect(solid,x,.031,5.8,1.37*scale,1.95,fir);
        arcade.rect(solid,x,.041,5.8,1.18*scale,1.79,0x64645d);
        arcade.rect(glassMesh,x,.079,5.8,1.18*scale,1.79,0x7e9fa6);
        for(int k=0;k<7-i;++k)arcade.rect(solid,x,.051,6.62-.11*k,1.13*scale,.066,0xb9b5a2);
    }
    auto passage=north(41.15);
    passage.box(0,-20.75,.078,6.3*scale,41.5,.127,0xb5a48d);
    passage.box(0,-32.,3.95,6.3*scale,.55,7.8,0xc0b295);
    for(int i=0;i<6;++i){
        double v=-2.-i*4.4;
        passage.box(0,v,3.72,6.28*scale,.18,.21,0x785037);
        for(int j:{-1,1})passage.box(j*2.7*scale,v,1.85,.19,.21,3.55,0x6f4e3c);
        if(i<5)for(int k=-5;k<=5;++k)
            passage.box(k*.55*scale,v-2.2,3.89,.088,4.41,.145,0x9a7350);
    }
    passage.box(0,-1.92,3.29,5.40*scale,.15,.86,fir);
    passage.lettering(solid,"SHOPS",0,-1.824,3.29,4.1*scale,.49,creamPaint);

    shell(44.3,58.6,1.48,39.72,7.0,0xe4c6a1);
    auto chicken=north(51.45,1.48);
    chicken.room(14.3*scale,Bay::Diner,terra,2);
    chicken.marquee("POLLO CAMPERO",14.19*scale,0xca5328,0xffe9ae,false);
    for(int j=-2;j<=2;++j){
        const double x=j*2.72*scale;
        chicken.rect(solid,x,.045,5.58,2.40*scale,1.72,0x573b31);
        chicken.rect(glassMesh,x,.073,5.58,2.21*scale,1.58,0x84989a);
        chicken.box(x,.11,5.58,.086,.144,1.66,0xc2aa8d);
        chicken.box(x,.135,4.72,2.54*scale,.35,.138,stone);
    }
    // The completed sign package includes an illuminated projecting blade.
    for(double z:{4.61,5.69})solid.pole(chicken.pos(4.374,.113,z),chicken.pos(4.374,1.991,z),.045,iron,6);
    chicken.box(4.374,1.247,5.177,.196,1.692,1.465,0xe78724);
    for(int s:{-1,1}){
        Bay f(solid,glow,glassMesh,printLayer,chicken.pos(4.374-.109*s,1.247,0),s*turn);
        f.rect(solid,0,0,5.177,1.604,1.402,0xb4311c);
        f.lettering(glow,"POLLO",0,.017,5.431,1.08,.233,creamPaint);
        f.lettering(glow,"CAMPERO",0,.017,5.027,1.492,.328,creamPaint);
    }
    chicken.canopy(-4.71*scale,4.29*scale,.854,0xd26925);
    chicken.canopy(4.71*scale,4.29*scale,.854,0xd26925);
    chicken.box(0,.17,6.98,14.36*scale,.66,.36,terra);
    for(int i=0;i<52;++i){
        const double x=(i-25.5)*.271*scale;
        solid.pole(chicken.pos(x,-.08,7.25),chicken.pos(x,.58,6.87),.12,i%3?0xb7663d:0x9d4e35,6);
    }

    // Former wax museum block. The two recessed sections follow the surveyed
    // footprint. Raised pilasters, limestone surrounds and brick repairs span
    // multiple storefronts independently of the tenants below.
    constexpr RGB brick=0x94533e, cider=0xb85226, lintel=0xdbc3a1;
    constexpr double edges[]={58.6,67.2,79.6,90.8,103.5,114.3};
    constexpr const char* names[]={"TOUR STORE","NATION'S","THE ESCAPE GAME","IT'SUGAR","CHOCOLATE STORE"};
    constexpr RGB panels[]={0x3c5161,0x9d2925,0x25354b,0x973254,0x603831};
    constexpr RGB letters[]={0xffdfa7,0xffedc8,0xf6e5b9,0xff9cb5,0xffc467};
    const Bay::Use uses[]={Bay::Souvenir,Bay::Diner,Bay::Lobby,Bay::Candy,Bay::Candy};
    for(int i=0;i<5;++i){
        const double lo=edges[i],hi=edges[i+1],w=(hi-lo)*scale;
        const double set=i%2?.72:0;
        const double h=i%2?11.8:12.33;
        auto b=north((lo+hi)*.5,set);
        shell(lo,hi,set,41.5-set,h,brick);
        b.room(w,uses[i],iron,i+6);
        if(i==2 || i==3){
            for(int s:{-1,1}){
                double x=s*(.5*w-.254);
                b.box(x,.162,h*.5,.503,.478,h,stone);
                b.box(x,.196,.439,.669,.618,.623,grout);
                b.box(x,.196,h-.393,.722,.634,.354,stone);
            }
            b.box(0,.124,h-.155,w,.643,.329,lintel);
            b.box(0,.112,h+.111,w,.781,.163,stone);
            b.rect(solid,0,.007,7.562,w-.523,8.17,0xb59c77);
            for(int j=0;j<54;j++)b.rect(solid,0,.014,3.668+.147*j,w-.49,.014,0xd9be90);
            if(i==2)b.escapeEntry(w,lintel);
            else b.confectionArch(w,lintel);
        }else{
            if(i==4)b.confectioner(w,panels[i]);
            else b.marquee(names[i],w-.14,panels[i],letters[i],i==1);
            b.box(0,.13,4.86,w,.5,.30,lintel);
            b.box(0,.183,5.10,w,.59,.166,grout);
            for(int j:{-1,1}){
                const double x=j*(w*.5-.252);
                b.box(x,.16,(h+.16)*.5,.50,.45,h-.16,i%2?grout:lintel);
                for(int k=0;k<14;++k)b.rect(solid,x,.39,5.42+.44*k,.491,.024,grout);
                b.box(x,.25,.58,.69,.64,.83,grout);
                b.box(x,.24,5.11,.67,.61,.29,stone);
                b.box(x,.24,h-.63,.72,.64,.47,stone);
            }
            b.box(0,.106,h-.28,w,.64,.377,lintel);
            b.box(0,.121,h+.05,w,.79,.238,stone);
            for(int j=1;j<int(w/.4);++j)b.box(j*.4-w*.5,.133,h-.526,.18,.43,.156,grout);
            // Face masonry is split at each change of plane. The courses share
            // vertices with neither windows nor signs and stay behind both.
            b.rect(solid,0,.007,(h+4.78)*.5,w-.438,h-4.78,0xb09676);
            for(int j=0;j<39;++j){
                const double z=5.24+.154*j;
                b.rect(solid,0,.014,z,w-.48,.011,0xd0b899);
                for(int k=0;k<5;++k){
                    const double x=std::fmod((j*11+k*7+i*3)*.366,w-1.4)-.5*(w-1.4);
                    b.rect(solid,x,.020,z+.076,.313,.131,(j+i+k)%3?0x9f8268:0xc1a68a);
                }
            }
            const int bays=i%2?4:3;
            const double pitch=(w-1.20)/bays;
            for(int j=0;j<bays;++j){
                const double x=(j+.5-bays*.5)*pitch,open=pitch-.47;
                b.rect(solid,x,.051,7.68,open,4.44,0x303737);
                b.rect(glassMesh,x,.089,7.68,open,4.44,0x7f999f);
                for(int panel=-1;panel<=1;panel++){
                    const double drop=.119+.127*((i+2*j+3*panel+5)%7);
                    const double u=x+panel*open/3.;
                    b.rect(solid,u,.059,9.887-.5*drop,open/3.-.044,drop,0x857867);
                    b.rect(solid,u,.065,9.887-drop,open/3.-.04,.047,0x594b37);
                }
                for(int k:{-1,1}){
                    b.box(x+k*(open*.5+.08),.126,7.70,.16,.254,4.53,lintel);
                    b.box(x+k*open/6.,.118,7.70,.064,.116,4.46,iron);
                }
                b.box(x,.134,5.45,open+.40,.384,.23,stone);
                for(double z:{7.96,9.9})b.box(x,.142,z,open,.13,.114,iron);
                b.arch(x,.252,9.91,open,1.15,.171,lintel);
                for(int k=0;k<16;++k){
                    auto p=[&](int n){return b.pos(x+open*.5*std::cos(n*pi/16),.057,9.86+1.15*std::sin(n*pi/16));};
                    solid.tri(b.pos(x,.057,9.858),p(k+1),p(k),0x33434a);
                }
                b.box(x,.22,11.1,.25,.297,.42,stone);
            }
            b.railing(w,i);
            // Painted upper-window inserts. Keep most glass visible at walking height.
            if(i==1){
                b.box(0,.28,7.97,w-.94,.23,1.47,iron);
                b.rect(solid,0,.413,7.97,w-1.16,1.32,cider);
                wharf::print::text(printLayer,b.pos(0,.432,7.97),b.axis,"BURGERS   BREAKFAST   PIES",
                                   w-1.46,.54,creamPaint,false,wharf::print::Block,.026);
            }
        }
        if(i==0){
            // A row of framed excursion offers, protected behind the shop window.
            for(int k=0;k<3;++k){
                const double x=(-3.18+.85*k)*scale;
                b.rect(solid,x,-.184,1.65,.77,1.36,0xf7e9bc);
                b.rect(solid,x,-.18,1.74,.684,.903,0x6f98ae);
                b.rect(solid,x,-.176,1.44,.684,.303,0x21628d);
                b.rect(solid,x,-.17,1.51,.56,.04,0xddd7c2);
                b.rect(solid,x,-.165,1.57,.34,.081,0xfce7bd);
                b.lettering(solid,k==0?"ISLAND":k==1?"BAY":"BOATS",x,-.158,1.145,.64,.114,0x152948);
            }
        }
        if(i==2){
            // A display near the outermost window, leaving the doors clear.
            b.box(-3.967,-.298,1.543,1.536,.086,1.979,iron);
            b.rect(solid,-3.967,-.247,1.543,1.411,1.858,0x31485c);
            b.lettering(glow,"ALCATRAZ",-3.967,-.239,2.151,1.234,.202,light);
            b.rect(solid,-3.967,-.235,1.312,1.399,.323,0x597881);
            b.rect(solid,-3.967,-.229,1.463,1.081,.149,0x2a2d2b);
            b.rect(solid,-3.967,-.223,1.592,.771,.202,0x343537);
            b.rect(solid,-3.721,-.219,1.737,.083,.339,0xe2dbc8);
            b.rect(solid,-3.721,-.211,1.908,.129,.062,0x28373b);
            for(int k=0;k<6;k++)b.rect(glow,-4.241+.096*k,-.211,1.625,.044,.061,0xf7db94);
            b.lettering(solid,"PRISON BREAK",-3.967,-.223,.891,1.186,.132,creamPaint);
            // Theatre-style illuminated ticket kiosk on one side of the door.
            b.box(1.825,-.782,1.02,2.26,.72,1.66,panels[i]);
            b.box(1.825,-.79,1.87,2.36,.81,.115,brass);
            b.lettering(glow,"TICKETS",1.825,-.40,1.34,1.167,.213,light);
            for(int k=0;k<3;++k)b.rect(solid,1.825,-.403,.65+k*.087,2.1,.025,brass);
        }
        if(i==3){
            // Lollipop display in front of the wall of smaller packages.
            for(int k=0;k<5;++k){
                double x=(-.402+.078*k)*w,z=1.82+.27*(k%3),r=.296+.045*(k%2);
                b.box(x,-.53,(z+.36)*.5,.037,.037,z-.36,stone);
                for(int j=0;j<16;++j){
                    auto spoke=[&](int a){return b.pos(x+r*std::cos(a*pi/8.),-.49,z+r*std::sin(a*pi/8.));};
                    solid.tri(b.pos(x,-.49,z),spoke(j+1),spoke(j),j%2?creamPaint:k%2?0x4ba4ae:0xe56080);
                }
            }
        }
        if(i==1){
            Bay blade(solid,glow,glassMesh,printLayer,b.pos(-w*.5+.53,1.09,7.088),turn);
            blade.box(0,0,0,1.93,.21,4.41,0x9d2e22);
            for(int k:{-1,1}){
                Bay f(solid,glow,glassMesh,printLayer,blade.pos(0,k*.121,0),k==1?turn:-turn);
                f.rect(solid,0,0,0,1.72,4.16,0xc45326);
                for(int j=0;j<4;++j)wharf::print::text(printLayer,f.pos(0,.014,1.43-j*.948),f.axis,std::string_view(&"PIES"[j],1),.81,.772,light,true,wharf::print::Narrow);
            }
        }
    }
    // Jefferson & Mason, permit 202506269517. The two advertised
    // sizes are 34 x 6 and 25 x 6 feet. Orientation and displays are
    // estimates from the February 2026 appearance of the corner.
    constexpr RGB aqua=0x77bcc6, ink=0x9e3028, goldLeaf=0xdeaf5a;
    const V apex(east,frontage-.46,0.);
    const double across=12.3*scale;
    auto mason=north(120.45,-.46);
    mason.box(.5*3.4,-15.925,2.49,across-3.4,25.05,4.98,0x6d837f);
    mason.box(0,-14.225,4.188,across,28.45,1.728,aqua);
    mason.box(0,-14.225,5.084,across,28.45,.106,0x67615b);
    mason.box(0,-14.225,.157,across,28.45,.038,0x45403a);
    mason.box(.5*across-.061,-1.71,1.783,.122,3.42,3.238,aqua);
    mason.box(-.5*across+1.715,-28.392,1.783,3.43,.114,3.24,aqua);
    mason.box(.5*across-1.74,-3.356,1.731,3.48,.109,3.2,iron);
    mason.box(-.5*across+.09,0,1.78,.18,.218,3.373,aqua);
    for(int dir:{-1,1}){
        Bay shop(solid,glow,glassMesh,printLayer,apex,dir==1?pi:-turn);
        const double width=dir==1?across:28.45,span=(dir==1?25.:34.)*.3048;
        shop.box(dir*width*.5,.036,4.059,width,.138,2.178,aqua);
        for(double z:{3.278,5.14})shop.box(dir*width*.5,.115,z,width,.117,.046,0x667471);
        shop.rect(solid,dir*span*.5,.157,4.19,span,1.829,0xb987ced5);
        const double price=span*.132,word=.629*span;
        auto title=[&](double u,const char* titleText,double w,RGB tone){
            for(double dz:{-.026,.026})
                wharf::print::text(printLayer,shop.pos(u*dir,.175,4.05+dz),shop.axis,titleText,w,1.182,creamPaint,false,wharf::print::Serif,.018);
            wharf::print::text(printLayer,shop.pos(u*dir,.188,4.05),shop.axis,titleText,w,1.159,tone,false,wharf::print::Serif,.018);
        };
        title(price,"$10",.253*span,goldLeaf);
        title(word,"HOODIES!",.719*span,ink);
        shop.lettering(solid,dir==1?"Don't be Chilly...":"Don't Pay More...",dir*word,.191,4.843,span*.55,.251,ink);
        // A short soffit over the corner entrance with painted arrows.
        shop.box(dir*width*.5,.017,2.979,width,.224,.579,aqua);
        shop.rect(solid,dir*3.326,.143,2.996,6.456,.469,0xa1cfce);
        shop.lettering(solid,"ENTER",dir*1.63,.161,2.982,1.56,.332,0x155739);
        shop.lettering(solid,"$5 TEES    $5 HATS",dir*4.513,.161,2.978,3.766,.337,iron);
        for(double x:{.267,.625}){
            shop.rect(solid,dir*x,.166,3.042,.114,.236,ink);
            solid.tri(shop.pos(x*dir-.142,.166,2.939),shop.pos(x*dir+.142,.166,2.939),shop.pos(x*dir,.166,2.773),ink);
        }
        // Shielded uplights and support arms along the bottom seam.
        for(int k=0;k<6;k++){
            double u=(k+.5)*dir*span/6.;
            solid.pole(shop.pos(u,.138,3.276),shop.pos(u,.617,3.392),.017,iron,5);
            shop.box(u,.621,3.429,.192,.151,.075,iron);
            shop.rect(glow,u,.554,3.456,.164,.047,light);
        }
        int bays=dir>0?3:7;
        double pitch=(width-2.394)/bays;
        for(int i=0;i<bays;++i){
            double u=dir*(2.394+(i+.5)*pitch);
            double v=i==0?-.661:-.92;
            shop.box(u-dir*pitch*.5,-.017,1.413,.174,.226,2.583,aqua);
            shop.box(u,-.079,.299,pitch,.205,.296,0x9b927f);
            shop.rect(solid,u,-2.86,1.58,pitch,2.86,0x282321);
            shop.rect(glassMesh,u,-.019,1.547,pitch-.157,2.272,0x8d9da1);
            shop.box(u,-.824,2.65,pitch*.923,.043,.052,0x70645c);
            if(i==0 && dir<0){
                shop.rect(solid,u,-.15,1.077,pitch-.193,1.287,0x66b5c3);
                shop.lettering(solid,"7,500 HOODIES!",u,-.134,1.507,pitch*.833,.236,ink);
                shop.lettering(solid,"ONLY $10",u,-.133,.916,pitch*.781,.572,0x253557);
            }else{
                const double rackWidth=pitch-.235;
                for(int row=0;row<3;row++){
                    const double z=.536+row*.394;
                    shop.shelf(u,-.467,z,rackWidth,.744,0xb5ab9a);
                    const int n=int(rackWidth/.449);
                    for(int k=0;k<n;k++){
                        const int code=3*i+row*5+k+3*dir+9;
                        if(code%11==0)continue;
                        shop.folded(u+rackWidth*((k+.5)/n-.5),-.521,z,.386,
                                    Bay::cotton[code%16],code%3+3,code);
                    }
                    if(row>0)shop.rect(glow,u,-.462,z-.035,rackWidth-.098,.017,0xcdb490);
                }
                for(int k=-1;k<=1;k++)shop.rect(solid,u+k*rackWidth*.32,-1.134,1.046,.046,1.104,iron);
            }
            shop.rect(glow,u,-.809,2.603,pitch-.411,.042,0xffeccb);
            const int garments=int((pitch-.161)/.59);
            for(int j=0;j<garments;j++){
                const double x=u+((j+.5)/garments-.5)*(pitch-.163);
                shop.sweatshirt(x,v,1.704+.024*((j+2*i)%3),i*5+3*j+7+(dir+1)*2);
            }
        }
        shop.box(dir*2.272,-.913,1.35,.064,.067,2.37,iron);
        shop.box(dir*1.734,-.913,.207,1.17,.096,.061,iron);
        shop.box(dir*1.193,-.913,1.352,.059,.076,2.37,iron);
        shop.rect(glassMesh,dir*1.734,-.923,1.36,1.054,2.266,0x8d9da1);
        shop.box(dir*1.343,-.844,1.237,.046,.062,.65,brass);
        shop.rect(solid,dir*1.743,-.885,1.696,.369,.183,iron);
        shop.lettering(glow,"OPEN",dir*1.743,-.876,1.691,.307,.092,0xfbd8a3);
        shop.box(dir*1.734,-.913,2.568,1.17,.09,.145,iron);
        for(int k=0;k<4;k++)shop.rect(glow,dir*(.92+.361*k),-.914,2.411,.061,.047,light);
        shop.box(dir*2.329,.021,1.079,.683,.107,1.676,iron);
        shop.rect(solid,dir*2.329,.127,1.079,.616,1.614,0x92c6cb);
        shop.lettering(solid,"SALE",dir*2.329,.137,1.408,.551,.207,ink);
        shop.lettering(solid,"$10",dir*2.329,.137,.814,.524,.397,0x233856);
    }
    // Two long shelves and a backlit panel behind the angled vestibule.
    // This closes the shop sightline without making an interior accessible.
    Bay vestibule(solid,glow,glassMesh,printLayer,apex+V(-2.63,2.63,0.),-.75*pi);
    vestibule.rect(solid,0,0,1.474,2.89,2.609,0x594333);
    vestibule.rect(solid,0,.04,2.152,2.622,.784,0x286575);
    vestibule.lettering(glow,"SAN FRANCISCO",0,.052,2.204,2.266,.188,creamPaint);
    vestibule.rect(solid,0,.058,1.956,2.247,.027,goldLeaf);
    vestibule.box(0,.253,.571,2.831,.491,.794,0x725a44);
    for(int j=0;j<2;j++){
        const double z=.974+j*.361;
        vestibule.shelf(0,.508,z,2.849,.46,stone);
        for(int k=-2;k<=2;k++)vestibule.folded(.49*k,.477,z,.401,
            Bay::cotton[6+k*2+3*j],4,k+j+6);
    }
    // Angled rooftop display. Only the support and inactive face persist.
    Bay board(solid,glow,glassMesh,printLayer,apex+V(-3.986,3.986,0.),-.75*pi);
    for(int s:{-1,1}){
        board.box(s*2.497,-.162,5.783,.414,.424,1.596,0xbab3a0);
        solid.pole(board.pos(s*2.497,-.106,7.911),board.pos(s*2.497,-2.,5.135),.078,iron,6);
    }
    board.box(0,0,8.159,9.15,.884,4.57,iron);
    board.rect(solid,0,.46,8.159,8.827,4.212,0x242830);
    for(int i=-6;i<=6;i++)board.rect(solid,i*.631,.472,8.159,.021,4.212,0x181a1b);
}
} // namespace bw

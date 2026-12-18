#pragma once
#include "Frontages.h"
    #include "WharfType.h"
    #include "WharfCraft.h"

namespace bw {
// Jefferson Street. DataSF ynuv-fyni 201006.0001962 gives the body, rear
// annex and detached flour silo. The saw-cut windows, trusses and equipment
// are original geometry, with proportions estimated from public views of
// the building (Wikimedia Commons, Boudin at Fisherman's Wharf).
inline void wharfBakery(Mesh& solid, Mesh& glow, Mesh& glassMesh, Mesh& printLayer, double west, double east, double frontage){
    if(!(east>west))return;
    const double sx=(east-west)/70.4;
    constexpr double depth=19.3, eave=9.74, ridge=13.70;
    constexpr RGB steel=0x56293137, edge=0x67525b5f, zinc=0x8b989e9d, stone=0xc1bdb1,
        enamel=0x66a31324, ivory=0xffebc7, brass=0xc78a3e, window=0x91b3bc;
    const V up(0,0,1),right(1,0,0),south(0,1,0);
    auto p=[&](double x,double y,double z){return V(west+x*sx,frontage+y,z);};
    auto box=[&](double x,double y,double z,double w,double d,double h,RGB col){
        solid.box(p(x,y,z),w*sx,d,h,col);
    };
    auto face=[&](Mesh& m,double x,double y,double z,double w,double h,RGB col){
        V c=p(x,y,z),u(w*sx*.5,0,0),v(0,0,h*.5);
        m.quad(c-u-v,c-u+v,c+u+v,c+u-v,col);
    };
    auto text=[&](Mesh& m,V c,V axis,std::string_view name,double h,RGB tint){
        wharf::print::label(printLayer,c,axis,name,name.size()*h*.94,h,tint,&m==&glow);
    };
    // The street-facing 5 m of the building is a real volume behind glass.
    // Keep the first-floor spandrel and deep reveals continuous between bays.
    box(35.2,-12.17,4.88,70.4,14.26,9.76,0x7c8383);
    box(35.2,-2.48,.085,70.4,5.2,.17,0x806c56);
    for(int dir:{-1,1})
        box(35.2+dir*18.66,-2.55,4.60,33.08,5.12,.26,steel);
    box(35.2,-.92,4.60,4.24,1.86,.26,steel);
    box(35.2,-4.47,4.60,4.24,1.27,.26,steel);
    box(35.2,-2.87,4.55,1.34,1.98,.26,0x976447);
    box(35.2,-2.52,9.35,70.4,5.12,.74,edge);
    box(12.10,-20.715,4.7,7.82,2.87,9.4,0x6c767a);
    box(12.10,-20.715,9.48,8.05,3.1,.18,steel);
    face(solid,35.2,-5.024,4.61,70.28,8.94,0x302829);
    for(int sign:{-1,1}){
        double wing=-depth*.5+sign*(depth*.5+.30);
        V a=p(-.24,wing,eave),b=p(70.64,wing,eave),c=p(70.64,-depth*.5,ridge),d=p(-.24,-depth*.5,ridge);
        if(sign==1)solid.quad(d,c,b,a,edge);else solid.quad(a,b,c,d,edge);
        // Underside, drip edges and ridge cap.
        box(35.2,wing,9.66,70.96,.16,.24,steel);
        for(double end:{-.20,70.60})
            solid.pole(p(end,wing,9.64),p(end,-depth*.5,ridge-.10),.145,steel,4);
    }
    box(35.2,-depth*.5,ridge,70.98,.40,.17,edge);

    #include "WharfBoudinGable.inl"
    #include "WharfBoudinSeal.inl"
    #include "WharfWestWall.inl"
    // Painted field on the rear loading annex.
    millSeal(p(12.1,-22.315,5.878),right*-1.,1.857,false);
    wharf::print::text(printLayer,p(12.1,-22.291,3.663),right*-1.,"BAKERY & CAFE",
                       4.509,.372,0x4f3029,false,wharf::print::Grotesk,.132);
    wharf::print::text(printLayer,p(12.1,-22.291,3.236),right*-1.,"FRESH EVERYDAY",
                       3.077,.161,0x483731,false,wharf::print::Roman,.18);

    // East flour silo with rolled seams, connecting catwalk and guard rails.
    V base=V(east+6.10,frontage-10,0);
    auto silo=[&](int j,double r,double h){
        double a=2*pi*j/32;
        return base+V(r*std::cos(a),r*std::sin(a),h);
    };
    constexpr RGB white=0xc9d0d3;
    for(int j=0;j<32;j++){
        V a=silo(j,1.55,.13),b=silo(j+1,1.55,.13),c=silo(j+1,1.55,12.68),d=silo(j,1.55,12.68);
        size_t start=solid.data.size();
        solid.quad(a,b,c,d,white);
        for(size_t k=start;k<solid.data.size();k++){
            V n=solid.data[k].pos-base;
            n.z=0;solid.data[k].n=n.unit();
        }
        solid.tri(d,c,base+up*12.79,white);
        for(double z:{2.62,5.16,12.55,12.94,13.30,13.69})
            solid.quad(silo(j,1.565,z),silo(j+1,1.565,z),silo(j+1,1.565,z+.039),silo(j,1.565,z+.039),
                       z>12.6?white:0x929c9f);
        if(j%4==0)solid.pole(d,silo(j,1.55,13.73),.032,white,5);
    }
    // Flour tank ventilation, manway and downlights on tubular arms.
    craft::turn(solid,base+up*12.711,up,20,{
        {0,.675,edge},{.055,.737,white},{.229,.737,zinc},
        {.302,.782,white},{.347,.782,white},{.38,0}});
    for(double a:{-.58,.578,1.793,2.932,4.284}){
        const V v=craft::radial(a),q=base+up*13.176;
        craft::rod(solid,q+v*1.532,q+v*2.31,.027,zinc);
        craft::rod(solid,q+v*1.543-up*.392,q+v*2.076,.021,zinc,5);
        craft::rod(solid,q+v*2.295+up*.024,q+v*2.22-up*.167,.098,white);
        glow.pole(q+v*2.22-up*.185,q+v*2.22-up*.161,.084,ivory,7);
    }
    const V tangent(.56,-.8285,0),outward=up.cross(tangent);
    millSeal(base+up*9.75+outward*1.591,tangent,1.212,true);
    wharf::print::text(printLayer,base+up*8.379+outward*1.586,tangent,"FRESH EVERYDAY",
                       1.513,.092,0x55312d,false,wharf::print::Roman,.174);
    solid.box(base+V(-3.42,0,6.30),5.44,2.12,.24,edge);
    craft::rod(solid,base+V(-4.961,0,6.827),base+V(-1.19,0,6.827),.132,zinc,10);
    for(int s:{-1,1}){
        solid.pole(base+V(-5.89,s*1.01,4.121),base+V(-1.68,s*1.01,6.229),.083,edge,4);
        solid.box(base+V(-3.54,s*1.01,7.42),5.05,.054,.063,steel);
        for(int j=0;j<6;j++)solid.box(base+V(-1.25-j*.95,s*1.01,6.89),.045,.056,1.04,steel);
    }

    // Long elevation. Vertical folds in the sheet metal are modeled in
    // pairs, leaving the glazing uninterrupted for oblique views.
    auto ribs=[&](double start,double stop,double bottom,double top,double y){
        int count=std::max(1,int((stop-start)/.184));
        double span=(stop-start)/count;
        for(int i=0;i<count;i++){
            double x=start+span*i;
            auto rib=[&](double a,double b,double h,double k,RGB tone){
                solid.quad(p(x+a,y+h,bottom),p(x+a,y+h,top),p(x+b,y+k,top),p(x+b,y+k,bottom),tone);
            };
            rib(0,span*.67,0,0,i%7==0?0x808887:0x858e8e);
            rib(span*.67,span*.83,0,.028,zinc);
            rib(span*.83,span,.028,0,0x797f80);
        }
    };
    auto lamp=[&](double x,double y,double z){
        box(x,y,(z+4.47)*.5,.029,.029,4.47-z,steel);
        solid.pole(p(x,y,z-.11),p(x,y,z+.06),.145,brass,8);
        glow.pole(p(x,y,z-.14),p(x,y,z-.095),.138,ivory,8);
    };
    #include "WharfCrust.inl"
    #include "WharfBoudinBreads.inl"
    auto beam=[&](double x,double z,double width,double h,RGB tint){
        box(x,-.042,z,width,.215,h,tint);
    };
    box(35.2,-.05,4.58,70.4,.34,.29,steel);
    box(35.2,-.02,9.28,70.4,.4,.38,stone);
    // A shallow upper register behind the entry. The trusses run
    // diagonally up to the eaves, set behind the inscription.
    for(int j=-5;j<=5;j++){
        face(solid,35.2+j*.976,-4.936,6.871,.893,3.982,j%2?0x394044:0x393837);
        face(solid,35.2+j*.976,-4.907,7.812,.895,.847,0x617276);
        box(35.2+j*.976,-3.897,8.517,.043,2.196,.053,steel);
    }
    for(int s:{-1,1})solid.pole(p(35.2+4.981*s,-3.686,4.685),p(35.2+s*.616,-3.686,8.93),.103,steel,4);
    box(35.2,-4.876,7.427,10.928,.182,.154,steel);
    box(35.2,-.018,6.702,10.244,.165,.077,steel);
    box(35.2,.026,9.49,70.4,.45,.068,zinc);
    // The west end contains the cafe. Central bays flank the entrance,
    // with bread production and cooling racks towards the flour tank.
    constexpr double pitch=70.4/12.,door=35.2;
    // Thirty foot opening under the east awning, centred between the
    // three extractors and the mural on the folded sheet metal.
    constexpr double sightline=30*.3048, demo=55.60;
    const double halfOpening=.5*sightline/sx,cheek=pitch-halfOpening;
    #include "WharfBoudinCafe.inl"
    for(int i=0;i<5;i++){
        bool mainPier=i==0;
        double x=mainPier?.24:i*pitch;
        box(x,-.31,4.66,mainPier?.49:.176,.83,9.31,mainPier?stone:steel);
        box(x,-.015,.39,mainPier?.53:.26,.30,.46,0x817b72);
    }
    for(int i=0;i<=10;i++){
        if(i==7||i==8)continue;
        const bool entry=i==5||i==6, work=i>=9;
        const double x=work?demo+(i-9.5)*pitch:pitch*(i+.5);
        RGB wall=work?0x888277:0x785344;
        face(solid,x,-4.987,2.32,pitch-.05,4.27,wall);
        box(x,-2.61,4.30,.135,4.96,.27,steel);
        face(glow,x,-4.972,3.76,pitch-.36,entry?.047:.103,work?0x955340:0xab6841);
        face(solid,x,-4.992,6.78,pitch-.02,4.08,i%3?0x594337:0x373635);
        for(int j=-1;j<=1;j++){
            double u=x+1.73*j;
            if(!entry && (i+j+3)%4!=0){
                const double dz=.152*((i+j+2)%3-1);
                face(solid,u,-4.955,7.47+dz,1.072,1.38,0x33272b);
                face(solid,u,-4.933,7.47+dz,.977,1.227,0xb78754);
                face(solid,u,-4.919,7.47+dz,.866,1.142,i%3?0x546970:0x825337);
                face(solid,u,-4.907,7.191+dz,.867,.481,0x483931);
                face(glow,u,-4.889,8.117+dz,.752,.028,0xd8a369);
            }
            box(u,-2.66,8.47,.04,.04,1.04,edge);
            solid.pole(p(u,-2.66,8.023),p(u,-2.66,8.138),.191,steel,8);
            face(glow,u,-2.66,7.957,.283,.125,0xefd2a0);
            face(solid,u,-2.628,7.877,.291,.026,brass);
            if(entry)continue;
            box(u,-1.12,5.28,1.31,.73,.105,0x80523a);
            box(u,-1.12,4.99,.13,.18,.60,steel);
            for(int dir:{-1,1})
                box(u+dir*.62,-1.17,5.32,.065,.61,.75,0x402f29);
        }

        double sill=(entry||work)?4.74:5.88;
        if(!entry&&!work)ribs(x-pitch*.5,x+pitch*.5,4.70,sill,-.061);
        face(glassMesh,x,-.15,(sill+9.08)*.5,pitch-.115,9.08-sill,window);
        beam(x,sill,pitch,.102,steel);
        beam(x,7.91,pitch,.073,steel);
        if(!entry)beam(x,6.89,pitch,.054,steel);
        for(int j=1;j<7;j++)
            box(x+(j-3.5)*pitch/7.,-.096,(sill+9.08)*.5,.058,.135,9.08-sill,steel);

        double low=entry?.18:.48;
        if(!entry){
            box(x,-.13,.312,pitch,.38,.35,0x978e80);
            beam(x,low,pitch,.084,edge);
        }
        if(!entry&&!work){
            face(glassMesh,x,-.19,(low+4.44)*.5,pitch-.105,4.44-low,window);
            for(int j=-1;j<=1;j++){
                box(x+j*pitch*.25,-.112,(low+4.44)*.5,.066,.14,4.44-low,steel);
            }
            beam(x,3.20,pitch,.085,steel);
        }
        if(entry){
            box(x,-4.63,1.56,2.67,.19,2.80,0x3e2821);
            for(int dir:{-1,1}){
                face(solid,x+dir*.61,-4.514,1.86,1.10,1.86,0x425963);
                face(glow,x+dir*.61,-4.498,2.59,.78,.043,0xf7c377);
            }
            box(x,-4.42,3.16,2.66,.32,.15,brass);
            // A single bistro stair and a rack at the far side of the
            // lobby. Preserve the opening under the cafe sign.
            if(i==5){
                box(x-.841,-3.524,1.447,2.161,.593,2.511,0x523022);
                for(int j=0;j<5;j++){
                    double z=.589+j*.397;
                    box(x-.841,-3.111,z,2.214,.419,.062,0x9f6744);
                    for(int k=-4;k<=4;k++){
                        double u=x-.841+k*.223,h=.201+.038*((j+k+5)%3);
                        box(u,-3.126,z+.024+h*.5,.172,.177,h,j%2?0x973424:0xc18f56);
                        face(solid,u,-3.032,z+.044+h*.5,.117,.083,ivory);
                    }
                }
                continue;
            }
            constexpr double dx=-1.;
            V foot=p(x-2.42*dx,-2.93,.20);
            V rise(4.8*dx*sx,0,4.44);
            for(int j=0;j<22;j++){
                V tread=foot+rise*((j+.5)/22.);
                solid.box(tread,.235*sx,1.319,.102,j%3?0x976447:0x95613f);
                solid.box(tread+right*.093+up*.046,.052,1.335,.017,brass);
                solid.box(tread-right*.097+up*.081,.029,1.328,.151,0x704733);
            }
            for(double y:{-.692,.692}){
                V bottom=foot+south*y-up*.121;
                solid.pole(bottom,bottom+rise,.129,steel,5);
                for(double z:{.367,.565,.761})solid.pole(bottom+up*z,bottom+rise+up*z,.013,zinc,5);
                solid.pole(bottom+up,bottom+rise+up,.037,enamel,5);
                for(int j=0;j<8;j++){
                    V post=bottom+rise*(j/7.);
                    solid.pole(post,post+up,.025,steel,4);
                }
            }
        }else if(work){
            // Marble worktop, steel cooling racks and three stages of crust.
            box(x,-.91,.619,pitch-.36,.75,.87,edge);
            box(x,-.89,1.089,pitch-.28,.88,.091,0xd5c6b0);
            box(x,-3.32,2.94,pitch-.25,1.34,.68,0x657074);
            face(solid,x,-2.637,2.951,pitch-.4,.47,0x874837);
            for(int rack:{-1,1}){
                double u=x+1.34*rack;
                for(int dir:{-1,1})box(u+.716*dir,-1.975,1.303,.044,.093,2.24,zinc);
                for(int j=0;j<9;j++){
                    double z=.51+j*.224;
                    V left=p(u-.74,-2.73,z),rightEdge=p(u+.74,-2.73,z);
                    solid.quad(left,rightEdge,rightEdge+south*.812,left+south*.812,edge);
                    face(solid,u,-1.905,z,1.47,.038,0xc0c3bf);
                    if((j+i+rack)%5==0)continue;
                    for(int k=-1;k<=1;k++){
                        const int sample=i*9+j+2*k+rack;
                        const bool longRoll=sample%5==1;
                        const V item=p(u+k*.409+.022*std::sin(sample),-2.186-.052*std::sin(2.37*(k+j)),z);
                        if(longRoll)loaf(item,south,.219,.127,.139,(i+j+3+k)%3,false);
                        else boule(item,.171+.011*std::cos(sample),.149+.022*std::sin(1.957*sample),(sample+3)%3);
                    }
                }
            }
            for(int j=0;j<5;j++){
                double u=x-1.18+j*.549;
                if(std::abs(std::abs(u-demo)-3.59)<.856)continue;
                if(i==10&&j<2){
                    boule(p(u,-.83,1.135),.235-.008*j,.192,(j+1)%3);
                    continue;
                }
                // Alternate orientation on the board without moving a
                // tapered end through the display glass.
                const V along=V(.384-.13*j,j%2?.158:-.224,0).unit();
                loaf(p(u,-.852+.037*std::sin(i*7.7+j),1.135),along,.247,.118,
                     .159+.019*(j%2),(i+j)%3,true);
            }
        }else if(i==4){
            breadCase(x);
            box(x,-4.247,1.549,pitch-.139,.881,2.744,0x4c2d22);
            for(int j=0;j<6;j++){
                double z=.663+.375*j;
                face(solid,x,-3.786,z,pitch-.184,.114,0xc29868);
                for(int k=-4;k<=4;k++){
                    double u=x+.539*k;
                    if((k+j)%4)face(solid,u,-3.786,z+.171,.494,.214,j%2?0x7f4830:0x85422e);
                    else face(solid,u,-3.786,z+.156,.446,.198,0xba9658);
                }
            }
        }else if(i==0||i==1){
            // Window seating and a deeper booth, with an open aisle.
            box(x,-4.38,.614,pitch-.26,.83,.67,0x822f2d);
            box(x,-4.71,1.21,pitch-.26,.19,.85,0x8e352e);
            for(int j=-1;j<=1;j++){
                double u=x+j*1.83,y=j==0?-3.42:-1.28;
                box(u,y,.94,1.12,.82,.071,0x976447);
                box(u,y,.548,.115,.115,.74,steel);
                box(u,y,.222,.56,.54,.057,steel);
                for(int dir:{-1,1}){
                    box(u+.756*dir,y,.604,.448,.476,.112,0x774734);
                    box(u+.922*dir,y,.91,.066,.45,.66,0x50352d);
                    for(double v:{-.208,.208})box(u+.756*dir,y+v,.368,.252,.057,.408,edge);
                }
                box(u+.32,y,1.075,.069,.205,.201,ivory);
                box(u+.23,y,1.045,.064,.078,.138,enamel);
            }
        }else{
            counter(i,x);
        }
        if(!entry)for(int wing:{-1,1})lamp(x+wing*1.38,-1.09,3.37);
    }

    #include "WharfBakersHall.inl"

    #include "WharfBoudinEntrance.inl"

    #include "WharfBoudinWing.inl"
    #include "WharfBoudinLetters.inl"
    #include "WharfBoudinWaterfront.inl"
}
} // namespace bw

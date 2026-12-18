// Baker's Hall, 160 Jefferson. The west terrace is between the palms and
// bakery. The patio extent and parapet are estimated from USGS 2023 lidar.
// Boudin's location page and Love to Eat and Travel describe the seating,
// umbrellas, heaters and hearth. Furniture and artwork are interpretations.
{
    auto at=[&](double u,double d,double z){return p(0,u-depth*.5,z)-right*d;};
    auto block=[&](double u,double d,double z,double w,double length,double h,RGB tint){
        solid.box(at(u,d,z),length,w,h,tint);
    };
    auto sheet=[&](Mesh& mesh,double u,double d,double z,double w,double h,RGB tint){
        V a=at(u-w*.5,d,z-h*.5),b=a+south*w;
        mesh.quad(a,a+up*h,b+up*h,b,tint);
    };
    auto copy=[&](double u,double d,double z,std::string_view title,double w,double h,RGB ink){
        wharf::print::text(printLayer,at(u,d,z),south,title,w,h,ink,false,wharf::print::Book,.095);
    };
    constexpr RGB mortar=0xbebbb3, coal=0x4324282a, trim=0x674c5858, bronze=0x64967444, timber=0x94684b;
    // The masonry breast meets two metal-clad wings under a raked fascia.
    auto rake=[&](double u){return ridge-.398*std::abs(u);};
    auto siding=[&](double a,double b,double d,double z,RGB tint){
        solid.quad(at(a,d,z),at(a,d,rake(a)),at(b,d,rake(b)),at(b,d,z),tint);
    };
    for(int wingSign:{-1,1}){
        const double u=wingSign*6.30;
        siding(wingSign<0?-3.31:0,wingSign<0?0:3.31,.19,.15,mortar);
        if(wingSign<0)siding(u-2.99,u+2.99,.06,4.14,0x808586);
        else{
            // Leave the upper dining room open behind the corner window.
            siding(3.31,6.30,.06,4.14,0x808586);
            siding(6.30,8.78,.06,8.9,0x808586);
            siding(8.78,9.29,.06,4.14,0x808586);
            sheet(solid,7.54,.06,4.555,2.48,.83,0x808586);
        }
        siding(wingSign*9.47-.18,wingSign*9.47+.18,.071,.16,mortar);
        block(wingSign*9.47,-.02,4.91,.36,.18,9.58,mortar);
        block(wingSign*3.27,.085,6.18,.18,.207,12.06,mortar);
        block(wingSign*3.27,.191,6.17,.05,.037,12.04,0x8c8478);
        block(u,.12,4.36,5.82,.34,.32,steel);
        block(u,.21,4.55,5.92,.32,.082,zinc);
        for(int wing:{-1,1}){
            const double centre=u+wing*1.686;
            block(centre,.072,.288,2.56,.201,.314,stone);
            block(centre,.145,.457,2.56,.256,.078,trim);
            block(u+wing*2.926,.108,2.342,.157,.211,3.773,steel);
        }
        if(wingSign<0){
            block(u,.072,.288,.812,.201,.314,stone);
            block(u,.145,.457,.812,.256,.078,trim);
        }else{
            // Closed patio door at the end of the aisle between the booth
            // and window tables. Align the kickplate with the paving.
            block(u,.151,.329,.777,.11,.317,trim);
            block(u,.198,.194,.834,.292,.048,zinc);
            block(u,.209,2.666,.784,.122,.097,trim);
            block(u-.262,.382,1.352,.04,.04,.91,bronze);
            for(double z:{.999,1.71})block(u-.262,.306,z,.046,.163,.051,bronze);
            block(u,.236,2.129,.509,.055,.181,coal);
            copy(u,.274,2.129,"PULL",.395,.088,ivory);
        }
        // Standing seams with returns that cast actual shadows at a low sun.
        for(int i=0;i<26;i++){
            const double a=u-2.99+i*.23,b=a+.216;
            const bool aperture=wingSign>0 && a>=6.29 && a<8.77;
            const double bottom=aperture?8.90:4.565;
            siding(a,b,.107,bottom,i%4==2?0x8b9ea29f:zinc);
            if(aperture)sheet(solid,.5*(a+b),.107,4.764,.216,.398,zinc);
            solid.quad(at(a,.06,bottom),at(a,.107,bottom),at(a,.107,rake(a)),at(a,.06,rake(a)),edge);
        }
        solid.pole(at(0,.282,ridge-.155),at(wingSign*9.78,.282,9.652),.096,trim,4);
        // Return the real corner dining room glazing around Jefferson.
        // The north bay is against a closed shell so give it its own reveal.
        for(int level=0;level<2;++level){
            const double mid=level?wingSign*7.54:u, panePitch=level?.62:.82;
            const int n=level?4:7;
            const double sill=level?4.97:.49,head=level?8.90:4.20;
            const double width=panePitch*n, height=head-sill,zc=(sill+head)*.5;
            const double plane=level?.238:.185;
            if(level && wingSign<0)block(mid,.143,zc,width+.21,.099,height+.18,steel);
            if(wingSign<0){
                sheet(solid,mid,plane-.038,zc,width,height,0x1d262b);
                for(int k=0;k<n;k++){
                    const double c=mid+panePitch*(k-.5*(n-1));
                    sheet(solid,c,plane-.033,zc,panePitch-.08,height-.084,k%3?0x354349:0x2e373a);
                    sheet(solid,c,plane-.026,head-.62,panePitch-.088,.075,0x191f23);
                    if(!level || k==1)sheet(glow,c,plane-.015,head-.34,.246,.051,0xfbc278);
                    if(!level)for(int j=0;j<3;j++){
                        const double z=1.16+j*.44;
                        sheet(solid,c,plane-.02,z,panePitch,.07,0x94684b);
                        for(int l=-1;l<=1;l++)
                            sheet(solid,c+.212*l,plane-.012,z+.159,.143,.258,(l+j+k)%2?0xb28258:0x765945);
                    }
                }
            }else if(!level){
                // The rear wall steps into the first two panes. Fit a
                // wood merchandise shelf in the shallow space in front.
                sheet(solid,4.244,.067,zc,1.646,height,0x563e32);
                for(int j=0;j<5;j++){
                    double z=.792+j*.539;
                    block(4.247,.106,z,1.622,.117,.062,timber);
                    for(int k=0;k<6;k++){
                        double x=3.585+.263*k;
                        double h=.351-.024*((k+3*j)%4);
                        sheet(solid,x,.116,z+.028+.5*h,.19,h,0xce9f67);
                        sheet(solid,x,.129,z+.183,.118,.084,0x932738);
                        sheet(solid,x,.132,z+.193,.077,.021,ivory);
                    }
                }
                block(4.238,.109,3.113,1.614,.136,.191,coal);
                copy(4.238,.182,3.113,"SOURDOUGH",1.373,.114,ivory);
            }
            sheet(glassMesh,mid,plane,zc,width,height,window);
            for(int k=0;k<=n;k++){
                double a=mid+(k-n*.5)*panePitch;
                block(a,plane+.019,zc,k&&k<n?.061:.111,.123,height,steel);
                block(a,plane+.085,zc,.022,.015,height,edge);
            }
            for(double z:{sill,head-.96,head})block(mid,plane+.036,z,width+.095,.138,.091,steel);
            if(level){
                for(double z:{5.99,6.96})block(mid,plane+.034,z,width,.114,.06,steel);
                block(mid,.263,sill-.098,width+.286,.294,.102,edge);
            }
        }
        // Folded red awnings, exposed stay rods, sewn edging and valance.
        V a=at(u-2.935,.28,4.126),b=a+south*5.87;
        V drop=up*(-.916)-right*1.602;
        solid.quad(a,b,b+drop,a+drop,0xe09e2232);
        solid.quad(a+drop,b+drop,b-up*.02,a-up*.02,0x72202a);
        solid.tri(a,a+drop,a-up*.916,0x802233);
        solid.tri(b,b-up*.916,b+drop,0x8c2635);
        for(int j=-2;j<=2;j++){
            double q=u+j*1.156;
            V seam=at(q,.28,4.137);
            solid.quad(seam,seam+south*.019,seam+drop+south*.019,seam+drop,0x7e2432);
            solid.pole(at(q,.262,3.153),at(q,1.86,3.153),.033,coal,4);
        }
        block(u,1.876,3.054,5.87,.039,.324,0xe0902233);
        sheet(solid,u,1.905,2.935,5.851,.022,0xdac097);
        copy(u,1.916,3.08,wingSign>0?"BAKERS HALL":"SAN FRANCISCO SOURDOUGH",4.98,.174,ivory);
        // Flashing, downpipes and saddle clamps on the two corner piers.
        solid.pole(at(9.476*wingSign,.187,.37),at(9.476*wingSign,.187,9.63),.071,edge,7);
        for(double z:{.46,2.34,4.55,6.98,9.42})block(9.476*wingSign,.179,z,.218,.193,.072,steel);
    }

    // Wheat and the blue founding-year ribbon also face the terrace.
    millSeal(at(0,.369,8.287),south,2.246,false);
    wharf::print::relief(printLayer,at(0,.238,5.316),south,"BAKERY & CAFE",5.45,.499,
                         0x522c27,false,wharf::print::Grotesk,.101,.041);
    wharf::print::text(printLayer,at(0,.259,4.806),south,"FRESH EVERYDAY",3.516,.203,
                       0x48362b,false,wharf::print::Roman,.16);
    for(int hand:{-1,1}){
        block(hand*2.133,.246,4.802,.507,.072,.035,bronze);
        for(int j=0;j<4;j++)for(int dir:{-1,1}){
            V root=at(hand*(1.911+.088*j),.293,4.803);
            solid.tri(root,root+up*(.091*dir)+south*(hand*.073),root+south*(hand*.082),bronze);
        }
    }

    // Cast stone hearth, soot-darkened firebox and brass screen. The two
    // adjacent menu cases sit below gooseneck lamps, clear of the awnings.
    block(0,.32,1.141,3.81,.44,2.062,0x8a6c5b);
    block(0,.53,.363,4.09,1.02,.448,0x8a6c5b);
    block(0,.554,.591,4.238,1.08,.109,0xd8c7a8);
    block(0,.483,2.169,4.118,.712,.149,0xd8c7a8);
    block(0,.584,1.307,2.916,.154,1.32,coal);
    sheet(solid,0,.669,1.307,2.699,1.12,0x141416);
    for(int j=-9;j<=9;j++){
        double x=.142*j;
        block(x,.688,.843,.138,.061,.095+(j*j%7)*.022,j%3?0x4d3529:0x5f3628);
        block(x,.734,1.119,.023,.021,.647,trim);
    }
    for(double z:{.795,1.425})block(0,.731,z,2.76,.039,.055,bronze);
    for(int wingSign:{-1,1}){
        const double u=wingSign*2.561;
        block(u,.281,1.749,1.059,.177,1.533,coal);
        sheet(solid,u,.384,1.749,.96,1.425,0xe2d2ae);
        copy(u,.398,2.244,"BOUDIN",.86,.108,0x862421);
        const char* items[]={"CHOWDER","SANDWICHES","SOURDOUGH","BREAKFAST","PIZZA","SALADS"};
        for(int i=0;i<6;i++){
            const double z=2.078-.166*i;
            copy(u,.399,z,items[i],.829,.065,coal);
            sheet(solid,u,.397,z-.087,.717,.009,0x9c6e52);
        }
        solid.pole(at(u,.18,2.965),at(u,.728,2.965),.034,trim,5);
        solid.pole(at(u,.728,2.965),at(u,.728,2.773),.043,trim,5);
        solid.pole(at(u,.728,2.776),at(u,.728,2.864),.141,coal,9);
        glow.pole(at(u,.728,2.743),at(u,.728,2.781),.097,ivory,8);
    }

    // Kink the glass windbreak at the existing plaza limit. Keep the
    // shorter return and its furniture outside the walking corridor.
    auto screen=[&](double u0,double d0,double u1,double d1,int bays){
        const V start=at(u0,d0,.14),end=at(u1,d1,.14),run=(end-start)*(1./bays);
        const double w=std::abs(u1-u0),l=std::abs(d1-d0);
        for(double z:{.387,1.102,1.746})
            block((u0+u1)*.5,(d0+d1)*.5,z,w+.085,l+.085,.064,trim);
        block((u0+u1)*.5,(d0+d1)*.5,.271,w+.126,l+.126,.254,coal);
        for(int i=0;i<bays;i++){
            const V a=start+run*i,b=a+run;
            solid.box(a+up*.819,.091,.091,1.638,trim);
            solid.box(a+up*1.651,.115,.115,.044,bronze);
            glassMesh.quad(a+up*.236,a+up*1.60,b+up*1.60,b+up*.236,window);
        }
    };
    screen(-8.63,.26,-8.63,6.92,4);
    screen(-8.63,6.92,2.311,6.92,7);
    screen(2.311,6.92,2.311,2.806,3);
    screen(2.311,2.806,5.367,2.806,2);
    screen(7.101,2.806,8.747,2.806,2);
    screen(8.747,2.806,8.747,.32,2);
    for(double u:{5.367,7.101}){
        block(u,2.806,1.006,.129,.129,1.728,coal);
        block(u,2.806,1.891,.172,.172,.071,bronze);
    }
    block(3.844,2.887,1.408,1.984,.074,.466,coal);
    sheet(solid,3.844,2.932,1.408,1.918,.403,0x8f2933);
    copy(3.844,2.946,1.428,"BOUDIN",1.637,.244,ivory);

    // Commercial patio heaters, stainless reflectors, burner sleeves.
    auto shade=[&](V origin,double top,double bottom,double r0,double r1,RGB tint,int count){
        auto point=[&](int j,double r,double z){
            const double theta=2*pi*j/count;
            return origin+V(std::cos(theta)*r,std::sin(theta)*r,z);
        };
        for(int i=0;i<count;i++)solid.quad(point(i,r0,top),point(i,r1,bottom),
            point(i+1,r1,bottom),point(i+1,r0,top),tint);
    };
    for(V foot:{at(-7.974,6.37,0),at(-3.243,6.373,0),at(1.707,6.37,0),at(8.421,2.295,0)}){
        auto tube=[&](double z0,double z1,double r,RGB tint){
            solid.pole(foot+up*z0,foot+up*z1,r,tint,10);
        };
        tube(.143,.797,.216,trim);
        shade(foot,.912,.796,.058,.217,zinc,10);
        tube(.894,2.059,.048,edge);
        tube(2.023,2.191,.125,trim);
        tube(2.179,2.469,.137,0x806252);
        for(int j=0;j<5;j++)tube(2.204+j*.055,2.223+j*.055,.144,coal);
        shade(foot,2.533,2.431,.126,.401,zinc,12);
        tube(2.406,2.431,.402,edge);
        tube(2.523,2.553,.129,trim);
    }

    // Pedestal tables and paired bent steel chairs. Adjust their angle
    // independently to break up the sightline along the perimeter.
    auto setting=[&](double u,double d,double angle,bool parasol){
        const V basePoint=at(u,d,0);
        solid.pole(basePoint+up*.143,basePoint+up*.188,.258,coal,8);
        solid.pole(basePoint+up*.189,basePoint+up*.894,.063,trim,5);
        solid.pole(basePoint+up*.864,basePoint+up*.928,.437,edge,12);
        solid.pole(basePoint+up*.919,basePoint+up*.945,.418,timber,12);
        for(int s:{-1,1}){
            const double theta=angle+s*.13;
            const V across=V(std::cos(theta),std::sin(theta)),away=V(-across.y,across.x)*s;
            const V seat=basePoint+away*(.654+s*.035);
            solid.box(seat+up*.595,.43,.429,.061,coal,theta);
            for(int k:{-1,1}){
                const V rail=seat+across*(.181*k);
                solid.pole(rail-away*.212+up*.142,rail-away*.157+up*.587,.024,trim,4);
                solid.pole(rail+away*.147+up*.142,rail+away*.274+up*1.037,.023,trim,4);
            }
            for(int k=0;k<3;k++)solid.box(seat+away*(.239+.014*k)+up*(.810+k*.104),
                .411,.031,.079,timber,theta);
        }
        if(!parasol)return;
        solid.pole(basePoint+up*.918,basePoint+up*3.247,.036,timber,6);
        auto tip=[&](int i,double z){
            const double a=angle+pi*i*.25;
            return basePoint+V(std::cos(a)*1.294,std::sin(a)*1.294,z);
        };
        for(int j=0;j<8;j++){
            V a=tip(j,2.544),b=tip(j+1,2.544),middle=(a+b)*.5-up*.061;
            V apex=basePoint+up*3.18;
            solid.tri(apex,a,middle,0xe09e2634);
            solid.tri(apex,middle,b,0xe0a32832);
            solid.quad(a,a-up*.183,b-up*.183,b,0xe0922633);
            solid.pole(apex-up*.04,a-up*.034,.019,timber,4);
        }
        shade(basePoint,3.221,3.112,.046,.303,0xe0802330,8);
    };
    setting(-6.965,1.941,.42,false);
    setting(-4.249,1.761,.18,false);
    setting(-6.241,4.912,-.284,true);
    setting(-1.561,4.844,.514,true);
    setting(1.141,4.632,.791,false);
    setting(3.891,1.606,1.113,false);
    setting(7.597,1.303,1.432,false);
}

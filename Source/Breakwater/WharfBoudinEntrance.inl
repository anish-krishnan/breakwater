// Angles from 160 Jefferson, looking past the doors to the hanging arrow.
// The lettered address sits on the transom. All doors are fixed shut.
{
    constexpr RGB trim=0x5520272a,lightMetal=0x76c0bfb8,bar=0x5d686767,creamTrim=0xf0e4c6;
    // Deep jambs and an articulated soffit under seven glazed canopy bays.
    for(int s:{-1,1}){
        const double x=door+5.783*s;
        box(x,-.149,4.617,1.448,.608,8.941,0xc2bbac);
        box(x,.109,.408,1.466,.202,.528,0x858176);
        box(x,.142,.652,1.471,.177,.063,zinc);
        face(solid,x+s*.606,.161,4.623,.017,7.821,0xa9a092);
        box(door+s*5.014,-.162,4.374,.102,.328,8.415,trim);
    }
    box(door,.108,8.522,11.872,.782,.972,0xb0a795);
    box(door,.481,8.915,11.931,.146,.113,edge);
    box(door,.229,8.032,10.291,.454,.118,trim);
    box(door,.918,4.305,11.066,2.193,.108,trim);
    for(int j=0;j<7;j++){
        const double u=door+(j-3)*1.562;
        box(u,.94,4.243,1.476,1.937,.039,0x839d9c);
        // Milky glazing over the beams catches a soft cool reflection.
        glow.quad(p(u-.718,-.009,4.215),p(u+.718,-.009,4.215),
                  p(u+.718,1.871,4.215),p(u-.718,1.871,4.215),0x8caaa8);
        box(u-.78,.925,4.226,.089,2.16,.233,trim);
        for(double y:{.036,1.88}){
            V q=p(u,y,4.204);
            craft::rod(solid,q,q-up*.159,.037,trim,6);
            glow.pole(q-up*.166,q-up*.144,.039,ivory,6);
        }
    }
    box(door+5.463,.925,4.226,.089,2.16,.233,trim);
    box(door,1.994,4.294,11.042,.125,.241,trim);
    box(door,2.033,4.399,11.152,.236,.038,bar);
    box(door,1.993,4.181,11.093,.223,.048,edge);
    for(int j=0;j<10;j++)box(door+(j-4.5)*1.103,2.067,4.243,.027,.039,.123,bar);
    // Broad glass wall and stainless centre doors, aluminum shoe and track.
    face(glassMesh,door,-.145,3.474,10.014,1.337,window);
    box(door,-.124,2.731,4.539,.179,.146,lightMetal);
    box(door,-.082,2.622,4.479,.078,.051,trim);
    box(door,-.178,4.12,10.039,.249,.117,trim);
    box(door,-.153,3.536,.046,.123,1.244,trim);
    box(door,-1.154,.187,4.316,1.892,.027,0xe02d2a28);
    box(door,.104,.177,4.601,.514,.031,lightMetal);
    for(int j=0;j<6;j++)box(door,-.094+.073*j,.197,4.442,.026,.012,bar);
    for(int s:{-1,1}){
        const double sidePanel=door+3.651*s;
        box(door+s*2.231,-.139,2.179,.085,.184,3.931,trim);
        box(door+s*3.895,-.21,2.155,.046,.108,3.963,trim);
        face(glassMesh,sidePanel,-.189,1.512,2.789,2.671,window);
        box(sidePanel,-.167,.313,2.735,.154,.255,lightMetal);
        box(sidePanel,-.181,.928,2.766,.141,.103,brass);
        box(sidePanel,-.181,.984,2.777,.125,.018,0x88d7c494);
        for(int i=0;i<2;i++){
            const double u=door+s*(i+.5)*1.089,y=i?-.172:-.084;
            face(glassMesh,u,y,1.381,1.084,2.341,window);
            box(u,y,.311,1.082,.062,.246,lightMetal);
            box(u,y,2.549,1.083,.068,.081,zinc);
            box(u+s*.537,y,1.397,.031,.095,2.364,lightMetal);
            if(i==0){
                box(u,y+.108,1.204,.886,.049,.039,lightMetal);
                for(int end:{-1,1})
                    box(u+end*.417,y+.058,1.204,.04,.123,.045,lightMetal);
                face(solid,u,y+.013,1.654,.158,.153,0xd8c39e);
                face(solid,u,y+.017,1.656,.118,.119,0x274951);
                face(solid,u,y+.023,1.655,.073,.018,ivory);
                solid.tri(p(u+s*.019,y+.026,1.628),p(u+s*.062,y+.026,1.659),p(u+s*.019,y+.026,1.686),ivory);
            }
        }
        box(door+s*.006,-.079,1.366,.008,.032,2.341,trim);
    }
    wharf::print::text(printLayer,p(door,-.025,2.972),right,"160",.548,.212,creamTrim,false,wharf::print::Gothic,.039);

    // Bistro neon arrow, with frosted blue letters over a red porcelain
    // face. Use two fine inner returns to keep its edges lit at an angle.
    const double ax=door+.112,ay=-1.534,az=2.279;
    constexpr RGB arrow=0x67231e,litEdge=0xffb83a;
    box(ax,ay,az,1.568,.171,.533,arrow);
    for(double k:{-.581,.581})box(ax+k,ay,3.398,.019,.021,1.756,0x332320);
    solid.tri(p(ax+.761,ay+.088,az+.421),p(ax+1.249,ay+.088,az),p(ax+.761,ay+.088,az-.421),arrow);
    solid.tri(p(ax+.761,ay-.081,az+.421),p(ax+1.249,ay-.081,az),p(ax+.761,ay-.081,az-.421),arrow);
    const V path[]={{-.773,.223},{-.731,.262},{.768,.262},{.768,.392},{1.231,0.},
                    {.768,-.392},{.768,-.263},{-.731,-.263},{-.773,-.221},{-.773,.223}};
    for(int i=0;i<9;i++){
        V a=p(ax+path[i].x,ay+.106,az+path[i].y),b=p(ax+path[i+1].x,ay+.106,az+path[i+1].y);
        solid.quad(a,b,b-south*.177,a-south*.177,0x54201c);
        craft::rod(glow,a,b,.012,litEdge,5);
        int n=static_cast<int>(std::sqrt(craft::dot(b-a,b-a))/.092);
        for(int j=0;j<n;j++){
            V q=a+(b-a)*((j+.5)/n)+south*.011;
            glow.quad(q-right*.016,q+up*.016,q+right*.016,q-up*.016,ivory);
        }
    }
    wharf::print::text(printLayer,p(ax,ay+.118,az),right,"BISTRO",1.426,.367,0x191d5b,false,wharf::print::Gothic,.041);
    wharf::print::relief(printLayer,p(ax,ay+.132,az),right,"BISTRO",1.394,.342,0x5e76ff,true,wharf::print::Gothic,.044,.022);

    box(ax,ay,az-.396,1.442,.094,.176,trim);
    for(int s:{-1,1})box(ax+s*.603,ay,az-.311,.021,.041,.193,brass);
    face(solid,ax,ay+.054,az-.396,1.401,.143,0xe8cd91);
    face(solid,ax,ay+.061,az-.396,1.381,.126,0x21416a);
    wharf::print::text(printLayer,p(ax,ay+.075,az-.396),right,"SERVING LUNCH & DINNER",1.293,.061,ivory,false,wharf::print::Gothic,.135);

    // Light boxes on the plaster piers. Hours reflect the two different
    // businesses and are based on the location pages, not the menu board.
    for(int s:{-1,1}){
        const double x=door+s*5.641;
        box(x,.206,1.697,.722,.106,1.308,trim);
        face(solid,x,.268,1.692,.681,1.257,creamTrim);
        wharf::print::text(printLayer,p(x,.289,2.203),right,"BOUDIN",.595,.108,0xa72826,false,wharf::print::Grotesk,.103);
        face(solid,x,.278,2.098,.662,.046,0x39332f);
        wharf::print::text(printLayer,p(x,.297,1.969),right,s<0?"Bakers Hall":"Bistro Boudin",.612,.081,0x593828,false,wharf::print::Italic);
        for(int j=0;j<2;j++){
            double z=1.804-.229*j;
            wharf::print::text(printLayer,p(x,.297,z),right,j?"FRIDAY & SATURDAY":"SUNDAY - THURSDAY",.534,.038,0x753329,false,wharf::print::Gothic,.063);
            const char* time=s<0?(j?"8 AM - 10 PM":"8 AM - 9 PM"):(j?"11:30 AM - 10 PM":"11:30 AM - 9 PM");
            wharf::print::text(printLayer,p(x,.299,z-.078),right,time,.527,.048,0x382d26,false,wharf::print::Grotesk,.02);
            face(solid,x,.271,z-.149,.503,.006,0xb29571);
        }
        face(solid,x,.272,1.273,.548,.148,0x942824);
        wharf::print::text(printLayer,p(x,.299,1.271),right,s<0?"BAKERY & CAFE":"UPSTAIRS",.498,.061,creamTrim,false,wharf::print::Grotesk,.09);
        // Double-sided porcelain blade, on a black standoff.
        craft::rod(solid,p(x,.137,3.009),p(x,.977,3.009),.039,trim);
        craft::rod(solid,p(x,.154,3.009),p(x,.199,3.009),.108,steel);
        craft::rod(solid,p(x,.133,3.883),p(x,1.227,3.883),.026,trim);
        craft::rod(solid,p(x,1.227,3.903),p(x,1.227,3.774),.043,trim);
        craft::rod(solid,p(x,1.225,3.778),p(x,1.193,3.688),.071,trim);
        glow.pole(p(x,1.192,3.679),p(x,1.192,3.693),.054,ivory,7);
        const V center=p(x,1.028,3.009);
        craft::rod(solid,center-right*.076,center+right*.076,.374,trim,24);
        for(int dir:{-1,1}){
            V normal=right*dir,across=south*(-dir);
            craft::rod(solid,center+normal*.076,center+normal*.092,.361,s<0?0xc99342:0x852925,24);
            craft::rod(solid,center+normal*.092,center+normal*.101,.309,creamTrim,24);
            if(s<0){
                wharf::print::text(printLayer,center+normal*.109,across,"B",.516,.363,0x253e69,false,wharf::print::Slab,.027);
            }else{
                // Upright fanned baguettes on the red-rimmed blade.
                for(int k=-1;k<=1;k++){
                    auto point=[&](double u,double v,double d){
                        return center+normal*d+across*(k*(.134+.218*v)+u)+up*v;
                    };
                    auto grain=[&](int j){double t=j*pi/9.;return point(.062*std::sin(t),(.252-.034*std::abs(k))*std::cos(t),.108);};
                    for(int j=0;j<18;j++)solid.tri(point(0,0,.108),grain(j),grain(j+1),k?0xa4422b:0xb97635);
                    for(int j=-1;j<=1;j++){
                        const double h=j*.091;
                        solid.quad(point(-.038,h-.025,.116),point(-.036,h-.006,.116),
                                   point(.042,h+.029,.116),point(.038,h+.013,.116),creamTrim);
                    }
                }
            }
        }
    }
    // A small coffee sign off to the left. The pastry counter and
    // mezzanine furnish a backdrop behind the closed glazing.
    face(solid,door-3.546,-.294,2.608,1.155,.704,0x382622);
    face(solid,door-3.546,-.269,2.731,.403,.331,0x725344);
    wharf::print::text(printLayer,p(door-3.546,-.254,2.751),right,"P",.282,.231,ivory,false,wharf::print::Slab);
    wharf::print::text(printLayer,p(door-3.546,-.254,2.464),right,"Peet's Coffee",1.019,.157,ivory,false,wharf::print::Script,0.);
    for(int i=-3;i<=3;i++){
        box(door+i*1.188,-2.531,4.097,.042,4.681,.051,trim);
        for(int j=0;j<3;j++){
            V q=p(door+i*1.188,-1.103-1.262*j,4.06);
            craft::rod(solid,q,q-up*.128,.038,trim,5);
            glow.pole(q-up*.151,q-up*.126,.049,0xffcf90,5);
        }
    }
    face(solid,door,-4.876,2.102,3.219,3.725,0x3a3731);
    face(solid,door,-4.858,1.911,2.913,2.684,0x5c6b6b);
    for(int j=-3;j<=3;j++){
        face(solid,door+j*.482,-4.827,1.871,.042,2.621,trim);
        face(solid,door+j*.482+.21,-4.841,1.711,.376,.624,0x3f5159);
        face(glow,door+j*.482,-4.796,3.229,.228,.041,ivory);
    }
    for(double z:{.557,1.338,2.529,3.22})box(door,-4.78,z,3.221,.076,.083,trim);
    box(door,-4.389,.668,2.983,.641,.978,0x6d4630);
    box(door,-4.389,1.183,3.082,.71,.103,0xb58453);
    face(solid,door,-4.048,.671,2.849,.864,0x5b331e);
    for(int j=-2;j<=2;j++){
        double u=door+j*.555;
        face(solid,u,-4.038,.677,.496,.753,0x966342);
        face(solid,u,-4.028,.677,.432,.685,0x764523);
        box(u,-3.998,.953,.181,.059,.027,brass);
    }
    for(int j=-3;j<=3;j++){
        if(j==2){
            box(door+.913,-4.287,1.279,.55,.354,.074,trim);
            box(door+.913,-4.266,1.433,.061,.052,.351,steel);
            box(door+.913,-4.255,1.623,.501,.075,.282,trim);
            face(solid,door+.913,-4.202,1.632,.453,.247,0x45545a);
            face(glow,door+.913,-4.188,1.634,.411,.032,0xbf883d);
        }else if(j==1||j==3){
            const double u=door+j*.421;
            craft::turn(solid,p(u,-4.211,1.236),up,9,{
                {0,.087,creamTrim},{.271,.117,creamTrim},{.277,.127,lightMetal},
                {.291,.127,creamTrim},{.291,0.}});
            for(int k=0;k<4;k++)face(solid,u,-4.083,1.479-.028*k,.189,.007,0xaf7952);
        }else boule(p(door+.409*j,-4.29,1.236),.161+.009*j,.163-.012*j,(j+4)%3);
    }
}

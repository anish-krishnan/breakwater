// Bakers Hall menu fragments and cashier area. The public menu informs
// the categories and examples; use original copy without unstable prices.
constexpr const char* offerings[]={"COFFEE & TEA","SOURDOUGH","BREAD BOWLS","SANDWICHES","SALADS","BEST OF BOUDIN"};
constexpr const char* lines[][4]={
    {"Americano","Espresso","Cappuccino","Tea"},
    {"Cheese Pizza","Pepperoni","Garlic Bread","Baguette"},
    {"Clam Chowder","Tomato Soup","Beef Chili","Crab Chowder"},
    {"French Dip","Turkey Avocado","Chicken Pesto","Grilled Cheese"},
    {"Chicken Caesar","Spring Salad","Chicken & Feta","Small Caesar"},
    {"Half sandwich","Soup & Salad","Soup & Sandwich","Salad & Sandwich"}};
constexpr RGB boardTrim=0x49242625,berry=0x9c2326,parchment=0xf4ead6,mahogany=0x532f26;
// A freestanding angled menu behind the clear glass near the Bistro stair.
// The paper, border, and glyphs share a single pitched coordinate frame.
{
    const double x=door+2.887;
    craft::rod(solid,p(x,-.72,.18),p(x,-.72,.226),.334,boardTrim,12);
    craft::rod(solid,p(x,-.72,.221),p(x,-.72,1.408),.038,boardTrim);
    const V origin=p(x,-.694,1.453),slope=up*.83205-south*.5547,norm=up*.5547+south*.83205;
    auto card=[&](double w,double h,double d,RGB ink){
        const V c=origin+norm*d,a=right*(.5*w),b=slope*(.5*h);
        solid.quad(c-a-b,c-a+b,c+a+b,c+a-b,ink);
    };
    card(1.096,.731,0,boardTrim);
    card(1.038,.683,.008,parchment);
    auto note=[&](double u,double v,std::string_view run,double w,double h,RGB col,wharf::print::Face font,double gap=.02){
        wharf::print::text(printLayer,origin+norm*.016+right*u+slope*v,right,run,w,h,col,false,font,gap,slope);
    };
    note(0,.271,"BOUDIN",.52,.072,berry,wharf::print::Grotesk,.145);
    note(0,.199,"BAKERS HALL CAFE MENU",.641,.021,mahogany,wharf::print::Slab,.069);
    for(int s:{-1,1}){
        const V q=origin+right*(s*.312)+slope*.258+norm*.015;
        solid.quad(q-right*.128,q+slope*.004-right*.123,q+slope*.004+right*.123,q+right*.128,berry);
        for(int j=0;j<2;j++){
            V a=origin+right*(s*.165)+slope*(.036-.228*j)+norm*.016;
            solid.quad(a-right*.0014-slope*.081,a-right*.0014+slope*.081,
                       a+right*.0014+slope*.081,a+right*.0014-slope*.081,0xc4a171);
        }
    }
    for(int k=0;k<6;k++){
        const double u=.328*(k%3-1),v=k>=3?-.108:.121;
        const int section=(k+4)%6;
        note(u,v,offerings[section],.264,.021,berry,wharf::print::Gothic,.044);
        for(int j=0;j<4;j++)
            note(u,v-.052-j*.034,lines[section][j],.259,.019,mahogany,wharf::print::Grotesk);
    }
}
// The green framed pendant above the cafe entrance. The wide red outline
// sits in register with the ink using two thinner outlines of the same cut.
{
    const double x=door-3.419;
    const V m=p(x,-1.716,3.391);
    box(x,-1.736,3.391,2.966,.124,.665,0x355143);
    face(solid,x,-1.669,3.391,2.914,.624,0xf6da88);
    face(solid,x,-1.659,3.391,2.874,.584,0x223c2e);
    face(solid,x,-1.647,3.391,2.838,.559,parchment);
    for(int j:{-1,1})craft::rod(solid,m+right*(1.147*j)+up*.309,m+right*(1.147*j)+up*1.049,.014,boardTrim,5);
    const auto font=wharf::print::Grotesk;
    for(int layer=0;layer<3;layer++){
        const double expand=layer==0?.014:layer==1?.008:0.;
        for(int sign:{-1,1}){
            if(layer==2&&sign==1)continue;
            wharf::print::text(printLayer,m+south*(.078+.007*layer)+up*.072+right*(expand*sign),right,
                            "BOUDIN CAFE",2.636,.271,layer==1?parchment:berry,false,font,.112);
        }
    }
    wharf::print::text(printLayer,m+south*.081-up*.166,right,"BAKERS HALL",1.525,.087,mahogany,false,wharf::print::Slab,.114);
}
auto counter=[&](int i,double x){
    // Pale glazed brick and under-shelf light by the back bar.
    box(x,-4.181,1.909,pitch-.036,.575,3.478,0x67514c);
    face(solid,x,-3.872,1.697,pitch-.055,1.177,0x978a7c);
    for(int h=0;h<8;h++)for(int k=0;k<19;k++){
        const double w=(h%2&&k==18)?.143:.302;
        const double u=x+(k+.5*(h%2)-9.)*.304-(w<.15?.073:0.);
        if(k==0&&h%2)face(solid,x-2.814,-3.866,1.176+.145*h,.142,.138,0xe6ddca);
        face(solid,u,-3.866,1.176+.145*h,w-.006,.138,(h+k*3)%7?0xe6ddca:0xe9ded1);
        face(solid,u,-3.861,1.237+.145*h,w-.011,.009,0xf8edd5);
    }
    box(x,-3.464,2.219,pitch-.055,.873,.085,edge);
    face(glow,x,-3.022,2.208,pitch-.276,.024,0xffdb9c);
    box(x,-3.624,1.101,pitch-.149,.629,.081,zinc);
    // Millwork. Maple rails over a white counter and recessed louvres.
    box(x,-1.85,.643,pitch-.23,1.03,.94,0x713e2b);
    box(x,-1.80,1.147,pitch-.14,1.2,.095,0x8bc2b4a5);
    box(x,-1.217,1.082,pitch-.118,.107,.067,0x6a979493);
    box(x,-1.274,1.029,pitch-.174,.126,.078,mahogany);
    for(int k=-3;k<=3;k++){
        const double u=x+k*.788;
        face(solid,u,-1.312,.623,.737,.672,0xb68a57);
        face(solid,u,-1.303,.623,.689,.627,0x905932);
        face(solid,u,-1.297,.623,.607,.546,0xb2885c);
        for(int n=-3;n<=3;n++)face(solid,u+n*.078,-1.291,.623,.006,.534,0x865330);
        box(u,-1.263,.896,.226,.066,.021,brass);
    }
    for(int j=-1;j<=1;j++){
        const double u=x+j*1.773;
        const int no=(i-2)*3+j+1;
        const bool special=no==5;
        box(u,-3.761,2.917,1.727,.159,1.282,boardTrim);
        face(solid,u,-3.671,2.917,1.643,1.199,special?0x672028:parchment);
        face(solid,u,-3.662,3.347,1.651,.347,special?0x672028:0x932126);
        face(solid,u,-3.656,3.229,1.481,.011,0xe2be7f);
        wharf::print::text(printLayer,p(u,-3.631,3.379),right,offerings[no],1.482,.134,parchment,true,wharf::print::Gothic,.094);
        for(int jRow=0;jRow<4;jRow++){
            double z=3.046-.166*jRow;
            wharf::print::text(printLayer,p(u,-3.649,z),right,lines[no][jRow],1.402,.081,special?parchment:mahogany,
                               false,wharf::print::Grotesk,.011);
            if(jRow<3)face(solid,u,-3.649,z-.078,1.211,.005,0xb08155);
        }
        constexpr const char* subtitle[]={"Peet's Coffee","From the oven","San Francisco Sourdough","Hot & Cold","Fresh Greens","Pick Two"};
        wharf::print::text(printLayer,p(u,-3.649,2.373),right,subtitle[no],1.431,.064,special?0xefd08d:berry,
                           false,wharf::print::Italic,.008);
        box(u,-3.528,3.629,.922,.256,.097,steel);
        face(glow,u,-3.393,3.604,.817,.036,ivory);
        // A working counter behind the till. Stacks of paper cups, tall
        // coffee urns and the circular lids of steel soup wells.
        for(int h=0;h<2;h++){
            const double a=u-.617+.173*h;
            craft::turn(solid,p(a,-3.476,1.142),up,8,{{0,.048,parchment},{.33,.067,parchment},{.33,0}});
            for(int k=0;k<6;k++)face(solid,a,-3.405,1.459-.036*k,.115,.007,0x9a7863);
        }
        if(no<2){
            craft::turn(solid,p(u,-3.522,1.143),up,12,{
                {0,.198,edge},{.073,.197,steel},{.11,.144,zinc},{.65,.144,steel},
                {.69,.153,steel},{.734,.161,edge},{.78,.024,steel},{.799,0}});
            box(u,-3.326,1.359,.067,.123,.084,steel);
            face(solid,u,-3.367,1.544,.208,.101,mahogany);
            wharf::print::text(printLayer,p(u,-3.355,1.561),right,"Peet's",.194,.043,ivory,false,wharf::print::Script,0.);
        }else{
            for(int k=0;k<2;k++){
                const double a=u+.399*k;
                craft::turn(solid,p(a,-3.474,1.143),up,10,{
                    {0,.184,zinc},{.153,.187,edge},{.159,.196,zinc},{.172,.199,zinc},
                    {.218,.092,edge},{.224,.032,steel},{.263,.024,steel},{.263,0}});
            }
        }
        // Basketry, display tickets and folded paper bags.
        if((j+i)%3==0){
            box(u,-1.592,1.292,1.196,.664,.178,0x744124);
            for(int k=0;k<7;k++)face(solid,u,-1.252,1.218+.024*k,1.193,.019,k%2?0xb47b45:0xd49d5f);
            for(int k=-13;k<=13;k++)face(solid,u+.044*k,-1.248,1.299,.009,.169,k%2?0x674323:0x89552a);
            box(u,-1.595,1.397,1.216,.708,.041,0xd5ac6c);
            stockCard(u,-1.199,1.29,"BAGUETTE","Sourdough");
            for(int k=-2;k<=2;k++){
                const double seed=k*2.44+i*1.647;
                const V start=p(u+k*.182,-1.641+.047*std::sin(seed),1.341);
                const V direction(.061*k+.037*std::cos(seed),.095*std::cos(seed+2.77),
                                  .542+.026*(k+2)+.086*std::sin(seed));
                const RGB skin=k%2?0xde8d38:0xc1712a;
                const V along=direction.unit(),across=craft::normal(south.cross(along));
                const V forward=along.cross(across);
                // The scoring cuts belong to the same loft as the crust.
                // Fold the skin down along each centre and brighten its lip.
                constexpr int count=12,rows=16;
                auto ring=[&](int band,int n){
                    const double t=(n%count)*2.*pi/count;
                    double a=std::sin(t),b=std::cos(t);
                    const int row=band-2;
                    const bool score=row>=0 && row<12 && row%3==1 && b>.426;
                    double h=0.;
                    if(band<=1)h=.163*band;
                    else if(band>=14)h=.947+(band-14)*.049;
                    else {
                        const double gap=(row%3-1)*(.005+.024*std::abs(b));
                        h=.304+.174*(row/3)+gap+.094*a+.013*std::sin(2.77*row/3.+seed);
                    }
                    double r=.074;
                    if(band==0||band==15)r=.055;
                    if(band==16)r=.025;
                    r*=.976+.052*std::cos(h*16.1+seed)+.029*a+.028*std::sin(4.17*a+2.66*b+h*3.);
                    const bool lip=row>=0 && row<12 && row%3!=1 && b>.391;
                    if(score)r-=.008*b;
                    if(lip)r+=.002*b;
                    const V dir=across*a+forward*b;
                    const V pos=start+direction*h+dir*r+across*(.008*std::sin(h*6.26+seed));
                    const V nrm=craft::normal(dir+along*(band<=14?(score?.112:lip?-.13:0.):band==15?.62:1.69));
                    const double toast=.941+.078*std::sin(seed+16.9*a-3.71*b+5.09*h);
                    return Vertex{pos,nrm,flora::tint(score?0xf0bf72:skin,toast)};
                };
                for(int n=0;n<count;n++){
                    auto a=ring(0,n),b=ring(0,n+1);
                    for(int jRow=1;jRow<=rows;jRow++){
                        auto c=ring(jRow,n+1),d=ring(jRow,n);
                        if(jRow>2&&jRow<14&&jRow%3==0&&(n<2||n>=count-2)){
                            a.rgb=b.rgb=0xa6531e;
                            c.rgb=d.rgb=0xeebf77;
                        }
                        solid.data.insert(solid.data.end(),{a,d,c,a,c,b});
                        a=d;b=c;
                    }
                    const Vertex top{start+direction*1.055+across*(.008*std::sin(6.61+seed)),along,0xcf8639};
                    solid.data.insert(solid.data.end(),{a,top,b});
                }
            }
        }else if((j+i)%3==1){
            for(int k=-1;k<=1;k++){
                loaf(p(u+k*.395,-1.523,1.195),right,.186,.176,.192,(k+2)%3,true);
                face(solid,u+k*.395,-1.281,1.242,.167,.078,0x3f2b1d);
                text(solid,p(u+k*.395,-1.269,1.243),right,k?"LOAF":"ROUND",.024,ivory);
            }
        }else for(int k=0;k<5;k++){
            // Printed kraft with a dark side gusset. Fold the paper back
            // at the neck, down over a tab, then crimp its upper edge.
            const double bx=u-.446+.219*k+.017*std::sin(k*7.73);
            const double by=-1.628+.068*std::sin(5.109*k+i);
            const double cap=1.401+.029*((k+i)%3);
            const double w=.086+.004*(k%2),slant=.013*std::sin(3.511*k+.73);
            const RGB sack[]={0xb88446,0xe2b575,0xd69d5a,0xae7948,0xdcb169};
            auto fold=[&](double a,double b,double z){return p(bx+a,by+b,z);};
            const RGB material=sack[(k+2*i)%5];
            for(int s:{-1,1}){
                const double h=w*s;
                const V shoulder=fold(h,-.059,cap+.027);
                const V corner=fold(h,-.179,cap);
                const V pinch=fold(h*.742,-.087,cap+.055);
                const V lip=fold(h*1.034,-.068,cap+.113+slant*s);
                solid.quad(fold(h,0,1.195),fold(h,0,cap),corner,fold(h,-.179,1.195),flora::tint(material,.833));
                solid.tri(fold(h,0,cap),pinch,corner,0x84532e);
                solid.tri(corner,pinch,lip,flora::tint(material,.91));
                solid.tri(fold(h,0,cap),lip,shoulder,flora::tint(material,.79));
            }
            face(solid,bx,by,1.195+(cap-1.195)*.5,2*w,cap-1.195,material);
            solid.quad(fold(-w,0,cap),fold(-1.034*w,-.068,cap+.113-slant),
                       fold(1.034*w,-.068,cap+.113+slant),fold(w,0,cap),flora::tint(material,1.12));
            solid.quad(fold(-w,-.179,cap),fold(-1.034*w,-.068,cap+.113-slant),
                       fold(1.034*w,-.068,cap+.113+slant),fold(w,-.179,cap),material);
            solid.quad(fold(-w,-.032,cap+.079-slant),fold(-1.034*w,-.056,cap+.117-slant),
                       fold(1.034*w,-.056,cap+.117+slant),fold(w,-.032,cap+.079+slant),0xb88550);
            face(solid,bx,by+.009,cap-.087,.151,.115,parchment);
            face(solid,bx,by+.011,cap-.087,.139,.103,k%3?enamel:0x693e2d);
            wharf::print::text(printLayer,fold(0,.016,cap-.117),right,"SAN FRANCISCO",.136,.009,ivory,false,wharf::print::Grotesk);
            wharf::print::text(printLayer,fold(0,.016,cap-.076),right,"BOUDIN",.133,.023,ivory,false,wharf::print::Grotesk,.06);
        }
    }
};

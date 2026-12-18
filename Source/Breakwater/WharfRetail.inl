// Shallow display cases along the side streets. A clear, one-sided face
// sits in front of the stock. Small props use relief silhouettes without
// hidden caps or backfaces. They are dressed scenery, never walkable.
void retailCase(const Elevation& b,double x,double w,int key,std::string_view label,
                std::string_view product,RGB fascia,RGB textInk,bool atMenu,bool corner){
    constexpr RGB ivory=0xede6d8,bronze=0x01b9995c,walnut=0x725a44,ink=0x222929;
    const bool eyewear=product=="OPTICAL",jewels=product=="GALLERY";
    const bool tickets=product=="SAN FRANCISCO" || product=="TICKETS";
    const bool food=label=="7-ELEVEN",shut=label=="COLD STONE";
    const bool cookies=label=="THE BAKED BEAR",cafe=label=="Darren's Cafe";
    const double left=x-w*.5,right=x+w*.5;
    const double back=label=="WOK EXPRESS" || product=="SOUVENIRS" || product=="SOUTH INDIAN CUISINE"?.123:
                 b.centre.x>150.?-.386:label=="enterprise"?.081:.026;
    b.rect(solid,x,back,1.559,w,1.783,jewels?0x4d3833:food?0x59605c:cafe?0x5c4135:0x293035);
    for(double edge:{left,right})solid.quad(b.pos(edge,back,.659),b.pos(edge,back,2.436),
                                            b.pos(edge,.228,2.436),b.pos(edge,.228,.659),ink);
    auto face=[&](double u,double z,double width,double h,RGB col,double d=.188){
        b.rect(solid,x+u,d,z,width,h,col);
    };
    auto logo=[&](std::string_view title,double z,double width,double h,RGB col,print::Face font=print::Sans){
        print::text(printLayer,b.pos(x,.226,z),b.axis,title,width,h,col,false,font);
    };
    auto light=[&](double y,double z,double width){
        b.rect(lamps,x,y,z,width,.025,0xffda9c);
    };
    if(shut){
        // Temporary paper remains behind the glass until opening.
        for(int i=-1;i<=1;i++){
            const double h=1.593+.117*std::sin((key+i)*2.7);
            face(w*i*.32,.637+h*.5,.317*w,h,i==0?0xbda688:0xb49e7f);
            face(w*i*.32,.61+h,.113,.038,0xd9cda9,.202);
        }
    }else if(product=="SOUVENIRS"){
        // Reuse Jefferson's existing garment forms. Keep their fronts
        // slightly behind the glass and clip unseen depth into the backing.
        const double step=(w-.107)/2.;
        b.shelf(x,.218,2.377,w-.042,.172,walnut);
        b.shelf(x,.219,1.155,w-.042,.181,walnut);
        light(.221,2.322,w*.884);
        for(int n:{-1,1})b.sweatshirt(x+n*step*.5,.18,1.463,key*5+n,key%3!=0);
        for(int j=-2;j<=2;j++){
            const int seed=3*key+j;
            b.folded(x+j*w*.182,.197,.677,w*.167,Elevation::cotton[seed%16],4+seed%4,seed);
        }
    }else if(eyewear){
        // Narrow elliptical lenses. Only the bridge and outer arms of
        // the display frames need to break the outline from the street.
        b.rect(solid,x,.089,1.561,w-.153,1.696,0xc2b38f);
        for(int j=-2;j<=2;j++){
            double z=1.579+j*.283;
            b.shelf(x,.216,z-.094,w-.118,.133,0x938270);
            for(int i=-2;i<=2;i++){
                const double center=i*w*.17;
                const RGB hue=(key+i+j)%3?0x202931:0x713727;
                face(center,z+.012,.163,.014,bronze);
                for(int s:{-1,1}){
                    double u=x+center+s*.049;
                    solid.quad(b.pos(u-.032,.196,z-.031),b.pos(u-.043,.196,z+.018),
                               b.pos(u+.043,.196,z+.018),b.pos(u+.029,.196,z-.031),hue);
                    face(center+s*.067,z-.019,.017,.007,0x969b94,.198);
                }
            }
        }
        light(.189,2.345,w-.238);
    }else if(jewels){
        // Velvet neck forms with a gold chain, pendant and card.
        for(int row=0;row<2;row++){
            double z=.353+row*.724;
            b.shelf(x,.216,z+.503,w-.039,.176,walnut);
            light(.219,z+.481,w-.214);
            for(int i=-1;i<=1;i++){
                double u=x+w*.283*i;
                const RGB stand=(key+i+row)%3?0xdbceb8:0x22272d;
                solid.quad(b.pos(u-.143,.112,z+.561),b.pos(u-.206,.129,z+.847),
                           b.pos(u+.206,.129,z+.847),b.pos(u+.143,.112,z+.561),stand);
                solid.quad(b.pos(u-.206,.129,z+.847),b.pos(u-.094,.118,z+.961),
                           b.pos(u+.094,.118,z+.961),b.pos(u+.206,.129,z+.847),stand);
                for(int s:{-1,1})solid.quad(b.pos(u,.19,z+.659),b.pos(u+.11*s,.142,z+.945),
                                         b.pos(u+.097*s,.142,z+.945),b.pos(u,.19,z+.686),bronze);
                face(u-x,z+.647,.047,.073,bronze,.196);
                face(u-x+.084,z+.535,.103,.044,ivory,.212);
            }
        }
        logo("GALLERY",2.217,w*.684,.142,ivory,print::Serif);
    }else if(food){
        constexpr RGB stock[]={0x973733,0xdb6742,0xb59634,0xe8d5b3,0x367184,0x2d6a40,0xc84f2c,0x295388,0xe8b648};
        for(int j=0;j<4;j++){
            const double z=.756+j*.351;
            b.shelf(x,.096,z,w-.051,.401,0xc3bda9);
            for(int n=0;n<12;n++){
                double u=w*((n+.5)/12.-.5),h=.157+.026*((n/3+j+key)%5);
                const RGB colour=stock[(key*4+n/3+7*j)%9];
                face(u,z+h*.5,w*.073,h,colour,.064);
                face(u,z+h*.551,w*.062,.041,ivory,.069);
                if(j%2)face(u,z+h+.02,w*.036,.039,0xb8a686,.06);
            }
        }
        light(.062,2.369,w*.894);
        for(int j=0;j<3;j++)face(0,1.891+j*.064,w,.057,j==0?0x12684b:j==1?0xc13521:0xdf6a19,.219);
    }else if(tickets || label=="enterprise"){
        if(atMenu || corner || key%3==0){
            // Matted print with a separate caption, route number and rail.
            // Change the destination across a run of windows.
            const int design=(key*5+(corner?1:0))%16;
            constexpr RGB mat[]={0x295269,0xaf5432,0x376963,0x354a5e};
            const char* place[]={"GOLDEN GATE","POWELL & HYDE","ON THE BAY","CITY LIGHTS"};
            face(0,1.55,1.18,1.429,ivory);
            face(0,1.55,1.135,1.386,mat[design%4],.198);
            lithograph(b.pos(x,.209,1.603),b.axis*1.044,{0,0,.718},design);
            logo(place[design%4],2.091,1.039,.109,ivory,print::Narrow);
            logo(tickets?"CITY TOURS":"CAR RENTAL",1.115,.872,.074,ivory);
            face(0,.968,.686,.009,ivory,.204);
            for(int sign:{-1,1})face(sign*.37,2.34,.008,.191,bronze,.203);
        }else{
            // Horizontal trim ties the office windows together without
            // reprinting a full logo on every pane.
            face(0,1.24,w,.271,fascia);
            if(key%2)logo(label,1.241,w-.187,.116,textInk,print::Slab);
            face(0,1.055,w,.038,ivory,.193);
            for(int k=0;k<4+key%6;k++)face(0,2.391-.052*k,w-.021,.038,0xb09e83,.166);
            light(.216,2.351,w*.74);
        }
    }else if(atMenu && label!="DENNY'S"){
        face(0,1.557,.983,1.357,walnut);
        face(0,1.557,.923,1.281,0x313937,.201);
        const bool indian=label=="CHENNAI KINGS";
        if(cafe || indian){
            logo(label,2.051,.861,.117,0xffcb78,cafe?print::Script:print::Book);
            logo(cafe?"BREAKFAST & LUNCH":product,1.967,.701,.046,ivory,print::Gothic);
        }else logo(product,2.032,.838,.094,0xffe1ad,print::Serif);
        face(0,1.912,.691,.016,bronze,.212);
        const char* breakfast[]={"Two Eggs","Pancakes","Omelettes","French Toast","Coffee"};
        const char* ice[]={"COOKIES","BROWNIES","ICE CREAM","TOPPINGS","SHAKES"};
        const char* coffee[]={"ESPRESSO","CAPPUCCINO","LATTE","MOCHA","COFFEE"};
        const char* wok[]={"EGG ROLLS","FRIED RICE","STIR FRIED TOFU","SHRIMP","TEA"};
        const char* india[]={"Mini Idli","Ghee Cone Dosa","Paneer Dosa","Madras Masala","Chutney"};
        const char* meals[]={"LUNCH","SPECIALS","SIDES","DRINKS","DESSERT"};
        const auto* bill=cafe?breakfast:cookies?ice:product=="COFFEE"?coffee:
                         label=="WOK EXPRESS"?wok:label=="CHENNAI KINGS"?india:meals;
        const auto textFace=indian?print::Book:cafe?print::Italic:cookies?print::Round:product=="COFFEE"?print::Gothic:print::Grotesk;
        for(int j=0;j<5;j++){
            logo(bill[j],1.79-.139*j,.741,cafe||indian?.073:.068,ivory,textFace);
            if(j<4)face(0,1.716-.139*j,.144,.004,bronze,.213);
        }
        for(int side:{-1,1})for(int end:{-1,1}){
            face(side*.427,1.557+end*.593,.022,.022,bronze,.214);
            face(side*.33,2.321,.007,.177,0x817558,.209);
        }
        face(0,1.073,.324,.014,bronze,.212);
    }else{
        // Restaurant booth, louvered upper blinds and shaded pendant.
        const RGB leather=cafe?0x8e513b:label=="DENNY'S"?0x8e3933:0x695144;
        face(0,.871,w-.047,.344,leather,.148);
        for(int j=0;j<8;j++)face(w*((j+.5)/8.-.5),.914,.109*w,.272,flora::tint(leather,j%2?.87:1.15),.163);
        b.shelf(x,.198,1.083,w*.883,.131,walnut);
        for(int k:{-1,1}){
            const RGB color=k<0?0x81b63616:0x89c88827;
            const V bottle=b.pos(x+k*.127,.181,1.102);
            craft::turn(fittings,bottle,V(0,0,1),10,
                       {{0,.031,color},{.014,.035},{.114,.035},{.153,.021},
                        {.158,.023,ivory},{.171,.024},{.175,.011},{.201,.004},{.201,0}});
            face(k*.127,1.174,.055,.069,ivory,.216);
            print::text(printLayer,b.pos(x+k*.127,.219,1.174),b.axis,k<0?"HOT":"GOLD",.051,.013,0x5f2819,false,print::Narrow);
        }
        if(cafe || label=="CHENNAI KINGS"){
            const V glassBase=b.pos(x+.291,.181,1.102);
            craft::turn(fittings,glassBase,V(0,0,1),10,{{0,.044,0x6898a39b},{.086,.048,0x71c0cbba},{.087,.039}});
            for(int k=-2;k<=2;++k)
                b.rect(solid,x+.29+.017*k,.2+.003*k,1.2+.017*(k%2),.015,.089,k%2?0xf3e5cb:0xd68e68);
        }
        const int slats=2+key%5;
        for(int j=0;j<slats;j++)face(0,2.392-.074*j,w-.026,.057,0x96856e,.207);
        if(!(key%2) || cafe || corner){
            // Fluted spun shade with a rolled lower lip. Shallow relief
            // lets the back stay behind the simulated display room.
            const double dz=.041*(key%5),h=1.612+dz;
            const RGB copper=label=="CHENNAI KINGS"?0x6da86633:cafe?0x68936846:0x57695f51;
            auto lamp=[&](double a,double radius,double z){
                return b.pos(x+std::sin(a)*radius,.171+.056*std::cos(a)*radius/.219,h+z);
            };
            face(0,(2.436+h+.217)*.5,.011,2.436-h-.217,ink,.171);
            face(0,h+.236,.056,.071,bronze,.183);
            const double radii[]={.216,.219,.213,.141,.106,.085,.039};
            const double heights[]={.001,.013,.024,.082,.163,.199,.214};
            for(int n=0;n<12;n++){
                const double a=pi*(n/12.-.5),d=a+pi/12.;
                for(int k=0;k<6;k++){
                    craft::patch(fittings,lamp(a,radii[k],heights[k]),lamp(a,radii[k+1],heights[k+1]),
                        lamp(d,radii[k+1],heights[k+1]),lamp(d,radii[k],heights[k]),k<2?bronze:copper);
                }
                craft::facet(lamps,lamp(d,.209,0),lamp(a,.209,0),lamp(0,0,-.012),0xffdda1);
            }
            b.rect(lamps,x,.173,h-.019,.047,.038,0xffd289);
        }
        if(cafe || (label=="DENNY'S" && key%4==0)){
            face(-.358,1.223,.196,.251,0x936f41,.147);
            face(-.361,1.224,.172,.218,ivory,.166);
            for(int j=0;j<5;j++)face(-.36,1.294-j*.036,.108+j%2*.029,.011,ink,.176);
            b.rect(solid,x+.327,.151,1.179,.106,.144,0xf1e4cf);
            b.rect(solid,x+.329,.163,1.251,.107,.018,ink);
            b.rect(solid,x+.328,.169,1.104,.162,.024,ivory);
        }
        if(cookies || label=="KAYMA"){
            b.shelf(x,.198,1.403,w*.871,.179,0xbeb7a3);
            for(int n=-3;n<=3;n++){
                const double u=x+n*.166;
                for(int j=0;j<2;j++){
                    const double z=1.421+j*.051;
                    solid.quad(b.pos(u-.068,.179,z),b.pos(u-.042,.179,z+.043),
                               b.pos(u+.051,.179,z+.043),b.pos(u+.068,.179,z),j?0xcd8e4e:0xb97341);
                }
            }
        }
    }
    b.rect(glass,x,.241,1.551,w,1.763,0x7e999d);
}

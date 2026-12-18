// 211 Jefferson, at the west curb of Taylor. The building footprint
// turns at (-15.3,8.0) and (-11.7,11.6). Permits establish the sign
// inventory. The upper bay spacing and elevations remain estimates.
void taylorCorner(){
    constexpr RGB sandstone=0xd8c7a8,blackened=0x353a3b,pale=0xe1dcd1,maroon=0x941e23,
        bright=0xfff0d7,shade=0x263439,lip=0xb39d79;
    auto jeff=elevation(-22.65,8.,pi);
    auto east=elevation(-11.7,24.41,-turn);
    auto chamfer=elevation(-13.5,9.8,-turn*1.5);
    // Keep the corner entrance clear behind the three glazed planes.
    solid.box({-22.44,26.63,6.16},15.12,20.32,12.32,0xb57f64);
    solid.box({-21.,14.757,6.15},11.39,3.46,12.3,sandstone);
    solid.box({-21.,43.426,3.66},18.01,13.282,7.32,sandstone);
    solid.box({-21.,43.426,7.212},18.326,13.44,.246,lip);
    for(int k=0;k<4;k++){
        double y=39.613+2.54*k;
        auto shop=elevation(-11.98,y,-turn);
        shop.rect(panes,0,.026,5.612,1.849,1.82,shade);
        shop.box(0,.077,5.617,.058,.094,1.857,blackened);
        shop.box(0,.1,4.644,2.05,.213,.122,pale);
    }
    auto sideBays=[&](const Elevation& b,double width,int bays,int face){
        const bool corner=face==2;
        double roof=corner?13.766:12.653;
        b.box(0,-2.074,(roof+3.46)*.5,width,4.13,roof-3.46,pale);
        b.box(0,-1.576,.299,width,3.135,.298,blackened);
        if(face==1){
            for(int i=0;i<2;i++){
                auto halfShop=elevation(-11.7,24.41+width*(i?.25:-.25),-turn);
                halfShop.room(width*.5,jefferson::Bay::Diner,blackened,i+3);
            }
        }else b.room(width,jefferson::Bay::Diner,blackened,face+1);
        b.box(0,.079,3.872,width,.347,.91,blackened);
        b.box(0,.202,4.466,width+.089,.81,.24,lip);
        b.box(0,.213,4.635,width+.165,.901,.115,pale);
        for(int k=0;k<=bays;k++){
            double u=(double(k)/bays-.5)*width;
            b.box(u,.178,8.463,.321,.655,7.595,sandstone);
            b.box(u,.146,8.419,.435,.733,.413,lip);
            b.box(u,.154,12.246,.449,.741,.408,pale);
            if(k%2==0 || k==bays)b.box(u,.012,1.895,.266,.509,3.512,blackened);
            if(k==bays)continue;
            double x=u+.5*width/bays,w=width/bays-.308;
            for(int f=0;f<2;f++){
                const double h=6.378+f*3.838;
                b.rect(solid,x,.018,h,w,3.438,blackened);
                for(int i=-1;i<=1;i++){
                    double v=x+i*(w-.096)/3.;
                    b.rect(panes,v,.055,h,w/3.-.091,3.198,(k+i+f)%3?0x324750:0x283337);
                    b.box(v,.096,h+.813,w/3.,.076,.058,blackened);
                    if(i<1)b.box(v+(w-.096)/6.,.119,h,.073,.161,3.218,blackened);
                }
                b.box(x,.174,h-1.692,w,.424,.159,lip);
                b.box(x,.127,h+1.611,w,.253,.092,0x836b4b);
                if((f+bays+k)%3==1)b.rect(solid,x,.078,h+1.148,w-.124,.712,0x85857b);
            }
        }
        for(double h:{8.271,12.147,roof}){
            b.box(0,.104,h,width+.214,.737,.147,lip);
            b.box(0,.322,h+.136,width+.258,.42,.138,pale);
        }
        b.box(0,.101,roof+.253,width+.612,1.391,.206,blackened);
        for(double sign:{-1.,1.}){
            const double x=sign*(.5*width-.151);
            b.box(x,.07,4.268,.489,.469,.284,sandstone);
            b.box(x,.208,1.93,.393,.556,3.75,sandstone);
            b.box(x,.211,.475,.44,.624,.631,blackened);
        }
        if(corner){
            b.box(0,.266,3.934,3.229,.167,.816,maroon);
            b.lettering(solid,"RAISING CANE'S",0,.369,3.928,2.953,.375,bright);
            b.lettering(solid,"211",0,.287,3.308,.716,.229,bright);
        }else{
            b.lettering(solid,"RAISING CANE'S",0,.299,3.888,9.33,.681,bright);
            b.rect(solid,width*.291,-.104,1.617,2.057,.779,maroon);
            b.lettering(solid,"CHICKEN",width*.291,-.092,1.717,1.774,.215,bright);
            b.lettering(solid,"FINGERS",width*.291,-.092,1.467,1.644,.206,bright);
            b.lettering(lamps,"OPEN",-.311*width,-.27,2.341,1.243,.302,0xff6943);
        }
    };
    sideBays(jeff,14.7,4,0);sideBays(east,25.62,7,1);sideBays(chamfer,5.091,2,2);
    // Low pyramidal cap, central lantern and a broad cantilevered eave.
    const V center(-17.819,14.441,13.032);
    for(int j=0;j<8;j++){
        double angle=(j+.5)*pi/4.;
        auto at=[&](int k,double r,double z){
            return center+V(r*std::cos(angle+k*pi/4.),r*std::sin(angle+k*pi/4.),z);
        };
        solid.quad(at(0,6.012,0),at(1,6.012,0),at(1,6.012,.481),at(0,6.012,.481),blackened);
        solid.quad(at(0,6.012,.481),at(1,6.012,.481),at(1,2.426,2.616),at(0,2.426,2.616),0x526361);
        solid.tri(at(0,2.426,2.616),at(1,2.426,2.616),center+V(0,0,2.714),0x454846);
        hardware.pole(at(0,6.012,.523),at(0,2.426,2.674),.071,0x70817e,5);
    }
    auto blade=[&](const Elevation& b,double u){
        for(double h:{4.643,5.74})hardware.pole(b.pos(u,.146,h),b.pos(u,2.197,h),.063,steel,7);
        const auto c=b.pos(u,1.331,5.214);
        for(int s:{-1,1}){
            auto plate=elevation(c.x,c.y,b.yaw+s*turn);
            if(s==1)plate.box(0,0,5.214,1.607,.161,1.433,blackened);
            plate.rect(solid,0,.091,5.214,1.523,1.347,maroon);
            print::text(printLayer,plate.pos(0,.106,5.529),plate.axis,"Raising",1.321,.237,bright,false,print::Book);
            print::text(printLayer,plate.pos(0,.106,5.127),plate.axis,"Cane's",1.461,.456,bright,false,print::Book);
            plate.lettering(solid,"CHICKEN FINGERS",0,.106,4.773,1.314,.106,bright);
        }
    };
    blade(jeff,-5.402);blade(east,9.588);
    for(int j=0;j<3;j++){
        double u=-9.13+5.473*j;
        for(double z:{5.241,8.151}){
            hardware.pole(east.pos(u,.294,z),east.pos(u,1.948,z),.032,steel,6);
        }
        for(int s:{-1,1}){
            auto c=east.pos(u+.02*s,1.231,0);
            auto flag=elevation(c.x,c.y,east.yaw+s*turn);
            flag.rect(solid,0,0,6.697,1.318,2.861,j==1?0xe0192529:0xe09f1b1f);
            flag.lettering(solid,"ONE",0,.031,6.899,1.151,.352,bright);
            flag.lettering(solid,"LOVE",0,.031,6.497,1.151,.332,bright);
        }
    }
    east.lettering(lamps,"ONE LOVE",-3.864,-.419,2.377,3.653,.596,0xff5a27);
}
// The red crab on the two clock faces is distinct from the large wooden
// ship's wheel down by Jefferson. The name and lettering are hand set,
// based on the exterior shown in the 2701 and 2737 Taylor leasing sheets.
void towerClock(const Elevation& b){
    constexpr RGB blue=0x253e54,redPaint=0xb92e20,ivory=0xece4cb,bezel=0x019e8455;
    const V center=b.pos(0,.26,6.88),up(0,0,1);
    auto polar=[&](double a,double r,double v){
        return center+b.axis*(std::sin(a)*r)+up*(std::cos(a)*r)+b.face*v;
    };
    auto ring=[&](double lo,double hi,double d,double e,RGB ink){
        for(int k=0;k<56;k++){
            double t=k*pi/28.,r=(k+1)*pi/28.;
            solid.quad(polar(t,lo,d),polar(t,hi,e),polar(r,hi,e),polar(r,lo,d),ink);
        }
    };
    ring(1.899,1.899,-.241,.024,blue);
    ring(1.799,1.899,.069,.024,bezel);
    ring(1.754,1.799,.053,.069,blue);
    ring(1.695,1.754,.049,.053,ivory);
    ring(1.673,1.695,.049,.049,blue);
    for(int k=0;k<60;k++){
        double t=k*pi/30.;
        solid.tri(center+b.face*.049,polar(t,1.678,.049),polar((k+1)*pi/30.,1.678,.049),ivory);
        const double a=k%5?.006:.021,r=k%5?1.561:1.451;
        solid.quad(polar(t-a,r,.064),polar(t-a,1.616,.064),polar(t+a,1.616,.064),polar(t+a,r,.064),blue);
    }
    std::string_view inscription="FISHERMAN'S WHARF";
    for(int i=0;i<int(inscription.size());i++){
        const double theta=(i-8)*.157;
        const V right=b.axis*std::cos(theta)+up*std::sin(theta);
        const V top=up*std::cos(theta)-b.axis*std::sin(theta);
        print::text(printLayer,polar(pi-theta,1.216,.078),right,inscription.substr(i,1),.183,.211,blue,false,print::Book,.045,top);
    }
    // Pointed enamel claws, segmented legs and a domed shell.
    auto crab=[&](int side,double u,double v,double d=.082){
        return center+b.axis*(u*side)+up*v+b.face*d;
    };
    for(int s:{-1,1}){
        auto p=[&](double u,double v){return crab(s,u,v);};
        for(int j=0;j<4;j++){
            double t=.215-j*.188,r=.981-.094*j;
            solid.quad(p(.341,.078-.095*j),p(.317,.171-.095*j),p(r,t+.064),p(r-.022,t-.024),redPaint);
            solid.tri(p(r-.056,t),p(r,t+.064),p(r+.068,t-.29),redPaint);
        }
        solid.quad(p(.334,.097),p(.344,.221),p(.687,.411),p(.714,.236),redPaint);
        solid.quad(p(.714,.236),p(.617,.321),p(.512,.58),p(.687,.636),redPaint);
        solid.quad(p(.612,.448),p(.266,.533),p(.411,.726),p(.687,.636),0xca3526);
        solid.tri(p(.533,.608),p(.426,.731),p(.091,.774),redPaint);
        solid.tri(p(.266,.533),p(.436,.643),p(.102,.534),redPaint);
    }
    for(int i=0;i<20;i++){
        auto curve=[&](int j){const double a=j*pi/10.;return crab(1,.498*std::sin(a),.299*std::cos(a),.101);};
        solid.tri(crab(1,0,0,.136),curve(i),curve(i+1),i<6||i>15?0xd94025:redPaint);
    }
    for(int k:{-1,1}){
        double a=k*1.034;
        solid.quad(polar(a-.291,.221,.15),polar(a-.076,.862,.15),polar(a+.076,.862,.15),polar(a+.291,.221,.15),blue);
        solid.tri(polar(a-.076,.86,.15),polar(a,k<0?1.009:1.27,.15),polar(a+.076,.86,.15),blue);
        solid.tri(polar(a-.365,.226,.15),center+b.face*.15,polar(a+.365,.226,.15),blue);
    }
    solid.pole(center+b.face*.147,center+b.face*.192,.096,bezel,12);
}
void taylorArcade(){
    // USGS CA_SanFrancisco_1_B23. The roof rises from about 5 m in the
    // north to 7.5 m near Beach. The steep 7 m square hip is centred on
    // (-12.5,90.6), about 13 m above the street. Historical footprint 4142
    // bundles the overhanging arcade with the lower roof at one height.
    constexpr RGB panel=0x33566a,cover=0x324b5c,post=0xd8c7a8,creamStone=0xe1dcd1,
        lip=0xbebbb3,cap=0x98412b,shadow=0x253840;
    solid.box({-17.835,71.872,2.126},15.49,42.14,4.251,0xbfb7a8);
    solid.box({-17.912,61.681,4.612},15.291,21.942,.931,lip);
    solid.box({-17.822,83.02,5.751},15.474,21.38,3.461,lip);
    // Covered passage running continuously around the corner.
    auto trim=[&](const Elevation& b,double w){
        b.box(0,1.281,3.874,w,3.19,.21,creamStone);
        b.box(0,2.892,3.613,w,.202,.599,creamStone);
        b.box(0,2.991,3.286,w,.144,.094,cover);
        b.box(0,2.898,3.956,w,.229,.094,cap);
        b.box(0,1.247,.137,w,3.221,.046,0xbebbb3);
        for(int i=0;i<int(w/3.4);i++){
            const double u=(i+.5)*3.4-w*.5;
            b.box(u,1.241,3.738,1.306,.177,.099,shadow);
            b.box(u,1.241,3.675,1.182,.141,.04,0xddd2b8);
            lamps.box(b.pos(u,1.241,3.644),1.122,.098,.025,0xffebbe,b.yaw);
        }
    };
    auto t=elevation(-9.902,73.54,-turn);
    auto beach=elevation(-17.944,92.912,0.);
    trim(elevation(-9.902,71.584,-turn),41.944);
    // Trim the joint so the two fascia boards do not share planar faces.
    // Face above the return, as the slab ends at the fascia line.
    t.box(-20.67,2.892,3.613,3.682,.202,.599,creamStone);
    t.box(-20.67,2.991,3.286,3.682,.144,.094,cover);
    t.box(-20.67,2.898,3.956,3.682,.229,.094,cap);
    auto edge=elevation(-16.108,92.921,0.);
    trim(edge,18.275);
    auto screen=[&](const Elevation& b,double u,double width,int segments){
        const double pitch=width/segments;
        b.box(u,-.78,5.973,width,1.901,4.113,panel);
        b.box(u,.098,4.199,width,.321,.386,creamStone);
        b.box(u,.106,7.914,width+.121,.475,.136,shadow);
        b.box(u,.134,8.016,width+.148,.568,.109,lip);
        b.box(u,.069,8.283,width,.067,.068,cap);
        for(int i=0;i<=segments;i++){
            const double x=u-width*.5+i*pitch;
            b.box(x,.142,6.017,.479,.463,4.089,post);
            b.box(x,.168,7.915,.611,.501,.218,creamStone);
            if(i==segments)break;
            for(int n=0;n<15;n++){
                const double k=x+.256+(pitch-.512)/15.*(n+.5);
                b.rect(solid,k,.188,6.103,.045,3.401,0x698595);
                b.rect(solid,k+.036,.189,6.103,.028,3.401,0x253a43);
            }
            for(int n=0;n<3;n++)b.rect(solid,x+n*pitch/3.,.089,8.181,.042,.241,cap);
        }
    };
    screen(t,4.469,36.86,8);
    screen(elevation(-17.944,93.695,0.),-2.816,9.689,2);
    // Downspouts run in front of the arcade backing. Keep the
    // foreground circulation clear of posts and bollards.
    for(double u:{-11.704,8.001,20.871}){
        hardware.pole(t.pos(u,.418,.141),t.pos(u,.418,3.793),.059,0x616568,7);
        for(int k=0;k<3;k++)hardware.pole(t.pos(u,.418,.381+1.56*k),t.pos(u,.418,.449+1.56*k),.073,steel,7);
    }
    // Return wall and corner pilasters.
    auto west=elevation(-25.526,90.58,turn);
    west.box(0,.018,6.109,6.448,.187,3.993,post);
    t.box(19.696,.033,8.502,5.711,.468,1.771,post);
    t.box(19.696,.184,9.402,5.834,.575,.233,creamStone);
    t.box(19.696,.215,9.596,5.927,.614,.151,shadow);
    for(int i=-3;i<=3;i++)t.rect(solid,19.696+i*.714,.284,8.562,.634,1.102,panel);
    // Cornice in front of the steel shop awning. White letters are
    // avoided on this pale background. Permit 202606032434 specifies
    // 126 x 21 inch Cold Stone letters, 202606032439 89 x 21 for Kahala.
    auto letteringRun=[&](const Elevation& b,double u,double width,const char* words,RGB color,
                          print::Face font,double h=.423){
        print::relief(printLayer,b.pos(u,3.009,3.624),b.axis,words,width,h,color,false,font,
                      font==print::Script?.005:.056,.037,&solid);
    };
    letteringRun(t,17.941,3.20,"COLD STONE",0x932a1b,print::Serif,.533);
    letteringRun(t,14.872,2.26,"KAHALA",0x674424,print::Sans,.533);
    letteringRun(t,5.772,5.606,"Darren's Cafe",0x18223b,print::Script);
    letteringRun(t,.934,3.459,"BREAKFAST ALL DAY",0x313736,print::Narrow,.217);
    letteringRun(t,-6.567,7.742,"ROYAL GALLERY",0x263947,print::Serif);
    letteringRun(t,-13.879,5.179,"R & K JEWELRY",0x663022,print::Slab);
    letteringRun(beach,-5.004,3.20,"COLD STONE",0x932a1b,print::Serif,.533);
    letteringRun(beach,-1.992,2.26,"KAHALA",0x63432b,print::Sans,.533);
    letteringRun(beach,4.487,6.48,"Darren's Cafe",0x18223b,print::Script);
    for(double x:{-21.96,-13.181}){
        auto suite=elevation(x,93.131,0.);
        streetDisplay(suite,8.576,x< -20?"SUNGLASSES":"JEWELRY",x< -20?"OPTICAL":"GALLERY",
                      0x253846,creamStone,0xf3dbb5,x< -20?3:4);
    }
    // Tower body, rolled cornice, two dials, roof seam ribs and vane.
    const V centre(-12.521,90.61,0.);
    solid.box(centre+V(0,0,6.829),6.501,6.53,5.652,post);
    solid.box(centre+V(0,0,4.304),6.819,6.796,.393,creamStone);
    solid.box(centre+V(0,0,9.083),6.621,6.638,.183,creamStone);
    solid.box(centre+V(0,0,9.721),6.864,6.884,.127,lip);
    solid.box(centre+V(0,0,9.849),7.105,7.105,.151,shadow);
    for(int j=0;j<2;j++){
        auto face=elevation(centre.x+(j?3.251:0.),centre.y+(j?0.:3.267),j?-turn:0.);
        face.rect(solid,0,.013,6.837,5.914,4.469,creamStone);
        towerClock(face);
        for(double side:{-1.,1.})face.box(side*2.942,.042,6.826,.322,.231,4.441,lip);
        print::text(printLayer,face.pos(0,.069,9.398),face.axis,"Nunzio Alioto",5.739,.402,0x71351f,false,print::Book,.076);
    }
    const V top=centre+V(0,0,12.466);
    for(int j=0;j<4;j++){
        auto point=[&](int k){const double a=(k+.5)*turn;return centre+V(5.016*std::cos(a),5.016*std::sin(a),9.902);};
        V p=point(j),q=point(j+1);
        solid.tri(p,q,top,cover);
        for(int k=0;k<10;k++){
            auto base=p+(q-p)*(k*.1);
            hardware.pole(base,top+(base-top)*.046,k?.018:.039,0x61717f,4);
        }
    }
    hardware.pole(top-V(0,0,.12),top+V(0,0,.931),.041,0x856d48,7);
    hardware.pole(top+V(-.72,0,.597),top+V(0.731,0,.597),.022,0x896b41,5);
    solid.tri(top+V(-.831,0,.597),top+V(-.362,0,.811),top+V(-.362,0,.449),0x877249);
    for(double sign:{-1.,1.})solid.tri(top+V(.241,0,.601),top+V(.861,0,.414),top+V(.786,.122*sign,.804),0x85704b);
}
// 2720 Taylor and 380 Beach refer to the same garage. The street
// elevation is a depth study within the DataSF 1640 footprint. Use
// real addresses rather than inventing rates, capacity or clearance.
void taylorParking(){
    auto b=elevation(8.526,74.34,turn);
    constexpr RGB ink=0x1d3038,concrete=0xbebbb3,cap=0xe1dcd1,ochrePaint=0xd3a044,
        blue=0x244766,darkMetal=0x374244,white=0xe6dfcf;
    b.box(0,.031,1.849,16.429,.196,3.512,0x2f3435);
    b.box(0,.211,3.716,16.64,.529,.969,blue);
    b.rect(solid,0,.487,3.693,16.386,.811,0xf2e6ce);
    b.rect(solid,0,.509,3.694,16.247,.762,blue);
    print::text(printLayer,b.pos(0,.527,3.709),b.axis,"PUBLIC PARKING",10.212,.494,0xf9eac9,true,print::Sans,.201);
    b.lettering(solid,"2720",6.809,.531,3.724,1.779,.394,0xe8dec9);
    b.lettering(solid,"TAYLOR",-6.762,.536,3.721,1.921,.264,0xe8dec9);
    b.box(0,.183,4.259,16.767,.883,.106,ink);
    // Distributed downlights and layered recesses. All silhouettes and
    // ticket furniture remain behind the playable Taylor sidewalk.
    for(int j=-1;j<=1;j++){
        const double x=j*5.172;
        b.rect(solid,x,.162,1.63,4.971,2.992,0x10181e);
        b.rect(solid,x,.171,2.439,4.915,.887,0x2f3434);
        b.rect(solid,x,.177,2.231,4.871,.062,0x1b2427);
        for(int k:{-1,1}){
            const double wall=x+2.328*k;
            b.rect(solid,wall,.193,1.387,.303,2.429,0x4f5049);
            b.rect(solid,wall,.203,.737,.306,.437,0x83582c);
            b.rect(lamps,x+k*.978,.195,2.517,1.125,.055,0xcad0c0);
            b.rect(solid,x+k*1.676,.198,1.113,.155,1.738,0x3b4343);
            b.rect(solid,x+k*1.676,.202,.838,.155,.394,0x70432e);
        }
        b.box(x,.261,2.986,4.871,.327,.446,darkMetal);
        b.rect(solid,x,.439,2.989,4.672,.366,0x191e21);
        b.lettering(lamps,j<1?"ENTER":"EXIT",x,.451,2.988,1.517,.222,j<1?0xb5df95:0xec786b);
        for(int s:{-1,1})lamps.pole(b.pos(x+s*1.51,.44,2.982),b.pos(x+s*1.51,.458,2.982),.067,j<1?0x4aa23e:0xd7412f,9);
        const double terminal=x-1.663;
        b.box(terminal,.288,.749,.366,.293,1.223,ochrePaint);
        b.box(terminal,.312,1.368,.388,.319,.131,ink);
        b.rect(solid,terminal,.444,1.066,.278,.395,darkMetal);
        b.rect(solid,terminal,.456,1.159,.198,.11,0x7e9190);
        b.rect(solid,terminal,.453,.966,.167,.036,0xebddc5);
        b.rect(solid,terminal,.448,.504,.234,.447,0xb68239);
        b.box(x,.445,1.029,3.309,.084,.079,white);
        for(int i=-4;i<=4;i++)b.rect(solid,x+.362*i,.492,1.029,.161,.081,0xb83425);
        b.box(x+1.714,.294,.626,.192,.223,.972,ochrePaint);
        b.rect(solid,x+1.714,.412,.928,.186,.092,white);
    }
    for(int j=-3;j<=3;j+=2){
        const double x=j*2.586;
        b.box(x,.229,1.71,.532,.481,3.135,concrete);
        b.box(x,.287,.599,.574,.399,.914,0xb18446);
        b.box(x,.228,3.127,.771,.531,.212,cap);
        if(j==-3){
            b.rect(solid,x,.487,1.973,.47,.624,white);
            b.lettering(solid,"PARK",x,.495,2.101,.387,.106,0xa93225);
            b.lettering(solid,"SMART",x,.495,1.978,.426,.089,0xa93225);
            b.rect(solid,x,.495,1.817,.376,.048,ink);
        }
    }
    for(int j=-2;j<=2;j++)shopLight(b,j*3.52,.392,4.317);
    // Street-side parapet returns rise to roughly 13.6 m in the B23
    // point cloud. Retain the survey window spacing on the long walls.
    auto deck=[&](const Elevation& bay,double length){
        bay.box(0,-.703,12.953,length,1.419,1.441,concrete);
        bay.box(0,.163,12.333,length+.203,.474,.183,0x61574e);
        bay.box(0,.113,13.698,length+.271,.464,.15,cap);
        for(int j=0;j<9;j++){
            const double u=(j-4)*length/9.;
            bay.rect(solid,u,.027,13.053,length/9.-.312,.864,0x8f8777);
            bay.rect(solid,u,.043,13.06,length/9.-.407,.778,0xd8c7a8);
        }
    };
    deck(elevation(8.583,72.147,turn),41.787);
    auto beach=elevation(27.475,93.183,0.);
    deck(beach,37.611);
    beach.box(0,.171,2.051,37.601,.215,3.862,0xbfb7a8);
    beach.box(0,.298,3.777,37.637,.41,.408,ink);
    beach.box(0,.285,.418,37.648,.343,.555,0x71685c);
    // A secondary garage opening faces Beach. 84 spaces were approved
    // at the Taylor address in SFPD permit 110744. Levels are suggested
    // in relief and no driveable ramp is added.
    for(int j=-8;j<=8;j++){
        const double u=j*2.165;
        if(std::abs(j)<=2){
            beach.rect(solid,u,.311,1.879,2.164,3.411,0x202729);
            for(int k=0;k<24;k++)beach.rect(solid,u,.327,.301+k*.123,2.164,.044,0x474d4d);
            if(j==0)beach.box(0,.365,1.867,.491,.215,3.614,cap);
        }else{
            beach.rect(panes,u,.317,2.153,2.047,2.642,0x364046);
            beach.rect(solid,u,.331,2.978,2.048,.115,darkMetal);
            beach.box(u,.342,.766,2.125,.274,.122,cap);
            beach.rect(solid,u,.346,1.331,2.041,.963,0x324247);
        }
        if(j%3==0)beach.box(u+1.09,.343,1.812,.156,.287,3.439,concrete);
    }
    beach.box(0,.539,3.973,13.225,.813,.967,blue);
    beach.lettering(solid,"380 BEACH",0,.961,3.966,9.44,.521,white);
    beach.box(0,.455,4.489,13.352,.983,.111,ink);
    for(int j=-1;j<=1;j++)shopLight(beach,4.3*j,.873,4.525);
}

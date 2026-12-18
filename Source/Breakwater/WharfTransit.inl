// Stop IDs are the live F Market & Wharves route identifiers. Positions
// start at SFMTA's stop and bike-rack coordinates, with curb adjustments
// so that the signs stand on pavement and clear the vehicle envelope.
void muni(double x,double y,double yaw,const char* stop,const char* title,const char* direction){
    constexpr RGB enamel=0xf3ebd7,scarlet=0xb12325,ink=0x25333b;
    const V z(0,0,1);
    craft::turn(fittings,{x,y},z,14,{{.14,.104,steel},{.156,.104,steel},{.17,.081,steel},
        {.408,.077,steel},{.44,.059,0x52868e8b},{.464,.051,0x529ba19b},{3.585,.049,steel},{3.585,0}});
    auto post=elevation(x,y,yaw);
    craft::shell(fittings,post.pos(0,0,3.002),post.axis,z,.731,1.319,.042,
        {{-.059,.008,0x7332393b},{-.052,0,0x51768081},{.052,0,0x7332393b},{.059,.008,0x7325333b}});
    for(double h:{1.34,1.88,2.27}){
        craft::turn(fittings,{x,y,h},z,12,{{-.015,.051,steel},{-.01,.065,zinc},{.01,.065,steel},{.015,.051}});
        craft::nut(fittings,post.pos(0,.063,h),post.face,.014,0x45b3b2a8);
    }
    for(double angle:{yaw,yaw+pi}){
        auto face=elevation(x,y,angle);
        face.rect(solid,0,.064,3.005,.699,1.289,enamel);
        face.rect(solid,0,.072,3.523,.695,.244,scarlet);
        print::text(printLayer,face.pos(0,.086,3.531),face.axis,"MUNI",.557,.166,enamel,false,print::Block,-.018);
        face.rect(solid,0,.073,3.118,.503,.499,0x9f4721);
        face.lettering(solid,"F",0,.088,3.117,.396,.403,enamel);
        print::text(printLayer,face.pos(0,.084,2.783),face.axis,"MARKET & WHARVES",.629,.068,ink,false,print::Grotesk,.014);
        print::text(printLayer,face.pos(0,.085,2.639),face.axis,direction,.598,.064,ink,false,print::Grotesk,.025);
        face.rect(solid,0,.073,2.458,.698,.197,ink);
        print::text(printLayer,face.pos(0,.087,2.465),face.axis,stop,.512,.151,enamel,false,print::Narrow,.076);
    }
    auto map=elevation(x,y,yaw+turn);
    map.box(0,.107,1.623,.45,.084,.714,ink);
    map.rect(solid,0,.152,1.623,.414,.672,enamel);
    map.lettering(solid,title,0,.171,1.907,.394,.052,ink);
    map.rect(solid,0,.163,1.841,.357,.034,scarlet);
    const char* stops[]={"FISHERMAN'S WHARF","PIER 39","THE EMBARCADERO","FERRY BUILDING",
                         "MARKET ST","POWELL ST","CIVIC CENTER","CHURCH ST","CASTRO"};
    map.rect(solid,-.167,.162,1.574,.006,.427,scarlet);
    for(int i=0;i<9;i++){
        const double h=1.785-i*.053;
        craft::rod(fittings,map.pos(-.167,.163,h),map.pos(-.167,.166,h),.012,i?scarlet:ink,8);
        map.lettering(solid,stops[i],.011,.17,h,.289,.021,ink);
        if(i<8)map.rect(solid,.006,.164,h-.027,.28,.002,0xbdb8ab);
    }
    map.lettering(solid,"F   MARKET & WHARVES",0,.17,1.319,.356,.024,scarlet);
}
void hoop(double x,double y,double yaw){
    const auto b=elevation(x,y,yaw);
    constexpr RGB alloy=0x4e87908e;
    for(int sign:{-1,1}){
        V base=b.pos(sign*.388,0,0);
        craft::turn(fittings,base,{0,0,1},12,{{.141,.097,steel},{.16,.097,steel},
            {.168,.085,steel},{.169,.054,alloy},{.186,.046,alloy},{.668,.046}});
        for(int j=0;j<3;j++)craft::nut(fittings,base+craft::radial(j*2.*pi/3.)*.074+V(0,0,.169),{0,0,1},.011,steel);
    }
    craft::wire(fittings,[&](double t){return b.pos(.388*std::cos(t*pi),0,.668+.39*std::sin(t*pi));},.046,alloy,20,12,b.face);
}
// Beach & Mason has a short high-level boarding platform with a long
// descending approach, beside the curb. The outline, rise and canopy
// station follow the 2023 3DEP returns. Guardrail details are authored.
void beachBoarding(){
    namespace b=beachPath;
    constexpr RGB concrete=0xb4b0a5,shade=0x8a867b,handrail=0x495c6866;
    constexpr double high=.819,low=.154;
    auto top=[](double u){
        return high+(low-high)*limit((u-b::slope)/(b::foot-b::slope),0.,1.);
    };
    for(int i=-1;i<7;i++){
        const double a=i<0?b::deck:b::slope+i*(b::foot-b::slope)/7.;
        const double c=b::slope+(i+1)*(b::foot-b::slope)/7.;
        V p(a,b::front,top(a)),q(c,b::front,top(c)),r(c,b::back,top(c)),t(a,b::back,top(a));
        paving.quad(p,q,r,t,i%2?concrete:0xada89b);
        auto wall=[&](V u,V v){paving.quad(u,{u.x,u.y,.14},{v.x,v.y,.14},v,shade);};
        wall(p,q);wall(r,t);
        if(i<0)wall(t,p);
        if(i==6)wall(q,r);
        for(double v:{b::front+.088,b::back-.088}){
            if(i<0 && v<b::front+.5)continue;
            for(double z:{.095,.483,.937}){
                hardware.pole({a,v,top(a)+z},{c,v,top(c)+z},z>.9?.035:.023,handrail,7);
            }
            hardware.pole({a,v,top(a)},{a,v,top(a)+.95},.043,handrail,7);
            if(i==6)hardware.pole({c,v,top(c)},{c,v,top(c)+.95},.043,handrail,7);
        }
    }
    hardware.pole({b::deck,b::front+.088,high},{b::deck,b::front+.088,high+.95},.043,handrail,7);
    for(double z:{.095,.483,.937})
        hardware.pole({b::deck,b::front+.088,high+z},{b::deck,b::back-.088,high+z},.035,handrail,7);
    for(int i=0;i<4;i++){
        const double u=b::deck+.416+i*.693;
        warningPanel(elevation(u,b::front+.283,0),0,0,.681,.531,high);
    }
}
void transport(){
    muni(26.9,-8.348,-turn,"15175","TAYLOR ST","TO JONES & BEACH");
    muni(-152.16,95.96,pi,"15184","JONES ST","TO CASTRO");
    muni(135.43,111.6,turn,"13092","MASON ST","TO CASTRO");
    // Beach and Mason, shelter with transparent windbreak, a red,
    // gently undulating canopy, timetable and perforated bench.
    auto stop=elevation(beachPath::waitX,beachPath::waitY,pi);
    constexpr RGB edge=0x3a3940,clearPanel=0x91afb6;
    for(double u:{-2.27,-.744,.744,2.27}){
        stop.box(u,-.455,1.511,.096,.124,2.75,edge);
        stop.box(u,-.455,.32,.136,.188,.36,zinc);
        stop.box(u,.061,2.833,.09,1.784,.132,edge);
    }
    stop.rect(glass,0,-.467,1.622,4.57,2.147,clearPanel);
    stop.box(0,-.441,.52,4.651,.062,.069,edge);
    stop.box(0,-.441,2.681,4.651,.108,.111,edge);
    for(int i=0;i<24;i++){
        auto p=[&](double n,double d){return stop.pos(-2.62+n*5.24/24.,d,3.04+.137*std::sin(n*pi/12.));};
        solid.quad(p(i,-.79),p(i+1,-.79),p(i+1,1.16),p(i,1.16),0x9e1e1e);
        for(double v:{-.79,1.16}){
            const V down(0,0,.166);
            hardware.quad(p(i,v),p(i+1,v),p(i+1,v)-down,p(i,v)-down,0xbe2925);
        }
    }
    for(int sign:{-1,1}){
        const double x=beachPath::waitX+2.31*sign;
        auto end=elevation(x,beachPath::waitY-.09,-turn*sign);
        end.box(0,0,1.523,1.291,.157,2.688,edge);
        end.rect(solid,0,.095,1.56,1.114,2.313,0x134154);
        end.lettering(lamps,"RIDE",0,.108,2.496,.981,.249,0xffdd95);
        end.lettering(lamps,"THE F",0,.109,2.141,1.018,.249,0xffdd95);
        for(int i=0;i<9;i++)end.rect(solid,.039,.103,1.697-i*.126,.656+.036*(i%3),.041,0xf7e1ae);
        stop.box(sign*1.18,-.09,.365,.115,.357,.444,edge);
    }
    for(int j=-2;j<=2;j++)stop.box(0,-.094+j*.097,.593,3.216,.081,.07,zinc);
    stop.box(0,-.197,2.451,1.947,.209,.362,edge);
    stop.lettering(lamps,"F   CASTRO",0,-.081,2.453,1.694,.182,0xffb83c);
    for(double sign:{-1.,1.}){
        hoop(7.15,82.+sign*.656,0.);
        hoop(-129.7+sign*.75,beachPath::northPost,0.);
        hoop(172.2+sign*.675,-10.38,turn);
    }
    for(int k=-1;k<=1;k++)hoop(.7+1.36*k,115.9,turn);
    beachBoarding();
    // Low-floor waiting edge. Keep a flush path through the platform.
    for(int k=0;k<11;k++){
        warningPanel(elevation(22.274+k*1.127,wharfPath::north(wharfPath::platform)-.356,0),0,0,1.114,.593);
        warningPanel(elevation(-151.989,80.166+k*1.4,turn),0,0,1.384,.563);
    }
}
// Solar head, payment interface and a separate double-sided wayfinder.
void paystation(const WharfKiosk& station){
    constexpr RGB ink=0x2a3235,post=0x515a60,blue=0x174982,paper=0xf2f4ed;
    auto k=elevation(station.x,station.y,station.yaw);
    const V up(0,0,1);
    craft::shell(fittings,k.centre,k.axis,k.face,.422,.387,.055,
        {{.14,.008,steel},{.152,0,steel},{.239,0,steel},{.253,.01,ink},{.27,.039,ink},
         {.88,.039,ink},{.916,.027,steel},{.927,.018,steel},{.936,.018,ink}},2,false);
    craft::shell(fittings,k.centre,k.axis,k.face,.451,.348,.04,
        {{.927,.014,steel},{.943,0,post},{1.747,0,post},{1.773,.009,steel}},3);
    craft::shell(fittings,k.centre,k.axis,k.face,.513,.439,.062,
        {{1.766,.023,ink},{1.789,.004,ink},{1.871,0,ink},{1.891,.008,steel},
         {1.905,.022,ink},{1.914,.031,0x49233354},{1.922,.036,0x49233354}},3);
    craft::shell(fittings,k.pos(0,0,1.381),up,k.axis,.739,.427,.032,
        {{.171,.004,steel},{.181,.009,ink},{.183,.016,ink}},2);
    for(int s:{-1,1}){
        for(double h:{.99,1.763})craft::nut(fittings,k.pos(s*.183,.176,h),k.face,.008,0x449e9d92);
        for(int j=0;j<6;j++)k.box(s*.226,-.012,1.51+j*.025,.006,.127,.009,ink);
    }
    k.box(0,.204,1.711,.356,.05,.013,ink);
    k.box(0,.193,1.151,.329,.031,.012,post);
    k.lettering(solid,"RECEIPT",0,.191,1.174,.132,.018,paper);
    k.lettering(solid,"INSERT CARD",.099,.193,1.244,.142,.018,paper);
    for(int i=-3;i<=3;i++)k.box(i*.062,0,1.927,.003,.363,.006,zinc);

    k.rect(solid,0,.185,1.599,.332,.186,0x82908b);
    k.rect(solid,0,.187,1.603,.294,.154,0x234156);
    k.lettering(solid,"PAY HERE",0,.194,1.607,.243,.044,paper);
    k.rect(solid,0,.184,1.429,.299,.064,paper);
    k.lettering(solid,station.id,0,.191,1.431,.26,.038,ink);
    k.rect(solid,-.089,.186,1.281,.136,.173,post);
    for(int j=0;j<4;j++)for(int i=-1;i<=1;i++)
    {
        const char symbols[]="123456789*0#";
        const char digit[]={symbols[j*3+1+i],0};
        k.box(-.089+i*.037,.193,1.34-j*.037,.029,.013,.026,paper);
        k.lettering(solid,digit,-.089+i*.037,.202,1.34-j*.037,.018,.018,ink);
    }
    k.box(.099,.194,1.322,.106,.061,.084,0x282a26);
    k.rect(solid,.099,.232,1.311,.085,.013,0x86b44b);
    k.rect(solid,0,.183,1.11,.344,.051,0x161817);
    craft::rod(fittings,k.pos(0,-.214,.14),k.pos(0,-.214,2.989),.039,0x51a6a7a2,12);
    k.box(0,-.214,2.637,.557,.082,.79,blue);
    for(double angle:{station.yaw,station.yaw+pi}){
        auto face=elevation(station.x,station.y,angle);
        const double d=(angle==station.yaw?-.214:.214)+.048;
        face.rect(solid,0,d,2.637,.519,.752,paper);
        face.rect(solid,0,d+.005,2.637,.488,.724,blue);
        face.lettering(solid,"P",0,d+.011,2.802,.316,.305,paper);
        face.lettering(solid,"PAY BY",0,d+.012,2.526,.421,.079,paper);
        face.lettering(solid,"PLATE",0,d+.012,2.392,.421,.079,paper);
    }
}
// Primary curb policy intervals from atn5-adnf. The longitudinal extent
// is measured. Height, curb width, scuffs and paint shades are authored.
void curbPaint(){
    constexpr RGB bus=0xbb3829,loading=0xe8b536,access=0x236da5;
    auto edge=[&](double x,double y,double yaw,double length,RGB paint){
        auto b=elevation(x,y,yaw);
        const int count=int(std::ceil(length/1.71));
        for(int i=0;i<count;i++){
            double u=(i+.5)*length/count;
            // Segment at the grade. Open joints expose the kerb underneath.
            const double width=length/count-.017;
            b.rect(solid,u,-.006,.082,width,.124,paint);
            const double a=u-.5*width,r=u+.5*width;
            solid.quad(b.pos(a,-.006,.15),b.pos(a,.151,.15),b.pos(r,.151,.15),b.pos(r,-.006,.15),paint);
            if(i%4==1)for(int k=0;k<4;k++)
                b.rect(solid,u+.047*k,-.011,.048+.024*std::sin(97*k+i),.037+.024*(k%3),.022,0xb6ad99);
        }
    };
    edge(-93.7,wharfPath::south(-93.7),0,51.1,loading);edge(52.8,wharfPath::south(52.8),0,51.1,loading);
    edge(50.8,wharfPath::north(wharfPath::platform),pi,28.1,bus);
    edge(-109.2,beachPath::north,0,19.9,loading);edge(69.9,beachPath::north,0,6.,loading);
    edge(116.,beachPath::south,pi,24.,bus);
    edge(-140.4,41.5,turn,18.,loading);edge(-140.4,85.4,turn,6.1,access);
    edge(5.6,87.6,turn,4.9,access);
    edge(-151.6,74.5,-turn,22.9,bus);edge(151.6,40.6,turn,13.9,loading);
    for(auto& station:wharfKiosks)paystation(station);
}
void cobra(V base,V axis){
    const V up(0,0,1);
    const V head=base+axis*2.7+up*7.776;
    hardware.pole(base+up*6.,base+up*7.143,.072,steel,7);
    hardware.pole(base+up*6.916,base+axis*.738+up*7.585,.065,steel,6);
    hardware.pole(base+axis*.738+up*7.585,head,.054,steel,6);
    hardware.pole(base+up*6.318,base+axis*1.848+up*7.697,.028,zinc,5);
    const double yaw=std::atan2(axis.y,axis.x);
    hardware.box(head,.862,.418,.136,0x666e70,yaw);
    hardware.box(head+up*.095-axis*.101,.563,.346,.076,zinc,yaw);
    lamps.box(head-up*.078+axis*.125,.524,.321,.039,0xffebcb,yaw);
}

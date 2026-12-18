// Street-facing additions on the survey shell. Each one replaces only
// the corresponding generic grid of sashes in Scene::massing. The decks,
// shop openings and hotel windows are approximations within those widths.
void hotelSash(const Elevation& b,double x,double d,double z,double w,double h,int seed){
    // Match the UV corner order in Wharf::massing for a Bay::rect,
    // where the second vertex is upper left rather than lower right.
    b.rect(panes,x,d,z,w,h,seed%4?0x485c62:0x324449);
    constexpr int bits[]={0,2,3,0,3,1};
    for(int k=0;k<6;k++)panes.data[panes.data.size()-6+k].rgb|=RGB(128+(seed%29)*4+bits[k])<<24;
}
void anchorLanding(){
    // DataSF 267. BH Properties' five-level garage at 500 Beach.
    // The 2026 relaunch changed the centre's name to Anchor's Landing.
    // Keep the Jones windows unbranded while tenant fit-outs change.
    const auto a=elevation(-159.53,49.885,-turn);
    constexpr RGB concrete=0xbebbb3,stucco=0xe1dcd1,slate=0x243239,shadow=0x171f24,
        warm=0x906447,bronze=0x01ab8052;
    constexpr double width=71.94,span=width/9.;
    a.box(0,.118,6.053,width,.247,12.086,concrete);
    a.box(0,.309,12.114,width+.38,.711,.296,slate);
    a.box(0,.198,3.65,width,.584,.467,slate);
    a.box(0,.203,.361,width,.532,.468,0x454443);
    for(int level=0;level<4;level++){
        const double z=4.33+level*2.55;
        a.box(0,.314,z,width,.59,.726,concrete);
        a.box(0,.312,z+.367,width+.044,.692,.066,stucco);
        a.rect(solid,0,.612,z-.289,width,.107,0x786e62);
        if(level==3)break;
        for(int j=-4;j<=4;j++){
            const double x=j*span;
            const int k=23+level*13+5*j;
            a.rect(solid,x,.251,z+1.23,span-.073,1.83,shadow);
            a.rect(solid,x,.256,z+1.662,span-.073,.442,0x3d3d38);
            a.rect(lamps,x+(j%2)*1.71,.278,z+1.806,1.44,.029,0xc9c9b2);
            a.rect(solid,x+2.7,.287,z+1.23,.36,1.72,0x2a312f);
            // Above the parapets only the roof, windshield and pillars
            // of the parked cars break the dark horizontal slots.
            for(int c=-1;c<=1;c++){
                if((k+7*c)%3==0)continue;
                const double mid=x+c*2.384+.13*std::cos(k+c);
                const double rise=(k+c)%2?.91:1.172;
                constexpr RGB paint[]={0x385567,0x948e83,0x372f2b,0x7e3533,0x92999b};
                auto crown=[&](double v,double r,double t,double y,RGB colour,Mesh& dest){
                    dest.quad(a.pos(mid-r,v,z+.397),a.pos(mid-t,v,z+y),
                        a.pos(mid+t,v,z+y),a.pos(mid+r,v,z+.397),colour);
                };
                crown(.316,.91,.644,rise,paint[(k+c)%5],solid);
                crown(.342,.79,.581,rise-.071,0x233038,panes);
            }
            a.rect(solid,x,.579,z+.774,span,.049,0x4c4d47);
            for(int c=-1;c<=1;c++)a.rect(solid,x+c*1.965,.583,z+.594,.039,.401,slate);
        }
    }
    for(int i=0;i<=9;i++){
        const double x=(i-4.5)*span;
        a.box(x,.49,6.264,.528,.696,12.173,stucco);
        a.box(x,.61,1.685,.692,.617,3.177,slate);
        a.box(x,.74,3.288,.803,.584,.174,bronze);
        if(i==9)break;
        const double mid=x+.5*span;
        if(i==2 || i==5){
            a.rect(solid,mid,.27,1.835,span-.48,3.261,slate);
            for(int l=0;l<24;l++)a.rect(solid,mid,.298,.398+l*.117,span-.62,.087,0x48504e);
            for(int n:{-1,1})a.box(mid+n*3.12,.46,1.777,.102,.345,3.122,0x4b585a);
            a.rect(solid,mid-2.15,.363,1.686,.536,.497,0xd5cfc2);
            a.lettering(solid,"NO",mid-2.15,.379,1.781,.421,.101,0xa12720);
            a.lettering(solid,"PARKING",mid-2.15,.379,1.603,.463,.078,0xa12720);
            continue;
        }
        for(int j=-2;j<=2;j++){
            const double u=mid+j*1.479;
            a.rect(panes,u,.292,1.943,1.462,2.889,(i+j)%3?0x2c3b41:0x4e534d);
            a.box(u-.727,.338,1.937,.057,.153,2.979,slate);
            a.rect(solid,u,.408,2.724,1.475,.075,slate);
            if(j==0){
                a.rect(solid,u,.416,1.425,.07,2.543,slate);
                for(int n:{-1,1})a.box(u+n*.113,.472,1.263,.031,.06,.517,bronze);
            }else{
                a.rect(solid,u,.334,.866,1.413,.612,0x35505a);
                a.rect(solid,u,.351,1.187,1.413,.031,bronze);
            }
        }
        a.box(mid,.694,3.089,span-.658,1.134,.197,warm);
        a.box(mid,1.255,3.103,span-.621,.094,.241,slate);
        for(int sign:{-1,1})hardware.pole(a.pos(mid+sign*2.92,.484,3.881),a.pos(mid+sign*2.92,1.197,3.131),.023,slate,4);
    }
    // Perpendicular blades visible from each approach. No copied logos.
    for(double u:{-20.04,19.98}){
        auto c=a.pos(u,1.497,0.);
        for(int sign:{-1,1}){
            auto blade=elevation(c.x,c.y,sign>0?0.:pi);
            if(sign==1)blade.box(0,0,5.948,1.393,.22,4.153,slate);
            blade.rect(solid,0,.128,5.965,1.31,4.066,bronze);
            blade.rect(solid,0,.137,5.965,1.261,4.014,0x20465d);
            blade.lettering(lamps,"P",0,.155,7.108,1.057,1.038,0xfef4dd);
            blade.rect(solid,0,.143,6.437,.883,.024,0xe1c888);
            for(int k=0;k<7;k++)print::text(printLayer,blade.pos(0,.15,6.153-k*.297),blade.axis,std::string_view("PARKING").substr(k,1),.308,.205,0xfff6d1,false,print::Sans);
        }
        for(double z:{4.367,7.597})a.box(u,.623,z,.142,.79,.154,slate);
    }
    a.box(0,.623,3.796,18.88,.193,.924,slate);
    print::text(printLayer,a.pos(0,.737,3.786),a.axis,"ANCHOR'S LANDING",16.43,.65,0xf7e7ce,false,print::Serif,.165);
}
void altonFront(){
    // The two Beach St survey footprints 738 and 661 have a step in
    // height and a setback at the seam. Keep the Denny's projecting
    // blade clear of the hotel windows. Lobby access is around on Jones.
    constexpr RGB ivory=0xe1dcd1,render=0xbebbb3,ink=0x293233,brass=0x01be965e;
    for(int i=0;i<2;i++){
        const auto b=i?elevation(-75.52,113.47,pi):elevation(-116.955,111.82,pi);
        const double w=i?42.04:41.61,h=i?12.14:13.59,start=i?3.681:4.201;
        const double step=(h-start)/3.;
        b.box(0,.009,.5*(h+start),w,.236,h-start,ivory);
        b.box(0,.142,h-.36,w,.365,.558,render);
        b.box(0,.215,h,w+.187,.531,.171,ink);
        b.box(0,.153,start+.132,w,.42,.263,ink);
        for(int j=0;j<11;j++){
            const double x=(j-5)*w/11.;
            if(j%3==0)b.box(x-w/22.,.13,.5*(h+start),.198,.309,h-start,render);
            for(int f=0;f<3;f++){
                const double z=start+step*(f+.487);
                const int seed=19*i+11*f+7*j;
                constexpr double wide=2.663;
                // Applied window lining, deep aluminium return and cast sill.
                b.rect(solid,x,.161,z,wide+.107,step*.689,ink);
                for(int s:{-1,1}){
                    const double edge=x+s*(wide*.5+.052);
                    b.box(edge,.191,z,.109,.183,step*.707,ink);
                    b.rect(solid,edge-.017,.293,z,.017,step*.692,0x697474);
                    b.rect(solid,edge,.138,z-step*.418,.068,step*.115,0xccc4b8);
                }
                b.box(x,.181,z+step*.336,wide+.182,.204,.097,ink);
                if(seed%4==0){
                    b.box(x,.143,z-step*.443,1.107,.105,.242,render);
                    for(int k=-2;k<=2;k++)b.rect(solid,x,.209,z-step*.443+.033*k,.978,.017,0x60645f);
                }
                hotelSash(b,x,.193,z,wide,step*.647,seed);
                b.box(x+((i+j)%2?.597:-.597),.213,z,.081,.107,step*.675,ink);
                b.rect(solid,x,.221,z-.161*step,wide,.059,ink);
                b.box(x,.159,z-.353*step,wide+.228,.344,.112,render);
            }
        }
        const double mid=i?0.:-11.8;
        const int count=i?19:8;
        auto g=i?elevation(-75.52,113.58,pi):elevation(-117.16,113.856,pi);
        const double pitch=(i?42.:18.32)/count;
        beachClerestory(g,mid,pitch,count,start,i==1);
    }
    // A projecting electric sign was signed off Sep 2021, permit
    // 202008312992. Dimension, lettering and station are interpretations.
    const auto b=elevation(-103.12,110.608,turn);
    for(double z:{5.127,10.62})b.box(1.23,0,z,.999,.188,.192,ink);
    b.box(0.,0.,7.962,1.714,.42,7.317,ink);
    for(int s:{-1,1}){
        auto face=elevation(-103.12,110.608,turn*s);
        face.rect(solid,0,.221,7.962,1.603,7.178,brass);
        face.rect(solid,0,.232,7.962,1.554,7.11,0x233535);
        print::text(printLayer,face.pos(0,.257,10.86),face.axis,"KIMPTON",1.298,.207,0xffe6b9,true,print::Sans,.094);
        for(int k=0;k<5;k++)print::text(printLayer,face.pos(0,.257,9.896-1.085*k),face.axis,
           std::string_view("ALTON").substr(k,1),1.277,.903,0xffedc9,true,print::Serif);
        face.rect(solid,0,.245,5.15,.996,.022,brass);
        face.lettering(solid,"HOTEL",0,.254,4.847,1.093,.188,0xf2e3c9);
    }
}
void beachArcade(){
    // The sawtooth footprint of 7083 has six projecting concrete bays.
    // Suites 442 and 448 appear on a leasing sheet. Papered windows
    // convey uncertainty without assigning fictitious businesses.
    const auto b=elevation(-58.615,94.492,0.);
    constexpr RGB frame=0x303638,concrete=0xbebbb3,cap=0xe1dcd1;
    constexpr double width=33.02,pitch=5.61;
    b.box(0,.035,5.853,width,.131,3.728,concrete);
    b.box(0,.123,7.751,width+.226,.443,.231,cap);
    b.box(0,.135,7.516,width+.076,.347,.126,0x65615a);
    b.box(0,.197,4.086,width+.147,.411,.173,cap);
    for(int j=0;j<6;j++){
        const double x=(j-2.5)*pitch;
        b.box(x,.124,5.91,4.261,.119,2.474,frame);
        for(int l=-1;l<=1;l++){
            hotelSash(b,x+l*1.414,.193,5.916,1.337,2.337,19*j+5*l+7);
            b.rect(solid,x+l*1.414,.212,6.591,1.373,.059,frame);
        }
        b.box(x,.208,4.614,4.436,.381,.165,cap);
        if(j==0)continue;
        b.box(x-2.811,.107,5.953,.373,.411,3.618,cap);
    }
    const char* addresses[]={"448","","442",""};
    for(int j=0;j<4;j++){
        double x=(j-2.5)*pitch;
        b.box(x,.102,1.854,5.267,.128,3.449,frame);
        b.box(x,.114,.331,5.266,.421,.379,0x4f504d);
        b.box(x,.276,3.616,5.328,.446,.674,j%2?0x574b3d:0x3c494d);
        b.box(x,.317,3.97,5.441,.533,.058,0x718082);
        b.box(x,.36,3.284,5.379,.419,.106,0x252929);
        for(int k=-1;k<=1;k++){
            const double u=x+1.701*k;
            const bool door=k==(j%2?-1:1);
            b.rect(panes,u,.182,1.817,1.656,2.813,0x304651);
            b.rect(solid,u,.214,2.764,1.692,.069,frame);
            if(door){
                b.box(u,.25,.358,1.652,.149,.342,frame);
                b.rect(solid,u,.21,1.634,.069,2.187,frame);
                for(int s:{-1,1})b.box(u+s*.129,.289,1.42,.035,.068,.402,0x01a79379);
                b.lettering(solid,addresses[j],u,.227,2.985,.616,.173,0xffefd9);
            }else if(j!=3){
                for(int p=-1;p<=1;p++){
                    const double column=u+p*.534,h=1.97+.082*std::cos(8.5*column);
                    const RGB paper[]={0xab926f,0x998766,0xa18f74,0x968462};
                    b.rect(solid,column,.201,.501+.5*h,.526,h,paper[(j+k+p+2)%4]);
                    b.rect(solid,column,.211,.473+h,.151,.033,0xdad1b7);
                }
                b.rect(glass,u,.232,1.616,1.634,2.202,0x779599);
            }
        }
        if(!j || j==2){
            b.box(x,.296,1.684,1.341,.027,.894,cap);
            b.rect(solid,x,.319,1.913,1.291,.381,0x8c351f);
            b.lettering(solid,"FOR LEASE",x,.331,1.913,1.148,.156,0xf1e5ce);
            b.lettering(solid,"RETAIL",x,.331,1.497,1.071,.193,0x34363a);
            b.lettering(solid,"BEACH STREET",x,.331,1.342,.943,.063,0x545455);
            shopLight(b,x,.454,4.087);
        }
    }
    // 430 and 452 Beach parking sign inventory, permit 202202178189.
    auto sign=elevation(-78.19,94.1,0.);
    for(double u:{-.472,.472})hardware.pole(sign.pos(u,0,.137),sign.pos(u,0,5.768),.088,steel,7);
    sign.box(0,0,4.936,3.265,.227,2.879,0x243342);
    for(int s:{-1,1}){
        auto face=elevation(-78.19,94.1,s>0?0.:pi);
        face.rect(solid,0,.126,4.936,3.155,2.752,0xe8dfc5);
        face.rect(solid,0,.145,5.327,3.078,1.868,0x183e68);
        face.lettering(lamps,"PUBLIC",0,.163,5.708,2.692,.476,0xfff0cf);
        face.lettering(lamps,"PARKING",0,.163,4.961,2.877,.572,0xfff0cf);
        face.lettering(solid,"450 BEACH",0,.161,3.964,2.785,.358,0x872b1b);
    }
}

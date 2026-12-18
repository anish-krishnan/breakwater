// BCV's Zephyr Walk rehabilitation wrapped the low retail structures in
// coloured shipping containers, with native grasses in hollowed-out units.
// USGS returns set the 4.5 m roof, 6 m pitch on the upright boxes, and the
// inset hotel wings. The exact container colours and lettering are inferred.
void zephyrCrate(const Elevation& b,double x,RGB finish,bool upright,double w=2.403){
    const double top=upright?8.663:5.671;
    constexpr double bottom=4.116;
    const double h=top-bottom,mid=(top+bottom)*.5;
    b.box(x,-.633,mid,w,1.916,h,finish);
    b.box(x,.353,mid,w-.153,.089,h-.206,finish);
    for(double s:{-1.,1.}){
        b.box(x+s*(w*.5-.051),.394,mid,.103,.208,h,finish);
        b.box(x,.388,mid+s*(h*.5-.059),w,.204,.116,finish);
        for(int sign:{-1,1}){
            const double u=x+s*(w*.5-.095),z=mid+sign*(h*.5-.089);
            b.rect(solid,u,.503,z,.171,.146,0x626565);
            b.rect(solid,u,.511,z,.087,.052,0x26292c);
        }
    }
    // Folded corrugations are profiled only on the street face.
    const int n=upright?15:int(w/.221);
    for(int j=0;j<n;j++){
        const double pitch=upright?(h-.332)/n:(w-.313)/n;
        auto p=[&](double a,double t,double v){
            return upright?b.pos(x+(w-.234)*t,.394+v,bottom+.166+(a+j)*pitch):
                   b.pos(x-w*.5+.156+(a+j)*pitch,.394+v,mid+t*(h-.26));
        };
        auto lip=[&](double a,double d,double e,double f){
            auto l=p(a,-.5,d),r=p(e,-.5,f),t=p(e,.5,f),u=p(a,.5,d);
            if(upright)solid.quad(l,r,t,u,finish);else solid.quad(l,u,t,r,finish);
        };
        lip(0,0,.18,.053);lip(.18,.053,.667,.053);lip(.667,.053,.816,0);
    }
    if(upright)return;
    b.box(x,-.132,top-.016,w-.16,.92,.074,0x4a4740);
    constexpr RGB blade[]={0x606635,0x747344,0x8e8b4e,0x838044,0x55592a};
    for(int j=0;j<int(w*13.);j++){
        const double u=x-.5*w+.139+.073*j;
        const V root=b.pos(u,.203+.073*std::cos(7.3*u),top-.012);
        V tip=root+V(.101*std::sin(17.33*u),.186*std::sin(u*10.),.21+.083*std::sin(u*4.71)+.151*std::cos(u*7.1));
        const V spread=b.axis*.052;
        solid.tri(root-spread,tip,root+spread,blade[(j+1)%5]);
        solid.tri(root,tip+spread*2.31,root+spread*1.49,blade[(3*j)%5]);
    }
}
void zephyrHotel(){
    // Mass 90 combines one-storey retail and a taller hotel. The hotel
    // sits behind the parapet for most of Mason, turning out to Beach.
    // The unplayable eastern half simplifies to the surveyed envelope.
    constexpr RGB lightStone=0xe1dcd1,steelBlue=0x2e4350,border=0x394447;
    solid.box({217.475,18.792,2.194},124.79,20.197,4.388,lightStone);
    solid.box({160.564,52.812,2.18},10.93,47.855,4.36,lightStone);
    solid.box({188.673,52.837,6.209},21.367,47.728,12.418,lightStone);
    solid.box({218.88,84.405,6.166},121.681,15.54,12.332,lightStone);
    solid.box({270.998,52.786,6.112},18.00,47.62,12.224,lightStone);
    solid.box({156.643,83.472,6.674},3.152,5.71,13.348,0xbebbb3);
    solid.box({156.64,83.469,13.433},3.299,5.889,.199,border);
    auto wing=[&](const Elevation& b,int n,double w,bool beachFace){
        double pitch=w/n;
        b.box(0,.045,12.412,w+.021,.423,.284,lightStone);
        b.box(0,.18,12.149,w,.125,.081,border);
        b.box(0,.093,3.854,w,.357,.249,steelBlue);
        for(int j=0;j<n;j++){
            const double u=(j-(n-1)*.5)*pitch;
            if(j%5==0)b.box(u-pitch*.5,.064,8.1,.161,.213,8.27,0xbebbb3);
            for(int i=0;i<3;i++){
                const double z=5.28+2.762*i;
                b.rect(solid,u,.051,z,pitch*.699,1.781,steelBlue);
                hotelSash(b,u,.076,z,pitch*.662,1.641,17*i+11*j);
                b.rect(solid,u-.371,.094,z,.086,1.721,border);
                b.rect(solid,u,.096,z-.628,pitch*.664,.068,border);
                if(j<13)b.box(u,.146,z-.934,pitch*.735,.278,.115,0xbebbb3);
            }
            if(!beachFace || j<4)continue;
            b.rect(panes,u,.073,1.894,pitch-.191,3.397,0x2d3e45);
            b.rect(solid,u,.098,1.817,.087,3.518,border);
            b.rect(solid,u,.119,2.908,pitch-.125,.092,border);
        }
    };
    wing(elevation(177.94,52.831,turn),12,47.68,false);
    wing(elevation(188.662,28.926,pi),6,21.369,false);
    wing(elevation(218.88,92.257,0.),30,121.68,true);
    wing(elevation(158.011,84.372,turn),4,15.474,false);
    wing(elevation(270.991,28.936,pi),5,17.98,false);
    auto bike=elevation(166.197,92.367,0.);
    bike.box(0,.023,1.901,16.128,.165,3.682,border);
    for(int j=-4;j<=4;j++){
        double x=j*1.761;
        bike.rect(panes,x,.137,1.812,1.716,3.186,0x28434a);
        bike.box(x-.856,.157,1.813,.065,.133,3.295,steelBlue);
        bike.rect(solid,x,.166,.784,1.699,1.038,0x2f697b);
    }
    bike.box(0,.36,3.601,16.041,.972,.792,0x22596b);
    bike.lettering(lamps,"BIKE & ROLL",0,.883,3.628,11.392,.498,0xffefc8);
    // The hotel lists its entrance on Beach, beyond this corner.
    const auto hotel=elevation(216.149,92.361,0.);
    hotel.box(0,1.531,3.939,26.03,3.248,1.069,steelBlue);
    hotel.lettering(lamps,"HOTEL ZEPHYR",0,3.191,3.918,21.147,.768,0xf2ede3);
}
void zephyrWalk(){
    zephyrHotel();
    constexpr RGB coral=0xb74b2c,ocean=0x326371,midnight=0x24363b,oxide=0x9a3b25,
        yellow=0xc79342,tan=0xd2b68b;
    const auto west=elevation(154.867,0.,turn);
    auto board=[&](const Elevation& b,double u,double width){
        b.box(u,-.126,4.434,width,.618,.976,0x414b49);
        b.box(u,-.101,4.965,width+.082,.717,.137,0x939183);
        b.box(u,.256,4.041,width+.099,.403,.132,midnight);
    };
    board(west,42.572,68.132);
    for(int j=0;j<4;j++)zephyrCrate(west,11.776+5.991*j,j%2?ocean:coral,true);
    for(int j=0;j<3;j++)zephyrCrate(west,14.783+5.991*j,j==0?yellow:midnight,false,3.284);
    zephyrCrate(west,35.45,oxide,false,7.485);
    zephyrCrate(west,45.493,ocean,false,8.703);
    zephyrCrate(west,56.092,yellow,false,10.302);
    // The old draft incorrectly added a hotel entrance along Mason,
    // including pillars across the pedestrian route. This section backs
    // the retail tenants' service area on the leasing plan.
    auto service=elevation(154.847,69.321,turn);
    service.box(0,-.017,2.056,14.855,.334,3.999,tan);
    service.box(0,.035,.384,14.907,.318,.475,midnight);
    for(int i=0;i<3;i++){
        const double x=i*4.365-4.312;
        service.box(x,.137,1.829,3.979,.177,3.324,midnight);
        service.box(x,.193,1.711,3.726,.121,3.042,0x4a5551);
        if(!i){
            service.rect(solid,x,.273,1.681,.062,2.954,midnight);
            service.box(x+.183,.314,1.33,.044,.068,.471,0x01acac9d);
            service.rect(solid,x-.584,.292,1.972,.588,.33,0xd4cec1);
            service.lettering(solid,"SERVICE",x-.584,.312,1.977,.509,.083,0x9f4121);
        }else for(int k=0;k<25;k++)service.rect(solid,x,.267,.282+k*.119,3.712,.041,0x2e3738);
        service.box(x,.226,3.726,.57,.215,.186,midnight);
        service.rect(lamps,x,.346,3.711,.455,.094,0xffdcac);
    }
    auto jeff=elevation(0.,8.523,pi);
    board(jeff,-217.317,124.817);
    const RGB palette[]={ocean,coral,oxide,yellow,midnight};
    for(int j=0;j<19;j++){
        const double x=163.52+j*6.047;
        zephyrCrate(jeff,-x,palette[(j*3)%5],true);
        if(j<8)zephyrCrate(jeff,-x-3.036,palette[(j*2+2)%5],false,3.196);
    }
    // Names from SF's register and Big Bus' current office directions.
    // The run continues east as a simplified retail backdrop.
    struct Brand{const char* word;double x,w;RGB color;};
    const Brand tenants[]={
        {"BIG BUS TOURS",162.472,14.907,0x6b2b24},{"PHONE REPAIR",173.58,7.21,midnight},
        {"A PIECE OF THE CITY",181.363,8.252,0x304f6b},{"FAIRY TALES",189.991,8.913,0x6c3949},
        {"MADE IN SAN FRANCISCO",199.48,9.971,ocean},{"THE BAKED BEAR",209.44,9.873,0x357188},
        {"SOCIALITE",221.767,14.612,oxide},{"LIDS",233.468,8.734,0x263f53},
        {"GIFTS",243.113,10.511,coral},{"SWEET HEAVEN",253.936,11.054,0x845166},
        {"CVS",269.855,20.603,0x953a35}};
    int index=0;
    for(const auto& t:tenants){
        auto b=elevation(t.x,8.578,pi);
        b.box(0,-.086,2.01,t.w,.289,3.911,midnight);
        b.box(0,.126,3.477,t.w,.352,.918,t.color);
        b.lettering(solid,t.word,0,.318,3.493,t.w-.71,.477,0xffedd1);
        int n=std::max(3,int(t.w/1.91));
        for(int k=0;k<n;k++){
            auto u=(k-(n-1)*.5)*t.w/n;
            b.rect(panes,u,.098,1.676,t.w/n-.093,2.507,0x364851);
            b.rect(solid,u,.141,.73,t.w/n-.098,.562,t.color);
            b.rect(solid,u,.127,2.571,t.w/n-.089,.063,midnight);
            if(k==n/2){
                b.rect(solid,u,.153,1.413,.094,2.211,midnight);
                b.rect(solid,u+.108,.168,1.263,.039,.54,0x01cbad77);
            }
        }
        if(index<3)for(int k:{-1,1})shopLight(b,k*t.w*.308,.184,3.989);
        ++index;
    }
}

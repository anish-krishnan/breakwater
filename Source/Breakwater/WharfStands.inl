// Corner of Jefferson and Taylor. The two kitchen passes stay centred
// on the vendors. Three different signs and awnings share the frontage.
void crabDevice(const Elevation& b,double u,double v,double h,double size,RGB paint){
    const auto p=[&](double x,double y){return b.pos(u+x*size,v,h+y*size);};
    auto line=[&](double x,double y,double dx,double dy,double weight){
        const V a=p(x,y),d=p(dx,dy),e=b.face.cross(d-a).unit()*(size*weight*.5);
        solid.quad(a-e,d-e,d+e,a+e,paint);
    };
    auto oval=[&](double x,double y,double w,double r){
        auto pt=[&](double a){return p(x+w*std::cos(a),y+r*std::sin(a));};
        for(int i=0;i<22;i++)solid.tri(p(x,y),pt((i+1)*pi/11),pt(i*pi/11),paint);
    };
    oval(0,-.071,.555,.353);
    for(int s:{-1,1}){
        for(int j=0;j<4;++j){
            double a=s*(.858-.076*j),t=.04-j*.191;
            line(.36*s,-.024-.083*j,a,t,.071);
            line(a,t,a+.08*s,t-.191,.048);
        }
        line(.368*s,.008,.796*s,.342,.124);
        oval(.784*s,.445,.175,.163);
        solid.tri(p(.613*s,.399),p(.421*s,.696),p(.808*s,.53),paint);
        solid.tri(p(.86*s,.411),p(.723*s,.817),p(.951*s,.498),paint);
        oval(.223*s,.346,.081,.091);
    }
    const auto arc=[&](int i,double r){double a=i*pi/24.;return p(r*std::cos(a),r*std::sin(a));};
    for(int i=0;i<48;++i)solid.quad(arc(i,1.112),arc(i+1,1.112),arc(i+1,1.061),arc(i,1.061),paint);
}
// Rolled rim, enamel reflector and porcelain socket over the market signs.
// A recessed globe leaves the edge of the reflector visible from below.
void marketLamp(const Elevation& bay,double u,double depth,double h){
    constexpr RGB enamel=0x68363732,edge=0x557b7667,inside=0xb3d5cdb6;
    const auto base=bay.pos(u,depth,h),neck=bay.pos(u,depth+.626,h+.092);
    const V down=V(0,0,-1)*.94868-bay.face*.31623;
    craft::turn(hardware,base,bay.face,12,{{-.014,.092,enamel},{.021,.092,edge},
                {.034,.077,enamel},{.042,.04,edge},{.081,.031,enamel},{.081,0}});
    craft::bend(hardware,base+bay.face*.073,bay.pos(u,depth+.22,h+.021),
                neck-down*.353,neck,.021,enamel,10,7);
    craft::turn(hardware,neck,down,16,{{-.015,.032,enamel},{.033,.04,edge},
                {.047,.039,enamel},{.052,.062,enamel},{.088,.089,enamel},
                {.125,.153,edge},{.142,.156,enamel},{.149,.142,inside},
                {.121,.117,inside},{.089,.076,inside},{.083,0}});
    craft::turn(lamps,neck,down,12,{{.081,.036,0xffdb97},{.113,.054,0xffdfac},
                {.141,.047,0xffe6be},{.167,.031,0xffdea3},{.175,0}});
}
void fishStandRoof(const Elevation& b){
    // The white return with pressed-metal caps is visible on both streets.
    constexpr RGB cream=0xf4efda,ink=0x12467d,flashing=0x6b818784;
    const double corner=-7.25;
    const auto front=elevation(-7.25,-9.25,0.);
    auto guardinos=[&](const Elevation& side,double start,double end){
        double u=(start+end)*.5,w=end-start;
        side.box(u,.177,5.679,w,.41,1.264,0x717672);
        side.rect(solid,u,.395,5.679,w-.087,1.132,cream);
        for(int k:{-1,1})side.box(u,.251,5.679+.604*k,w+.059,.48,.055,flashing);
        for(int j=1;j<14;j++){
            double x=start+w*j/14.;
            side.rect(solid,x,.399,5.679,.009,1.127,0xcac9ba);
            for(int s:{-1,1})side.rect(solid,x,.403,5.679+s*.524,.021,.018,0x676861);
        }
        // Narrow slab forms. The two faces have different widths.
        print::relief(printLayer,side.pos(u,.412,5.684),side.axis,"GUARDINO'S",w-.73,.951,ink,false,print::Slab,.089,.039,&solid);
        for(double f:{.23,.76})marketLamp(side,start+w*f,.397,6.301);
    };
    guardinos(b,corner-.411,-2.481);
    guardinos(front,-9.96,.395);
    // Half hip. Each course has its own head lap and broken shingle joints.
    const auto eave=[&](const Elevation& side,double x0,double x1,int s){
        auto at=[&](double t,double k,double dz){
            double d=1.573-1.47*t;
            return side.pos(x0+(s==1?-d:0)+(x1-x0+d)*k,d,4.039+1.174*t+dz);
        };
        flora::Random rng(27081+s);
        for(int j=0;j<11;j++){
            double t=j/11.,next=(j+1)/11.;
            int n=int((x1-x0)*2.77);
            for(int k=0;k<n;++k){
                double l=double(k)/n,r=double(k+1)/n;
                RGB shade=flora::tint(j<3?0x565350:0x615951,.9+.19*rng.next());
                solid.quad(at(t,l,.018),at(next,l,0),at(next,r,0),at(t,r,.018),shade);
                solid.quad(at(t,l,0),at(t,l,.018),at(t,r,.018),at(t,r,0),0x302d29);
            }
        }
        auto a=at(0,0,0),d=at(0,1,0);
        hardware.pole(a,d,.071,0x7584817b,8);
        solid.quad(a-V(0,0,.19),a,d,d-V(0,0,.19),0xe1ded0);
        solid.quad(at(0,0,-.19),at(0,1,-.19),at(1,1,-1.364),at(1,0,-1.364),0xbab7a8);
        const double edge=s>0?1.:0.;
        solid.tri(at(0,edge,-.19),at(1,edge,0),at(1,edge,-1.364),0xa39785);
    };
    eave(b,corner,-2.437,1);
    eave(front,-9.954,0,-1);
    hardware.pole(b.pos(corner-1.573,1.573,4.074),b.pos(corner-.103,.103,5.213),.06,0x6a6765,8);

    // Folded canvas awnings. A separate drop hangs off the roller. Each
    // sign sits on a flat seam band to avoid text swimming through folds.
    const auto tent=[&](double l,double r,double reach,double top,RGB color){
        const double w=r-l,mid=(r+l)*.5;
        const int n=int(w/.28);
        auto p=[&](double k,double t){
            return b.pos(l+w*k/n,.088+t*(reach-.088),top-.443*t-(.039+.019*std::sin(k*1.609))*std::sin(t*pi));
        };
        for(int k=0;k<n;k++){
            RGB shade=flora::tint(color,k%4==1?.926:k%7==0?1.019:1.);
            for(int i=0;i<5;i++){
                double t=i*.2;
                solid.quad(p(k,t),p(k+1,t),p(k+1,t+.2),p(k,t+.2),0xe0000000|shade);
            }
            if(k%4==0)hardware.pole(p(k,0),p(k,.5),.009,0xe0000000|shade,4);
        }
        for(int edge:{0,n}){
            solid.tri(p(edge,0),p(edge,1),b.pos(edge?r:l,.088,top-.94),0xe0000000|color);
            hardware.pole(b.pos(edge?r:l,.09,2.812),p(edge,1),.024,flashing,6);
        }
        b.box(mid,reach-.056,top-.697,w,.112,.514,0xe0000000|color);
        b.rect(solid,mid,reach+.004,top-.921,w,.019,flora::tint(color,1.41));
        hardware.pole(b.pos(l,reach,top-.994),b.pos(r,reach,top-.994),.049,0x56848b8c,10);
        // Puckering is strongest along the free lower edge. Keep the
        // painted line outside every crest even at an oblique viewing angle.
        auto hem=[&](int k,double t){
            double x=l+.008+(w-.016)*k/(n*4.);
            double fold=std::sin(k*1.534+l)+.41*std::cos(k*.487);
            return b.pos(x,reach+.0056*fold*t*t,
                         top-.991-(.312+.007*fold+.011*std::sin(pi*k/(4*n)))*t);
        };
        for(int k=0;k<4*n;k++){
            const auto a=hem(k,0),d=hem(k+1,0),c=hem(k+1,1),e=hem(k,1);
            const RGB yarn=flora::tint(color,k%15==0?1.04:1.14);
            solid.quad(a,d,c,e,0xe0000000|yarn);
            const V bias=b.face*.0015;
            solid.quad(hem(k,.967)+bias,hem(k+1,.967)+bias,c+bias,e+bias,flora::tint(yarn,1.29));
        }
        for(int j:{-1,1}){
            const V pin=b.pos(mid+j*w*.5,reach,top-.994);
            craft::turn(hardware,pin,b.axis*j,12,{{-.008,.056,flashing},{.009,.056,flashing},
                      {.014,.047,0x66515351},{.014,0}});
        }
    };
    tent(-7.22,-2.472,1.511,3.78,0x802236);
    tent(-2.445,.022,1.713,3.839,0x164231);
    tent(.052,7.245,1.807,3.927,0x153e76);
    auto type=[&](double u,double d,double h,const char* word,double w,double cap,print::Face face,double spacing=.029,RGB col=0xfff7e3){
        print::text(printLayer,b.pos(u,d,h),b.axis,word,w,cap,col,false,face,spacing);
    };
    type(-4.877,1.521,3.094,"GUARDINO'S",3.617,.346,print::Slab,.118);
    type(-4.87,1.521,2.625,"Since 1908",2.652,.205,print::Italic);
    // Number 2. Green rim, red crab roundel, mixed-case serif in two sizes.
    b.box(-1.219,.272,4.943,2.516,.456,.952,0x194326);
    b.rect(solid,-1.224,.51,4.942,2.421,.849,cream);
    crabDevice(b,-2.074,.518,4.922,.276,0xad3822);
    type(-1.474,.523,5.229,"The",.41,.118,print::Book,.018,0x24392a);
    type(-.864,.523,4.973,"Crab Station",1.693,.273,print::Book,.008,0x182c1c);
    type(-.706,.523,4.687,"Fisherman's Wharf",1.287,.111,print::Book,.023,0x193426);
    type(-1.204,1.725,3.145,"The Crab Station",2.202,.219,print::Book);
    type(-1.204,1.725,2.685,"Seafood Cocktails",2.064,.142,print::Book);
    // Number 3. Indigo capitals, rising script, red keyline and matching
    // name painted again below in mixed case on blue fabric.
    const V z(0,0,1);
    constexpr RGB red=0x7c2525,indigo=0x18245c;
    b.box(3.651,.358,5.111,6.822,.329,.867,red);
    b.rect(solid,3.651,.529,5.109,6.735,.778,0xf2e4b5);
    for(int s:{-1,1})b.box(3.651,.379,5.111+.422*s,6.897,.383,.034,0x69463c);
    print::relief(printLayer,b.pos(1.65,.539,5.124),b.axis,"SABELLA",2.492,.51,indigo,false,print::Roman,.003,.019,&solid);
    print::relief(printLayer,b.pos(4.805,.539,5.124),b.axis,"LA TORRE",2.817,.51,indigo,false,print::Roman,.003,.019,&solid);
    print::text(printLayer,b.pos(3.128,.547,5.102),b.axis*.718+z*.696,"and",.614,.19,0x291c17,false,print::Script,0.,z*.718-b.axis*.696);
    crabDevice(b,6.586,.553,5.123,.26,red);
    for(int i:{-1,1})marketLamp(b,3.619+2.147*i,.528,4.544);
    type(.516,1.818,3.291,"No. 3",.481,.092,print::Book);
    type(.706,1.818,3.155,"Fisherman's Wharf",1.111,.083,print::Book);
    type(3.652,1.818,3.231,"Sabella & LaTorre",4.452,.307,print::Slab,.007);
    type(6.655,1.818,3.181,"Since 1927",.913,.096,print::Slab);
    type(2.607,1.818,2.767,"ORIGINAL FISHERMAN'S WHARF RESTAURANT",4.76,.129,print::Roman,.035);
    type(6.112,1.818,2.767,"\"If It Swims We Have It\"",1.959,.143,print::Narrow);
}

// Separate casework, printing and price columns at each pass. Baselines
// and dot leaders follow the measured width of each dish name.
void kitchenCard(const Elevation& b,double u,int index,int j){
    const bool restaurant=index>0,crabStation=!restaurant&&j>0;
    const RGB paper=restaurant?0x12366b:crabStation?0xf4e1a4:0xf9eee2;
    const RGB title=restaurant?0xffdd91:crabStation?0x8b2121:0xb31c1c;
    const RGB ink=restaurant?0xfff9e7:crabStation?0x254535:0x25232a;
    const RGB edge=restaurant?0xccac66:crabStation?0x173d2c:0x215274;
    const int panel=restaurant?(j>0?3:2):crabStation?1:0;
    constexpr double center=2.196;
    b.box(u,.249,center,1.201,.114,.927,0x50636869);
    b.rect(solid,u,.313,center,1.163,.881,paper);
    for(int s:{-1,1}){
        b.box(u+s*.585,.314,center,.027,.029,.911,0x49818a8d);
        b.box(u,.314,center+s*.446,1.157,.029,.021,0x449fa7a9);
        b.rect(solid,u+s*.556,.321,center,.006,.826,edge);
        b.rect(solid,u,.321,center+s*.41,1.11,.005,edge);
        for(int t:{-1,1})hardware.pole(b.pos(u+s*.536,.316,center+t*.391),b.pos(u+s*.536,.331,center+t*.391),.008,0x4854595b,6);
    }
    const char* head[]={"GUARDINO'S","Crab Station","Clam Chowder","Appetizers"};
    print::text(printLayer,b.pos(u,.331,2.489),b.axis,head[panel],1.008,.119,title,false,
                restaurant?print::Italic:crabStation?print::Book:print::Slab,.015);
    b.rect(solid,u,.327,2.384,1.02,.008,edge);
    const char* dishes[][4]={{"CRAB SANDWICH","LOBSTER ROLL","FRESH CRAB","SHRIMP COCKTAIL"},
                             {"Clam Chowder","Fried Calamari","Crab Cocktail","Dungeness Crab"},
                             {"Cup","Bowl","Sourdough Bowl","Crab Cakes"},
                             {"Calamari","Fried Shrimp","Mussels & Clams","Oysters Rockefeller"}};
    const char* amount[][4]={{"EA","EA","MKT","CUP"},{"BOWL","SIDE","CUP","MKT"},{"10","13","15","MP"},{"22","26","25","26"}};
    const print::Face font=restaurant?print::Book:crabStation?print::Slab:print::Gothic;
    for(int k=0;k<4;++k){
        double h=2.299-.119*k;
        if(panel==2 && k==3)b.rect(solid,u,.325,h+.058,.982,.004,edge);
        const char* name=dishes[panel][k];
        double cap=restaurant?.054:.063;
        double width=std::min(.792,cap*print::measure(name,font,.019));
        print::text(printLayer,b.pos(u-.494+.5*width,.332,h),b.axis,name,width,cap,ink,false,font,.019);
        for(double x=.313;x>width-.466;x-=.032)b.rect(solid,u+x,.326,h-.017,.009,.007,edge);
        print::text(printLayer,b.pos(u+.424,.333,h),b.axis,amount[panel][k],.144,.069,title,false,
                    restaurant?print::Number:print::Narrow,.045);
    }
    b.rect(solid,u,.324,1.865,1.022,.006,edge);
    const char* tag[]={"SINCE 1908","FRESH SEAFOOD","HOUSE MADE","SABELLA & LA TORRE"};
    print::text(printLayer,b.pos(u,.334,1.819),b.axis,tag[panel],.93,.032,ink,false,print::Grotesk,.191);
}

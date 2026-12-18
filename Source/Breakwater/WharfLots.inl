// Static fleet, all in metres. A shared belt crease, curved crown and
// narrow painted A pillars keep the silhouette intact at street distance.
void parked(double x,double y,double z,double yaw,int variant,RGB tint){
    constexpr RGB rubber=0x16191a,alloy=0x01b2b6ba,trim=0x0112181c,chromium=0x01dadcd8;
    const RGB finish=0x01000000|(tint&0xffffff);
    const V along(std::cos(yaw),std::sin(yaw)),across(-along.y,along.x);
    const bool suv=variant%3==0,van=variant%7==0,hatch=suv||van||variant%5==3;
    const double tall=van?1.94:suv?1.75:hatch?1.527:1.452,w=van?.984:suv?.929:.89;
    const double scale=van?1.067:suv?1.04:hatch?.91:1.;
    auto p=[&](double u,double v,double h){return V(x,y,z)+along*(u*scale)+across*v+V(0,0,h);};
    struct Row {double u,breadth,sill,top,crown;};
    const Row profile[]={{-2.225,.834,.769,.819,.844},{-2.166,.947,.821,.91,.953},
        {-1.986,.994,.91,.987,1.067},{hatch?-1.939:-1.644,1.,.942,1.011,1.078},
        {van?-1.832:hatch?-1.571:-.958,1.,.93,tall-.126,tall-.051},
        {-.296,1.,.92,tall-.075,tall},{.431,.998,.909,tall-.105,tall-.031},
        {van?1.435:1.246,1.,.863,.923,1.012},{1.772,.999,.792,.84,.944},
        {2.098,.932,.714,.771,.837},{2.216,.783,.638,.692,.73}};
    V point[11][13],normal[11][13];
    for(int i=0;i<11;i++)for(int j=0;j<=12;j++){
        auto row=profile[i];
        const double f=(j<=6?1.:-1.)*row.breadth*w;
        const V contour[]={p(row.u,.883*f,.17),p(row.u,.986*f,.415),
            p(row.u,f,row.sill-.111),p(row.u,.942*f,row.sill),
            p(row.u,.93*f,row.sill+.046),p(row.u,(i>=4&&i<=6?.769:.849)*f,row.top),
            p(row.u,0,row.crown)};
        point[i][j]=contour[std::min(j,12-j)];
    }
    for(int i=0;i<11;i++)for(int j=0;j<=12;j++){
        V tangent=(point[i][std::min(j+1,12)]-point[i][std::max(j-1,0)]).unit();
        V chord=(point[std::min(i+1,10)][j]-point[std::max(i-1,0)][j]).unit();
        normal[i][j]=(tangent.cross(chord)+along*(i==0?-.69:i==10?.78:0.)).unit();
    }
    for(int i=0;i<10;i++)for(int j=0;j<12;j++){
        const bool side=j==4||j==7;
        const bool screen=i>=3&&i<7&&(side||((j==5||j==6)&&(i==3||i==6)));
        auto& part=screen?panes:solid;
        RGB color=screen?(variant%4?0x192d39:0x1c2629):j==0||j==11?trim:finish;
        for(int index:{0,1,2,0,2,3}){
            const int row=i+(index>1),col=j+(index==1||index==2);
            V n=normal[row][col];
            if(screen){
                const V a=point[i][j],b=point[i][j+1],c=point[i+1][j];
                n=((b-a).cross(c-a).unit()*.78+n*.22).unit();
            }
            part.data.push_back({point[row][col],n,color});
        }
    }
    for(int i:{0,10})for(int j=0;j<12;j++)
        solid.tri(p(profile[i].u,0,.436),point[i][j+(i==0)],point[i][j+(i==10)],finish);
    for(int sign:{-1,1}){
        // Slightly proud of the glazing. Leave both windshield halves
        // unobstructed where they meet at the longitudinal centreline.
        for(int i=3;i<=7;i++){
            int lo=sign>0?4:8,hi=sign>0?5:7;
            V a=point[i][lo]+across*(.017*sign),b=point[i][hi]+across*(.017*sign);
            if(i<7) {
                V c=point[i+1][lo]+across*(.017*sign),d=point[i+1][hi]+across*(.017*sign);
                V lip(0,0,.026);
                solid.quad(a,c,c+lip,a+lip,alloy);
                solid.quad(b,d,d-lip,b-lip,finish);
            }
            if(i==4||i==5||i==6){
                V stile=along*(i==5?.051:.036);
                solid.quad(a-stile,a+stile,b+stile,b-stile,i==5?trim:finish);
            }
        }
        solid.box(p(.918,w*sign,1.039),.172,.243,.105,finish,yaw);
        for(double u:{-.997,.022}){
            V c=p(u,.979*w*sign,.811),a=along*.081,h(0,0,.018);
            solid.quad(c-a-h,c+a-h,c+a+h,c-a+h,alloy);
        }
        for(double axle:{-1.382,1.397}){
            auto disk=[&](int i,double r,double offset){
                const double angle=i*pi/6.;
                return p(axle+r*std::cos(angle)/scale,sign*(w+offset),.343+r*std::sin(angle));
            };
            for(int k=0;k<12;k++){
                auto a=disk(k,.351,.026),b=disk(k+1,.351,.026);
                hardware.quad(a,b,disk(k+1,.351,-.218),disk(k,.351,-.218),rubber);
                hardware.tri(a,b,disk(k,0,.026),rubber);
                solid.tri(disk(k,.225,.032),disk(k+1,.225,.032),disk(k,0,.032),alloy);
                solid.tri(disk(k,.195,.042),disk(k+1,.195,.042),disk(k,0,.042),k%2?trim:alloy);
            }
        }
        // Different lamp, chin, plate and hatch arrangements. Use laid
        // sheets instead of stacked boxes on each end of the vehicle.
        const double nose=sign>0?2.222:-2.232;
        auto panel=[&](double u,double bottom,double top,double center,double low,double high,RGB color){
            solid.quad(p(u,center-low,bottom),p(u,center+low,bottom),
                       p(u,center+high,top),p(u,center-high,top),color);
        };
        panel(nose,.192,.347,0,.642,.658,trim);
        panel(nose,.437,.581,0,.357,.331,sign>0?trim:finish);
        if(sign>0)panel(nose,.273,.418,0,.552,.489,trim);
        else panel(nose,.679,.716,0,.461,.461,chromium);
        panel(nose+.009*sign,.369,.531,0,.175,.175,0x01f7f4e6);
        panel(nose+.013*sign,.407,.461,0,.128,.128,0x014b5970);
        for(int sideSign:{-1,1}){
            const double h=sign>0?.584:.689;
            panel(nose,h-.079,h+.053,sideSign*.493,.157,.192,sign>0?0x0169737c:0x01b11917);
            panel(nose+.008*sign,h+.012,h+.043,sideSign*.5,.161,.161,sign>0?chromium:0x01e33a28);
            solid.quad(p(nose,.663*sideSign,h-.059),p(nose,.679*sideSign,h+.048),
                p(nose-sign*.243,w*.987*sideSign,h+.136),p(nose-sign*.214,w*.985*sideSign,h+.04),
                sign>0?alloy:0x01981211);
        }
    }
}
// The forecourt and the curbside cars use the fleet's curved body
// panels. Bake in local space, then share a batch by material and cell.
void forecourtCar(double x,double y,double yaw,int variant,RGB tint,bool atCurb=false){
    Mesh shell,windshield,lights;
    const RGB base=tint&0xffffff;
    const auto model=fleet::parked(variant);
    fleet::assemble(model,variant,base,shell,windshield,lights);
    const V origin(x,y,atCurb?-.001:.156),axis(std::cos(yaw),std::sin(yaw)),right(-axis.y,axis.x);
    auto project=[&](V p){return axis*p.x+right*p.y+V(0,0,p.z);};
    for(auto* m:{&shell,&windshield,&lights})for(const auto& v:m->data){
        RGB col=v.rgb;
        if(m==&shell && col==base)col=flora::tint(col,(v.irradiance&255)/255.);
        if(m==&lights){
            col=col==motorcoach::stop||col==red?0x9c1d28:col==motorcoach::indicator?0xae6125:0xb8c5ca;
        }
        const bool enamel=v.rgb==base || v.rgb==motorcoach::satin || v.rgb==motorcoach::alloy || m==&lights;
        auto& batch=m==&windshield?panes:enamel?solid:hardware;
        col=m==&windshield?fleet::glazing:enamel?(0x01000000u|(col&0xffffff)):col;
        batch.data.push_back({origin+project(v.pos),project(v.n),col});
    }
    // The template rim has a negative local Y face. Rotate it onto the
    // opposite axle without mirroring its normals or reversing winding.
    const auto wheels=fleet::rim(model,true);
    for(int sign:{-1,1})for(double axle:{-1.292,1.35}){
        const auto hub=origin+project({axle,sign*.969,.353});
        for(const auto& v:wheels.data){
            const V p(-sign*v.pos.x*.899,-sign*v.pos.y*.81,v.pos.z*.899);
            const V n(-sign*v.n.x/.899,-sign*v.n.y/.81,v.n.z/.899);
            const bool metal=v.rgb==motorcoach::satin || v.rgb==0xadadb0 || v.rgb==0xc8c9c6;
            auto& batch=metal?solid:hardware;
            batch.data.push_back({hub+project(p),project(n.unit()),metal?(v.rgb|0x01000000u):v.rgb});
        }
    }
}
void lot(double x,double y,double width,double depth,int rows,int cols){
    paving.box({x,y,.121},width,depth,.071,0x565552);
    const RGB colors[]={0x50e9e3d9,0x382b3843,0x43a6a6a1,0x4284312c,0x46171c20,0x42c0c8cd,0x52294155};
    for(int j=0;j<rows;j++){
        const double v=y+(j-(rows-1)*.5)*7.96;
        for(int i=0;i<cols;i++){
            const double u=x+(i-(cols-1)*.5)*2.774;
            const int k=std::abs(i*17+31*j+int(y));
            paving.box({u-1.39,v,.164},.075,5.337,.012,0xd7d4ba);
            if(k%5<2)continue;
            double px=u+.21*std::cos(k),py=v+.19*std::sin(k*.63);
            const double angle=turn*(k%3?1.:-1.)+.018*std::cos(k);
            if(x>26.6 && x<26.8 && rows==1)forecourtCar(px,py,angle,k,colors[k%7]);
            else parked(px,py,.161,angle,k,colors[k%7]);
        }
    }
}
void patioTable(double x,double y,bool sunshade,RGB color){
    constexpr RGB leg=0x33393b;
    for(int i=-3;i<=3;i++)hardware.box({x,y+i*.103,.932},1.94,.094,.068,0x936441);
    for(int s:{-1,1}){
        hardware.box({x,y+s*.73,.631},1.95,.255,.062,0xa37751);
        for(int sideSign:{-1,1}){
            hardware.pole({x+.681*s,y+sideSign*.69,.143},{x+.681*s,y+sideSign*.3,.907},.048,leg,5);
            hardware.box({x+.681*s,y+sideSign*.695,.485},.08,.114,.279,leg);
        }
    }
    if(!sunshade)return;
    hardware.pole({x,y,.14},{x,y,2.92},.034,leg,7);
    const V middle(x,y,2.88);
    for(int k=0;k<8;k++){
        auto vertex=[&](double n){
            double a=pi*.25*n;
            return middle+V(1.453*std::cos(a),1.453*std::sin(a),-.482);
        };
        auto a=vertex(k),b=vertex(k+1),m=(a+b)*.5-V(0,0,.073);
        solid.tri(middle,a,m,color);
        solid.tri(middle,m,b,color);
        const V edge(0,0,.117);
        solid.quad(a,m,m-edge,a-edge,color);
        solid.quad(m,b,b-edge,m-edge,color);
        hardware.pole(middle-V(0,0,.22),a,.015,leg,4);
    }
}
void fishTruck(){
    // The Codmother, 496 Beach. New street art, no extracted logo.
    auto b=elevation(-126.18,87.62,0.);
    constexpr RGB navy=0x184476,ink=0x172639,white=0xe9e8dd,steelTrim=0x63888e92;
    b.box(0,-1.194,1.692,7.561,2.425,2.748,white);
    b.box(0,-1.194,3.105,7.689,2.544,.135,steelTrim);
    b.box(1.132,-1.317,3.382,1.32,1.46,.445,0xb4b4af);
    b.box(-1.476,-1.472,3.209,1.18,.904,.22,0xb9b6a9);
    for(int i=-3;i<=3;i++)b.box(1.131+i*.143,-.559,3.411,.054,.041,.225,0x4b4b47);
    for(int s:{-1,1})for(double z:{.34,3.011})b.box(3.72*s,-1.18,z,.122,2.51,.107,steelTrim);
    b.box(0,.037,.81,7.59,.136,.897,navy);
    b.rect(solid,-.51,.035,1.878,4.41,1.243,ink);
    for(int j=0;j<8;j++){
        b.box(-2.16+.39*j,.09,1.42,.13,.12,.288,j%2?0xa6472a:0xe0b458);
        b.box(-2.16+.39*j,.089,1.598,.036,.063,.074,0xe8e4c4);
    }
    b.box(-.51,.26,1.316,4.58,.519,.081,steelTrim);
    b.box(-.51,.604,2.589,4.66,1.321,.11,navy);
    for(int s:{-1,1})hardware.pole(b.pos(-.51+2.234*s,.046,1.447),b.pos(-.51+2.234*s,1.204,2.53),.025,steelTrim,5);
    b.lettering(solid,"THE CODMOTHER",-.27,.041,2.852,5.62,.325,navy);
    b.lettering(solid,"FISH & CHIPS",-.146,.143,.906,3.384,.287,white);
    // Recessed order hatch, polished splashback and slim service lights.
    b.rect(solid,-.513,.047,2.032,4.156,.756,0x504c44);
    b.rect(solid,-.513,.052,1.894,3.981,.496,0x4b5556);
    for(int i=0;i<12;i++)b.rect(solid,-2.27+i*.318,.062,1.894,.025,.475,0x86847b);
    b.box(-.513,.107,2.361,4.227,.269,.081,steelTrim);
    b.rect(lamps,-.513,.231,2.329,3.982,.029,0xffddac);
    b.box(.727,.233,1.521,.307,.105,.262,0x25292b);
    b.rect(solid,.727,.292,1.526,.24,.205,0x6f8795);
    b.lettering(solid,"PAY",.727,.301,1.532,.198,.061,white);
    for(int j=0;j<3;j++){
        double u=-1.713+j*.691;
        b.rect(solid,u,.087,1.976,.54,.422,navy);
        b.lettering(solid,j==0?"FISH":j==1?"CHIPS":"SHRIMP",u,.093,2.087,.458,.07,white);
        for(int k=0;k<3;k++)b.rect(solid,u,.096,1.995-.071*k,.366-(k%2)*.052,.018,white);
    }
    b.box(3.523,.04,2.028,.163,.136,1.83,steelTrim);
    b.box(3.517,.138,1.891,.121,.114,.526,white);
    for(int i=0;i<22;i++)b.rect(solid,-3.572+i*.331,.067,3.021,.024,.031,0x77756a);
    b.rect(solid,2.648,.038,1.92,1.42,1.328,navy);
    const char* menu[]={"FISH & CHIPS","SHRIMP","BAJA TACOS","CHOWDER","CALAMARI","CHIPS"};
    for(int i=0;i<6;i++)b.lettering(solid,menu[i],2.625,.057,2.418-.186*i,1.17,.094,white);
    for(double u:{-2.44,-1.65,2.18}){
        hardware.pole(b.pos(u,-.323,.486),b.pos(u,.127,.486),.332,0x192023,16);
        hardware.pole(b.pos(u,.129,.486),b.pos(u,.146,.486),.202,0x01a7abb2,13);
        hardware.pole(b.pos(u,.148,.486),b.pos(u,.167,.486),.113,0x495456,10);
    }
    for(int j=0;j<4;j++)patioTable(-134.131+3.836*j,92.04,j!=2,j%2?0xb54131:0x235584);
    auto gate=elevation(-127.6,95.29,0.);
    for(int i=-9;i<=9;i++){
        if(std::abs(i)<2)continue;
        gate.box(i*1.077,0,.627,1.044,.115,.953,0x3f5768);
        gate.box(i*1.077,.016,1.105,1.079,.157,.082,0x9c815d);
        gate.box(i*1.077+.503,.062,.653,.081,.132,1.07,0x232c34);
    }
    gate.lettering(solid,"THE CODMOTHER",-5.581,.089,.725,5.278,.316,white);
    gate.box(5.581,.181,.629,5.12,.064,.479,0x1f3545);
    gate.lettering(solid,"496 BEACH ST",5.581,.225,.629,4.736,.251,white);
}
void returnShops(){
    constexpr RGB creamStone=0xe1dcd1,frame=0x344043;
    // Taylor west, walking from the wharf towards Beach. Cold Stone's
    // store finder indicates a forthcoming opening. Keep the glazing shut.
    auto cafe=elevation(-9.87,59.08,-turn);
    streetDisplay(cafe,12.85,"COLD STONE","CREAMERY",0x913329,creamStone,0xffeace,1,false);
    cafe.rect(solid,0,.438,1.52,3.45,.574,0x9c3124);
    cafe.lettering(solid,"COMING SOON",0,.462,1.522,3.02,.262,0xffe8c6);
    streetDisplay(elevation(-9.89,70.24,-turn),9.33,"Darren's Cafe","BREAKFAST ALL DAY",0x7f2820,0xd8c7a8,0xffe5ac,2,true);
    streetDisplay(elevation(-9.89,80.09,-turn),10.28,"SUNGLASSES","OPTICAL",0x253743,0x8e795c,0xe2ddd3,3);
    streetDisplay(elevation(-9.87,89.17,-turn),7.76,"JEWELRY","GALLERY",0x715031,0xd8c49f,0xffdeb4,4);
    streetDisplay(elevation(-11.84,44.14,-turn),11.83,"WOK EXPRESS","TAKE OUT",0x864128,creamStone,0xffefab,2,true);
    // Ground floor along Taylor frontage of 1640.
    streetDisplay(elevation(8.61,58.74,turn),14.57,"WHARF CENTRAL","SOUVENIRS",0x193740,0xcac4b2,0xffd790,4,true);
    streetDisplay(elevation(8.61,87.95,turn),9.97,"CABLE CAR SOUVENIRS","SOUVENIRS",0x773825,0xd8c7a8,0xffdda6,6,true);
    taylorParking();
    // Commercial frontage along the promenade return.
    streetDisplay(elevation(-33.86,96.04,0.),14.845,"CHENNAI KINGS","SOUTH INDIAN CUISINE",0x68342b,0xba8d5b,0xedc472,3,true);
    streetDisplay(elevation(-50.33,94.56,0.),6.03,"LATTE EXPRESS","COFFEE",0x244139,0xd8c7a8,0xf7e5bd,2,true);
    auto parking=elevation(-44.42,94.52,0.);
    parking.box(0,.064,1.782,5.435,.381,3.29,frame);
    parking.rect(solid,0,.278,1.582,4.68,2.735,0x1e2124);
    parking.box(0,.201,3.629,5.41,.5,.894,0x29436a);
    parking.lettering(lamps,"PARKING",0,.489,3.588,4.248,.503,0xffeadb);
    parking.box(-1.878,.52,.734,.432,.47,1.2,0xd89734);
    // The survey includes the projecting upper storey at the hotel.
    // Recess the dining room behind the trees under the long soffit.
    solid.box({-117.17,152.12,2.046},42.29,76.24,4.091,0xd8c7a8);
    solid.box({-117.29,113.48,4.117},42.291,3.12,.19,0xe1dcd1);
    auto denny=elevation(-126.78,113.88,pi);
    streetDisplay(denny,22.86,"DENNY'S","DINER",0xa23e29,0xa37856,0xffdb6a,2,false);
    auto crest=[&](double scale,double d,RGB tone){
        constexpr double xs[]={-3.36,0.,3.36,3.36,0.,-3.36},zs[]={.74,1.074,.74,-.74,-1.074,-.74};
        auto edge=[&](int n,double v){return denny.pos(xs[n%6]*scale,v,4.779+zs[n%6]*scale);};
        for(int i=0;i<6;i++){
            solid.tri(denny.pos(0,d,4.779),edge(i,d),edge(i+1,d),tone);
            if(scale>1.)solid.quad(edge(i,d),edge(i,2.07),edge(i+1,2.07),edge(i+1,d),0x87794d);
        }
    };
    crest(1.023,2.574,0x93723f);crest(1.,2.59,0xf3eee6);crest(.94,2.607,0xe9bd43);
    print::text(printLayer,denny.pos(0,2.627,4.82),denny.axis,"Denny's",5.889,.899,0x9c2918,false,print::Book);
    auto go=elevation(-43.29,112.61,pi);
    streetDisplay(go,19.43,"GoCar Tours","SAN FRANCISCO",0xeebc34,0x3b3a34,0x23252a,3);
}
#include "WharfTanguito.inl"
void jonesCorner(){
    // Partial stalls on the Jones shoulder of the open lots are absent
    // from the older footprint set. Use the 2023 roof return clusters.
    constexpr RGB creamStone=0xe1dcd1;
    lot(-100.1,67.11,41.81,55.92,6,14);
    lot(-108.42,33.11,50.09,13.73,1,17);
    for(double x:{-118.38,-98.71,-79.55}){
        for(double y:{49.67,76.31}){
            const V top(x,y,8.89);
            hardware.pole({x,y,.14},top,.099,0x514b43,8);
            hardware.box(top,1.26,.379,.167,0x565855);
            hardware.box(top-V(0,0,.084),1.13,.34,.038,0xe6dab0);
        }
    }
    auto unit=[&](double y,double width,double h,const char* title,const char* item,RGB color,int seed){
        auto b=elevation(-136.617,y,turn);
        b.box(0,-7.23,h*.5,width,14.39,h,creamStone);
        b.box(0,-7.23,h,width+.22,14.76,.219,0x776b5c);
        b.box(0,-7.01,h+.38,2.3,1.74,.58,0x889193);
        streetDisplay(b,width-.18,title,item,color,0x987c69,0xf2e8c9,seed,true);
    };
    tanguito();
    unit(57.63,7.405,4.182,"TOURS","TICKETS",0x323b5d,1);
    unit(74.24,13.85,4.626,"THE BAKED BEAR","ICE CREAM SANDWICHES",0x386d83,4);
    fishTruck();
    for(int k=0;k<4;k++)patioTable(-115.61+k*3.112,89.43,k%2==0,0x2e6688);
    for(int n=0;n<2;n++){
        auto p=elevation(-94.92,94.88,0.);
        double x=6.91*(n-.5);
        p.box(x,0.,1.21,2.57,2.12,2.247,0xc9c6b8);
        p.box(x,0.,2.41,2.766,2.34,.168,0x394546);
        p.rect(panes,x,1.071,1.671,2.31,1.083,0x364752);
        p.box(x,1.08,.676,2.52,.169,.856,0x2f5365);
        p.lettering(solid,"PAY HERE",x,1.184,.711,1.735,.26,0xeee8d2);
        p.box(x-1.949,.763,.73,.351,.26,1.182,0xb24227);
        p.box(x-3.242,.763,1.28,2.876,.089,.114,0xefe6d9);
    }
}

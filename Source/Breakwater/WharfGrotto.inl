// Grotto No. 9. The two early facades meet at a gable with a canted
// leaded window. 2023 survey heights, Port photos and Takahara fig 3.12
// inform the proportions. The rooftop panel is newly drawn.
#include "WharfGrottoSign.inl"
void grotto(){
    constexpr RGB warm=0xe1dcd1,navy=0x18314e,ochreTile=0xb56d42,creamTrim=0xeae1c2,
                  darkTimber=0x57392a,panel=0x29414c,bronze=0x725a44,gilt=0xd3a347;
    const auto wall=elevation(-8.47,-55.67,-turn+.173);
    constexpr double span=24.2;
    wall.box(0,-10.77,3.615,span,21.54,7.23,warm);
    wall.box(8.26,-10.77,7.774,7.68,21.54,1.13,warm);
    wall.box(0,-12.42,7.716,span,18.24,1.019,warm);
    wall.box(1.269,-9.373,8.803,span-3.06,12.39,1.663,warm);
    // Northern service return behind the hipped roof.
    wall.box(18.35,-7.9,4.86,12.5,15.6,9.72,0xbebbb3);
    grottoReturn(wall);
    for(int i=0;i<5;i++){
        double u=13.56+i*2.34;
        wall.rect(panes,u,-.054,6.58,1.43,2.47,panel);
        wall.box(u,-.004,5.29,1.612,.201,.137,creamTrim);
        wall.box(u,-.015,6.583,.05,.157,2.475,bronze);
    }
    // S-tiles, alternating crowns with a darker bed and broken courses.
    auto roof=[&](const Elevation& b,double u,double depth,double h,double width,double rise,double length){
        auto tile=[&](double s,double t,double dz){
            return b.pos(u+s,depth-t*length,h+t*rise+dz);
        };
        const double l=-width*.5,r=-l;
        solid.quad(tile(r,0,0),tile(l,0,0),tile(l,1,0),tile(r,1,0),0x693f2d);
        // Close both rakes and the ridge. The underlying parapet stops
        // below the eaves so the courses also read at a grazing angle.
        for(double side:{l,r}){
            solid.tri(tile(side,0,0),tile(side,1,-rise-.09),tile(side,1,0),warm);
            hardware.pole(tile(side,0,0),tile(side,1,0),.081,0x7e4127,6);
        }
        b.box(u,depth-length,h+rise*.5-.15,width,.119,rise+.3,warm);
        hardware.pole(tile(l,1,.047),tile(r,1,.047),.103,0x8a4c33,7);
        b.box(u,depth-.119,h-.124,width,.292,.21,0x6b4129);
        int n=int(width/.191),m=std::max(1,int(std::hypot(rise,length)/.381));
        for(int i=0;i<n;i++){
            double x=l+(i+.5)*width/n;
            RGB c=flora::tint(ochreTile,.69+.244*std::cos(i*5.278));
            auto ridge=[&](double s,double t){return tile(x+s,t,.071-.901*std::abs(s));};
            for(double d:{-.073,.073})
                solid.quad(ridge(0,0),ridge(d,0),ridge(d,1),ridge(0,1),d<0?c:flora::tint(c,1.22));
            solid.tri(ridge(0,0),ridge(-.075,0),ridge(.075,0),0x45382b);
        }
        for(int i=1;i<=m;i++){
            double t=double(i)/m;
            solid.quad(tile(l,t,.079),tile(r,t,.079),tile(r,t-.016,.079),tile(l,t-.016,.079),0x753a24);
        }
    };
    roof(wall,-3.96,.305,7.385,12.69,2.274,3.43);
    roof(wall,8.385,.386,8.425,8.033,1.341,2.571);
    for(int j=0;j<4;j++){
        const double u=-10.84+j*2.092;
        wall.rect(panes,u,.078,5.248,1.324,2.033,0x263743);
        wall.arch(u,.207,6.264,1.324,.711,.127,0xc7bea6);
        for(int i=0;i<12;i++){
            auto archPoint=[&](int k){
                double a=k*pi/12.;
                return wall.pos(u+.662*std::cos(a),.077,6.265+.711*std::sin(a));
            };
            panes.tri(wall.pos(u,.077,6.264),archPoint(i),archPoint(i+1),0x263743);
        }
        wall.box(u,.124,5.543,.067,.097,2.683,darkTimber);
        for(double z:{4.977,5.623,6.27})
            wall.box(u,.119,z,1.36,.071,.052,darkTimber);
        wall.box(u,.19,4.191,1.6,.443,.139,bronze);
        for(int i=-4;i<=4;i++)
            hardware.pole(wall.pos(u+i*.144,.39,4.26),wall.pos(u+i*.144,.39,4.893),.018,steel,4);
        wall.box(u,.392,4.889,1.475,.063,.068,steel);
    }
    for(double u:{-2.118,.135,7.662,10.276}){
        wall.rect(panes,u,.065,6.612,1.296,1.835,0x22323e);
        wall.box(u,.151,5.633,1.553,.312,.141,0xbfb69f);
        wall.box(u,.119,6.667,.064,.11,1.94,bronze);
        wall.box(u,.126,6.79,1.392,.136,.08,darkTimber);
    }
    wall.box(9.046,.35,5.02,5.799,.766,1.33,0xd5cfbd);
    wall.box(9.046,.432,5.714,6.02,.863,.194,0xe8dfc4);
    for(int j=0;j<4;++j){
        double u=6.97+j*1.387;
        wall.rect(solid,u,.742,5.03,1.15,.93,0x367166);
        for(int k=-1;k<=1;k++){
            V center=wall.pos(u+.318*k,.762,5.038);
            solid.quad(center+wall.axis*.141,center+V(0,0,.362),
                       center-wall.axis*.141,center-V(0,0,.362),0x9db6a4);
        }
    }
    // The tower, stepped chimney cap and little bay below the peak.
    wall.box(3.617,.202,7.11,4.691,1.104,6.118,warm);
    solid.tri(wall.pos(1.26,.754,10.16),wall.pos(5.972,.754,10.16),wall.pos(3.616,.754,10.965),warm);
    for(int s:{-1,1}){
        hardware.pole(wall.pos(3.616,.788,10.988),wall.pos(3.616+s*2.513,.788,10.197),.129,0x7c432c,7);
        solid.quad(wall.pos(3.616,.748,10.963),wall.pos(3.616+s*2.383,.748,10.18),
            wall.pos(3.616+s*2.383,-2.793,10.18),wall.pos(3.616,-2.793,10.963),0x914526);
    }
    wall.box(5.61,-1.629,10.235,.919,1.096,2.779,warm);
    wall.box(5.61,-1.629,11.611,1.134,1.27,.173,0xb3a082);
    for(double u:{5.37,5.881})hardware.pole(wall.pos(u,-1.63,11.689),wall.pos(u,-1.63,12.457),.151,0x965233,9);
    wall.box(3.614,1.016,7.227,2.973,.728,3.809,bronze);
    for(int j=-1;j<=1;j++){
        const double u=3.613+j*.966;
        wall.rect(panes,u,1.39,7.263,.816,2.713,panel);
        for(int k=-3;k<=3;k++)for(double s:{-1.,1.})
            hardware.pole(wall.pos(u-.396,1.415,7.25+.336*k-s*.312),
                          wall.pos(u+.396,1.415,7.25+.336*k+s*.312),.018,zinc,4);
        wall.box(u,1.423,7.28,.879,.074,.089,darkTimber);
        wall.box(u,1.415,8.3,.879,.056,.092,darkTimber);
    }
    wall.box(3.613,1.043,5.521,3.23,1.039,.27,bronze);
    roof(wall,3.613,1.61,9.179,3.331,.41,1.113);
    // Storefront counter, blue canvas hoods, glazed transoms and rails.
    for(int i=0;i<10;i++){
        double u=(i-4.5)*2.411;
        wall.box(u,.286,.647,2.354,.579,1.166,navy);
        wall.rect(panes,u,.159,2.359,2.219,2.284,0x1b282b);
        wall.box(u,.443,1.324,2.411,.812,.154,0x6f665a);
        wall.box(u+1.169,.324,1.956,.154,.344,3.912,0x42443f);
        wall.box(u,.26,2.885,2.297,.143,.087,bronze);
        wall.box(u,.22,2.374,.073,.156,2.316,bronze);
    }
    for(double u:{-6.74,3.643}){
        wall.arch(u,1.839,3.003,4.81,.889,.175,navy);
        for(int j=0;j<14;j++){
            auto apex=[&](int i){return wall.pos(u+2.411*std::cos(i*pi/14.),1.817,3.012+.89*std::sin(i*pi/14.));};
            solid.tri(wall.pos(u,1.817,2.996),apex(j),apex(j+1),navy);
        }
        print::text(printLayer,wall.pos(u,1.868,3.346),wall.axis,"No 9  Fishermen's Grotto",4.317,.282,0xeabc58,false,print::Western,.009);
    }
    // Sign is raised above the clay ridge on a lattice with open sky behind.
    auto sign=[&](const Elevation& b,double length,double z){
        const double halfWidth=.5*length;
        for(int j=0;j<=8;j++){
            double x=-halfWidth+j*length/8.;
            hardware.pole(b.pos(x,-1.619,z-3.888),b.pos(x,-1.619,z+.52),.059,steel,5);
            hardware.pole(b.pos(x,-1.619,z-.732),b.pos(x,-3.58,z-3.818),.046,steel,5);
            if(j<8)hardware.pole(b.pos(x,-1.619,z-2.3),b.pos(x+length/8.,-1.619,z-.832),.03,steel,4);
        }
        for(double offset:{-2.287,-.923,.94})b.box(0,-1.618,z+offset,length,.096,.097,steel);
        grottoMarquee(b,length,z);
    };
    sign(wall,22.15,12.203);
    // South elevation faces the new plaza at the former Alioto's.
    auto plaza=elevation(-19.15,-43.5,0.);
    plaza.box(0,-2.667,3.478,25.295,5.33,6.956,0xe1dcd1);
    plaza.box(-2.032,-6.909,8.317,21.18,6.709,2.817,warm);
    plaza.box(12.291,-.13,3.549,.492,.539,6.865,0xd4cbb9);
    auto returnBay=elevation(-6.48,-45.856,-turn);
    returnBay.box(0,0,.527,4.883,.23,.817,0x726f5f);
    for(int k:{-1,1}){
        double u=k*.988;
        for(double z:{2.016,5.349}){
            returnBay.rect(panes,u,.09,z,1.616,1.971,panel);
            returnBay.box(u,.145,z,.08,.173,1.983,bronze);
            returnBay.box(u,.126,z+.42,1.616,.148,.099,bronze);
            returnBay.box(u,.194,z-1.036,1.827,.421,.127,0x917964);
        }
    }
    returnBay.box(0,.12,3.673,4.64,.428,.554,navy);
    returnBay.lettering(solid,"FISHERMEN'S GROTTO",0,.354,3.68,4.438,.295,gilt);
    for(int j=-5;j<6;j++){
        double u=j*2.28;
        for(double z:{1.89,5.48}){
            plaza.rect(panes,u,.026,z,1.972,2.19,panel);
            plaza.box(u,.114,z,.052,.162,2.2,creamTrim);
            plaza.box(u,.136,z-.94,2.17,.357,.108,0x84705d);
            plaza.box(u,.132,z+.39,1.98,.147,.078,bronze);
        }
    }
    roof(plaza,0,.429,7.091,25.783,2.831,3.982);
    for(int k=0;k<3;k++){
        double u=-5.87+4.331*k;
        plaza.box(u,.137,1.769,3.919,.374,3.399,darkTimber);
        for(int i=-2;i<=2;i++){
            plaza.rect(panes,u+i*.761,.344,1.881,.687,2.818,0x263639);
            plaza.box(u+i*.761,.389,2.821,.737,.087,.063,bronze);
        }
    }
    plaza.box(-1.55,.44,3.647,12.983,.482,.526,navy);
    plaza.lettering(solid,"9     FISHERMEN'S GROTTO",-1.55,.711,3.665,10.599,.312,gilt);
    // Long illuminated support on the lagoon-facing side and corner.
    auto end=elevation(-19.37,-43.71,0.);
    for(int i=-4;i<=4;i++){
        const double u=i*1.68;
        hardware.pole(end.pos(u,-.82,8.241),end.pos(u,-.82,13.892),.052,steel,5);
        hardware.pole(end.pos(u,-.82,13.164),end.pos(u,-3.53,9.68),.063,steel,5);
    }
    end.box(0,-.79,12.305,14.84,.244,2.61,navy);
    end.rect(solid,0,-.655,12.305,14.52,2.292,0xd8c79a4f);
    print::text(printLayer,end.pos(0,-.623,12.41),end.axis,"Fishermen's Grotto",13.944,1.19,navy,false,print::Western,.011);
    end.lettering(solid,"NO. 9",0,-.623,11.606,2.626,.343,navy);
}

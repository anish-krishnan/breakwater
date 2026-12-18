// 301 Beach. The original Progressive Architecture account (April 1960,
// pp. 166–169) describes Hill & Kruse's hexagonal auditorium, glazed
// crown, folded copper skin and exposed-aggregate precast sides. The
// outer wall slopes 1:3 to the eave in the 2023 3DEP cross sections.
// Ring radii below are apothems. Dimensions in local metres, ungraded.
void longshoreHall(){
    constexpr RGB concrete=0xc2b292,frame=0x3b4545,footing=0x918b7f,copper=0x595c58;
    constexpr RGB panels[]={0x756e69,0x797370,0x756f69,0x77706c,0x736e69};
    constexpr RGB patina[]={0x666560,0x6c6a65,0x696966,0x686a64,0x706f69,0x73736f};
    constexpr double halfSide=.5773502691896258;
    hallGarden();
    for(int side=0;side<6;++side){
        const auto b=elevation(109.86,140.72,pi+(side-.5)*pi/3.);
        auto ring=[&](double f,double r,double z){return b.pos(f*r*halfSide,r,z);};
        auto band=[&](double f,double g,double r0,double z0,double r1,double z1,RGB color){
            solid.quad(ring(f,r0,z0),ring(f,r1,z1),ring(g,r1,z1),ring(g,r0,z0),color);
        };
        band(-1,1,18.921,0,18.921,3.221,frame);
        band(-1,1,18.921,3.221,19.506,3.221,footing);
        band(-1,1,19.506,3.221,19.506,3.522,concrete);
        band(-1,1,19.506,3.522,18.964,3.522,footing);
        // Standing seam copper over the concrete, weathered to a
        // chocolate grey. There are three inverted triangles per face.
        int strips=(side<2 || side==5)?54:12;
        for(int p=0;p<strips;p++){
            const double l=2.*p/strips-1.,r=l+2./strips;
            band(l,r,18.964,3.522,16.941,10.183,panels[(side*9+3*p)%5]);
            band(l,l+.0027,18.98,3.523,16.957,10.182,0x46403c);
            if(p%4==2)solid.tri(ring(l+.006,16.981,10.149),
                ring(l+.011,17.395,8.799),ring(l+.017,16.981,10.149),0x999690);
        }
        for(int p=-1;p<=1;p++){
            for(int s:{-1,1}){
                const V bottom=ring(p*2./3.,19.019,3.522);
                const V joint=ring((2.*p+s)/3.,17.028,10.228);
                const V top=ring((2.*p+s)/3.,4.381,14.675);
                const V rim=ring(p*2./3.,17.217,10.397);
                const V rise(0,0,.101);
                solid.quad(bottom,bottom+rise,joint+rise,joint,0x34322f);
                solid.quad(top,top+b.axis*.102,rim+b.axis*.102,rim,0x413e39);
            }
        }
        // Projecting inclined concrete bents on all six corners.
        const V low=ring(1.,20.193,.013),high=ring(1.,17.217,10.369);
        const V thick=b.axis*.426,deep=b.face*.316;
        solid.quad(low-thick,high-thick,high,low,concrete);
        solid.quad(low,high,high-deep,low-deep,footing);
        solid.quad(low-thick-deep,high-thick-deep,high-thick,low-thick,footing);
        band(-1,1,16.941,10.183,17.116,10.183,frame);
        band(-1,1,17.116,10.183,17.116,10.377,copper);
        for(int p=0;p<22;p++){
            const double l=p/11.-1.,r=l+1./11.;
            band(l,r,17.116,10.377,4.324,14.614,patina[(p*7+side*5+p/4)%6]);
            band(l,l+.004,17.116,10.397,4.324,14.634,0x40534e);
        }
        // Six glazed sections beneath the crown.
        solid.tri(ring(-1,4.324,14.614),b.pos(0,0,15.613),ring(1,4.324,14.614),0x334443);
        band(-1,1,4.402,14.626,4.209,14.728,copper);
        solid.tri(ring(-1,4.324,14.666),b.pos(0,0,15.69),ring(-.899,4.324,14.666),copper);
        if(side>1 && side!=5)continue;
        b.box(0,18.981,1.632,20.572,.189,3.239,concrete);
        for(int i=-8;i<=8;i++)
            b.rect(solid,i*1.16,19.082,1.721,.032,3.273,0x9e9070);
        if(side==5)continue;
        // Beach Street canopy. Blue-green square posts, security
        // machine set into the west opening and a steel door pair.
        constexpr RGB post=0x568b94;
        b.box(0,19.664,2.839,13.917,1.631,.171,0xa19a85);
        b.rect(solid,0,20.493,2.814,13.916,.107,frame);
        b.rect(solid,0,19.105,1.498,10.897,2.574,0xe3ddd0);
        b.rect(lamps,0,20.372,2.727,.337,.052,0xffbd66);
        for(int s:{-1,1}){
            b.box(3.527*s,19.303,1.766,.344,.62,3.471,post);
            b.rect(solid,3.527*s,19.627,1.725,.327,.052,0x3f6768);
            b.rect(solid,8.804*s,19.128,1.946,.317,.872,0x354140);
        }
        b.rect(panes,4.628,19.148,1.451,2.003,2.472,0x263436);
        b.rect(solid,4.628,19.174,1.409,.08,2.356,post);
        b.rect(solid,4.628,19.216,2.223,2.048,.085,post);
        for(int s:{-1,1})b.rect(solid,4.628+s*.47,19.231,1.486,.748,.094,0xe0dfd2);
        if(side==0){
            b.box(-4.492,19.282,1.511,1.616,.391,2.011,0x222f4c);
            b.rect(solid,-4.492,19.489,1.382,.918,1.095,frame);
            b.rect(panes,-4.492,19.514,1.656,.576,.349,0x475863);
            b.rect(solid,-4.492,19.525,1.095,.451,.168,0x9e9278);
            b.lettering(solid,"ATM",-4.492,19.503,2.263,1.138,.209,0xdfd9c3);
        }
        // The building is beyond the playable kerb. Keep its apron clear.
        b.box(0,19.238,.151,13.541,2.53,.162,footing);
        b.box(0,19.802,.082,13.918,2.313,.127,concrete);
    }
}
// Across Jones, 505 Beach occupies the oblique frontage at Columbus.
// Three storeys, office bands over a recessed restaurant and patio.
// Surisan's public listing establishes the address and outdoor seating.
// Tenant width, cladding and lettering are approximations.
void columbusCorner(const Elevation& b,double w,double h,bool beach){
    constexpr RGB frame=0x293437,pale=0xe1dcd1,concrete=0xbebbb3,bronze=0x927356;
    const int count=beach?9:5;
    const double step=w/count,deck=(h-3.891)*.5;
    b.box(0,.113,h,w+.196,.726,.234,pale);
    b.box(0,.07,h-.241,w,.46,.221,frame);
    for(int floor=0;floor<2;floor++){
        const double z=3.854+deck*floor;
        b.box(0,.089,z+.266,w,.608,.428,concrete);
        b.box(0,.149,z+.52,w,.656,.088,frame);
        for(int i=0;i<count;i++){
            const double x=(i-(count-1)*.5)*step;
            b.rect(solid,x,.031,z+1.757,step,2.491,frame);
            for(int s=-1;s<=1;s++){
                double u=x+s*step*.31;
                hotelSash(b,u,.073,z+1.811,step*.295,2.189,2+5*i+7*floor+s);
                b.rect(solid,u,.088,z+2.333,step*.301,.059,frame);
                b.rect(solid,u-step*.149,.104,z+1.814,.027,2.142,bronze);
            }
            b.box(x-step*.5,.196,z+1.694,.293,.638,3.33,pale);
        }
    }
    for(int i=0;i<count;i++){
        const double x=(i-(count-1)*.5)*step;
        b.rect(solid,x,.046,1.847,step,3.512,frame);
        for(int k=-1;k<=1;k++){
            double u=x+k*step*.3125;
            b.rect(panes,u,.077,1.625,step*.289,2.68,(i+k)%3?0x344446:0x604f38);
            b.rect(solid,u,.105,2.32,step*.292,.085,frame);
            b.box(u,.162,.325,step*.315,.353,.444,frame);
            if((i+k)%2==0)b.rect(lamps,u,.142,2.615,.231,.058,0xddb784);
        }
        b.box(x-step*.5,.231,1.87,.347,.611,3.618,concrete);
        b.box(x-step*.5,.287,.541,.419,.668,.771,frame);
        b.box(x,.271,3.383,step+.012,.677,.727,frame);
        if(beach && i<5){
            b.box(x,.787,3.03,step-.174,1.555,.134,0x62503e);
            b.box(x,1.521,2.991,step-.163,.147,.247,frame);
            for(double u:{x-1.421,x+1.421}){
                hardware.pole(b.pos(u,.421,3.784),b.pos(u,1.479,3.065),.022,frame,4);
                b.box(u,2.274,.576,.124,.128,.861,frame);
            }
            b.box(x,2.31,.448,step-.094,.382,.582,bronze);
            b.box(x,2.311,.745,step-.08,.419,.09,frame);
            b.box(x,2.31,.941,step-.335,.278,.364,0x425037);
            for(int v=-5;v<=5;v++)b.rect(solid,x+v*.361,2.513,.438,.031,.528,0x413a34);
        }
    }
    if(beach){
        const double u=-step*2;
        b.box(u,.649,3.535,6.481,.279,.796,0x3b3831);
        print::text(printLayer,b.pos(u,.814,3.571),b.axis,"SURISAN",5.69,.51,0xeee6d4,false,print::Sans,.221);
        b.lettering(solid,"505",step*2,.629,3.463,1.938,.388,pale);
    }
}
// The off-street trees on each side of the apron lie beyond the
// collision envelope. Keep them in the same masked foliage pass as
// the inventory trees. Approximate the clipped crowns with broad fans.
void gardenCrown(V centre,double radius,int seed,RGB hue){
    const V up(0,0,1);
    flora::Random rng(seed);
    for(int i=0;i<32;i++){
        const double az=2.39996*i+.73*seed;
        const V ray(std::cos(az),std::sin(az),0);
        const V cross(-ray.y,ray.x,0);
        const double rise=(i/8-.48)*.239;
        const V base=centre+ray*(radius*(.305+.234*rng.next()))+up*(radius*(rise-.464));
        const V tip=base+ray*((.67-.61*rise)*radius)+up*(radius*(.518+.323*rng.next()));
        const V spread=cross*radius*(.449+.139*rng.next());
        auto vert=[&](V point,double u,double v){
            auto shade=flora::tint(hue,.68+.19*rng.next()-.18*v);
            return Vertex{point,(point-centre+up*.19).unit(),flora::flex(shade,v?18:76),
                          packedUV(.501+.498*u,.001+.498*v)};
        };
        auto a=vert(base-spread,0,1),d=vert(base+spread,1,1);
        auto c=vert(tip+spread,1,0),p=vert(tip-spread,0,0);
        leaves.data.insert(leaves.data.end(),{a,d,c,a,c,p});
    }
}
void hallGarden(){
    constexpr RGB post=0x3f514b,base=0xa6a194;
    struct Tree{double x,y,h,r;};
    Tree sites[]={{84.23,131.39,8.48,3.971},{81.53,140.53,10.19,5.113},
        {86.26,136.883,9.86,3.912},{132.37,124.27,8.781,4.282},
        {130.68,132.03,10.181,4.206},{115.074,117.413,6.821,2.717}};
    for(auto& t:sites){
        const int seed=int(t.x*313);
        flora::Random rng(seed);
        const V root(t.x,t.y,.097),knee=root+V(.219*rng.signedUnit(),.17*rng.signedUnit(),1.319);
        const V fork=knee+V(.366*rng.signedUnit(),.359*rng.signedUnit(),.846+.651*rng.next());
        hardware.pole(root,knee,.199,0x544941,7);
        hardware.pole(knee-V(0,0,.135),fork,.159,0x5b534b,6);
        for(int k=0;k<5;k++){
            V limb(std::cos(k*2.4+seed),std::sin(k*2.4+seed),0);
            V start=fork-V(0,0,.618*rng.next()),elbow=fork+limb*(t.r*(.189+.132*rng.next()))+V(0,0,.516+.591*rng.next());
            V end=root+limb*(t.r*(.345+.181*rng.next()))+V(0,0,t.h*(.582+.106*rng.next()));
            hardware.pole(start,elbow,.108,0x564c44,5);
            hardware.pole(elbow,end,.079,0x635648,5);
            for(int l:{-1,1}){
                V tip=end+V(l*.598*limb.y,-l*.598*limb.x,.946);
                hardware.pole(elbow*.419+end*.581,tip,.047,0x544537,4);
            }
            gardenCrown(end+V(0,0,t.h*.065),t.r*(.641+.176*rng.next()),seed+k,0x648045);
        }
        gardenCrown(root+V(0,0,t.h*.811),t.r*.682,seed+7,0x728544);
    }
    for(auto x:{88.7,123.23}){
        solid.box({x,116.421,.137},10.063,2.573,.244,base);
        solid.box({x,116.421,.262},9.87,2.322,.112,0x514934);
        for(int k=-5;k<=5;k++)gardenCrown({x+k*.887,116.463,.63},.804,15+k,0x6a803a);
    }
    // Low chain strung between weathered posts in front of the plots.
    for(double x:{89.36,123.71})for(int i=-2;i<=2;i++){
        const double u=x+i*2.672;
        hardware.pole({u,115.041,.082},{u,115.041,.936},.084,post,6);
        if(i==2)continue;
        auto pt=[&](double f){return V(u+f*2.672,115.041,.845-.664*f*(1.-f));};
        for(int j=0;j<5;j++){
            const V a=pt(j*.2),d=pt((j+1)*.2),drop(0,0,.033);
            hardware.quad(a,a-drop,d-drop,d,post);
        }
    }
}

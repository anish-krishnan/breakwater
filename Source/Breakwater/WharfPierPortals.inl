// At Shed A the museum occupies the right half of the old freight door.
// The upper right of the temporary banner has changed over time. Use just
// the submarine direction here, as the Liberty ship moved to Pier 35.
void mechanicalMuseum(const Elevation& b){
    constexpr RGB enamel=0xf7eddd,ink=0x252329,red=0xb02b2a,navy=0x263957;
    const auto words=[&](double u,double v,double z,const char* name,double w,double h,RGB dye,print::Face face){
        print::text(printLayer,b.pos(u,v,z),b.axis,name,w,h,dye,false,face,.061);
    };
    b.box(3.059,1.428,2.789,6.073,.443,5.427,ink);
    b.rect(solid,3.083,1.671,4.214,5.826,2.092,enamel);
    // Shadow behind the red outline of the old painted lettering.
    for(int i=0;i<2;i++){
        words(3.076+.027*i,1.713+.023*i,4.579-.033*i,"MUSEE MECANIQUE",5.641,.618,i?red:ink,print::Narrow);
        words(3.063+.024*i,1.714+.023*i,3.864-.031*i,"ENTRANCE",3.097,.431,i?red:ink,print::Slab);
    }
    words(3.076,1.697,3.402,"Antique Coin Operated Arcade",4.769,.172,ink,print::Serif);
    for(int s:{-1,1}){
        for(int i=0;i<2;i++){
            double x=3.059+1.964*s,z=.871+1.449*i;
            b.rect(solid,x,1.673,z,1.869,1.354,enamel);
            for(int j=0;j<4;j++){
                double u=x+.449*(j-1.5);
                for(int k=0;k<2;k++){
                    double width=k?.166:.198,height=k?.541:.599,d=1.696+.017*k;
                    solid.quad(b.pos(u-width,d,z),b.pos(u,d,z+height),b.pos(u+width,d,z),b.pos(u,d,z-height),k?red:ink);
                }
            }
        }
        b.rect(solid,3.064+s*.446,1.672,1.543,.796,2.743,0x212123);
        for(int j=0;j<4;j++){
            double x=3.064+s*(.11+.162*j);
            b.rect(lamps,x,1.691,2.643,.059,.067,0xffd98f);
            b.rect(solid,x,1.689,1.533,.115,.511,(j+s)%2?0x854432:0x553423);
        }
        b.rect(glass,3.064+s*.446,1.756,1.577,.866,2.818,0x798d98);
    }
    b.box(.014,1.664,2.805,.257,.334,5.576,0x364761);
    b.box(.014,1.686,.379,.533,.494,.573,0x232423);
    b.box(7.988,1.717,1.38,1.321,.178,2.553,0x797a7b);
    b.rect(solid,7.988,1.84,1.714,.764,.647,enamel);
    solid.quad(b.pos(7.331,1.914,3.614),b.pos(8.636,1.914,3.614),
               b.pos(8.754,2.845,2.712),b.pos(7.196,2.845,2.712),navy);
    b.box(-8.045,1.711,1.38,1.294,.211,2.549,0x292427);
    b.rect(solid,-6.987,2.196,2.205,1.173,.693,ink);
    words(-6.987,2.217,2.207,"Restroom",1.074,.179,enamel,print::Book);

    // Slight bow in the free-admission banner over the transom.
    for(int i=0;i<14;i++){
        auto p=[&](int j,double h){
            double a=j*pi/14.;
            return b.pos((j-7)*.701,1.599+.071*std::sin(a*5.),h-.079*std::sin(a));
        };
        solid.quad(p(i,6.672),p(i,7.611),p(i+1,7.611),p(i+1,6.672),i<9?enamel:red);
    }
    words(-1.765,1.723,7.315,"MUSEE MECANIQUE",5.499,.366,red,print::Slab);
    words(-1.765,1.718,6.893,"FREE ADMISSION!",4.637,.23,ink,print::Sans);
    words(2.919,1.715,7.275,"WORLD WAR II",2.357,.189,enamel,print::Book);
    words(2.919,1.715,6.974,"SUBMARINE",2.427,.213,enamel,print::Slab);
    b.rect(solid,4.428,1.712,7.102,.123,.562,enamel);
    solid.tri(b.pos(4.164,1.728,7.249),b.pos(4.716,1.728,7.249),b.pos(4.436,1.728,7.55),enamel);
}
// Low gable, shallow radiused shoulders, stepped reveals and the
// ornamental paired pier caps follow the Pier 45 bulkhead facade.
void shedPortal(const Elevation& b,bool east){
    constexpr RGB plaster=0xe0cfc2,rim=0xeae2d6,bronze=0x343033;
    b.box(0,.683,4.829,61.191,.748,9.393,plaster);
    b.box(0,.833,.618,61.182,.913,1.121,0xa09381);
    b.box(0,.931,4.841,19.114,.71,9.593,plaster);
    for(int s:{-1,1}){
        for(int j=0;j<3;j++){
            double u=s*(13.103+6.918*j);
            for(int f=0;f<2;f++){
                const double z=f?6.561:2.432,h=f?1.984:2.358;
                b.rect(solid,u,1.138,z,5.991,h+.182,bronze);
                b.rect(panes,u,1.181,z,5.834,h,s==1&&j==0?0x56646a:0x3d4a54);
                for(int i=-5;i<=5;i++){
                    b.rect(solid,u+i*.483,1.298,z,i%3?.045:.069,h+.071,bronze);
                    if((21*i+33*f+s+j)%4==0)
                        b.rect(solid,u+(i+.5)*.483,1.212,z+h*.339,.476,h*.314,i%3?0x37424a:0x5b666e);
                }
                for(int k:{-1,1})b.rect(solid,u,1.279,z+k*h/6.,5.944,.065,bronze);
                b.box(u,1.266,z-.5*h-.143,6.177,.39,.181,0xc2b3a2);
            }
            b.box(u+s*3.411,1.134,4.915,.665,.439,9.556,plaster);
            for(double z:{4.517,8.604}){
                for(int i=-1;i<=1;i++){
                    const double x=u+i*1.983;
                    b.rect(solid,x,1.134,z,1.876,.933,0xbaa99b);
                    b.rect(solid,x,1.179,z-.038,1.774,.817,rim);
                    b.rect(solid,x,1.213,z-.025,1.661,.719,0xd5c4b7);
                }
            }
            b.box(u,1.132,9.414,6.928,.629,.179,0x918374);
            b.box(u,1.128,9.56,6.927,.763,.117,rim);
        }
        // Cap lights, scored plaster and faded streaks under the sill bed.
        for(int i=0;i<11;i++){
            const double x=s*(10.36+i*1.765);
            const double len=.156+.057*((13*i+7)%8);
            const double z=5.414;
            solid.tri(b.pos(x,1.087,z),b.pos(x+.165,1.087,z),b.pos(x+.047,1.087,z-len),0xc4b3a6);
        }
        for(double x:{6.961,9.045}){
            b.box(s*x,1.428,4.946,1.117,1.109,9.709,plaster);
            b.box(s*x,1.426,.619,1.171,1.275,1.117,0xaca092);
            b.rect(solid,s*x,2.012,8.399,.591,1.769,0xc1b6a9);
            b.rect(solid,s*x,2.026,8.369,.461,1.66,rim);
            b.rect(solid,s*x,2.013,9.539,.513,.381,0xcbbcb0);
            for(int k:{-1,1}){
                double u=s*x+k*.107;
                solid.quad(b.pos(u-.109,2.036,9.514),b.pos(u,2.036,9.665),
                           b.pos(u+.109,2.036,9.514),b.pos(u,2.036,9.407),rim);
            }
            b.box(s*x,1.426,9.799,.831,1.105,.36,plaster);
            solid.tri(b.pos(s*x-.414,1.978,9.979),b.pos(s*x+.414,1.978,9.979),b.pos(s*x,1.978,10.253),plaster);
        }
        b.box(s*9.041,2.231,9.873,.091,.778,.107,bronze);
        b.box(s*9.041,2.646,9.812,.413,.217,.306,0x706a63);
        b.rect(solid,s*9.041,2.771,9.782,.361,.177,rim);
        b.box(s*8.006,1.457,5.199,1.281,.543,8.534,0xe0d9cf);
        b.rect(panes,s*8.006,1.752,5.593,.512,1.845,0x434f52);
        for(double z:{2.639,4.631,6.541,7.522,9.631})b.box(s*8.006,1.752,z,1.057,.352,.111,rim);
        // Glazing behind the arched steel sash. Mouldings follow its profile.
        auto knot=[&](int i,double offset,double d){
            if(i==0)return b.pos(s*(6.076+offset),d,6.484);
            if(i==7)return b.pos(0,d,9.124+offset);
            double a=(i-1)*1.323/5.;
            return b.pos(s*(5.136+(.94+offset)*std::cos(a)),d,6.835+(.94+offset)*std::sin(a));
        };
        for(int i=0;i<=6;i++){
            solid.tri(knot(i,0,1.397),knot(i+1,0,1.397),b.pos(0,1.397,6.41),0x404c58);
            for(int k=0;k<3;k++){
                const double r=.112*k,d=1.937-.121*k;
                solid.quad(knot(i,r,d),knot(i+1,r,d),knot(i+1,r+.113,d),knot(i,r+.113,d),k==1?0xb9a899:rim);
                solid.quad(knot(i,r,d),knot(i+1,r,d),knot(i+1,r,1.371),knot(i,r,1.371),0xab9988);
            }
        }
        for(int i=(s<0?1:0);i<13;i++){
            double x=i*.461;
            double h=2.592-x*.245-(i==12?.187:0.);
            b.rect(solid,s*x,1.471,6.46+.5*h,.043,h,bronze);
        }
        // Raise the sloped parapet above the flat roof of the general mass.
        auto slope=[&](double x,double z,double d){return b.pos(s*x,d,z-.248*x);};
        solid.quad(slope(0,9.097,1.391),slope(6.45,9.097,1.391),slope(6.45,11.171,1.391),slope(0,11.171,1.391),plaster);
        solid.quad(slope(0,11.171,1.391),slope(6.45,11.171,1.391),slope(6.45,11.171,.44),slope(0,11.171,.44),0x8a7765);
        solid.tri(slope(0,11.171,.44),slope(6.45,11.171,.44),b.pos(0,.44,9.332),plaster);
        for(double z:{9.863,11.173}){
            solid.quad(slope(0,z,1.783),slope(6.45,z,1.783),slope(6.45,z-.137,1.783),slope(0,z-.137,1.783),rim);
            solid.quad(slope(0,z,1.783),slope(6.45,z,1.783),slope(6.45,z,1.368),slope(0,z,1.368),0xac9f8f);
        }
        for(int i=1;i<=3;i++){
            double x=i*1.723;
            b.rect(solid,s*x,1.418,10.382-.248*x,.041,1.103,0xc5b6ac);
            solid.tri(slope(x-.221,10.969,1.42),slope(x-.099,10.969,1.42),
                      slope(x-.174,10.386+.096*i,1.42),0xc3b2a4);
        }
        if(!east || s<0){
            b.box(s*3.041,1.432,2.878,6.038,.261,5.673,0x292e36);
            for(int i=0;i<25;i++)b.rect(solid,s*3.041,1.589,.341+i*.218,5.973,.046,0x434851);
        }
    }
    for(int i=0;i<6;i++)b.rect(solid,0,1.489,6.513+i*.458,std::min(11.863,20.521-i*3.746),.04,bronze);
    b.box(0,1.811,6.04,12.513,.756,.932,0x242329);
    for(double z:{5.64,6.441})b.box(0,2.169,z,12.451,.238,.083,0x534c45);
    print::text(printLayer,b.pos(0,2.224,6.051),b.axis,east?"PIER 45    SHED A":"PIER 45    SHED B",11.306,.567,0xcfbea1,false,print::Serif,.323);
    if(east)mechanicalMuseum(b);
    hardware.pole(b.pos(0,.73,11.13),b.pos(0,.73,20.872),.089,zinc,6);
}

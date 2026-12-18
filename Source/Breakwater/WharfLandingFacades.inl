// Two older buildings fronting the fishing basin. Use the existing
// survey roofs and returns. Glazing, eaves and hardware follow each
// segment including the arc of 3475's west end, not its bounding box.
void franciscan(const Elevation& b,double width,int edge){
    constexpr RGB navy=0x222e37,clad=0xe1dcd1,metal=0x5b6869,teal=0x245055;
    auto panel=[&](double d,double z,double h,RGB ink){
        b.rect(solid,0,d,z,width,h,ink);
    };
    const bool prow=edge>=12 && edge<=16,entry=edge>=8 && edge<=11;
    panel(.018,4.667,9.251,clad);
    b.box(0,.072,9.217,width+.066,.438,.282,navy);
    b.box(0,.129,9.266,width+.056,.439,.074,clad);
    if(prow){
        // Slanted floor-to-ceiling glazing, brushed vertical fins and
        // rounded rails above the black spandrel on the restaurant prow.
        const int n=std::max(1,int(width/2.78+.36));
        const double pitch=width/n;
        b.box(0,.171,3.873,width+.046,.418,1.384,navy);
        b.box(0,.237,9.05,width+.064,.869,.481,clad);
        for(int k=0;k<3;k++)b.rect(solid,0,.682,9.212-k*.132,width+.148,.063,navy);
        for(int k=0;k<n;k++){
            const double u=(k-(n-1)*.5)*pitch;
            auto line=[&](double x,double z){return b.pos(x,.197+.089*(z-4.25),z);};
            double l=u-pitch*.5,r=u+pitch*.5;
            b.rect(panes,u,.036,1.57,pitch-.117,2.384,0x27393b);
            b.box(l,.073,1.539,.127,.209,2.779,navy);
            b.rect(solid,u,.089,1.048,pitch-.074,.083,metal);
            b.rect(solid,u,.117,.311,pitch,.376,navy);
            b.rect(lamps,u,.139,2.481,pitch*.74,.034,0xe0c399);
            b.box(u,.286,2.962,pitch+.015,.657,.427,navy);
            panes.quad(line(l,4.212),line(l,8.834),line(r,8.834),line(r,4.212),
                k%3==0?0x38454b:0x273339);
            b.box(u,.494,7.443,pitch,.163,.084,navy);
            b.rect(solid,u,.437,5.637,pitch,.071,navy);
            solid.quad(line(l-.06,3.794)+b.face*.201,line(l-.237,8.944)+b.face*.201,
                       line(l+.237,8.944)+b.face*.201,line(l+.06,3.794)+b.face*.201,clad);
            b.rect(lamps,l,.435,3.819,.117,.156,0xffe9cd);
            if(k%3==0){
                b.box(u,.056,9.623,.529,.354,.553,metal);
                hardware.pole(b.pos(u,.08,9.72),b.pos(u-.451,.08,10.62),.043,metal,4);
                solid.tri(b.pos(u+.567,.094,9.861),b.pos(u-.581,.094,10.621),
                          b.pos(u-.182,.094,9.859),0x5e7575);
            }
        }
        return;
    }
    if(entry){
        panel(.041,4.587,8.695,teal);
        for(int k=0;k<4;k++){
            b.box(0,.17,9.557-k*.209,width+.366,.681,.171,navy);
            b.box(0,.153,4.466-k*.168,width+.318,.658,.113,navy);
        }
        b.box(0,.132,3.395,width+.047,.427,1.046,clad);
        b.box(-width*.47,.105,4.493,.311,.28,8.946,clad);
        if(edge==10 || edge==9){
            for(int k:{-1,1}){
                const double x=width*k*.231;
                hardware.pole(b.pos(x,.313,3.406),b.pos(x,.402,3.406),.356,metal,12);
                hardware.pole(b.pos(x,.401,3.406),b.pos(x,.419,3.406),.284,teal,12);
            }
        }else{
            b.rect(panes,0,.109,1.432,width-.551,2.578,0x443929);
            b.lettering(solid,"Franciscan",0,.367,3.409,width*.788,.373,navy);
        }
        return;
    }
    if(edge==7){
        // The typographic sign and three sinuous strips above the
        // coffee counter are drawn here without reproducing a logo.
        print::text(printLayer,b.pos(0,.139,8.053),b.axis,"FRANCISCAN",12.46,.919,0x9b2e28,false,print::Serif,.119);
        print::text(printLayer,b.pos(0,.138,7.107),b.axis,"CRAB RESTAURANT",10.416,.383,0x982a22,false,print::Sans,.201);
        for(int k=-1;k<=1;k++){
            auto v=[&](int i,double dz){
                return b.pos(width*((i/42.)-.5),.142,4.91+.286*k+.398*std::sin(i*5.*pi/42.)+dz);
            };
            for(int i=0;i<42;i++)lamps.quad(v(i,-.058),v(i,.058),v(i+1,.058),v(i+1,-.058),0x8de9dc);
        }
    }else if(width>3.3){
        b.rect(panes,0,.049,6.726,width-.221,3.577,0x39464a);
        b.box(0,.328,4.744,width,.796,.452,navy);
        for(int k=0;k<5;k++)b.rect(solid,0,.697,5.016+.123*k,width,.066,metal);
        int n=std::max(1,int(width/2.321));
        for(int i=0;i<n;i++)b.box(width*((i+.5)/n-.5),.116,6.771,.132,.219,3.664,metal);
    }
    b.box(0,.269,3.107,width,.813,.598,navy);
    if(edge==7)b.lettering(solid,"COFFEE BAR",0,.696,3.116,4.008,.286,0xc4aa77);
    const int n=std::max(1,int(width/1.431));
    for(int i=0;i<n;i++){
        double x=width*((i+.5)/n-.5);
        b.rect(solid,x,.074,1.513,width/n-.054,2.723,navy);
        b.rect(solid,x,.086,1.811,width/n-.228,1.75,clad);
        b.rect(panes,x,.115,1.811,width/n-.301,1.671,0x384443);
    }
}
// Everett and Jones, 300 Jefferson. The Port lease identifies a
// two-storey former Lou's with a terrace. 3DEP returns at 6 m put
// the overhang on the Jefferson frontage. Sign treatment is estimated.
void jeffersonBBQ(const Elevation& b,double width,int edge){
    constexpr RGB soot=0x34312c,redOxide=0x823824,wood=0x694837,cream=0xe5d7b8;
    const int count=edge%2==0?7:6;
    const double pitch=width/count;
    b.box(0,.096,8.671,width,.571,.298,soot);
    b.box(0,.083,8.476,width+.038,.452,.114,cream);
    b.box(0,.093,4.187,width,.478,.392,wood);
    b.box(0,.156,4.011,width,.624,.126,soot);
    for(int i=0;i<count;i++){
        const double u=(i-(count-1)*.5)*pitch;
        b.box(u,.07,6.432,pitch-.593,.173,2.932,soot);
        for(int s:{-1,1}){
            b.rect(panes,u+pitch*.188*s,.174,6.426,pitch*.358,2.632,
                (i+s+edge)%4?0x33474c:0x62503e);
            b.rect(solid,u+s*.755,.226,7.206,1.511,.078,wood);
            b.rect(lamps,u+s*.716,.208,6.783,.177,.071,0xf0c699);
        }
        b.box(u,.183,4.966,pitch-.441,.44,.162,cream);
        if(i==1 && edge!=2){
            b.box(u,.082,1.737,pitch-.468,.185,3.127,soot);
            for(int s:{-1,1}){
                b.rect(panes,u+s*.738,.193,1.692,1.382,2.557,0x3a4543);
                b.box(u+s*.143,.232,1.418,.053,.105,.622,cream);
            }
            b.lettering(solid,"300",u,.219,2.712,.683,.161,cream);
        }else{
            b.rect(panes,u,.061,2.036,pitch-.482,2.691,0x2e3c3f);
            b.box(u,.152,.61,pitch-.263,.463,.856,wood);
            b.rect(solid,u,.099,2.831,pitch-.481,.124,soot);
            b.rect(solid,u,.112,2.033,.106,2.577,soot);
            b.rect(solid,u,.118,1.259,pitch-.492,.476,0x69372b);
        }
        b.box(u-pitch*.5,.068,2.039,.422,.333,3.891,redOxide);
        if(i%2==1)shopLight(b,u,.137,8.166);
    }
    if(edge==0){
        b.box(0,1.424,5.982,width,3.397,.157,soot);
        b.box(0,3.106,5.889,width,.212,.392,redOxide);
        for(int k=-3;k<=3;k++)hardware.pole(b.pos(k*4.48,.219,7.389),b.pos(k*4.48,3.139,5.942),.054,soot,5);
        // Overhang at the corner remains clear of walkers.
        b.box(0,.561,3.571,width,1.552,.673,soot);
        b.box(0,1.452,3.88,15.653,.263,1.796,redOxide);
        print::text(printLayer,b.pos(0,1.618,4.197),b.axis,"EVERETT & JONES",14.391,.837,cream,false,print::Slab,.057);
        b.lettering(solid,"BARBEQUE",0,1.623,3.405,7.019,.414,cream);
        for(int k:{-1,1})b.rect(solid,5.261*k,1.607,3.416,3.491,.076,cream);
    }else if(edge==3){
        b.box(0,.213,3.723,width,.583,.692,redOxide);
        b.lettering(solid,"EVERETT & JONES BARBEQUE",0,.531,3.719,19.66,.467,cream);
    }
}
// Utility elevation seen beyond the awnings in the Taylor apron.
// The paired wet-service doors, grilles, rain leader and vent stacks
// are modeled detail at the existing wall, not surveyed fixtures.
void grottoReturn(const Elevation& b){
    constexpr RGB trim=0x455353,pale=0xe1dcd1,stain=0xa9a393,old=0x83837b;
    constexpr double u=18.35;
    b.box(u,-.021,.61,12.49,.238,1.142,0x8c897e);
    b.box(u,-.015,1.199,12.518,.229,.119,old);
    b.box(u,-.041,4.383,12.622,.288,.169,pale);
    b.box(u,-.012,9.693,12.71,.482,.23,trim);
    b.box(u,.058,9.518,12.733,.517,.093,pale);
    for(int k=0;k<6;k++){
        const double x=u+(k-2.5)*2.321;
        b.box(x,-.028,6.885,.252,.227,4.904,pale);
        b.rect(solid,x,.099,6.88,.049,4.789,stain);
        b.rect(solid,x,.041,2.782,.036,2.837,stain);
        if(k==5)continue;
        const double pane=x+1.16;
        b.box(pane,-.012,7.894,1.683,.276,.125,pale);
        b.rect(solid,pane,.02,7.219,1.436,.062,trim);
        b.rect(solid,pane,.022,5.929,1.428,.052,trim);
        for(int sign:{-1,1}){
            b.rect(solid,pane+.736*sign,.009,6.615,.089,2.634,trim);
            const double v=pane+.591*sign;
            solid.tri(b.pos(v-.083,.011,5.228),b.pos(v-.037,.011,4.761-.23*std::cos(k+sign)),
                      b.pos(v+.059,.011,5.228),stain);
        }
    }
    b.box(u+.96,.08,1.768,3.397,.281,3.296,trim);
    for(int s:{-1,1}){
        const double x=u+.96+s*.832;
        b.rect(solid,x,.238,1.768,1.564,3.166,old);
        b.rect(panes,x,.257,2.31,1.18,.944,0x304348);
        b.rect(solid,x,.274,2.271,.043,.975,trim);
        b.rect(solid,x,.274,2.271,1.179,.051,trim);
        b.box(x-.571*s,.291,1.357,.074,.058,.496,trim);
        b.rect(solid,x,.253,.498,1.507,.364,0x657170);
        b.box(x,.043,3.607,1.711,.722,.071,trim);
    }
    for(double x:{13.86,15.823,22.922}){
        b.box(x,.051,2.896,1.417,.255,.975,trim);
        for(int j=-4;j<=4;j++)b.rect(solid,x,.189,2.9+.096*j,1.313,.049,old);
        b.box(x,.12,3.398,1.578,.399,.077,old);
    }
    for(double x:{12.418,24.283}){
        hardware.pole(b.pos(x,.188,.134),b.pos(x,.188,9.681),.084,old,7);
        for(double z:{.916,4.417,7.511,9.356})b.box(x,.105,z,.243,.309,.103,trim);
        b.box(x,.095,9.213,.361,.321,.379,old);
    }
    for(int i=0;i<3;i++){
        double x=19.15+1.072*i,h=10.645+.276*i;
        hardware.pole(b.pos(x,-2.013,9.663),b.pos(x,-2.013,h),.189,old,8);
        hardware.pole(b.pos(x,-2.013,h),b.pos(x,-2.013,h+.196),.228,trim,8);
    }
}

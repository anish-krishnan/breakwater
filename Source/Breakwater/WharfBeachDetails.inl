// A continuous band of storefront glass can look like an opaque office
// wall in the approaches along Beach. These shallow sets provide parallax.
// The 2019 alterations moved the hotel entry to Jones (201910306001).
// The two footprints' exact ground floor subdivisions are unverified.
void beachClerestory(const Elevation& b,double mid,double pitch,int count,double start,bool east){
    constexpr RGB ink=0x293233,bronze=0x01b88c54,pale=0xd8c7a8,wood=0x875d3e;
    const double run=count*pitch,head=start-.484;
    b.box(mid,.117,start-.244,run,.627,.481,ink);
    b.box(mid,.242,start-.438,run,.624,.105,bronze);
    b.box(mid,.143,.286,run,.461,.288,0x575048);
    b.box(mid,.218,.447,run,.477,.091,0x927d65);
    for(int i=0;i<count;i++){
        const double x=mid+(i-(count-1)*.5)*pitch;
        const bool entry=east?(i==3 || i==15):i==5;
        const bool screen=east?(i==0 || i==1 || i==8 || i==12 || i==18):i<2;
        const bool ventilator=east && (i==16 || i==17);
        const bool framed=screen || i%4==1;
        const double intersection=framed?.163:.076;
        b.box(x-.5*pitch,.352,head*.515,intersection,.302,head-.087,ink);
        b.rect(solid,x-.5*pitch+.018,.509,head*.509,.019,head-.22,0x766853);
        if(framed){
            b.box(x-.5*pitch,.361,.566,.207,.334,.662,bronze);
            b.box(x-.5*pitch,.372,head-.194,.236,.331,.388,wood);
        }
        if(ventilator){
            b.box(x,.143,head*.529,pitch-.049,.286,head-.289,0x1d2021);
            for(int k=0;k<25;k++)b.rect(solid,x,.307,.552+k*.104,pitch-.105,.066,0x424846);
            b.box(x,.316,head*.543,.058,.073,head-.461,ink);
            continue;
        }
        b.rect(solid,x,.023,(head+.14)*.5,pitch,head-.121,screen?0x3a312c:0x362a23);
        b.rect(solid,x,.039,2.898,pitch,.544,0x664937);
        b.rect(solid,x,.046,2.609,pitch,.106,wood);
        if(screen){
            // Filtered daylight through oiled vertical fins.
            for(int k=-6;k<=6;k++){
                auto pt=b.pos(x+k*pitch/13.,.192,0.);
                const double tilt=.308+.06*std::cos(k+7.*i);
                V right=b.axis*(.053*std::cos(tilt))+b.face*(.076*std::sin(tilt));
                auto d=pt+V(0,0,.466),a=pt+V(0,0,head-.037);
                solid.quad(d-right,a-right,a+right,d+right,k%3?wood:0x93694d);
                solid.quad(d+right,a+right,a+right-b.face*.088,d+right-b.face*.088,0x563522);
            }
        }else if(entry){
            b.rect(solid,x,.101,1.437,pitch-.059,2.263,0x403e36);
            b.rect(solid,x,.139,2.417,pitch-.116,.106,0x867662);
            b.rect(solid,x,.403,1.421,.093,2.193,ink);
            b.rect(solid,x,.432,.497,pitch-.085,.323,ink);
            b.rect(solid,x,.471,2.519,pitch,.122,ink);
            for(int sign:{-1,1}){
                b.box(x+.144*sign,.503,1.362,.033,.072,.714,bronze);
                b.rect(solid,x+.504*sign,.431,1.533,.333,.094,0xa99a7e);
            }
            b.rect(solid,x+.544,.438,1.797,.206,.286,pale);
            for(int k=0;k<4;k++)b.rect(solid,x+.541,.443,1.887-k*.048,.145-k*.007,.014,ink);
            b.lettering(solid,"PULL",x-.505,.449,1.53,.241,.061,ink);
        }else{
            // A mix of shaded openings, banquettes and small round tables.
            const bool curtain=(i%5==2 || i%7==0);
            if(curtain){
                for(int k=0;k<18;k++){
                    const double u=x+pitch*((k+.5)/18.-.5);
                    b.rect(solid,u,.131,head*.55,pitch/18.,head*.872,
                        k%2?0xe083796a:0xe0666055);
                }
                b.box(x,.184,2.504,pitch-.034,.138,.117,wood);
            }else{
                const double offset=(i%2?.483:-.434);
                b.rect(solid,x,.121,1.284,pitch,.065,wood);
                for(int k=-2;k<=2;k++){
                    const double u=x+k*pitch*.199;
                    b.rect(solid,u,.159,.856,pitch*.194,.861,i%3?0xe07b493c:0xe0576852);
                    b.rect(solid,u,.178,1.247,pitch*.19,.019,0xe09c8059);
                }
                // An open, flared pendant with recessed brass trim.
                const double top=2.237+.112*(i%4);
                b.rect(solid,x+offset,.217,(head+top)*.5,.021,head-top,ink);
                auto shade=[&](double u,double z){return b.pos(x+offset+u,.264,top+z);};
                solid.quad(shade(-.189,-.209),shade(-.076,.013),shade(.076,.013),shade(.189,-.209),0xe0d8c7a8);
                b.rect(lamps,x+offset,.271,top-.213,.369,.047,0xf8cf91);
                b.rect(solid,x+offset,.283,1.073,.712,.064,wood);
                b.rect(solid,x+offset,.274,.761,.071,.59,ink);
                b.rect(solid,x+offset+.128,.279,1.212,.147,.192,0xc59d7d);
                b.rect(solid,x+offset+.128,.281,1.356,.071,.129,0xb88663);
                b.rect(solid,x+offset+.128,.293,1.482,.039,.153,0x79905b);
                b.rect(solid,x+offset+.174,.295,1.464,.086,.073,0x66804a);
            }
        }
        if(!entry){
            b.box(x,.427,2.568,pitch,.124,.081,ink);
            b.rect(solid,x,.446,.813,pitch-.083,.044,bronze);
            b.rect(solid,x,.448,.764,pitch-.077,.018,0xd9c7a0);
        }
        b.rect(glass,x,.382,(head+.422)*.5,pitch-.074,head-.401,0x94aaad);
    }
    b.box(mid+run*.5-.046,.34,head*.516,.144,.291,head-.086,ink);
    for(int k=0;k<(east?4:2);k++){
        const double u=mid+run*((k+.5)/(east?4:2)-.5);
        b.box(u,.464,start-.273,run/(east?4:2)-.183,.371,.218,wood);
        b.rect(solid,u,.658,start-.242,run/(east?4:2)-.246,.022,0xad8966);
    }
}
// Side wall returns beside the Jones food stalls. Keep equipment tight
// against the plaster and off the pedestrian route. These are dressing
// details, not surveyed equipment locations or confirmed wall graphics.
void jonesServices(){
    constexpr RGB steelTrim=0x465152,paint=0x617882,wall=0xe1dcd1,bronze=0xa08c70;
    for(int face=0;face<3;face++){
        auto b=elevation(-129.387,face==0?81.165:face==1?67.315:61.333,face==1?pi:0.);
        const double top=face==2?4.182:4.626;
        b.box(0,.028,.44,14.387,.114,.664,0x978975);
        b.box(0,.078,.768,14.391,.155,.075,bronze);
        b.box(0,.089,top-.29,14.428,.211,.164,steelTrim);
        b.box(0,.125,top-.452,14.438,.184,.217,face==2?0x323b5d:0x386d83);
        b.rect(solid,0,.027,top-.642,14.364,.058,paint);
        for(int i=-3;i<=3;i++){
            const double x=2.282*i;
            b.rect(solid,x,.013,(top+.05)*.5,.037,top-1.453,0xb4aa96);
            b.rect(solid,x-.032,.017,(top+.05)*.5,.021,top-1.453,0xece4d8);
            if(i%2)continue;
            b.box(x,.075,top-.896,.418,.252,.206,0x5e6665);
            b.rect(lamps,x,.206,top-.952,.388,.062,0xebd9b8);
            b.rect(solid,x-.115,.031,top-1.142,.041,.283,0xd1c4af);
            b.rect(solid,x+.088,.029,top-1.106,.071,.207,0xcfc4b2);
        }
        const double pole=face==1?-6.3:6.239;
        hardware.pole(b.pos(pole,.131,.132),b.pos(pole,.131,top-.386),.063,steelTrim,7);
        for(double z:{.428,2.05,3.003})b.box(pole,.131,z,.171,.171,.058,bronze);
        const double x=face==1?-4.126:4.125;
        b.box(x,.038,1.306,1.387,.184,2.37,steelTrim);
        b.rect(solid,x,.139,1.274,1.201,2.232,paint);
        b.box(x-.431,.185,1.14,.083,.092,.183,bronze);
        b.rect(solid,x,.151,1.866,.465,.332,wall);
        b.lettering(solid,"EXIT",x,.167,1.918,.37,.084,0x903728);
        b.lettering(solid,"ONLY",x,.167,1.8,.304,.062,steelTrim);
        b.box(x,.143,2.581,1.497,.388,.126,steelTrim);
        const double vent=face==1?2.867:-2.867;
        for(int k=0;k<2;k++){
            const double u=vent+k*1.66;
            b.box(u,.048,top-1.548,1.413,.212,.783,steelTrim);
            for(int n=-4;n<=4;n++)b.rect(solid,u,.173,top-1.548+n*.074,1.307,.041,0x7c8783);
        }
        if(face==2)continue;
        // Shallow split-face infill and a row of tinted clerestories.
        b.box(-.756,.051,1.696,4.73,.129,1.371,steelTrim);
        for(int k=-1;k<=1;++k){
            b.rect(panes,-.756+k*1.535,.125,1.696,1.474,1.275,0x45585c);
            b.rect(solid,-.756+k*1.535,.143,1.91,1.497,.052,steelTrim);
        }
        b.box(-.756,.116,.979,4.913,.358,.134,wall);
        b.box(-.756,.128,2.441,4.913,.364,.108,steelTrim);
    }
}
// The low block beyond the Taylor crossing, DataSF shell 2276.
// Dumpling Kitchen lists 2699 Taylor, Bay City Bike 2661. The addresses
// constrain the order around the corner, not each unit width or finish.
void taylorSouth(){
    constexpr RGB clay=0x8b3925,frame=0x353634,cream=0xe8dece,stone=0xbebbb3,rail=0x6f5741;
    auto bay=[&](const Elevation& b,double w,int style){
        const bool eatery=style==1,bikes=style==2;
        const RGB board=eatery?clay:bikes?0x2b4d63:style==3?0x51655e:0x49403e;
        b.box(0,.088,2.081,w,.251,3.966,frame);
        b.box(0,.176,.429,w,.342,.573,rail);
        b.box(0,.204,.736,w,.426,.101,cream);
        b.box(0,.207,3.524,w,.518,.844,board);
        b.box(0,.216,3.938,w,.662,.147,cream);
        b.box(0,.102,4.273,w,.261,.546,stone);
        for(int s:{-1,1}){
            b.box(s*(w*.5-.173),.178,2.127,.339,.431,3.892,cream);
            b.box(s*(w*.5-.173),.151,.581,.371,.529,.826,stone);
        }
        if(bikes || eatery){
            b.lettering(solid,bikes?"BAY CITY BIKE":"DUMPLING KITCHEN",0,.491,3.524,w-.821,.482,cream);
            for(int k=-1;k<=1;k++)shopLight(b,k*w*.307,.489,3.899);
        }else{
            for(int k=-2;k<=2;k++)b.rect(solid,0,.481,3.526+.116*k,w-.125,.054,flora::tint(board,.674));
        }
        int n=std::max(3,int(w/1.638));
        double step=(w-.76)/n;
        for(int i=0;i<n;i++){
            double x=step*(i-(n-1)*.5);
            b.rect(panes,x,.231,1.91,step-.034,2.434,i%3?0x31454b:0x544e41);
            b.rect(solid,x,.256,2.631,step,.103,frame);
            b.box(x-step*.5,.282,1.895,.065,.148,2.427,frame);
            if(i==1){
                b.box(x,.387,.876,.067,.144,1.502,frame);
                b.rect(solid,x,.388,1.697,.062,1.503,frame);
                for(int s:{-1,1})b.box(x+.115*s,.367,1.364,.033,.106,.566,0x01a98859);
                if(eatery||bikes)b.lettering(solid,eatery?"2699":"2661",x,.313,2.854,.538,.148,cream);
            }else if(eatery){
                const double offset=(i%2?.37:-.31);
                b.rect(solid,x,.261,1.073,step-.127,.713,0x784135);
                b.rect(solid,x,.282,1.356,step-.157,.065,rail);
                b.rect(solid,x+offset,.292,2.384,.034,.431,frame);
                b.box(x+offset,.279,2.109,.327,.145,.413,0xb54627);
                b.rect(lamps,x+offset,.363,2.086,.223,.286,0xee9f5b);
                b.rect(solid,x+offset,.372,2.009,.283,.022,clay);
                b.rect(solid,x+offset,.372,2.164,.283,.022,clay);
                b.rect(glass,x,.394,1.653,step-.079,1.799,0x80a0a9);
            }else if(bikes){
                // Rim, bottom bracket, saddle and forks of a rental bike.
                for(int s:{-1,1}){
                    V axle=b.pos(x+s*.446,.299,1.13);
                    for(int k=0;k<12;k++){
                        auto pt=[&](int t,double r){return axle+b.axis*(r*std::cos(t*pi/6.))+V(0,0,r*std::sin(t*pi/6.));};
                        solid.quad(pt(k,.314),pt(k,.277),pt(k+1,.277),pt(k+1,.314),0x202326);
                    }
                }
                auto strut=[&](double u,double z,double v,double h){
                    V a=b.pos(x+u,.317,z),d=b.pos(x+v,.317,h);
                    const V width=(d-a).cross(b.face).unit()*.021;
                    solid.quad(a+width,a-width,d-width,d+width,0xb3c05f);
                };
                strut(-.441,1.123,-.112,1.49);
                strut(-.441,1.123,.038,1.077);
                strut(.038,1.077,-.156,1.609);
                strut(.038,1.077,.292,1.483);
                strut(-.12,1.487,.292,1.483);
                strut(.446,1.124,.231,1.663);
                b.rect(solid,x-.179,.332,1.646,.218,.056,0x302c2b);
                b.rect(solid,x+.274,.332,1.661,.162,.028,0xa0977e);
            }else{
                b.rect(solid,x,.297,1.227,step-.098,.893,style==3?0x78634f:0x44484b);
                b.rect(solid,x,.309,1.691,step-.095,.058,cream);
                for(int k=-2;k<=2;k++)b.rect(solid,x+.196*k,.304,2.332,.124,.307,0x62645b);
            }
        }
        if(eatery || style==3)b.canopy(0,w-.446,1.196,board);
    };
    auto top=[&](const Elevation& b,double w){
        b.box(0,.136,4.789,w,.369,.709,stone);
        b.box(0,.203,5.13,w,.471,.116,rail);
        b.box(0,.159,5.366,w,.622,.204,cream);
        int count=int(w/1.378);
        for(int i=0;i<count;i++)b.rect(solid,w*((i+.5)/count-.5),.329,4.765,.041,.608,0x918878);
    };
    top(elevation(-33.246,113.086,pi-.011),42.074);
    top(elevation(-12.195,134.172,-turn+.004),42.512);
    bay(elevation(-17.443,112.895,pi-.011),10.407,1);
    bay(elevation(-27.953,113.009,pi-.011),10.557,3);
    bay(elevation(-12.093,118.22,-turn+.004),10.62,1);
    bay(elevation(-12.143,128.312,-turn+.004),9.521,0);
    bay(elevation(-12.183,137.749,-turn+.004),9.325,3);
    bay(elevation(-12.231,148.981,-turn+.004),13.038,2);
}
void altonJonesEntry(){
    // Return from the Denny's corner to the recessed main entry. Keep
    // the hotel soffit and an exterior colonnade at first-floor height.
    const auto b=elevation(-138.339,131.98,turn);
    constexpr RGB ink=0x303938,pale=0xe1dcd1,bronze=0x01a98859;
    b.box(0,.123,3.782,36.093,.489,.475,ink);
    b.box(0,.217,3.558,36.011,.476,.083,bronze);
    for(int i=-8;i<=8;i++){
        double x=i*2.119;
        b.rect(panes,x,.08,1.81,2.109,3.321,i<0?0x394851:0x554a3c);
        b.box(x-1.041,.132,1.831,.111,.165,3.341,ink);
        b.rect(solid,x,.179,2.612,2.122,.094,ink);
        if(i==-1){
            b.rect(solid,x,.193,1.421,.093,2.358,ink);
            for(int s:{-1,1})b.box(x+.12*s,.242,1.418,.041,.071,.84,bronze);
            b.lettering(solid,"2700",x,.151,3.012,.683,.186,pale);
        }else{
            b.box(x,.132,.511,2.103,.264,.717,ink);
            b.rect(solid,x,.193,1.13,1.953,.47,i<-3?0x704437:0x696455);
            b.rect(solid,x,.209,1.404,1.948,.038,bronze);
        }
    }
    for(int i=0;i<=5;i++){
        const double x=-17.681+i*7.074;
        b.box(x,.253,2.022,.477,.592,4.049,pale);
        b.box(x,.267,.521,.529,.636,.779,ink);
    }
    b.box(-2.14,.903,3.859,9.969,2.231,.432,ink);
    b.box(-2.14,.986,4.494,9.964,.244,.929,ink);
    print::text(printLayer,b.pos(-2.14,1.168,4.534),b.axis,"KIMPTON ALTON",8.807,.481,0xf1e2c8,false,print::Sans,.214);
    b.rect(solid,-2.14,2.032,3.827,9.928,.053,bronze);
    for(double x:{-6.57,2.27})b.box(x,1.753,1.892,.249,.249,3.632,bronze);
}

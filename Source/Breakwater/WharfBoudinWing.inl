// The east half is an oven plant, a showroom and a blind wall, with
// different bay widths from the restaurant. The extractor centres,
// raised monitor and opening follow the returns in the 2023 lidar.
{
    constexpr double stacks=46.335;
    constexpr RGB flue=0x69242729,collar=0x673a4042;
    const double leftPier=demo-pitch,rightPier=demo+pitch;
    const double opening=leftPier-41.68;
    const double centre=leftPier-.5*opening;
    box(centre,-.345,2.318,opening,.633,4.546,edge);
    ribs(41.68,leftPier,.438,4.46,-.017);
    box(centre,-.252,.336,opening,.736,.361,stone);
    box(centre,-.986,6.785,opening,.213,4.396,0x2a2c2a);
    face(glassMesh,centre,-.137,6.89,opening,4.381,0x728b92);
    for(int i=1;i<10;i++)box(41.68+opening*i*.1,-.041,6.87,.073,.166,4.36,steel);
    for(double z:{5.77,6.89,7.91})beam(centre,z,opening,.088,steel);
    for(double x:{leftPier,demo,rightPier,70.16}){
        if(x==demo)box(x,-.33,6.863,.12,.891,4.422,steel);
        else{
            box(x,-.273,4.643,.49,.796,9.273,stone);
            box(x,-.161,.395,.527,.607,.467,0x7b7e7b);
            box(x,-.118,.655,.531,.571,.036,zinc);
        }
    }
    const double muralWidth=70.16-rightPier;
    box(rightPier+.5*muralWidth,-.346,4.629,muralWidth,.653,9.213,edge);
    ribs(rightPier,70.16,.494,9.093,.013);
    box(rightPier+.5*muralWidth,-.132,.332,muralWidth,.513,.338,stone);
    box(rightPier+.5*muralWidth,.049,.542,muralWidth,.158,.088,zinc);
    box(rightPier+.5*muralWidth,.127,4.602,muralWidth,.027,.316,steel);
    ribs(rightPier+.23,69.94,4.38,4.84,.146);
    millSeal(p(65.81,.217,5.734),right,2.121,false);
    for(double x:{63.68,65.81,67.94}){
        craft::rod(solid,p(x,.074,8.546),p(x,.838,8.487),.029,steel);
        craft::rod(solid,p(x,.829,8.553),p(x,.787,8.337),.123,steel,10);
        craft::rod(glow,p(x,.787,8.337),p(x,.781,8.319),.095,ivory,10);
    }

    // Double-walled stacks with swept elbows, concentric shrouds,
    // crimped seams, brackets and dark bores under the crown.
    for(int k=-1;k<=1;k++){
        const double x=stacks+k*.891;
        craft::rod(solid,p(x,-.031,3.627),p(x,.168,3.627),.404,collar,16);
        craft::wire(solid,[&](double t){
            return p(x,.133+.624*std::sin(.5*pi*t),4.251-.624*std::cos(.5*pi*t));
        },.307,flue,7,16,right);
        craft::turn(solid,p(x,.757,0),up,16,{
            {4.251,.307,flue},{9.663,.307,collar},{9.842,.393,flue},
            {10.949,.393,collar},{10.978,.412,collar},{11.058,.412,flue},
            {11.071,.373,flue},{11.162,.353,edge},{11.162,.314,0x141618},
            {10.681,.314,0x111317},{10.681,0}});
        craft::rod(solid,p(x,.617,10.406),p(x-1.367,-.481,10.021),.022,zinc,5);
        for(double z:{4.316,5.94,7.645,9.261}){
            box(x,.214,z,.154,.587,.095,flue);
            craft::turn(solid,p(x,.757,z),up,16,{
                {-.047,.306,collar},{-.036,.329,collar},{.036,.329,edge},{.047,.306}});
            box(x,1.085,z,.049,.024,.116,edge);
        }
    }
    // Blackened roof lantern with clerestory glazing. Keep the rear
    // sign supports visible above the ridge as on the waterfront.
    box(47.12,-9.57,13.018,34.927,7.206,1.764,steel);
    box(47.12,-9.57,13.982,35.306,7.579,.196,edge);
    for(int k=-18;k<=18;k++)
        face(solid,47.12+k*.936,-5.941,13.207,.858,1.126,k%5?0x435557:0x566569);
    box(47.12,-5.92,13.214,34.617,.126,.054,steel);
    for(int j=0;j<3;j++){
        const double x=10.78+2.164*j;
        box(x,-9.811,13.238,2.089,2.416,1.602,zinc);
        for(int k=0;k<6;k++)face(solid,x,-8.577,13.806-.108*k,1.911,.062,edge);
        box(x,-9.811,14.094,2.164,2.539,.113,edge);
    }

    // Porcelain and brass casework. Draw the food illustrations on
    // the lightbox itself, with lettering and a second sheet of glass.
    const double panelX=45.91;
    box(panelX,.113,2.082,6.557,.163,1.432,steel);
    face(solid,panelX,.207,2.082,6.472,1.329,brass);
    face(solid,panelX,.214,2.082,6.409,1.278,0xe4d0ae);
    face(solid,panelX,.222,2.592,6.405,.259,0xffdfaf);
    wharf::print::text(printLayer,p(panelX,.245,2.586),right,"BOUDIN AT FISHERMAN'S WHARF",
                       5.61,.127,0x7c3827,false,wharf::print::Grotesk,.286);
    box(panelX,.108,1.354,6.544,.177,.178,steel);
    face(solid,panelX,.213,1.357,6.394,.137,0xe4d0ae);
    wharf::print::text(printLayer,p(panelX,.228,1.361),right,"ESTABLISHED 1849",2.111,.081,
                       mahogany,false,wharf::print::Grotesk,.188);
    for(int s:{-1,1}){
        V q=p(panelX+s*2.255,.075,3.121);
        craft::rod(solid,q,q+south*.327,.027,steel);
        craft::rod(solid,q+south*.334+up*.055,q+south*.306-up*.105,.084,steel);
        glow.pole(q+south*.306-up*.11,q+south*.306-up*.099,.069,ivory,8);
    }
    for(int k=-2;k<=2;k++){
        const double x=panelX+k*1.276;
        constexpr const char* legend[]={"BAKERY & CAFE","MARKET","BOUDIN","BISTRO BOUDIN","DEMONSTRATION BAKERY"};
        constexpr const char* sub[]={"Chowder in a bread bowl","Gifts & provisions","Since 1849","Waterfront dining","Watch us bake"};
        face(solid,x,.224,1.952,1.241,.978,k%2?0xeeddbb:0xf7efdc);
        wharf::print::text(printLayer,p(x,.241,1.694),right,legend[k+2],1.101,.083,0x762c25,false,wharf::print::Gothic,.037);
        wharf::print::text(printLayer,p(x,.241,1.547),right,sub[k+2],1.091,.074,0x38231a,false,wharf::print::Italic,.018);
        if(k==0){
            wharf::print::text(printLayer,p(x,.242,2.111),right,"B",.562,.407,0x134070,false,wharf::print::Slab);
            for(int s:{-1,1})for(int n=0;n<4;n++)
                face(solid,x+s*(.273+n*.022),.239,2.057+n*.044,.133,.012,enamel);
        }else{
            // Elliptical colour separations on the illustrated cards.
            auto wash=[&](double a,double b,double r,double h,int layer,RGB col){
                const V c=p(x+a,.228+.0016*layer,2.121+b);
                auto point=[&](int n){return c+right*(r*std::sin(n*pi/10.))+up*(h*std::cos(n*pi/10.));};
                for(int n=0;n<20;n++)solid.tri(c,point(n),point(n+1),col);
            };
            wash(.042,-.179,.392,.062,0,0xd2b685);
            if(k==-2){
                wash(0,0,.318,.223,1,0x97442a);wash(0,.044,.307,.184,2,0xd98b36);
                wash(0,.123,.265,.121,3,0x8c3c22);wash(0,.104,.23,.094,4,0xf4e7c3);
                for(int n=-2;n<=2;n++)wash(.071*n,.118+.036*std::sin(n*2.),.018,.012,5,0x556443);
            }else if(k==2){
                for(int j=-1;j<=1;j++){
                    wash(j*.143,j*.027,.109,.249,3+j,0xc67735);
                    for(int n=0;n<3;n++)wash(j*.143,j*.027+.137-.099*n,.071,.024,4+j,0xf4c678);
                }
            }else if(k==-1){
                face(solid,x,.232,2.138,.332,.493,0xbb8d53);
                face(solid,x,.235,2.376,.367,.042,0x704029);
                wash(0,.011,.119,.119,6,enamel);
                wharf::print::text(printLayer,p(x,.246,2.134),right,"B",.184,.144,ivory,false,wharf::print::Slab);
            }else{
                wash(0,-.164,.118,.017,1,brass);
                face(solid,x,.233,2.046,.018,.211,brass);
                wash(0,.107,.134,.152,4,0xb18853);wash(0,.088,.121,.118,5,0x792b2a);
                face(solid,x,.241,2.284,.174,.083,0xf7efdc);
            }
        }
    }
    face(glassMesh,panelX,.269,2.082,6.407,1.274,0xabc9cf);
    for(int k=-2;k<=2;k++)for(int s:{-1,1})
        craft::rod(solid,p(panelX+k*1.493,.194,2.082+s*.683),p(panelX+k*1.493,.219,2.082+s*.683),.016,zinc,6);

    auto shade=[&](double x,double width,double z,double fall,std::string_view title){
        const double reach=1.762,h=.5*width;
        V a=p(x-h,.031,z),b=p(x+h,.031,z),c=p(x+h,reach,z-fall),d=p(x-h,reach,z-fall);
        solid.quad(a,b,c,d,0xe0a31324);
        solid.quad(d-up*.018,c-up*.018,b-up*.018,a-up*.018,0x762634);
        const int seams=static_cast<int>(width/.93);
        for(int k=0;k<=seams;k++){
            const double u=x+(k/double(seams)-.5)*(width-.141);
            solid.quad(p(u-.007,.041,z+.004),p(u+.007,.041,z+.004),
                       p(u+.007,reach,z-fall+.009),p(u-.007,reach,z-fall+.009),0x7e2732);
            V root=p(u,.04,z-fall-.032);
            solid.pole(root,root+south*1.70,.025,steel,4);
        }
        solid.tri(a,d,d-south*1.729,0x842538);
        solid.tri(b,c-south*1.729,c,0xa52b31);
        face(solid,x,reach,z-fall-.127,width,.256,0xe0932533);
        face(solid,x,reach+.007,z-fall-.223,width,.026,ivory);
        wharf::print::text(printLayer,p(x,reach+.016,z-fall-.107),right,title,width-.413,.150,ivory,false,wharf::print::Grotesk,.151);
    };
    shade(demo,9.803,4.37,.739,"DEMONSTRATION BAKERY");
    shade(3.036,5.267,3.95,.88,"BAKERS HALL");
    shade(8.756,5.49,3.95,.88,"SAN FRANCISCO SOURDOUGH");
    shade(26.007,5.098,3.95,.88,"BOUDIN BAKERY");
    // Projecting double-sided cloth wayfinding, readable down Jefferson.
    const double marks[]={.286,11.73,23.48,leftPier,rightPier,70.06};
    for(int j=0;j<6;j++){
        const double x=marks[j];
        const RGB cloth[]={0xac7531,0x595b43,0x9c3029,0xc39850,0x594339,0x315b3a};
        for(double z:{4.44,7.068}){
            box(x,.141,z,.135,.149,.267,steel);
            craft::rod(solid,p(x,.122,z),p(x,1.332,z),.023,steel);
            craft::rod(solid,p(x,1.315,z),p(x,1.357,z),.043,brass);
        }
        for(int dir:{-1,1}){
            const V c=p(x+.012*dir,.775,5.754),v=south*(-dir);
            auto stripe=[&](double dx,double dy,double w,double h,double d,RGB tint){
                const V o=c+right*(dir*d)+v*dx+up*dy;
                const V u=v*(.5*w),l=up*(.5*h);
                solid.quad(o-u-l,o-u+l,o+u+l,o+u-l,tint);
            };
            stripe(0,0,.986,2.649,0,cloth[j]);
            for(int s:{-1,1}){
                stripe(s*.444,0,.012,2.592,.003,ivory);
                stripe(0,s*1.261,.879,.012,.003,ivory);
            }
            const char* run=j>=3?"Demonstration Bakery":j==2?"Bistro Boudin":"Bakers Hall";
            wharf::print::text(printLayer,c+right*(.009*dir)+v*.096,up*-1.,run,2.358,.217,ivory,false,wharf::print::Fine,.009,v);
            wharf::print::text(printLayer,c+right*(.009*dir)-v*.216,up*-1.,"B O U D I N",1.897,.111,ivory,false,wharf::print::Grotesk,.238,v);
        }
    }
}

// Included in bw::port_arch after the signwriter. The walk and camera
// bounds use these same architectural reference points in AzurePlan.h.
inline void azureLobby(Mesh& m,Mesh& glow,Mesh& panes){
    const V axis(1,0,0),out(0,1,0),up(0,0,1);
    constexpr RGB brass=0xbc985a,wood=0x906447,walnut=0x563b34,marble=0xd1c8b3;
    constexpr RGB ink=0x1d343d,teal=0x346569,linenPaint=0xc7bca7;
    constexpr double floor=azure::floor,threshold=azure::throat-azure::street;
    constexpr double ledger=azure::counter-azure::street;
    auto p=[](double x,double y,double z){return V(azure::x+x,azure::street+y,z);};
    auto box=[&](double x,double y,double z,double w,double d,double h,RGB tint){
        m.box(p(x,y,z),w,d,h,tint);
    };
    auto panel=[&](Mesh& mesh,double x,double y,double z,double w,double h,RGB tint){
        V a=p(x-w*.5,y,z-h*.5);
        mesh.quad(a,a+up*h,a+up*h+axis*w,a+axis*w,tint);
    };
    auto label=[&](V at,V dir,const char* text,double size,double spacing,RGB tint){
        int n=0;while(text[n])++n;
        for(int i=0;i<n;i++)letter(glow,at+dir*((i-.5*(n-1))*spacing),dir,size,text[i],tint);
    };
    // A tiled threshold connects to the street slab. Cove strips reflect in
    // the polished nosings. Multiple surfaces sample the warm light locally.
    box(0,-6.68,.038,10.9,7.82,.178,0x655645);
    for(int i=0;i<14;i++)for(int j=0;j<10;j++){
        double x=(i-7)*.77,y=-2.79-(j+1)*.77;
        const RGB tint=(i==2 || i==11 || j==1 || j==8)?0x607575:
                       (i+j)%2?0xbdb3a0:0xbac0ba;
        V a=p(x,y,floor),b=a+axis*.765;
        m.quad(a,b,b+out*.765,a+out*.765,tint);
        V c=a+up*(3.4-floor);
        m.quad(c,c+out*.77,c+out*.77+axis*.77,c+axis*.77,linenPaint);
    }
    // Recessed centre field and stepped perimeter coffers.
    for(int k:{-1,1}){
        box(k*4.76,-6.64,3.286,1.28,7.78,.25,walnut);
        glow.box(p(k*4.1,-6.64,3.303),.038,7.64,.079,0xebad70);
        box(k*4.095,-6.64,3.19,.118,7.62,.107,brass);
        box(0,-6.61+k*3.342,3.286,8.236,.916,.25,walnut);
        glow.box(p(0,-6.61+k*2.87,3.303),8.162,.034,.079,0xebad70);
        box(0,-6.61+k*2.868,3.19,8.187,.101,.107,brass);
    }
    // Both sides of the entrance must read when walking out. A vertical
    // diffuser on the jamb and a brass strip carry the eye to the exit.
    for(int k:{-1,1}){
        box(k*3.305,threshold+.082,1.729,4.39,.164,3.27,teal);
        box(k*1.134,threshold+.06,1.361,.15,.293,2.52,walnut);
        box(k*1.067,threshold+.06,1.361,.02,.33,2.493,brass);
        glow.box(p(k*1.173,threshold-.104,1.443),.056,.043,1.928,0xffda99);
        box(k*1.211,-2.574,1.325,.152,.538,2.41,wood);
        box(k*1.238,-2.259,1.41,.047,.14,2.56,brass);
        for(int j=0;j<5;j++)box(k*(1.45+j*.819),threshold-.021,1.434,.041,.065,2.614,wood);
        box(k*3.273,threshold-.064,.238,4.178,.125,.224,walnut);
        box(k*3.273,threshold-.058,2.743,4.178,.132,.106,brass);
    }
    box(0,threshold+.066,2.935,2.356,.229,.936,walnut);
    label(p(0,threshold+.202,2.681),axis,"LOBBY",.195,.243,0xffde99);
    label(p(0,threshold-.073,2.717),axis*-1.,"EXIT",.153,.202,0xffdc9e);
    // Lit entrance lettering below the street transom, visible through
    // the canopy. No suspended sign or handle intersects the clear path.
    box(0,-.191,2.411,1.66,.09,.29,ink);
    for(int k:{-1,1})box(k*.671,-.191,2.613,.026,.027,.151,brass);
    label(p(0,-.132,2.424),axis,"LOBBY",.159,.258,0xffe4af);

    // Wrapped panelling and vertical light washes behind the reception bar.
    for(int j=-7;j<=7;j++){
        box(j*.719,-10.492,1.742,.718,.162,3.28,j%2?walnut:0x815739);
        for(int k=0;k<5;k++)
            box(j*.719+(k-2)*.136,-10.393,1.728,.064,.064,3.18,wood);
    }
    box(0,-10.332,1.997,4.61,.106,1.862,brass);
    box(0,-10.263,1.997,4.524,.066,1.772,ink);
    // Inlaid sun, three rippling wave crests and individual lettering.
    for(int i=0;i<18;i++){
        auto rim=[&](int j){return p(.255*std::cos(j*pi/18),-10.211,2.494+.255*std::sin(j*pi/18));};
        glow.tri(p(0,-10.211,2.494),rim(i+1),rim(i),0xfec780);
    }
    for(int j=0;j<3;j++)panel(glow,0,-10.212,2.466-.035*j,.715-.128*j,.014,0xf2bd7a);
    label(p(0,-10.199,2.061),axis,"AZURE",.391,.564,0xe7cca2);
    label(p(0,-10.189,1.652),axis,"SEAFRONT HOTEL",.124,.178,0xcba270);
    for(int k:{-1,1}){
        panel(m,1.8*k,-10.182,2.06,.575,.024,brass);
        // Twenty key cubbies, with unequally spaced ivory key tags.
        double x=k*3.32;
        box(x,-10.214,1.905,1.546,.342,1.413,walnut);
        for(int j=0;j<4;j++)for(int i=0;i<5;i++){
            double dx=x+.289*(i-2),z=1.905+(j-1.5)*.32;
            panel(m,dx,-10.031,z,.254,.274,0x211d1a);
            panel(m,dx,-10.017,z-.091,.099,.037,brass);
            if((j*7+i+2*k)%3)panel(m,dx-.024,-10.009,z+.024,.055,.109,0xc9b68f);
        }
        glow.box(p(x,-9.998,2.665),1.572,.084,.042,0xffc27e);
        for(double u:{2.435,4.41}){
            m.pole(p(k*u,-10.245,1.193),p(k*u,-10.245,2.742),.112,brass,10);
            glow.pole(p(k*u,-10.167,1.231),p(k*u,-10.167,2.69),.09,0xf7c384,10);
        }
    }
    // Reception is an island: marble returns, fluted walnut face, kickplate,
    // subtle underlighting, a register, binders, correspondence and service bell.
    box(0,ledger-.514,.605,4.604,.898,.944,walnut);
    for(int j=-22;j<=22;j++)box(j*.099,ledger-.057,.664,.067,.064,.728,wood);
    box(0,ledger-.503,.209,4.647,.934,.143,brass);
    box(0,ledger-.506,1.136,4.888,1.012,.127,marble);
    box(0,ledger-.495,1.073,4.846,.953,.026,brass);
    glow.box(p(0,ledger-.025,1.035),4.562,.027,.024,0xf9b772);
    for(int k:{-1,1})box(k*2.352,ledger-.506,.623,.174,1.012,.978,marble);
    const double top=1.2;
    box(-1.31,-8.572,top+.023,.446,.366,.042,ink);
    box(-1.31,-8.572,top+.124,.112,.107,.214,brass);
    box(-1.31,-8.572,top+.334,.615,.059,.38,ink);
    panel(m,-1.31,-8.535,top+.36,.119,.052,brass);
    box(-.295,-8.373,top+.033,.644,.374,.066,0x8d452e);
    for(int k:{-1,1})box(-.295+k*.152,-8.373,top+.073,.293,.353,.019,linen);
    m.pole(p(-.192,-8.27,1.295),p(.017,-8.48,1.295),.012,ink,6);
    V bell=p(.417,-8.329,top);
    m.pole(bell,bell+up*.031,.102,ink,12);
    for(int j=0;j<12;j++){
        auto rim=[&](int n,double r,double h){
            return bell+V(r*std::cos(n*pi/6),r*std::sin(n*pi/6),h);
        };
        m.quad(rim(j,.087,.031),rim(j+1,.087,.031),rim(j+1,.068,.085),rim(j,.068,.085),brass);
        m.tri(rim(j,.068,.085),rim(j+1,.068,.085),bell+up*.111,brass);
    }
    m.pole(bell+up*.102,bell+up*.138,.023,brass,8);
    for(int i=0;i<4;i++)
        m.box(p(1.148+.015*i,-8.614,top+.03+i*.06),.482,.383,.057,i%2?0xe2bc7c:teal,.061*i);
    // Brass ring light above the open carpet. Shallow staggered glass fins
    // surround warm diffusers, each suspended from a separate drop.
    auto ring=[](double a,double r,double z){return V(azure::x+r*std::cos(a),-15.86+r*std::sin(a),z);};
    for(int layer=0;layer<2;layer++){
        const int count=layer?18:30;
        const double h=layer?2.539:2.76,r=layer?.624:1.079;
        for(int j=0;j<count;j++){
            double a=2*pi*j/count,b=2*pi*(j+1)/count;
            V left=ring(a,r,h),right=ring(b,r,h);
            m.quad(left,right,right+up*.102,left+up*.102,brass);
            m.quad(left,ring(a,r-.077,h),ring(b,r-.077,h),right,brass);
            const V point=ring(.5*(a+b),r-.032,h);
            glow.pole(point-up*(.084+.043*(j%2)),point+up*.053,.056,0xffd394,6);
            if(j%(count/3)==0)m.pole(left+up*.101,ring(a,r,3.411),.017,brass,5);
        }
    }
    // Cut-pile rug with a double border and a stylised compass rose.
    auto rug=[&](double x,double y,double w,double d,double z,RGB tint){
        V a=p(x-w*.5,y-d*.5,z),b=a+axis*w;
        m.quad(a,b,b+out*d,a+out*d,tint);
    };
    rug(0,-5.694,4.633,3.548,.143,0xe0405d72);
    rug(0,-5.694,4.469,3.401,.146,0xe0b58e55);
    rug(0,-5.694,4.366,3.302,.149,0xe0537776);
    rug(0,-5.694,4.27,3.196,.152,0xe0405d72);
    for(int j=0;j<16;j++){
        auto polar=[&](double a,double r){return p(r*std::cos(a),-5.694+r*std::sin(a),.156);};
        const double a=j*pi/8,r=j%2?.58:.993;
        m.tri(polar(a,0),polar(a-.154,.305),polar(a,r),0xe0b58e55);
        m.tri(polar(a,0),polar(a,r),polar(a+.154,.305),0xe0537776);
    }
    // Reading alcoves face each other across the rug. Each has its own
    // framed mirror, upholstered banquette, side light and planted urn.
    for(int k:{-1,1}){
        for(int j=0;j<9;j++){
            double y=-3.267-j*.853;
            box(k*5.365,y,1.748,.158,.853,3.28,teal);
            box(k*5.235,y-.412,1.689,.123,.031,3.123,brass);
            box(k*5.192,y,.382,.201,.848,.498,walnut);
        }
        box(k*5.132,-5.992,1.882,.127,3.766,1.721,brass);
        box(k*5.06,-5.992,1.882,.073,3.684,1.642,walnut);
        panes.box(p(k*5.013,-5.992,1.882),.054,3.56,1.532,0x667779);
        for(int j=-2;j<=2;j++)box(k*4.974,-5.992+j*.681,1.882,.034,.032,1.511,brass);
        box(k*4.501,-5.992,.305,1.066,3.566,.344,walnut);
        box(k*4.956,-5.992,.796,.178,3.537,.641,textiles[k+1]);
        box(k*4.482,-5.992,.476,.991,3.511,.193,textiles[k+1]);
        for(int j=-2;j<=2;j++){
            V a=p(k*4.479,-5.992+j*.662,.58);
            pillow(m,a,axis*.446,out*.322,up*.091,textiles[k+1]);
            pillow(m,a+axis*(k*.321)+up*.318,axis*.106,out*.322,up*.329,textiles[k+1]);
        }
        for(int j:{-1,1}){
            box(k*4.469,-5.992+j*1.721,.581,1.063,.158,.553,wood);
            const V a=p(k*4.534,-5.992+j*1.212,.864);
            pillow(m,a,axis*.112,out*.241,up*.236,0xe0b58e55);
            const V post=p(k*4.824,-5.992+j*2.119,floor);
            m.pole(post,post+up*.066,.243,brass,12);
            m.pole(post,post+up*1.782,.028,brass,8);
            glow.pole(post+up*1.426,post+up*1.879,.254,0xf8c481,16);
            for(double h:{1.419,1.877})m.pole(post+up*h,post+up*(h+.022),.262,brass,16);
        }
        const V base=p(k*(azure::table+.452),-5.998,floor);
        m.pole(base,base+up*.055,.289,marble,16);
        m.pole(base,base+up*.417,.064,brass,12);
        m.pole(base+up*.396,base+up*.438,.443,brass,20);
        m.pole(base+up*.437,base+up*.48,.452,marble,20);
        m.box(base+up*.508,.349,.294,.056,teal,.312*k);
        m.box(base+up*.561,.38,.24,.049,0xcead88,.128*k);
        // Luggage, leather trim and extended handles beside the front desk.
        double u=3.158*k,v=-8.578;
        for(int j=0;j<2;j++){
            double c=u+k*.567*j,d=v+.246*j,h=.743-.166*j;
            RGB tint=j==0?0x64382d:0x35414b;
            for(int t:{-1,1}){
                m.pole(p(c+t*.168-.041,d,.198),p(c+t*.168+.041,d,.198),.066,ink,8);
                box(c+t*.112,d-.085,.965,.022,.022,.741,brass);
            }
            box(c,d-.085,1.348,.29,.047,.055,walnut);
            box(c,d,.235+h*.5,.502,.335,h,tint);
            for(int t:{-1,1})box(c+t*.136,d,.235+h*.5,.034,.347,h+.01,0xb27b4e);
            box(c,d+.184,.235+h*.79,.113,.018,.092,brass);
        }
        V pot=p(k*4.262,-9.182,floor);
        m.pole(pot,pot+up*.586,.351,0x9a5637,14);
        m.pole(pot+up*.571,pot+up*.668,.376,brass,14);
        m.pole(pot+up*.665,pot+up*.69,.308,walnut,14);
        strelitzia(m,pot+up*.683,1.114,13+k);
    }
}

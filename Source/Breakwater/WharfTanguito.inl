// Tanguito is described as an Argentine food truck in the district's
// dining guide. The survey return is the canopy and sheltered patio,
// rather than a continuous run of glazed restaurant doors. Truck,
// colours, patio furniture and awnings here are an exterior study.
void tanguito(){
    const auto b=elevation(-136.531,45.07,turn);
    constexpr RGB maroon=0x8a251b,navy=0x233843,canopy=0xe035718d,white=0xe8e4cd,
        painted=0x0179a9b7,chrome=0x019ea49f,oak=0x906447;
    b.box(0,-6.38,.137,17.61,12.85,.047,0xbebbb3);
    b.box(0,-10.721,1.813,17.603,5.254,3.533,0xd8c7a8);
    b.box(0,-10.741,3.654,17.734,5.544,.142,0x474945);
    // Truck facing the waterfront, viewed from Jones.
    constexpr double x=-3.17;
    b.box(x,-1.977,1.809,6.604,2.422,2.618,0x01dfdfd4);
    b.box(x,-1.948,3.154,6.719,2.543,.139,chrome);
    b.box(x+.527,-1.812,3.408,1.761,1.133,.413,0x868d8a);
    for(int i=-3;i<=3;i++)b.rect(solid,x+.527+i*.204,-1.229,3.408,.127,.269,navy);
    b.box(x-4.016,-1.949,1.227,1.659,2.299,1.474,painted);
    b.box(x-4.837,-1.915,.646,.229,2.455,.217,chrome);
    b.box(x-3.783,-1.949,2.728,1.283,2.343,.18,painted);
    V r=b.pos(x-4.783,-.856,1.829),l=b.pos(x-4.392,-.856,2.694);
    panes.quad(r,l,l-b.face*2.207,r-b.face*2.207,0x1e3134);
    b.rect(panes,x-3.796,-.789,2.29,1.097,.802,0x273641);
    hardware.pole(r,l,.068,chrome,7);
    for(double u:{x-3.896,x+1.844,x+2.626}){
        hardware.pole(b.pos(u,-1.212,.546),b.pos(u,-.704,.546),.391,0x1f2020,15);
        hardware.pole(b.pos(u,-.701,.546),b.pos(u,-.673,.546),.229,chrome,13);
        b.rect(solid,u,-.661,.546,.129,.105,navy);
    }
    b.box(x,-.759,.883,6.596,.058,.586,painted);
    b.rect(solid,x,-.719,.959,6.594,.094,white);
    b.rect(solid,x-.367,-.731,1.911,4.203,1.182,navy);
    b.rect(solid,x-.367,-.723,2.236,4.02,.447,0x4d4031);
    b.rect(lamps,x-.367,-.701,2.422,3.953,.055,0xffe4b8);
    b.box(x-.367,-.431,1.305,4.327,.788,.106,chrome);
    b.box(x-.367,-.268,2.559,4.413,1.256,.102,painted);
    for(int n:{-1,1}){
        double u=x-.367+n*2.091;
        hardware.pole(b.pos(u,-.752,1.422),b.pos(u,.291,2.546),.029,steel,5);
    }
    for(int n=0;n<7;n++){
        const double u=x+.412+n*.157;
        b.box(u,-.356,1.479,.086,.094,.242,n%2?maroon:0xc99e47);
        b.box(u,-.356,1.625,.04,.048,.076,white);
    }
    b.rect(solid,x+2.487,-.712,1.843,1.212,1.301,maroon);
    const char* menu[]={"EMPANADAS","BEEF","CHICKEN","SPINACH","BURGERS","CHIMICHURRI"};
    for(int j=0;j<6;j++)b.lettering(solid,menu[j],x+2.487,-.686,2.329-j*.179,1.02,j==0?.148:.094,white);
    b.lettering(solid,"GRILL   &   EMPANADAS",x-.131,-.716,2.879,4.619,.224,navy);
    b.rect(solid,x-.481,-.713,2.231,3.617,.297,0x36291f);
    b.lettering(solid,"ORDER HERE",x-.481,-.689,2.233,1.718,.134,white);
    for(int i=-3;i<=0;i++){
        const double u=x+.297+i*.456;
        b.rect(solid,u,-.708,1.844,.417,.594,0xaaa282);
        b.rect(solid,u,-.692,1.845,.377,.545,i%2?0x773026:0x75553a);
        for(int j=0;j<6;j++)b.rect(solid,u,-.672,2.029-j*.067,.298-(j%3)*.036,.018,white);
    }
    // A painted windbreak across the back of the dining area and the
    // Jones return. Keep the canvas transparent openings between them.
    auto windbreak=elevation(-132.391,53.721,pi);
    windbreak.box(0,-.041,1.743,7.992,.106,3.184,0x725a44);
    for(int i=0;i<25;i++){
        double u=-3.819+i*.318;
        windbreak.rect(solid,u,.028,1.727,.301,3.128,i%3?0x906447:0x94684b);
    }
    windbreak.box(0,.041,2.28,5.137,.129,1.102,0x253e4f);
    windbreak.rect(solid,0,.117,2.278,5.017,.999,white);
    windbreak.lettering(solid,"EMPANADAS",0,.132,2.418,4.689,.442,maroon);
    windbreak.lettering(solid,"HAND MADE",0,.131,2.031,3.48,.189,navy);
    for(int i=0;i<3;i++){
        b.rect(solid,4.322,-8.059,1.044+i*.738,8.379,.738,i%2?white:0x4785a0);
    }
    for(int k=0;k<24;k++){
        auto point=[&](int j,double r){const double a=j*pi/12.;return b.pos(4.322+r*std::cos(a),-8.04,1.782+r*std::sin(a));};
        solid.tri(b.pos(4.322,-8.04,1.782),point(k,.282),point(k+1,.282),0xd49b2e);
        if(k%2)solid.tri(point(k,.301),point(k+1,.301),point(k,.437),0xd49b2e);
    }
    // Three tensile panels with scalloped edges, stay rods
    // and turned-down end triangles. Maintain the Jones clear width.
    for(int j=0;j<3;j++){
        const double a=-8.781+5.838*j;
        for(int i=0;i<14;i++){
            const double d=5.838/14.,u=a+i*d;
            RGB tint=i%2?canopy:0xe0e5debf;
            V p=b.pos(u,.293,3.421),q=b.pos(u+d,.293,3.421);
            V f=b.pos(u,-2.967,4.406),g=b.pos(u+d,-2.967,4.406);
            solid.quad(f,p,q,g,tint);solid.quad(f,g,b.pos(u+d,-7.881,3.369),b.pos(u,-7.881,3.369),tint);
            b.rect(solid,u+d*.5,.293,3.283,d,.279,tint);
            solid.tri(p-V(0,0,.273),q-V(0,0,.273),(p+q)*.5-V(0,0,.362),tint);
        }
        b.box(a,.193,1.768,.104,.112,3.277,navy);
        hardware.pole(b.pos(a,.278,3.398),b.pos(a,-2.998,4.379),.048,steel,6);
        b.box(a+2.919,.185,3.374,5.839,.128,.12,navy);
        if(j==0 || j==2){
            V t=b.pos(a,-2.949,4.391)+b.axis*(j?5.838:0.);
            solid.tri(t,b.pos(j?8.733:a,.291,3.384),b.pos(j?8.733:a,-7.91,3.368),canopy);
        }
    }
    b.box(8.732,.193,1.766,.105,.12,3.286,navy);
    b.box(-1.211,.321,3.729,11.054,.218,1.193,navy);
    b.rect(solid,-1.211,.443,3.729,10.894,1.045,painted);
    b.rect(solid,-1.211,.463,3.729,10.761,.827,white);
    print::text(printLayer,b.pos(-2.749,.484,3.725),b.axis,"TANGUITO",7.311,.684,maroon,false,print::Slab,.146);
    b.lettering(solid,"ARGENTINE",2.497,.481,3.924,2.374,.214,navy);
    b.lettering(solid,"GRILL",2.497,.481,3.583,2.381,.245,navy);
    for(int j=-1;j<=1;j++)shopLight(b,-1.211+3.913*j,.381,4.343);
    for(int j=0;j<3;j++){
        auto p=b.pos(1.671+j*2.61,-2.52,0.);
        patioTable(p.x,p.y,false,white);
        b.box(1.682+j*2.679,-.027,.664,2.622,.112,.952,navy);
        b.box(1.682+j*2.679,-.044,1.183,2.662,.193,.105,oak);
        for(int i=-5;i<=5;i++)b.rect(solid,1.682+j*2.679+i*.236,.049,.684,.218,.839,i%2?oak:0x94684b);
    }
    for(double u:{-.392,2.492,5.486,8.13}){
        hardware.pole(b.pos(u,-1.799,3.937),b.pos(u,-1.799,2.79),.015,navy,4);
        hardware.pole(b.pos(u,-1.799,2.868),b.pos(u,-1.799,2.743),.178,navy,10);
        lamps.pole(b.pos(u,-1.799,2.74),b.pos(u,-1.799,2.633),.077,0xffd888,7);
    }
}

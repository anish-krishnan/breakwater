// Mason Street gable. Keep a shallow, closed display section even where
// the deep building mass returns behind the glass. Truss rods, the stair
// and the atrium frame sit between a dark lining and the outer glazing.
{
    constexpr double end=70.4;
    auto g=[&](double u,double z,double d){return p(end,-depth*.5-u,z)+right*d;};
    auto panel=[&](Mesh& layer,double a,double b,double bottom,double za,double zb,double d,RGB tint){
        layer.quad(g(a,bottom,d),g(a,za,d),g(b,zb,d),g(b,bottom,d),tint);
    };
    auto rake=[](double t){return 12.822-.405*std::abs(t);};
    auto member=[&](double u,double z,double d,double width,double h,double thickness,RGB tint){
        solid.box(g(u,z,d),thickness,width,h,tint);
    };
    box(end-.10,-depth*.5,4.89,.20,depth,9.78,stone);
    panel(solid,-9.65,9.65,.12,9.79,9.79,.014,stone);
    solid.tri(g(-9.65,9.79,.014),g(0,ridge,.014),g(9.65,9.79,.014),stone);
    member(0,.319,.127,19.344,.396,.224,0x8b887f);
    member(0,.557,.161,19.346,.079,.218,edge);
    for(int hand:{-1,1}){
        for(int i=0;i<24;i++){
            const double l=hand*(3.23+i*.231),r=l+hand*.231;
            const double a=std::min(l,r), b=std::max(l,r);
            panel(solid,a,b,4.4,rake(a),rake(b),.042,zinc);
            panel(solid,a,a+.048,4.4,rake(a),rake(a+.048),.067,0x697174);
        }
        const double u=hand*6.031;
        panel(solid,u-2.7,u+2.7,.501,4.08,4.08,.072,0x474a45);
        for(int j=0;j<2;j++){
            V root=g(u-2.564,.578+1.714*j,.137);
            V extent=g(u+2.546,2.291+1.714*j,.137)-root;
            solid.pole(root,root+extent,.089,steel,4);
            solid.pole(root+up*.739,root+extent+up*.739,.037,steel,4);
            for(int k=0;k<16;k++){
                V q=root+extent*(k/16.);
                solid.box(q,.107,.342,.057,edge);
                if(k%2==0)solid.pole(q,q+up*.735,.024,steel,4);
            }
        }
        for(int j=-2;j<=2;j++){
            double v=u+j*.94;
            panel(solid,v-.387,v+.387,3.294,3.938,3.938,.089,j%2?0x617177:0x586568);
            panel(glow,v-.345,v+.345,3.759,3.812,3.812,.112,0xffdfa7);
        }
        panel(glassMesh,u-2.704,u+2.704,.503,4.082,4.082,.249,window);
        for(int i=0;i<=7;i++)member(u+(i-3.5)*.769,2.327,.272,.068,3.582,.114,steel);
        for(double z:{.596,1.626,2.816,3.96})member(u,z,.275,5.464,.085,.143,steel);
        member(u,4.157,.226,5.582,.302,.372,steel);
        member(u,4.388,.195,5.712,.142,.409,edge);
        for(int j=0;j<4;j++){
            const double a=hand*7.62-1.115+j*.558,b=a+.558;
            panel(solid,a,b,4.815,rake(a),rake(b),.084,j%3?0x435156:0x414d53);
            panel(glassMesh,a,b,4.815,rake(a),rake(b),.242,window);
            double h=rake(a)-4.815;
            member(a,4.815+h*.5,.252,.079,h,.136,steel);
            if(j==3)member(b,4.815+h*.5,.252,.076,h,.136,steel);
        }
        for(double z:{4.861,5.92,6.984,8.026})
            member(hand*7.62,z,.269,2.298,.063,.138,steel);
        member(hand*4.773,4.594,.116,.148,8.004,.141,edge);
        member(hand*9.204,4.789,.074,.753,9.318,.136,stone);
        member(hand*3.027,5.466,.081,.438,10.641,.153,stone);
        solid.pole(g(hand*2.699,6.629,.14),g(.031*hand,12.668,.14),.103,steel,4);
        solid.pole(g(hand*2.699,11.615,.141),g(.031*hand,9.518,.141),.076,steel,4);
        solid.pole(g(hand*2.828,11.708,.279),g(.006*hand,12.822,.279),.079,steel,4);
        solid.pole(g(hand*8.839,9.247,.269),g(hand*6.421,10.217,.269),.086,steel,4);
        solid.pole(g(hand*9.848,9.657,.243),g(0,13.691,.243),.176,edge,4);
    }
    for(int i=0;i<10;i++){
        const double a=-2.763+i*.5526,b=a+.5526,h=rake(a)-6.763;
        panel(solid,a,b,6.763,rake(a),rake(b),.026,i%4?0x2b383d:0x343737);
        panel(glassMesh,a,b,6.763,rake(a),rake(b),.245,window);
        member(a,6.763+h*.5,.264,.067,h,.138,steel);
        if(i==9)member(b,6.763+h*.5,.264,.077,h,.138,steel);
        panel(glow,a+.059,b-.059,10.75,10.787,10.787,.089,0xc8a977);
    }
    for(double z:{6.811,8.035,9.232,10.461,11.578})member(0,z,.262,5.581,.103,.156,steel);
    member(0,6.526,.153,5.766,.448,.338,edge);
    panel(solid,-2.812,2.812,.48,6.252,6.252,.029,steel);
    for(int j=-3;j<=3;j++){
        const double a=j*.792;
        panel(solid,a-.344,a+.344,.61,5.846,5.846,.051,j%2?0x555c59:0x536263);
        member(a,5.619,.116,.597,.067,.057,zinc);
    }
    panel(glassMesh,-2.812,2.812,.479,6.257,6.257,.147,window);
    for(double z:{.535,2.768,4.069,5.917})member(0,z,.193,5.728,.116,.186,steel);
    // Protective pipe rail and the restricted feed connection.
    for(int j=-2;j<=2;j++){
        const V q=g(j*.972,.159,.521);
        craft::rod(solid,q,q+up*.947,.039,steel);
        craft::rod(solid,q,q+up*.121,.077,edge);
    }
    for(double z:{.59,1.102})craft::rod(solid,g(-1.974,z,.521),g(1.974,z,.521),.038,steel);
    const V nozzle=p(69.933,.169,1.195);
    craft::rod(solid,nozzle-south*.074,nozzle+south*.114,.118,edge,12);
    craft::rod(solid,nozzle+south*.114,nozzle+south*.168,.096,enamel,12);
    for(int hand:{-1,1}){
        const V dir=right*(.83*hand)+south*.557;
        craft::rod(solid,nozzle,nozzle+dir*.221,.049,brass);
        craft::rod(solid,nozzle+dir*.172,nozzle+dir*.241,.064,enamel);
    }
    face(solid,69.929,.178,1.452,.33,.115,ivory);
    wharf::print::text(printLayer,p(69.929,.188,1.454),right,"FDC",.242,.067,0x942226,false,wharf::print::Gothic,.114);
}

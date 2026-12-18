// Beyond the Taylor driving limit, the vehicle apron angles past the
// octagon. The kerb alignment is estimated from the 2023 road returns.
void shedApproach(){
    constexpr RGB white=0xdad6cb,iron=0x373d3f,red=0x9a3b32;
    const auto road=elevation(.023,-43.497,.193);
    auto line=[&](double u,double v,double w,double length,double z,RGB color){
        street.quad(road.pos(u,v,z),road.pos(u+w,v,z),road.pos(u+w,v-length,z),road.pos(u,v-length,z),color);
    };
    // The port road is asphalt, with a marked crossing beside the museum.
    street.quad({-4.39,-42.864,.009},{4.39,-42.864,.009},{4.39,-43.51,.164},{-4.39,-43.51,.164},0x616164);
    line(-4.367,-3.69,8.731,47.773,.164,0x626264);
    street.quad({-4.39,-43.51,.164},{4.39,-43.51,.164},road.pos(4.364,-3.69,.164),road.pos(-4.367,-3.69,.164),0x616164);
    for(int side:{-1,1}){
        const double x=side*4.361;
        road.box(x,-27.56,.217,.151,47.729,.144,0xb1a89a);
        for(int j=0;j<4;j++){
            road.box(x,-8.041-12.74*j,.241,.17,5.119,.117,red);
            if(j>0){
                road.box(x-side*.317,-5.841-12.74*j,.184,.448,.839,.027,iron);
                for(int k=0;k<5;k++)road.box(x-side*.317,-5.841-12.74*j+.141*(k-2),.202,.382,.033,.021,0x818689);
            }
        }
        line(x-side*.27,-3.782,-side*.092,47.432,.187,0xaca899);
    }
    for(int j=0;j<4;j++)line(-.08,-5.47-j*9.415,.151,4.237,.186,0xb49e56);
    for(int j=0;j<10;j++)line(-3.883+.842*j,-39.92,.391,2.13,.186,white);
    for(int j=0;j<5;j++){
        double x=4.883,y=-8.361-2.737*j;
        road.box(x,y,.641,.151,.151,.98,iron);
        road.box(x,y,.988,.166,.165,.112,0xddcfa1);
    }
    // The asphalt turns parallel to the bulkhead. A hatched aisle leads
    // to the museum doors and the public crossing beside the freight bay.
    const auto front=elevation(3.95,-113.85,.1897);
    street.quad(front.pos(-28,4.689,.171),front.pos(29.,4.689,.171),
                front.pos(29.,20.117,.171),front.pos(-28,20.117,.171),0x616164);
    for(int i=0;i<18;i++)front.box(-8.195,5.88+i*.731,.185,2.432,.253,.014,white);
    for(int s:{-1,1}){
        front.box(-8.195+1.284*s,12.536,.187,.091,14.869,.016,white);
        front.box(3.416+16.73*s,4.716,.242,21.706,.314,.211,0xc2b9a6);
    }
    for(int j=-5;j<=5;j++){
        if(j==0 || j==-2)continue;
        double x=4.138*j+.764;
        front.box(x,4.53,.665,.193,.194,1.095,0x898988);
        front.box(x,4.53,1.108,.223,.224,.083,0xafb5b6);
    }
    front.box(3.211,4.676,.188,4.732,.574,.051,0xd3a553);
    for(int s:{-1,1}){
        const auto gate=elevation(3.95+s*19.142,-104.535+3.673*s,.1897);
        for(int j=-2;j<=2;j++){
            gate.box(j*1.846,0,.692,.072,.098,1.125,0x625e5a);
            gate.box(j*1.846,0,.207,.069,.667,.124,zinc);
        }
        for(int j=-12;j<=12;j++)gate.rect(solid,j*.291,0,.761,.036,.822,zinc);
        for(double z:{.351,1.185})gate.box(0,0,z,7.439,.094,.075,zinc);
        gate.box(0,.046,.75,1.31,.062,.726,0xf1eade);
        gate.lettering(solid,"NO PARKING",0,.093,.771,1.222,.169,0xab362b);
    }
    // The public restrooms open to the pedestrian side of the loading bay.
    for(double x:{-11.281,9.531}){
        front.box(x,2.644,.724,.651,.638,1.178,x<0?0x405443:0x255373);
        front.box(x,2.669,1.271,.695,.694,.157,0x2e4147);
        front.rect(solid,x,2.991,.926,.464,.149,0xd5cdba);
        for(int j=-1;j<=1;j++)front.rect(solid,x+.156*j,2.978,.552,.055,.398,0x24353a);
    }
    // Bell lamps form two staggered rows on the Little Embarcadero side.
    // Approximate mounting heights and spacing from USGS returns.
    // Offset the two western posts to clear the straightened kerb.
    const V sites[]={{8.36,-45.17,5.16},{9.69,-53.77,5.47},{11.79,-64.5,5.611},
        {20.45,-75.33,5.511},{31.29,-72.91,5.524},{42.19,-70.59,5.312},
        {24.86,-87.83,5.22},{34.08,-85.91,5.151},{45.06,-83.71,5.333},
        {1.218,-79.923,5.01},{-3.174,-56.081,4.992}};
    for(auto pos:sites){
        V arm=(pos.x<13.?V(.909,.192,0):V(.188,-.981,0));
        const V base(pos.x,pos.y,.141);
        hardware.pole(base,pos,.084,iron,7);
        hardware.pole(base,base+V(0,0,.652),.16,iron,7);
        hardware.pole(base+V(0,0,.651),base+V(0,0,.773),.137,0x525a58,7);
        V top=pos+arm*.757-V(0,0,.137);
        const V elbow=pos+arm*.477+V(0,0,.091);
        hardware.pole(pos-V(0,0,.193),elbow,.057,iron,5);
        hardware.pole(elbow,top,.058,iron,5);
        hardware.pole(top,top-V(0,0,.261),.061,iron,5);
        for(int k=0;k<8;k++){
            auto rim=[&](int j,double r,double h){
                return top+V(r*std::cos(j*pi*.25),r*std::sin(j*pi*.25),-h);
            };
            hardware.quad(rim(k,.091,.242),rim(k+1,.091,.242),rim(k+1,.271,.452),rim(k,.271,.452),iron);
            lamps.tri(rim(k+1,.202,.457),rim(k,.202,.457),top-V(0,0,.594),0xefdeb0);
        }
    }
}
// Guardwork and cold-storage staging on the working (Shed B) side.
// Keep the apron open, with the loading rail wholly above the quay.
void shedGuard(){
    constexpr RGB beam=0x4a5352;
    auto edge=elevation(-85.,-96.43,0.);
    for(int i=-12;i<=12;i++){
        double x=i*4.187;
        edge.box(x,0,.798,.171,.151,1.318,beam);
        edge.box(x,0,.281,.278,.223,.334,0x746d62);
        edge.box(x,0,1.423,.186,.187,.093,0x887966);
        if(i==12)continue;
        for(double z:{.588,.951,1.317})edge.box(x+2.0935,0,z,4.188,.068,.057,beam);
        if(i%4==1 || i%4==-1){
            edge.rect(solid,x,.094,.923,.778,.579,0xeae6dc);
            edge.rect(solid,x,.108,1.114,.762,.148,0xb73c2e);
        }
    }
    for(int j=0;j<4;j++){
        const auto access=elevation(-115.+20.952*j,-100.46,0.);
        access.box(0,0,3.419,.168,.172,6.546,beam);
        access.box(0,0,6.669,1.723,.287,.125,beam);
        for(int s:{-1,1}){
            access.box(s*.65,.068,6.809,.658,.362,.421,0x565758);
            access.rect(solid,s*.65,.261,6.829,.564,.339,0xcdc6ae);
        }
    }
}

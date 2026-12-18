// Awnings on the dining faces have overhanging corners and a scalloped
// edge. The order window has a short projection with broad white hems.
void hutAwning(const Elevation& b,int side){
    const bool order=side==2;
    const bool broad=side==1 || side==3 || side==7 || side==4;
    const double reach=order?1.747:side==1?1.598:broad?3.113:1.536;
    const double width=order?6.948:broad?8.582:7.462;
    const double drop=order?3.028:side==1?2.903:2.645;
    const RGB paint=0xe0175597;
    const int steps=order?24:40;
    auto path=[&](int j,double depth,double z){
        const double u=(double(j)/steps-.5);
        return b.pos(u*(6.754+(width-6.754)*depth),.076+depth*reach,z);
    };
    auto hem=[&](int j,double dz){
        double sag=order?-.092*(1.+std::cos(j*pi/3.))*.5:-.061*double(j%2);
        return path(j,1.,drop+sag+dz);
    };
    for(int j=0;j<steps;j++){
        RGB dye=(j%7==0)?0xe0195491:paint;
        solid.quad(path(j,0.,3.466),path(j+1,0.,3.466),path(j+1,1.,drop+.134),path(j,1.,drop+.134),dye);
        solid.quad(path(j,1.,drop+.134),path(j+1,1.,drop+.134),hem(j+1,0),hem(j,0),dye);
        if(order)solid.quad(hem(j,0),hem(j+1,0),hem(j+1,-.054),hem(j,-.054),0xe0f4ead6);
    }
    for(int j:{0,steps}){
        solid.tri(path(j,0.,3.466),path(j,1.,drop+.134),path(j,0.,drop-.021),paint);
        hardware.pole(path(j,.042,2.583),path(j,1.,drop+.132),.048,0x46382c,5);
    }
    if(!order && broad){
        const char* copy=side==1?"FRIED SHRIMP  -  COLD BEER":side==3?"FRESH CLAM CHOWDER":"FISH AND CHIPS";
        b.lettering(solid,copy,0,.108+reach,drop+.062,3.033,.118,0xf4e8d3);
    }
}
// Exposed timber, cream shiplap and two red neon OPEN signs flank the
// service counter. The ordering depth is a shallow display, not a room.
void hutCounter(const Elevation& b,bool order,bool bar){
    constexpr RGB wood=0x58382e,cream=0xeee5cb,iron=0x343437;
    b.box(0,.086,.591,6.571,.199,.947,wood);
    b.box(0,.129,.316,6.611,.261,.312,iron);
    for(int j=0;j<5;j++)b.rect(solid,0,.217,.542+.13*j,6.511,.123,cream);
    b.box(0,.252,1.158,6.58,.539,.105,0xcfc6b9);
    b.rect(solid,0,.063,2.14,6.466,1.967,0x2b2928);
    b.rect(solid,0,.102,1.743,4.076,1.087,0x584b3c);
    for(int s:{-1,1}){
        b.box(s*2.239,.232,2.134,.166,.429,1.939,wood);
        b.rect(solid,s*2.715,.128,1.842,.812,1.248,0x323036);
        b.rect(solid,s*2.715,.167,2.581,.755,.297,0x322748);
        if(order||bar)b.lettering(lamps,"OPEN",s*2.715,.192,2.581,.691,.204,0xf24d34);
        b.rect(glass,s*2.715,.246,1.832,.834,1.202,0x889496);
        b.rect(solid,s*1.379,.122,1.749,.842,.451,0x37332d);
        b.rect(solid,s*1.379,.13,1.849,.759,.174,0x847b6a);
        b.box(s*1.691,.353,1.371,.336,.226,.242,iron);
        b.rect(solid,s*1.691,.474,1.421,.293,.117,0x67756f);
        b.rect(solid,s*1.691,.476,1.319,.241,.037,0xa3977e);
    }
    b.box(0,.366,2.153,.174,.237,1.919,wood);
    b.box(0,.335,2.288,4.532,.278,.213,wood);
    for(int i=-2;i<=2;i++){
        double u=i*.897;
        b.rect(solid,u,.437,2.728,.883,.797,wood);
        b.rect(solid,u,.458,2.728,.818,.717,cream);
        b.rect(solid,u,.473,2.959,.373,.031,0x944d37);
        for(int j=0;j<7;j++){
            b.rect(solid,u-.096,.478,2.884-.064*j,.401+.063*((i+j)%3),.014,0x846c5a);
            b.rect(solid,u+.291,.478,2.884-.064*j,.078,.019,0x6e5948);
        }
    }
    if(bar){
        for(int j=-2;j<=2;j++){
            double u=j*.91;
            b.box(u,1.044,.938,.399,.399,.07,0xb86632);
            b.box(u,1.246,1.133,.426,.073,.427,0xbb6e35);
            for(int s:{-1,1})b.box(u+s*.161,1.085,.522,.043,.221,.777,0x8f512c);
        }
    }
}
void hutPatio(const Elevation& b,int side){
    const bool open=side==1||side==2;
    const bool gate=side==2||side==4;
    constexpr double width=9.829;
    constexpr RGB wood=0x4a332d,cream=0xe9dfbe,steelFrame=0x262f31;
    if(open){
        for(double s:{-1.,1.}){
            const double edge=gate?1.597:0.;
            double w=width*.5-edge,u=(width*.5+edge)*s*.5;
            b.box(u,4.055,.732,w,.155,1.112,wood);
            b.rect(solid,u,4.143,.739,w-.09,1.047,cream);
            for(int j=0;j<7;j++)b.rect(solid,u,4.156,.353+.131*j,w-.122,.014,0xb2a893);
            b.box(u,4.047,1.336,w,.195,.071,wood);
        }
        if(gate){
            for(int s:{-1,1}){
                b.box(s*3.367,4.071,.744,.101,.217,1.189,wood);
                b.box(s*1.951,4.161,1.055,.473,.077,.656,cream);
                b.rect(solid,s*1.951,4.214,1.287,.432,.161,0x9b3026);
                b.rect(solid,s*1.951,4.217,1.033,.171,.028,0xa32a25);
                b.lettering(solid,"NO SMOKING",s*1.951,4.235,1.277,.396,.061,cream);
            }
        }
    }else{
        for(int i=0;i<=8;i++){
            const double u=(i/8.-.5)*width;
            if(gate && i==4)continue;
            b.box(u,4.042,1.333,.079,.098,2.349,steelFrame);
        }
        b.box(0,4.042,2.493,width,.105,.101,steelFrame);
        for(int s:{-1,1}){
            double u=s*width*(gate?.3125:.25),w=width*(gate?.375:.5);
            b.rect(glass,u,4.024,1.343,w,2.289,0x93a1a1);
            b.box(u,4.048,.239,w,.115,.155,steelFrame);
            b.box(u,4.037,2.007,w,.071,.049,steelFrame);
            if(gate)b.lettering(solid,s<0?"CLAM CHOWDER":"GRILLED SHRIMP",u,4.098,1.827,2.192,.151,cream);
        }
    }
    if(side==1 || side==7){
        const double x=side==1?1.:-1.;
        const V a=b.pos(x*width*.5,4.055,0),end=b.pos(x*3.236,.02,0);
        const V mid=(a+end)*.5;
        const auto wall=elevation(mid.x,mid.y,std::atan2(a.y-end.y,a.x-end.x));
        if(open){
            wall.box(0,0,.752,4.368,.142,1.171,wood);
            for(int j=0;j<8;j++)wall.rect(solid,0,-.082,.284+.131*j,4.297,.124,cream);
        }else{
            wall.box(0,0,2.493,4.368,.111,.102,steelFrame);
            wall.box(0,0,.239,4.368,.111,.162,steelFrame);
            for(int j=-1;j<=1;j++)wall.box(j*1.096,0,1.333,.084,.081,2.347,steelFrame);
            wall.rect(glass,0,.018,1.343,4.368,2.289,0x93a1a1);
        }
    }
    for(int s:{-1,1}){
        V p=b.pos(s*2.558,2.611,0);
        patioTable(p.x,p.y,open,0xe0e17129);
    }
    // Service-side cart with a clear display cover.
    if(side==2){
        b.box(-.371,3.55,.655,1.021,.658,.859,0x963b2b);
        b.box(-.371,3.55,1.025,1.091,.721,.118,cream);
        b.rect(glass,-.371,3.881,1.256,1.013,.361,0xa8b4b9);
        for(int i=-2;i<=2;i++)b.box(-.371+.173*i,3.642,1.166,.151,.191,.167,i%2?0xab6234:0xdc994c);
        for(int s:{-1,1}){
            b.box(-.371+.485*s,3.883,1.261,.033,.039,.367,0x877c74);
            b.box(-.371+.434*s,3.762,.214,.101,.096,.145,steelFrame);
        }
        b.box(-.371,3.862,1.434,1.026,.043,.05,cream);
    }
}

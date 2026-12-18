// Portable café settings on the plaza tables. Every item stays inside the
// tabletop footprint so the existing seat and collision clearances apply.
void picnic(double x,double y,int number){
    using namespace craft;
    auto table=elevation(x,y,0.);
    const V up(0,0,1),right(1),out(0,1);
    const RGB paint=number%3?0x7292beb2:0x727bb0a8,frame=0x6c578a86;
    constexpr RGB stainless=0x42b1b9b3,paper=0xcde8dbbf,creamCup=0xadf6edd7,
                  cardboard=0xc69c7045,coffee=0xa134231b,maroon=0x936e1f1b;
    Mesh& m=fittings;
    // Routed top slats, swept tubes, and visible carriage bolt heads.
    for(int i=-3;i<=3;i++)plank(table,0,i*.118,.931,2.27,.108,.07,0,i%2?0x669e9b:0x76a9a0);
    for(int s:{-1,1}){
        for(int j=-1;j<=1;j++)plank(table,0,s*.783+j*.11,.594,2.27,.103,.061,0,0x669e9b);
        const double u=x+.775*s;
        for(int j=-3;j<=3;++j)rod(m,{u,y+j*.118,.964},{u,y+j*.118,.969},.009,stainless,6);
        for(int sign:{-1,1}){
            const V a(u,y+.29*sign,.881),b(u,y+.349*sign,.193),c(u,y+.741*sign,.193),d(u,y+.818*sign,.553);
            rod(m,a,b+up*.099,.044,frame);
            bend(m,b+up*.099,b,b,b+out*(sign*.094),.044,frame,5,8);
            rod(m,b+out*(sign*.094),c-out*(sign*.085),.044,frame);
            bend(m,c-out*(sign*.085),c,c,c+up*.089,.044,frame,5,8);
            rod(m,c+up*.089,d,.044,frame);
            rod(m,d-out*.158,d+out*.112,.031,paint);
        }
        rod(m,{u,y-.378,.872},{u,y+.378,.872},.034,paint);
    }
    const V o(x,y,.969);
    auto drink=[&](V c,bool cold){
        craft::turn(m,c,up,14,{{0,.035,paper},{.006,.035,creamCup},{.044,.041,cardboard},
            {.046,.042,maroon},{.094,.047,maroon},{.097,.046,creamCup},{.13,.05,paper},
            {.133,.054,cold?creamCup:coffee},{.139,.054,cold?paper:coffee},
            {.141,.049,cold?paper:coffee},{.15,.048,cold?creamCup:coffee},{.15,0}});
        if(cold)rod(m,c+up*.148,c+V(.014,-.012,.232),.0035,0x92b74638,6);
        for(int i:{-1,1})print::text(printLayer,c+out*(i*.047)+up*.069,right*i,"SF",.051,.022,0xffe4b8,false,print::Slab);
    };
    auto lunch=[&](V c,int side){
        const V u=radial(.29*side),v=up.cross(u);
        shell(m,c,u,v,.345,.314,.033,{{0,.026,cardboard},{.043,.004,cardboard},{.047,.006,paper},
            {.044,.009,paper},{.008,.034,creamCup}},3,false);
        // Bread bowl, chowder and a torn cap offset against the rim.
        V q=c+up*.009-u*.028;
        craft::turn(m,q,up,16,{{0,.071,0x90703e21},{.025,.099,0x95aa6224},{.061,.109,0x90d99c58},
            {.091,.099,0x90c58539},{.112,.084,0x9ce7c892},{.115,.069,0xb7ead2a0},{.099,.066,0x72e3d3ad},{.099,0}});
        craft::turn(m,q+u*.118+up*.038,u*.83+up*.55,12,{{0,0,0xc9e3c083},{0,.067,0xc5e8b565},
            {.016,.064,0xb2dd9a50},{.027,.04,0xa4b26a2c},{.034,0}});
        flora::Random rng(number+124);
        for(int j=0;j<11;j++){
            V fleck=q+radial(j*2.4)*(.053*rng.next())+up*.1;
            facet(m,fleck-u*.005,fleck+v*.007,fleck+u*.005,j%3?0x80687628:0x91c18b52);
        }
        rod(m,q+up*.091,q+up*.194+v*(.121*side),.0045,0x75ded9cc,6);
    };
    auto bag=[&](V c){
        constexpr RGB kraft=0xbeae8055;
        const V u=radial(.286),v=up.cross(u);
        shell(m,c,u,v,.284,.14,.011,{{0,.009,cardboard},{.011,.006,kraft},{.226,.001,kraft},
            {.263,.004,kraft},{.261,.007,cardboard},{.071,.011,coffee}},2,false);
        for(int s:{-1,1}){
            V q=c+v*(.066*s)+up*.239;
            bend(m,q-u*.071,q-u*.072+up*.178,q+u*.071+up*.177,q+u*.071,.0043,0xc3976b42);
            print::text(printLayer,c+v*(.072*s)+up*.142,u*s,"WHARF",.214,.041,0x78312a,false,print::Slab);
        }
    };
    if(number==0 || number==7 || number==2){
        if(number!=2)bag(o+V(.708,-.041));
        lunch(o+V(-.384,.174),1);drink(o+V(-.683,.184),number==7);
        if(number!=0){
            lunch(o+V(.164,-.18),-1);
            drink(o+V(.483,-.154),true);
        }
        for(int i=0;i<2;++i)m.box(o+V(.019-.013*i,.204,.001+.003*i),.144,.141,.0025,paper,.37+.26*i);
    }
    if(number==5 || number==3){
        drink(o+V(.157,.141),true);drink(o+V(-.42,-.214),false);
        if(number==5)bag(o+V(-.679,-.064));
    }
}

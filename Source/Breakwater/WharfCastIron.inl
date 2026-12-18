// Blue-bonnet auxiliary hydrants. Sites are illustrative. Flanges, curved
// outlets, packing joints and chain anchors are modelled at walking scale.
void hydrant(physics::XY site){
    using namespace craft;
    Mesh& m=fittings;
    const bool close=std::abs(site.x)<20.;
    const int n=close?32:18;
    const V up(0,0,1),base(site.x,site.y,.141);
    constexpr RGB ivory=0x79e7e5d9,shade=0x89c8c1ad,scuff=0xb78b7763,cobalt=0x6e265894,
                  blueLip=0x60244876,joint=0xaf493a30,alloy=0x45695f53;
    // The delivery necks meet the barrel under a rolled shoulder.
    craft::turn(m,base,up,n,{{0,.246,scuff},{.017,.249,scuff},{.06,.245,shade},
        {.072,.234,shade},{.076,.204,scuff},{.098,.189,shade},{.159,.177,shade},
        {.201,.175,ivory},{.224,.179,ivory},{.233,.175,ivory},{.72,.168,ivory},
        {.753,.177,shade},{.779,.207,ivory},{.79,.215,ivory},{.833,.215,shade},
        {.838,.209,joint},{.846,.209,blueLip},{.853,.218,cobalt},{.89,.218,cobalt},
        {.902,.209,cobalt},{.904,.183,blueLip},{.921,.171,cobalt},{.964,.162,cobalt},
        {1.004,.139,cobalt},{1.033,.105,cobalt},{1.048,.069,cobalt},{1.05,0}});
    craft::turn(m,base,up,n/2,{{1.041,.067,blueLip},{1.059,.068,cobalt},{1.065,.064,cobalt},{1.065,0}});
    craft::turn(m,base,up,5,{{1.064,.048,blueLip},{1.123,.042,cobalt},{1.13,.036,0x5877929c},{1.13,0}},true);
    for(int i=0;i<8;++i){
        V dir=radial((i+.5)*pi/4.);
        V seat=base+dir*.193+up*.903;
        if(close)rod(m,seat,seat+up*.005,.019,blueLip,10);
        nut(m,seat+up*.003,up,.016,i%3?cobalt:alloy);
        nut(m,base+dir*.219+up*.074,up,.017,i%3?scuff:alloy);
    }
    // Spalled coating follows each specific casting, including short
    // water trails below the joint. Keep the chips away from the outlets.
    flora::Random patina(int(423.+site.x*619.));
    for(int k=0;k<(close?62:19);++k){
        const double angle=(k%2?bw::turn:-bw::turn)+.85*patina.signedUnit();
        const V dir=radial(angle),side=up.cross(dir);
        const double z=k%3?.727-.039*patina.next():.232+.404*patina.next();
        const double r=.175-(z-.224)*.014+.00063;
        const V o=base+up*z+dir*r;
        double size=.0014+.007*patina.next();
        RGB brown=k%3==0?0xa7877056:0xb6b3a492;
        if(k%8==0)facet(m,o-side*.003,o+up*(-.045*patina.next())+dir*.0007,o+side*.003,0xbfc9b7a1);
        V t=side*size,u=up*(size*.446);
        patch(m,o-t+u*.21,o+t*.196-u,o+t+u*.091,o-t*.231+u,brown);
        if(k%4==0)facet(m,o+dir*.0004,o+t*.88+dir*.0004,o+u*.86+dir*.0004,0x8d795239);
    }
    for(int sign:{-1,1}){
        V dir(sign),front(0,sign),c=base+up*.529;
        craft::turn(m,c,dir,n,{{.062,.154,shade},{.128,.144,ivory},{.18,.127,ivory},
            {.19,.126,ivory},{.197,.138,ivory},{.216,.138,shade},{.222,.12,scuff},
            {.243,.116,joint},{.251,.114,shade},{.255,.132,ivory},{.266,.133,ivory},
            {.276,.124,ivory},{.292,.122,ivory},{.307,.111,ivory},{.314,.09,ivory},
            {.316,.057,shade},{.32,.052,ivory},{.32,0}});
        craft::turn(m,c,dir,5,{{.317,.045,ivory},{.358,.043,shade},{.365,.035,ivory},{.365,0}},true);
        for(int i=0;i<6;++i){
            double a=i*pi/3.;
            V radialOut=up*std::cos(a)+front*std::sin(a);
            rod(m,c+dir*.262+radialOut*.123,c+dir*.298+radialOut*.11,.012,shade,6);
        }
        // A catenary with independent alternating links, sampled at equal
        // distances down the slack, not equal increments along the barrel.
        const V a=c+dir*.267+front*.135-up*.042,b=c+dir*.067+front*.197+up*.259;
        auto curve=[&](double t){return bezier(a,a+front*.094-up*.408,b+front*.072-up*.524,b,t);};
        for(auto p:{a,b})craft::hoop(m,p,dir*.019,up*.023,.005,alloy,10,5);
        double arc[65]={};
        for(int k=1;k<=64;k++){
            const V delta=curve(k/64.)-curve((k-1)/64.);
            arc[k]=arc[k-1]+std::sqrt(dot(delta,delta));
        }
        const int links=int(arc[64]/(close?.036:.046));
        int k=1;
        for(int l=0;l<links;++l){
            const double length=(l+.5)*arc[64]/links;
            while(k<64 && arc[k]<length)++k;
            const double t=(k-1+(length-arc[k-1])/(arc[k]-arc[k-1]))/64.;
            const V along=normal(curve(t+.001)-curve(t-.001)),side=normal(along.cross(dir));
            const V wide=l%2?along.cross(side):side;
            craft::hoop(m,curve(t),along*(.67*arc[64]/links),wide*.012,.0036,l%3?alloy:0x45786c59,close?10:7,4);
        }
        // Cast lettering lies on the cylinder rather than hovering on
        // a single plane beyond the nozzles.
        auto castLine=[&](const char* text,int count,double pitch,double z,double h){
            for(int i=0;i<count;i++){
                double angle=(i-(count-1)*.5)*pitch/.172;
                V local=front*std::cos(angle)+dir*std::sin(angle);
                V tangent=dir*std::cos(angle)-front*std::sin(angle);
                print::text(printLayer,c+local*(.173-.014*z)+up*z,tangent,
                    std::string_view(text+i,1),pitch*.98,h,0x867a69,false,print::Slab);
            }
        };
        castLine("S.F.",4,.039,.008,.056);
        castLine("A.W.S.S.",8,.023,-.053,.031);
    }
}
// Sawn surrounds and cast lids. The intermediate chamfer catches a sun
// highlight rather than a solid white line painted around the edge.
void servicePlate(double x,double y,double theta,double w,double d,bool isWater){
    auto P=[&](double u,double v,double z){return V(x+u*std::cos(theta)-v*std::sin(theta),y+u*std::sin(theta)+v*std::cos(theta),z);};
    hardware.box(P(0,0,.136),w+.089,d+.075,.028,0x736f65,theta);
    hardware.box(P(0,0,.149),w,d,.008,0x353733,theta);
    hardware.box(P(0,0,.154),w-.037,d-.033,.009,isWater?0x54534a:0x898776,theta);
    for(int sign:{-1,1}){
        for(int i=0;i<4;i++){
            const double v=sign*(.061+.031*i);
            V a=P(-w*.411,v,.1588),b=P(w*.411,v,.1588);
            hardware.quad(a,b,b+V(-.009*std::sin(theta),.009*std::cos(theta),0),
                            a+V(-.009*std::sin(theta),.009*std::cos(theta),0),0x353633);
        }
        hardware.pole(P(sign*(w*.5-.049),.0,.156),P(sign*(w*.5-.049),.0,.16),.017,0x212321,7);
    }
    print::text(printLayer,P(0,0,.16),{std::cos(theta),std::sin(theta)},
                isWater?"WATER":"S F",w*.69,.061,isWater?0x838071:0x54564f,false,print::Slab,.086,
                {std::sin(theta),-std::cos(theta)});
}
void serviceIron(){
    for(auto h:wharfHydrants)hydrant(h);
    for(double x:{-134.,-119.2,-90.7,-65.35,-58.1,-36.26,-28.4,-13.2,10.8,29.2,47.9,57.2,74.8,94.1,109.7,131.2}){
        servicePlate(x,wharfPath::south(x)+.811,.016,.598,.388,true);
        if(int(x)%3==0)servicePlate(x+.53,wharfPath::south(x)+1.372,-.023,.867,.494,false);
    }
    for(double a:{-146.,0.,146.}){
        for(double y:{14.21,35.643,58.14,75.33,89.27})
            servicePlate(a+(int(y)%2?6.398:-6.431),y,turn+.012,.621,.427,int(y)%3==0);
    }
    for(double x:{-97.,-73.24,-62.14,-47.1,-12.08,10.77,23.4,53.42,68.031,73.69,96.96,102.7,115.1,119.3,126.9}){
        servicePlate(x,wharfPath::north(x)-1.273,pi-.021,.762,.392,int(x)%3==0);
    }
}
// Radial pick holes, perimeter ring and cross-hatched iron in the travelled lane.
void manhole(double x,double y,double theta){
    V o(x,y);
    auto p=[&](double height){return o+V(0,0,height);};
    hardware.pole(p(.003),p(.016),.372,0x3c3b36,24);
    hardware.pole(p(.014),p(.019),.347,0x857e72,24);
    hardware.pole(p(.017),p(.021),.323,0x292a27,24);
    hardware.pole(p(.02),p(.023),.304,0x595953,24);
    for(double angle:{theta,theta+turn}){
        V u(std::cos(angle),std::sin(angle)),v(-u.y,u.x);
        for(int i=-6;i<=6;i++){
            double spacing=i*.041,half=std::sqrt(.282*.282-spacing*spacing);
            V a=p(angle==theta?.024:.025)+v*spacing;
            hardware.quad(a-u*half-v*.006,a+u*half-v*.006,a+u*half+v*.006,a-u*half+v*.006,0x333533);
        }
    }
    for(int side:{-1,1}){
        V f=V(std::cos(theta),std::sin(theta))*(.264*side);
        hardware.pole(p(.023)+f,p(.027)+f,.021,0x161715,8);
    }
}

// Trolley wire support and spun reflector. Keep the envelope of the
// original pole so the footpath clearance and cable points still agree.
void catenaryPost(double x,double y,bool twin){
    const V p(x,y),up(0,0,1);
    const int n=twin?14:10;
    constexpr RGB enamel=0x6636403e,scuff=0x6355564d;
    craft::turn(fittings,p,up,n,{{.14,.156,scuff},{.163,.156,enamel},
        {.178,.138,enamel},{.217,.132,enamel},{.65,.122,enamel},
        {.682,.105,enamel},{.692,.095,scuff},{.716,.095,enamel},{.724,.083,enamel},
        {6.36,.069,scuff},{6.389,.082,enamel},{6.411,.08,enamel},{6.428,0}});
    if(!twin)return;
    for(int i=0;i<4;i++)craft::nut(fittings,p+craft::radial(.785+i*turn)*.135+up*.177,up,.011,zinc);
    const V shaft=p+V(.205,0,0);
    craft::turn(fittings,shaft,up,12,{{.14,.064,scuff},{.599,.061,0x62829289},{4.052,.055,steel},
        {4.079,.087,enamel},{4.201,.08,steel},{4.201,0}});
    craft::turn(fittings,shaft,up,24,{{4.226,.302,0x539a9476},{4.221,.379,enamel},{4.235,.396,scuff},
        {4.254,.41,0x548e968e},{4.273,.411,enamel},{4.286,.404,0x6c808d87},{4.299,.367,0x6c808d87},
        {4.331,.221,0x6c808d87},{4.344,.063,enamel},{4.344,0}});
    craft::turn(lamps,shaft,up,24,{{4.215,.08,ochre},{4.215,.312,ochre},{4.222,.32}});
    for(double h:{1.818,3.91}){
        craft::turn(fittings,p+up*h,up,10,{{0,.085,zinc},{.03,.085,enamel},{.034,.08}});
        craft::rod(fittings,p+V(.079,0,h+.015),shaft+up*(h+.015),.02,scuff,6);
    }
}

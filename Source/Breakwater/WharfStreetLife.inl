// Cast litter baskets with individual ribs, a recessed liner and rolled
// edges around the opening. All text is original typesetting.
void receptacle(double x,double y,bool recycle){
    using namespace craft;
    Mesh& m=fittings;
    const V at(x,y),up(0,0,1);
    const RGB edge=recycle?0x78234a64:0x78234439,paint=recycle?0x6d235e82:0x6d295749;
    constexpr RGB liner=0xb619201d,rim=0x59617a6a,bolt=0x4c968f7f;
    craft::turn(m,at,up,32,{{.14,.388,edge},{.151,.408,edge},{.188,.408,paint},
        {.206,.396,paint},{.213,.37,edge},{.222,.37,paint},{.235,.38,paint},
        {.258,.38,edge},{.268,.341,liner},{.87,.342,edge},{.877,.387,paint},
        {.892,.394,edge},{.946,.394,rim},{.952,.401,paint},{.964,.399,paint},
        {.976,.38,paint},{.976,.309,rim},{.962,.298,liner},{.756,.295,liner},{.756,0}});
    craft::turn(m,at,up,32,{{1.241,0,liner},{1.208,.321,edge},{1.209,.371,paint},
        {1.22,.388,paint},{1.245,.388,rim},{1.252,.38,edge},{1.264,.374,paint},
        {1.281,.374,paint},{1.325,.344,paint},{1.37,.295,paint},
        {1.41,.231,paint},{1.439,.153,paint},{1.455,.069,paint},{1.457,0}});
    craft::turn(m,at,up,12,{{1.45,.053,edge},{1.466,.053,paint},{1.477,.036,paint},{1.477,0}});
    for(int k=0;k<32;k++){
        const double a=(k+.5)*pi/16.;
        V dir=radial(a),side=up.cross(dir),base=at+dir*.351;
        // Convex bands bend at the top and foot of each slat.
        V last;
        for(int j=-2;j<=2;j++){
            V p=base+side*(j*.013)+dir*(.028-.005*j*j);
            if(j>-2)patch(m,last+up*.256,p+up*.256,p+up*.882,last+up*.882,k%5?paint:edge);
            last=p;
        }
        if(k%4==2)nut(m,at+dir*.394+up*.92,dir,.013,bolt);
    }
    for(int i=0;i<4;i++){
        const V dir=radial((i+.5)*pi*.5),base=at+dir*.343+up*.96;
        craft::turn(m,base,up-dir*.082,10,{{0,.051,edge},{.028,.051,paint},{.052,.037,paint},
            {.243,.037,edge},{.251,.052,paint},{.285,.052,paint},{.285,0}});
        if(i%2==0)rod(m,base+up*.224+dir*.023,base+up*.303+dir*.023,.015,bolt);
        auto label=elevation(x,y,i*pi*.5);
        // Retain a curved plaque, bringing its centre just forward of
        // the ribs. Thin badges wrap back into the cylindrical basket.
        for(int j=-4;j<4;j++){
            auto p=[&](double u,double z){return label.pos(.389*std::sin(u*.137),.389*std::cos(u*.137),z);};
            for(double h:{.495,.507,.727}){
                double z=h<.5?.507:h<.6?.727:.739;
                patch(m,p(j,h),p(j,z),p(j+1,z),p(j+1,h),h==.507?edge:rim);
            }
        }
        for(int s:{-1,1})nut(m,label.pos(.18*s,.345,.618),label.face,.009,bolt);
        // Split words into short runs that follow the curvature.
        const char* word=recycle?"RECYCLE":"TRASH";
        const int count=recycle?7:5;
        for(int j=0;j<count;j++){
            const double a=(j-.5*(count-1))*(recycle?.12:.15);
            const auto f=elevation(x,y,i*pi*.5-a);
            char letter[]={word[j],0};
            print::text(printLayer,f.pos(0,.391,.657),f.axis,letter,.045,.066,0xece8d6,false,print::Sans);
        }
        for(int s:{-1,1}){
            auto f=elevation(x,y,i*pi*.5-.205*s);
            const char* line=recycle?(s<0?"BOTTLES":"CANS"):(s<0?"SAN":"FRANCISCO");
            print::text(printLayer,f.pos(0,.392,.567),f.axis,line,.142,.025,0xe6dfc2,false,print::Sans);
        }
    }
}

void bicycle(double x,double y,double yaw,RGB paint){
    using namespace craft;
    Mesh& m=fittings;
    auto frame=elevation(x,y,yaw);
    paint|=0x63000000;
    constexpr RGB rubber=0xb2252424,sidewall=0x99342f2d,chrome=0x34b2b4b0,hub=0x4d535954,
                  seat=0x98262526,thread=0x7c5a5447,brake=0x4c434542,reflector=0x5de29e3b;
    const V up(0,0,1),axle=frame.face,along=frame.axis;
    auto point=[&](double u,double z,double v=0.){return frame.pos(u,v,z+.143);};
    auto tube=[&](V a,V b,double r,RGB tint){rod(m,a,b,r,tint,8);};
    for(double u:{-.546,.536}){
        const V c=point(u,.348);
        craft::turn(m,c,axle,48,{{-.01,.309,rubber},{-.019,.316,sidewall},{-.021,.328,sidewall},
            {-.017,.338,rubber},{-.01,.345,rubber},{0,.348,rubber},{.01,.345,rubber},
            {.017,.338,sidewall},{.021,.328,sidewall},{.019,.316,rubber},{.01,.309,rubber},{-.01,.309}});
        craft::turn(m,c,axle,48,{{-.011,.291,chrome},{-.014,.309,hub},{-.013,.314,chrome},
            {.013,.314,hub},{.014,.309,chrome},{.011,.291,hub},{0,.286,hub},{-.011,.291}});
        craft::turn(m,c,axle,14,{{-.071,.009,hub},{-.044,.01,chrome},{-.041,.028,chrome},
            {-.036,.028,hub},{-.027,.015,chrome},{.027,.015,hub},{.036,.028,chrome},
            {.041,.028,chrome},{.044,.01,hub},{.071,.009}});
        auto rim=[&](int i,double r,double d){double a=i*pi/16.+(u<0?.19:.48);return c+(along*std::cos(a)+up*std::sin(a))*r+axle*d;};
        for(int k=0;k<32;k++){
            V a=rim(k+(k%4<2?5:-5),.025,k%2?.039:-.039),b=rim(k,.288,0);
            rod(m,a,b,.00145,k%4?chrome:hub,4);
            if(k%16==3)rod(m,rim(k,.231,0),rim(k+2,.231,0),.011,reflector,6);
        }
        for(int sign:{-1,1})nut(m,c+axle*(.067*sign),axle*sign,.012,chrome);
        rod(m,rim(0,.289,0),rim(0,.263,0),.0045,rubber,6);
    }
    V crank=point(-.075,.31),crown=point(-.209,.829),head=point(.379,.821),stem=point(.432,.672);
    tube(crank,crown,.018,paint);tube(crank,stem,.023,paint);
    tube(crown,head,.016,paint);tube(stem,head,.023,paint);
    tube(crown,point(-.247,.933),.014,chrome);
    V headDir=(head-stem).unit();
    tube(head,head+headDir*.029,.024,hub);
    tube(head+headDir*.029,point(.348,.916),.015,chrome);
    tube(point(.348,.916),point(.427,.946),.017,chrome);
    // Rail-mounted leather saddle. Width, cantle and centre depression
    // vary along the nose. The welt follows the perimeter of the cover.
    struct Pad {double x,width,z,h;};
    const Pad profile[]={{-.388,.02,.991,.021},{-.371,.073,.99,.043},{-.327,.082,.981,.046},
        {-.281,.069,.975,.045},{-.236,.039,.973,.039},{-.182,.022,.976,.028},{-.115,.018,.977,.024},{-.103,.005,.971,.013}};
    for(int s:{-1,1}){
        bend(m,point(-.343,.954,.04*s),point(-.257,.899,.023*s),point(-.209,.921,.023*s),point(-.159,.96,.017*s),.004,chrome);
        for(int i=0;i<7;i++){
            auto edge=[&](Pad q,int k){
                double a=pi*k/6.;
                return point(q.x,q.z+q.h*(std::cos(a)-1.)*.51+std::sin(a*2.)*.004,q.width*std::sin(a)*s);
            };
            for(int k=0;k<6;k++){
                V a=edge(profile[i],k),b=edge(profile[i+1],k),c=edge(profile[i+1],k+1),d=edge(profile[i],k+1);
                patch(m,a,s>0?b:d,c,s>0?d:b,k>3?rubber:seat);
            }
            rod(m,edge(profile[i],3),edge(profile[i+1],3),.0018,thread,4);
        }
        V rear=point(-.546,.348,.055*s),fork=point(.536,.348,.055*s),knuckle=point(.448,.633,.041*s);
        tube(rear,crank,.012,paint);tube(rear,crown,.009,paint);
        tube(stem,knuckle,.017,paint);
        bend(m,knuckle,point(.465,.507,.054*s),point(.492,.386,.055*s),fork,.013,paint);
        V grip=point(.375,.993,.191*s),tip=point(.35,1.,.295*s);
        bend(m,point(.427,.946),point(.427,.946,.155*s),point(.411,.987,.089*s),grip,.011,chrome);
        tube(grip,tip,.017,rubber);
        tube(grip,grip+(tip-grip)*.084,.018,hub);
        V lever=grip+along*.043-up*.028;
        tube(grip,lever,.01,brake);
        bend(m,lever,lever+axle*(s*.031),tip+along*.062-up*.036,tip+along*.053-up*.038,.005,chrome);
        V loop=point(.519,.844,.05*s);
        bend(m,lever,lever+along*.128,point(.576,.89,.04*s),loop,.0035,rubber);
        bend(m,loop,point(.415,.741,.05*s),point(.397,.761,.033*s),point(.449,.637,.03*s),.0035,rubber);
        tube(point(.449,.637,.03*s),point(.454,.626,.026*s),.009,brake);
        const V arm=crank+axle*(.074*s),pin=point(-.075+.119*s,.31+.116*s,.074*s);
        tube(arm,pin,.012,chrome);
        tube(pin,pin+axle*(.101*s),.009,hub);
        for(int j:{-1,1}){
            V a=pin+along*(.035*j);
            tube(a+axle*(.011*s),a+axle*(.106*s),.009,rubber);
            tube(a+axle*(.025*s)+along*(.008*j),a+axle*(.086*s)+along*(.008*j),.004,reflector);
            tube(pin+axle*(s*(.059+.047*j))-along*.036,pin+axle*(s*(.059+.047*j))+along*.036,.007,rubber);
        }
    }
    tube(crank-axle*.076,crank+axle*.076,.028,hub);
    const V ring=crank+axle*.058;
    craft::turn(m,ring,axle,32,{{-.004,.072,chrome},{-.004,.092,hub},{.004,.092,chrome},{.004,.072,hub},{-.004,.072}});
    for(int k=0;k<5;++k){
        V dir=along*std::cos(k*2.*pi/5.)+up*std::sin(k*2.*pi/5.);
        tube(ring,ring+dir*.08,.009,hub);
        nut(m,ring+dir*.078+axle*.004,axle,.006,chrome);
    }
    for(int i=0;i<4;i++){
        double d=.04+i*.005;
        tube(point(-.546,.348,d),point(-.546,.348,d+.003),.055-.006*i,hub);
    }
    for(int s:{-1,1})tube(point(-.546,.348+s*.038,.058),ring+up*(.092*s),.0045,thread);
    tube(point(-.28,.33,-.032),point(-.406,.001,-.221),.008,hub);
    // The shackle encircles both the rack upright and down tube.
    const double nearSide=x>0?.058:-.056,farSide=x>0?-.193:.294;
    const V catchPoint=point(.352,.605,nearSide);
    for(int s:{-1,1}){
        V start=catchPoint+along*(s*.089),end=point(.387+s*.089,.546,farSide);
        tube(start,end,.0085,rubber);
        V center=point(.387,.546,farSide+(x>0?-.097:.097));
        bend(m,end,end+axle*(x>0?-.053:.053),center+along*(s*.061),center,.0085,rubber,6);
    }
    tube(catchPoint-along*.113,catchPoint+along*.113,.017,brake);
    tube(catchPoint-along*.049,catchPoint+along*.049,.018,0x86d89b27);
    tube(catchPoint,catchPoint+axle*(x>0?.02:-.02),.008,chrome);
    // Retroreflector and a pressed collar at the seat tube.
    V clamp=point(-.225,.879);
    tube(clamp,clamp-along*.033,.018,brake);
    craft::turn(m,clamp,along*(-1.),10,{{.028,.024,chrome},{.034,.024,0x4eaa2417},{.041,.022,0x65e73a1c},{.043,0}});
    if(x<0){
        // Commuter rack with tubular stays and a pearl-grey wire basket.
        for(int s:{-1,1}){
            V hubPoint=point(-.546,.348,s*.061);
            for(double end:{-.742,-.408})tube(hubPoint,point(end,.727,s*.066),.005,hub);
            tube(point(-.761,.727,s*.066),point(-.363,.727,s*.066),.007,hub);
            tube(point(-.363,.727,s*.066),point(-.224,.771,s*.015),.005,hub);
        }
        constexpr RGB wirework=0x54676e6b;
        V c=point(-.592,.732);
        shell(m,c,along,axle,.358,.313,.049,{{0,.018,hub},{.011,.018,wirework}},3);
        for(int j=1;j<=4;j++){
            double h=j*.055;
            shell(m,c,along,axle,.354+h*.21,.316+h*.21,.054,{{h,.008,wirework},{h,.003,chrome},
                  {h+(j==4?.011:.004),.003,wirework},{h+(j==4?.011:.004),.008}},3,false,false);
        }
        for(int i=-4;i<=4;i++)for(int s:{-1,1}){
            rod(m,c+V(0,0,.009)+along*(i*.031)+axle*(.139*s),c+up*.225+along*(i*.036)+axle*(.178*s),.0026,wirework,4);
            rod(m,c+V(0,0,.009)+axle*(i*.026)+along*(.16*s),c+up*.225+axle*(i*.031)+along*(.197*s),.0026,wirework,4);
        }
    }
    print::text(printLayer,point(.177,.492,.024),along*.811+up*.585,"BAYSIDE",.21,.025,0xebe1c9,false,print::Sans,.047,up*.811-along*.585);
}
void streetLife(){
    int i=0;
    for(auto site:wharfBins)receptacle(site.x,site.y,i++==3);
    bicycle(7.14,82.812,.037,0xa94a22);
    bicycle(-129.70,97.276,.017,0x2a7276);
    // Leaf litter follows the planted strips and gutters. Each group
    // has a few raised edges over a darker contact footprint.
    flora::Random rng(156591);
    constexpr RGB leavesDry[]={0x805336,0x946637,0x966d3e,0x635837,0x9c8650,0x765d33,0xb09158};
    for(const auto& tree:wharfTrees){
        if(tree.family==WharfTree::Palm)continue;
        for(int j=0;j<16;++j){
            double x=tree.x+1.89*rng.signedUnit(),y=tree.y+1.43*rng.signedUnit();
            if(j<6 && std::abs(tree.y)<9.)y=tree.y>0.?wharfPath::south(x)-.162-.55*rng.next():wharfPath::north(x)+.073+.36*rng.next();
            if(std::abs(wharfCurb(x,y))<.065)continue;
            const double z=wharfCurb(x,y)>0.?.15:.013;
            const double a=2.*pi*rng.next(),r=.042+.069*rng.next();
            V c(x,y,z),along(std::cos(a)*r,std::sin(a)*r),side(-along.y*.601,along.x*.601),up(0,0,.016);
            RGB tone=leavesDry[int(6.99*rng.next())%7];
            hardware.quad(c-along*.78,c-side,c+along,c+side,0x594d39);
            for(int s:{-1,1}){
                V base=c-along*.742+up*.278,corner=c+side*s+up*.416;
                hardware.tri(base,corner,c+up*.699,tone);
                hardware.tri(c+up*.699,c+along+up,corner,flora::tint(tone,s>0?.93:1.18));
            }
        }
    }
}

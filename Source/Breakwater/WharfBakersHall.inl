// Part of wharfBakery. The bakery describes a thirty-foot demonstration
// window with a two-way intercom at boudinbakery.com/boudin-at-the-wharf/.
// Its exact position, the basket track and the display dressing are estimates.
face(glassMesh,demo,-.19,2.02,2*pitch-.176,2.36,window);
face(glassMesh,demo,-.19,3.82,2*pitch-.176,1.24,window);
beam(demo,3.2,2*pitch,.117,steel);
beam(demo,.845,2*pitch,.12,edge);
box(demo,-.131,.645,pitch*2-.2,.359,.347,zinc);
for(int dir:{-1,1}){
    const double seam=demo+dir*halfOpening;
    const double u=seam+dir*cheek*.5;
    ribs(seam+std::min(0.,dir*cheek),seam+std::max(0.,dir*cheek),.522,3.19,.014);
    box(seam,-.061,2.01,.117,.295,2.37,steel);
    box(u,.121,1.522,.451,.153,.673,steel);
    face(solid,u,.209,1.522,.402,.633,0x9b9890);
    face(solid,u,.215,1.622,.288,.271,0x343336);
    for(int row=-3;row<=3;row++)
        face(solid,u,.222,1.622+row*.038,.286,.011,0x929696);
    text(solid,p(u,.219,1.823),right,"INTERCOM",.039,steel);
    solid.pole(p(u,.213,1.363),p(u,.267,1.363),.058,steel,10);
    solid.pole(p(u,.262,1.363),p(u,.28,1.363),.042,enamel,10);
    // Pale markings separate sheets of flush glass in the wide window.
    face(solid,demo+dir*halfOpening/3.,-.177,2.031,.012,2.238,0x6a777e);
    for(int k=0;k<3;k++)
        box(demo+dir*(k+.5)*pitch/3.,-.112,3.816,.063,.181,1.22,steel);
}
box(demo,-.066,.839,2*pitch,.491,.068,0xb7b5a9);
box(demo,-.885,1.088,.36,.877,.093,0xd5c6b0);
box(demo,-.917,.62,.397,.72,.87,edge);
for(int j=-1;j<=1;j++){
    double x=demo+2.99*j;
    for(int k=-1;k<=1;k++)
        face(solid,x+k*.794,-.171,1.022,.526,.024,ivory);
}
// Bakehouse apron. Service hatches, vents and two temperature controls sit
// below the worktop. A rail and shallow wood lip hold bread at eye level.
for(int i=9;i<=10;i++){
    double x=demo+(i-9.5)*pitch;
    for(int hand:{-1,1}){
        double a=x+hand*2.016;
        face(solid,a,-.492,.803,1.217,.489,steel);
        face(solid,a,-.486,.803,1.155,.432,edge);
        for(int j=0;j<4;j++)face(solid,a,-.474,.751+j*.054,.884,.019,steel);
        box(a,-.445,.97,.502,.093,.041,zinc);
        face(solid,a,-2.622,2.924,1.25,.289,steel);
        face(glow,a,-2.602,2.93,.152,.037,0xff6b33);
    }
    // Recessed deck ovens and a strip of white tile behind the last rack.
    for(int dir:{-1,1}){
        double u=x+dir*2.326;
        box(u,-3.581,1.546,.911,1.081,2.089,zinc);
        for(int k=0;k<4;k++){
            double z=.801+.504*k;
            face(solid,u,-3.028,z,.876,.474,edge);
            face(solid,u,-3.021,z,.759,.287,steel);
            face(glow,u,-3.014,z,.646,.156,(k+i)%4?0x743519:0x44281d);
            face(solid,u,-3.005,z-.036,.636,.044,0x7e4924);
            face(solid,u,-2.995,z+.19,.571,.041,0xbbbbb2);
        }
    }
    box(x,-3.693,1.537,1.119,.948,2.1,0x9b978a);
    for(int k=0;k<5;k++){
        double z=.847+k*.356;
        face(solid,x,-3.201,z,.949,.341,edge);
        face(solid,x,-3.195,z+.088,.221,.056,steel);
        face(glow,x-.314,-3.182,z+.089,.031,.027,k%2?0xf16c3e:0x86d478);
    }
    for(double z:{1.975,2.67})
        face(glow,x,-3.024,z,3.707,.049,0xd38741);
}
// Inclined boards by the production racks. The work areas remain
// visible from outside between the three sculptural loaves.
for(double x:{demo-3.45,demo-.056,demo+3.72}){
    V centre=p(x,-.857,1.446);
    const V incline=up*.848-south*.530,normal=south*.848+up*.53;
    auto q=[&](double a,double b){return centre+right*a+incline*b;};
    for(int slat=-3;slat<=3;slat++){
        const double l=slat*.144-.071,r=l+.143;
        solid.quad(q(l,-.36),q(l,.37),q(r,.37),q(r,-.36),slat%2?0x96683e:0x8c613e);
        solid.quad(q(l,-.36),q(r,-.36),q(r,-.36)-normal*.026,q(l,-.36)-normal*.026,0x573d27);
    }
    for(int hand:{-1,1}){
        V a=q(hand*.504,-.361),b=q(hand*.504,.374);
        craft::rod(solid,a,b,.018,brass,6);
        craft::rod(solid,a,a-normal*.058,.023,steel,6);
        craft::rod(solid,b,b-normal*.058,.023,steel,6);
    }
    craft::rod(solid,q(-.532,-.341),q(.529,-.341),.022,0xb27b41);
    solid.pole(q(0,.14),centre-south*.286-up*.304,.034,edge,4);
    stockCard(x,-.391,1.091,x<demo-2?"TEDDY BEAR":x>demo+2?"TURTLE":"CRAB","Sourdough");
    if(x<demo-2){
        bearBread(q(0,-.314)+normal*.016,right,incline,normal,.655);
        continue;
    }
    if(x>demo+2){
        for(int s:{-1,1}){
            dough(q(.242*s,.113),right*.115,incline*-.082,normal*.084,0x93482a,0xd59545);
            dough(q(.242*s,-.128),right*.086,incline*-.074,normal*.068,0x93482a,0xce8739);
        }
        dough(q(0,.201),right*.131,incline*-.133,normal*.125,0x974420,0xe8a754);
        for(int s:{-1,1})solid.pole(q(.059*s,.247)+normal*.083,q(.059*s,.247)+normal*.139,.015,0x402419,7);
        dough(q(0,-.044),right*.247,incline*-.219,normal*.139,0x87411c,0xae5929);
        for(int k=-2;k<=2;k++)for(int j=-1;j<=1;j++){
            if(std::abs(k)==2 && j)continue;
            const double h=(j-.32)*.113;
            dough(q(k*.086,h)+normal*(.124-.013*k*k-.018*j*j),right*.049,incline*-.058,normal*.041,0xb4682e,0xedaf58);
        }
        continue;
    }
    // Crust-cut Dungeness loaf. Sweep tapered, uneven rolls along the
    // folded legs. The inside of each bend browns more slowly than the tip.
    dough(centre,right*.219,incline*-.173,normal*.146,0x933f1d,0xda8c43);
    for(int sign:{-1,1}){
        auto appendage=[&](V a,V b,V c,double width,double toast){
            auto mid=[&](double t){
                const double l=1.-t;
                return a*(l*l)+b*(2.*l*t)+c*(t*t);
            };
            constexpr int count=7,rows=7;
            auto outer=[&](int j,int k){
                const double t=j/double(rows),phi=(k%count)*2.*pi/count;
                const V along=craft::normal(mid(t+.001)-mid(t-.001));
                const V sideways=normal.cross(along);
                double w=width*std::sqrt(1.-std::pow(t,4.))*(.939+.146*std::sin(t*5.91+toast));
                V n=normal*std::sin(phi)+sideways*std::cos(phi);
                const V pos=mid(t)+n*w+normal*(.006+.64*w);
                n=craft::normal(n+along*(.071+.971*t*t*t));
                const RGB tone=std::sin(phi)<.14?0x9e4b25:(t>.76?0x9d4220:0xd2823b);
                const double f=std::sin(toast+4.09*j+7.58*k);
                return Vertex{pos,n,flora::tint(tone,.983+.146*f)};
            };
            for(int k=0;k<count;k++){
                auto v=outer(0,k),w=outer(0,k+1);
                for(int j=1;j<rows;j++){
                    auto t=outer(j,k+1),u=outer(j,k);
                    solid.data.insert(solid.data.end(),{v,w,t,v,t,u});
                    v=u;w=t;
                }
                solid.data.insert(solid.data.end(),{v,w,outer(rows,k)});
            }
        };
        auto bend=[&](double a,double b){return q(sign*a,b);};
        for(int k=0;k<4;k++){
            const double h=.061-k*.063,w=.359-k*.021;
            appendage(bend(.138,h),bend(w+.041,h+.023-k*.012),bend(w+.045-k*.012,h-.147),
                      .036-k*.002,.85+k*.317+.129*sign);
            dough(bend(.169,h-.016)+normal*.028,right*.058,incline*-.037,normal*.049,0xa1562c,0xf2b462);
        }
        appendage(bend(.131,.079),bend(.282,.043),bend(.311,.169),.056,.231*sign);
        dough(bend(.303,.158),right*.101,incline*-.085,normal*.112,0x99421e,0xe5984e);
        appendage(bend(.269,.185),bend(.185,.193),bend(.188,.293),.039,.817);
        appendage(bend(.318,.167),bend(.363,.294),bend(.235,.311),.046,.399);
        dough(bend(.082,.106)+normal*.091,right*.041,incline*-.037,normal*.053,0xa15b27,0xeab374);
        dough(bend(.082,.106)+normal*.136,right*.019,incline*-.018,normal*.021,0x3e2116,0x4d2915);
    }
    // Incise the carapace with three gently curling scored ridges. Each
    // rib follows the same convex envelope as the crown of the loaf.
    for(int j=-1;j<=1;j++){
        auto score=[&](int k,double band){
            double t=k*.25-1.;
            double a=.294*j-.083*t+.057*band*(1.-.91*t*t),b=.57*t-.127;
            double h=.146*std::sqrt(std::max(0.,1.-a*a-b*b));
            return q(.219*a,.173*b)+normal*(h+(band==0?.009:0.));
        };
        for(int k=0;k<8;k++){
            solid.quad(score(k,-1),score(k,0),score(k+1,0),score(k+1,-1),0xf3c076);
            solid.quad(score(k,0),score(k,1),score(k+1,1),score(k+1,0),0x873c1d);
        }
    }
}
// Rail with suspended bakery baskets. The public-facing view is a still
// excerpt of an overhead bread conveyor. Clear the hanging cafe lights.
for(int part:{0,1}){
    double begin=part?demo-pitch:1.89*pitch,finish=part?demo+pitch:4.79*pitch;
    const double y=-1.595;
    box((begin+finish)*.5,y,3.536,finish-begin,.124,.103,steel);
    face(solid,(begin+finish)*.5,y+.065,3.552,finish-begin,.019,zinc);
    for(int k=0;k<5;k++)box(begin+(finish-begin)*k*.25,y,3.995,.037,.049,.89,steel);
    const int carriers=part?4:6;
    for(int k=0;k<carriers;k++){
        const double c=begin+(.27+k+.11*((k*3)%4))*(finish-begin)/carriers;
        const double centreHeight=(part?2.556:2.797)+.064*(k%2);
        box(c,y,3.453,.176,.107,.12,edge);
        for(int s:{-1,1})solid.pole(p(c,y,3.422),p(c+.38*s,y,centreHeight+.293),.019,steel,4);
        auto hoop=[&](double n,double z,double dr){
            double t=pi*n/5.;
            return p(c+(.302+.283*z+dr)*std::cos(t),y+(.186+.194*z+dr)*std::sin(t),centreHeight+z);
        };
        for(int n=0;n<10;n++){
            auto ring=[&](double lo,double hi,double dr,RGB ink){
                solid.quad(hoop(n,lo,dr),hoop(n+1,lo,dr),hoop(n+1,hi,dr),hoop(n,hi,dr),ink);
            };
            for(int row=0;row<8;row++){
                double z=.035*row;
                ring(z,z+.027,.001,row%2?0xb9783b:0xb57a43);
                ring(z+.027,z+.035,0,0x714728);
            }
            craft::rod(solid,hoop(n,0,.009),hoop(n,.278,.009),.007,n%2?0xd69b54:0x976334,4);
            ring(.251,.301,.017,0xd5a461);
            ring(.036,.065,.011,0x844421);
            solid.tri(hoop(n+1,0,0),hoop(n,0,0),p(c,y,centreHeight),0x89532d);
        }
        if((k+part)%3!=1)
            for(int h:{-1,1})boule(p(c+.163*h,y,centreHeight+.192),.182,.186,(k+2+h)%2);
    }
}
// Vinyl lettering and pull-side decals sit on the outer surface of glass.
// Keep broad unobstructed openings through the display panes.
for(int j:{0,1}){
    double x=(j+.5)*pitch;
    for(int dir:{-1,1}){
        double u=x+dir*pitch*.125;
        for(double z:{1.391,1.838})face(solid,u,-.171,z,.983,.014,0xe6cb95);
        wharf::print::text(printLayer,p(u,-.156,1.674),right,"BOUDIN",1.074,.175,ivory,false,wharf::print::Grotesk,.139);
        wharf::print::text(printLayer,p(u,-.156,1.493),right,"SAN FRANCISCO",.898,.073,ivory,false,wharf::print::Roman,.094);
    }
}

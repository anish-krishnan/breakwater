// Local to jefferson::Bay. Reference views of 145 Jefferson show a single
// large stadium arch on the candy shop and paired lights to its right.
void confectionArch(double width,RGB limestone)const{
    namespace type=wharf::print;
    constexpr RGB pink=0xd11674,cream=0xfff2df,steelwork=0x29373f;
    fanlight(width-.94,limestone);
    box(0,.045,4.48,width-.123,.135,1.95,0xe2c89d);
    rect(wall,0,.127,4.473,width*.698,1.894,frame);
    rect(glazing,0,.162,4.473,width*.682,1.866,0x72818c);
    for(int k=-3;k<=3;++k)box(k*1.047,.184,4.454,.068,.124,1.915,steelwork);
    for(int s:{-1,1}){
        const double x=s*.417*width;
        box(x,.26,4.23,1.572,.397,7.843,0xe5cca6);
        for(int k=0;k<16;k++)rect(wall,x,.465,.694+.466*k,1.573,.023,0xb19875);
        for(double z:{.365,.616,6.136,6.398})box(x,.341,z,1.724,.562,.131,stone);
        box(x,.514,3.452,1.47,.163,3.808,pink);
        rect(wall,x,.607,3.452,1.313,3.626,s>0?0x236097:0x0092a7);
        rect(wall,x,.615,3.767,1.288,.514,0xfbce6b);
        for(int j=0;j<7;++j){
            double a=.94*j+s;
            wall.pole(pos(x+.41*std::cos(a),.614,4.588+.347*std::sin(a)),
                      pos(x+.41*std::cos(a),.676,4.588+.347*std::sin(a)),.155,j%2?0xd83143:0xdf9855,11);
        }
        type::text(printLayer,pos(x,.628,3.764),axis,"IT'SUGAR",1.183,.197,0xa91a61,false,type::Round,-.026);
        type::text(printLayer,pos(x,.626,3.082),axis,s>0?"CANDY":"SWEET",1.165,.261,cream,false,type::Block);
        type::text(printLayer,pos(x,.626,2.754),axis,s>0?"FOR MILES":"TREATS",1.173,.227,0xffcb39,false,type::Block);
        for(double z:{2.15,2.23})rect(wall,x,.628,z,.72,.018,cream);
    }
    // The two curved truss rails project beyond the glass. The cross
    // braces, lamp cages, pins and steel legs are separate geometry.
    auto rail=[&](double t,double d,double height){
        return pos(t*width*.449,d,6.521+height-1.078*t*t);
    };
    for(int j:{0,1}){
        const double z=j*1.197;
        for(int k=-32;k<32;k++){
            double l=k/32.,r=l+1./32.;
            wall.quad(rail(l,.975,z-.116),rail(l,.975,z+.116),rail(r,.975,z+.116),rail(r,.975,z-.116),steelwork);
            for(int s:{-1,1})wall.quad(rail(l,.553,z+s*.114),rail(l,.975,z+s*.114),rail(r,.975,z+s*.114),rail(r,.553,z+s*.114),iron);
            wall.pole(rail(l,.953,z),rail(l,1.039,z),.054,0xb08047,8);
            lit.pole(rail(l,1.036,z),rail(l,1.063,z),.039,0xffcf73,7);
        }
    }
    for(int k=-6;k<6;++k){
        double l=k/6.,r=l+1./6.;
        wall.pole(rail(l,.746,0),rail(l,.746,1.196),.083,steelwork,5);
        wall.pole(rail(l,.756,k%2?0:1.186),rail(r,.756,k%2?1.186:0),.075,steelwork,5);
    }
    for(int s:{-1,1}){
        double x=s*.395*width;
        for(int k:{-1,1}){
            box(x+.268*k,.625,7.971,.092,.156,3.595,steelwork);
            wall.pole(pos(x+.273*k,.697,7.037),pos(x-.273*k,.697,9.431),.05,steelwork,4);
        }
        wall.pole(rail(s,.711,0),rail(s,.711,1.187),.109,iron,5);
        box(x,.629,9.836,1.704,.231,1.049,iron);
        for(int k=-2;k<=2;k++)for(int r=-1;r<=1;r++){
            double y=x+k*.334,z=9.84+r*.329;
            wall.pole(pos(y,.717,z),pos(y,.931,z),.151,0x333537,10);
            lit.pole(pos(y,.929,z),pos(y,.968,z),.112,0xffba42,10);
        }
    }
    box(0,.473,4.403,6.458,.494,1.511,iron);
    for(int k:{-1,1})box(2.713*k,.495,5.323,.103,.355,1.92,iron);
    rect(wall,0,.737,4.403,6.323,1.405,pink);
    // A low, wide monoline with rounded terminals, drawn from strokes.
    const auto pt=[&](double x,double z){return pos(x-2.65,.798,4.394+z);};
    // Sweep the diffuser once along each bend. Only terminate open ends,
    // leaving tangential joins flush with the straight sections.
    constexpr RGB porcelain=0x87fff6f1;
    auto tip=[&](V p,V dir){
        craft::turn(wall,p,dir,12,{{-.002,.061,porcelain},{.025,.056,porcelain},
                                    {.049,.038,porcelain},{.061,0}});
    };
    auto stroke=[&](double x,double z,double a,double y,bool start=true,bool end=true){
        const V v=pt(x,z),w=pt(a,y);
        craft::wire(wall,[&](double t){return v+(w-v)*t;},.061,porcelain,1,12,face);
        if(start)tip(v,v-w);
        if(end)tip(w,w-v);
    };
    auto arcStroke=[&](double x,double z,double rx,double ry,double lo,double hi,bool start=false){
        auto path=[&](double t){
            double a=lo+(hi-lo)*t;
            return pt(x+rx*std::cos(a),z+ry*std::sin(a));
        };
        craft::wire(wall,path,.061,porcelain,int((hi-lo)*7),12,face);
        if(start)tip(path(0),path(0)-path(.001));
    };
    stroke(0,-.318,0,.318);
    stroke(.206,.316,.901,.316);stroke(.548,.316,.548,-.317,false);
    stroke(1.074,.315,1.031,.193);
    arcStroke(1.416,.166,.299,.16,0,pi*1.5,true);
    arcStroke(1.416,-.154,.331,.16,pi,2.5*pi,true);
    for(double x:{1.892,2.63})stroke(x,.313,x,-.056,true,false);
    arcStroke(2.261,-.056,.369,.265,pi,2*pi);
    arcStroke(3.182,0,.389,.337,.161*pi,2*pi,true);
    stroke(3.571,0,3.261,0);
    for(double x:{3.742,4.436})stroke(x,.023,x,-.322,false);
    arcStroke(4.089,.023,.347,.297,0,pi);
    stroke(3.742,-.051,4.436,-.051,false,false);
    stroke(4.632,-.321,4.632,.311);stroke(4.632,.311,5.108,.311,false,false);
    arcStroke(5.108,.162,.188,.149,-pi*.5,pi*.5);
    stroke(4.632,.013,5.108,.013,false,false);stroke(5.102,.011,5.311,-.323);
    // Double-sided projecting sign with warm perimeter bulbs.
    V hub=pos(4.013,1.956,5.307);
    for(int s:{-1,1}){
        Bay f(wall,lit,glazing,printLayer,hub,yaw+s*turn);
        if(s>0)f.box(0,0,0,2.682,.36,2.109,0x711238);
        f.rect(wall,0,.187,0,2.623,2.034,0xbc1457);
        for(int k:{-1,1}){
            for(int i=-10;i<=10;i++)f.rect(lit,i*.124,.201,k*.971,.038,.038,light);
            for(int i=-7;i<=7;i++)f.rect(lit,k*1.264,.201,i*.118,.038,.038,light);
            if(s>0)f.box(-1.633,0,k*.524,.706,.183,.141,iron);
        }
        type::text(printLayer,f.pos(0,.209,.405),f.axis,"WORLD'S LARGEST",2.171,.158,cream,true,type::Grotesk);
        type::text(printLayer,f.pos(0,.209,0),f.axis,"CANDY",2.118,.424,0xffc92e,true,type::Block,-.029);
        type::text(printLayer,f.pos(0,.209,-.426),f.axis,"DEPARTMENT STORE",2.171,.153,cream,true,type::Grotesk);
    }
}

void escapeEntry(double width,RGB trim)const{
    namespace type=wharf::print;
    constexpr RGB dark=0x171b26,white=0xf8fbff;
    box(0,.193,4.528,width-.132,.456,2.043,trim);
    const double span=width-.942;
    for(int s:{-1,1}){
        double u=span*.231*s;
        double w=.432*span;
        arch(u,.394,8.774,w,1.428,.196,stone);
        arch(u,.451,8.774,w+.377,1.631,.11,trim);
        rect(wall,u,.09,7.32,w,3.013,dark);
        rect(wall,u,.128,7.5,w-.142,2.389,s<0?0x922c52:0x1f5982);
        rect(glazing,u,.224,7.367,w-.086,2.817,0x8095a1);
        for(int k=0;k<24;k++){
            auto arcPoint=[&](int j,double d){
                double a=pi*j/24.;
                return pos(u+.5*w*std::cos(a),d,8.774+1.425*std::sin(a));
            };
            wall.tri(pos(u,.105,8.772),arcPoint(k+1,.105),arcPoint(k,.105),k%4?0x20546c:0x842a43);
            glazing.tri(pos(u,.223,8.772),arcPoint(k+1,.223),arcPoint(k,.223),0x748e9c);
        }
        for(int j:{-1,1})box(u+j*w*.299,.272,7.898,.056,.16,3.997,iron);
        box(u,.247,8.735,w,.155,.106,iron);
        box(u,.448,5.47,w+.208,.436,.212,stone);
    }
    // Coloured fan over the door, beneath a riveted bulb fascia.
    arch(0,.471,3.362,span-.146,1.017,.191,trim);
    constexpr RGB wedges[]={0xbf6033,0xaa3c76,0x4d5c99,0xc0374e,0x267489,0x882a52,0xd99447,0x419484};
    for(int i=0;i<32;++i){
        auto pt=[&](int j,double d){double a=pi*j/32.;return pos((span*.5-.079)*std::cos(a),d,3.362+std::sin(a)*1.021);};
        wall.tri(pos(0,.448,3.331),pt(i+1,.448),pt(i,.448),wedges[i/4]);
        if(i%4==0)wall.pole(pos(0,.455,3.336),pt(i,.455),.022,iron,4);
    }
    gameTransom(span);
    box(0,.917,5.161,span,1.469,1.26,dark);
    for(int s:{-1,1}){
        for(int k=0;k<55;k++)lit.pole(pos(span*(k/55.-.49),1.641,5.16+.55*s),pos(span*(k/55.-.49),1.721,5.16+.55*s),.033,light,7);
        for(int i=0;i<12;i++)rect(lit,s*(span*.5-.061),1.671,4.71+.083*i,.046,.048,light);
        box(0,1.428,5.162+s*.633,span,.51,.058,iron);
        for(int k=0;k<5;++k)wall.pole(pos(s*(.94+k*.93),.201,4.277),pos(s*(.94+k*.93),1.467,4.56),.048,iron,5);
    }
    type::relief(printLayer,pos(.542,1.665,5.172),axis,"THE ESCAPE GAME",span-1.88,.678,white,true,type::Sans,.031,.042,&wall);
    const double x=-span*.5+.816;
    for(int i=0;i<34;++i){
        auto mark=[&](int n){return pos(x+.407*std::cos(pi*n/17.),1.691,5.162+.407*std::sin(pi*n/17.));};
        wall.pole(mark(i),mark(i+1),.032,white,6);
    }
    rect(wall,x,1.704,5.071,.339,.288,white);
    rect(wall,x,1.721,5.097,.051,.125,dark);
    arch(x,1.704,5.229,.187,.151,.047,white);
    V hub=pos(.451*width,.924,8.516);
    for(int s:{-1,1}){
        Bay f(wall,lit,glazing,printLayer,hub,yaw+s*turn);
        if(s>0)f.box(0,0,0,1.285,.334,4.967,0x77251d);
        f.rect(wall,0,.181,0,1.217,4.893,iron);
        f.rect(wall,0,.194,0,1.101,4.747,dark);
        for(int k=0;k<6;k++)type::text(printLayer,f.pos(0,.215,1.941-.767*k),f.axis,
            std::string_view(&"ESCAPE"[k],1),.904,.569,white,true,type::Sans);
    }
}

void grillBoard(double u,int i)const{
    namespace type=wharf::print;
    constexpr RGB cream=0xffedd4;
    const char* titles[]={"From the Grill","Starters","At the Bar"};
    const char* lines[][7]={
        {"Top Sirloin","Riblets","Baby Back Ribs","Classic Burger","Grilled Chicken","Steak & Shrimp","Fish & Chips"},
        {"Boneless Wings","Mozzarella Sticks","Spinach Dip","Onion Rings","Quesadilla","Chicken Tenders","Chicken Salad"},
        {"Margarita","Lemonade","Draft Beer","Iced Tea","Bottled Beer","Sangria","Coffee"}
    };
    type::text(printLayer,pos(u,.408,3.321),axis,titles[i],1.125,.142,cream,true,type::Italic,.001);
    for(int s:{-1,1}){
        rect(wall,u,.402,2.48+.624*s,1.067,.014,brass);
        for(int t:{-1,1})rect(wall,u+.571*t,.404,2.57+.999*s,.033,.033,brass);
    }
    for(int k=0;k<7;k++){
        double z=2.974-k*.166;
        type::text(printLayer,pos(u,.415,z),axis,lines[i][k],1.138,.067,cream,false,type::Grotesk,.042);
        if(k!=6)rect(wall,u,.409,z-.082,.193,.009,brass);
    }
    type::text(printLayer,pos(u,.411,1.708),axis,"FISHERMAN'S WHARF",1.033,.049,cream,false,type::Gothic,.143);
}

// A hand-shaped fruit outline sits beside the mixed-case white letters.
// Concentric sections round the rim and pull the upper lobes down at
// the stem. All three parts cast a shadow onto their own steel bracket.
void orchardBadge(double u,double d,double z,double size)const{
    auto at=[&](double x,double v,double y){return pos(u+size*x,d+v*size,z+y*size);};
    constexpr int segments=40;
    auto curve=[&](int i,double scale,double v){
        double a=i*2.*pi/segments,s=std::sin(a),c=std::cos(a);
        double x=.497*c*(1.+.144*s);
        double h=.455*s-.035+(s>0.?-.15:.052)*std::exp(-c*c*14.);
        return at(scale*x,v,scale*h);
    };
    constexpr double r[]={1.119,1.119,1.057,.956,.878,.734,.534,.371};
    constexpr double reach[]={0.,.043,.073,.073,.087,.133,.158,.165};
    constexpr RGB tint[]={0x36312d,0x84b79272,0xfff0d9,0x84372b,0x812024,0xa82526,0xb72b2c};
    for(int i=0;i<segments;i++){
        for(int j=0;j<7;j++)
            wall.quad(curve(i,r[j],reach[j]),curve(i+1,r[j],reach[j]),curve(i+1,r[j+1],reach[j+1]),curve(i,r[j+1],reach[j+1]),tint[j]);
        wall.tri(curve(i,r[7],reach[7]),curve(i+1,r[7],reach[7]),at(0,.169,0),0xba3030);
    }
    wall.pole(at(-.049,.122,.251),at(.041,.108,.557),size*.032,0x694729,6);
    for(int s:{-1,1}){
        for(int j=0;j<10;j++){
            auto leaf=[&](int k,int side){
                double t=k*.1,c=(.009+.117*std::sin(t*pi))*side;
                return at(.017+t*.367-c,.151+std::sin(t*pi)*.047-.026*std::abs(side),.401+t*.41+c);
            };
            wall.quad(leaf(j,0),leaf(j,s),leaf(j+1,s),leaf(j+1,0),s<0?0x5d8338:0x779035);
        }
    }
}

// Display graphics for the games tenant. Keep text within individual
// panes, with a coloured number wheel rising above the entrance.
void gameTransom(double span)const{
    namespace type=wharf::print;
    const char* numbers[]={"5","10","15","25","50","75","90","100"};
    for(int i=0;i<8;i++){
        double a=(i+.5)*pi/8.;
        double x=span*.342*std::cos(a),z=3.448+.691*std::sin(a);
        type::text(printLayer,pos(x,.469,z),axis,numbers[i],.492,.203,0xf6df98,false,type::Block,.03);
    }
    const auto center=pos(0,.448,3.713);
    wall.pole(center,center+face*.091,.489,0x41255b,28);
    wall.pole(center+face*.091,center+face*.106,.436,0x68294e,28);
    for(int i=0;i<27;i++){
        const auto lightP=center+axis*(.458*std::cos(i*2.*pi/27.))+V(0,0,.458*std::sin(i*2.*pi/27.));
        wall.pole(lightP,lightP+face*.108,.016,light,5);
    }
    type::text(printLayer,pos(0,.565,3.799),axis,"GREAT BIG",.717,.112,0xf9e4c9,true,type::Block,-.027);
    type::text(printLayer,pos(0,.565,3.633),axis,"GAME SHOW",.744,.115,0xffecb7,true,type::Block,-.027);
    for(int s:{-1,1}){
        double u=span*.231*s,w=.432*span;
        for(int j=-2;j<=2;++j){
            double x=u+j*w*.201;
            rect(wall,x,.137,7.457,.2*w,2.301,s<0?(j%2?0x9e275a:0x287494):(j%2?0x354761:0xac2755));
            for(int k=0;k<20;k++){
                double a=k*pi/10.;
                rect(wall,x+.33*std::cos(a),.145,7.471+.814*std::sin(a),.072,.063,0xe29957);
            }
        }
        rect(wall,u,.166,7.543,w-.156,1.355,s<0?0x46214c:0xf4e9cb);
        for(int j:{-1,1})rect(wall,u,.179,7.543+j*.644,w-.234,.024,s<0?0xf6bd5e:0x443243);
        type::text(printLayer,pos(u,.193,7.823),axis,s<0?"GREAT BIG":"THE ESCAPE",w-.392,.412,s<0?0xffe6c1:0x231d29,false,type::Block,.02);
        type::text(printLayer,pos(u,.193,7.26),axis,s<0?"GAME SHOW":"GAME",w-.466,.461,s<0?0xfff5d5:0x231d29,false,type::Block,.019);
        for(int j=0;j<14;++j){
            auto p=[&](double k,double r){double a=k*pi/14.;return pos(u+std::cos(a)*(.5*w+.235+r),.474,8.774+std::sin(a)*(1.655+r));};
            wall.quad(p(j+.02,0),p(j+.02,.094),p(j+.976,.094),p(j+.976,0),j%4?0xd3bc96:0xc7ab81);
        }
    }
    for(int s:{-1,1}){
        for(int j=0;j<12;j++){
            double x=(span*.5+.288)*s;
            box(x,.263,3.52+.346*j,.512,.418,.338,j%2?0xc3a989:0xceb68d);
        }
    }
}

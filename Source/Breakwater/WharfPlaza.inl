// Port opening photographs, September 2026. Approximate furnishing
// positions in the gap left after the demolition of No. 8. All shapes
// below are modelled in metres, including individual letters on the blade.
void plazaPot(double x,double y,double size,int seed){
    const V base(x,y,.14),up(0,0,1);
    auto p=[&](double a,double r,double z){return base+(craft::radial(a)*r+up*z)*size;};
    constexpr RGB rim=0x788a9086,patina=0x94666558,body=0x95616a64;
    craft::turn(fittings,base,up,24,{{0,.395*size,patina},{.044*size,.406*size,patina},
        {.059*size,.445*size,body},{.176*size,.503*size,body},{.421*size,.606*size,body},
        {.655*size,.674*size,body},{.73*size,.689*size,patina},{.75*size,.701*size,rim},
        {.782*size,.7*size,rim},{.797*size,.686*size,rim},{.797*size,.641*size,patina},
        {.78*size,.629*size,patina},{.74*size,.62*size,0xbc443832},{.74*size,0}});
    flora::Random rng(134987u+seed);
    const int variant=seed%3;
    // Strappy, folded rosettes separate from the bush behind. Vary the
    // terminal curl, width and the amount of dead foliage on the rim.
    const RGB shades[]={0x687b46,0x5a7440,0x607d51,0x4a6339,0x869b65};
    for(int i=0;i<47;i++){
        const double a=i*2.39996+seed;
        const double r=.151+.671*i/46.;
        const double h=1.53-.671*r+.181*rng.signedUnit()-.119*variant;
        const V side=craft::radial(a+turn)*size*(.032+.033*rng.next());
        V tip=p(a+.182,r,std::max(h-.226,.557));
        const V start=p(a,.238*r,.734),out=p(a,.336*r,h+.311),mid=p(a+.1,.851*r,h+.165);
        V left=start-side*.24,last=start,right=start+side*.24;
        const RGB leaf=i>37 && i%4==0?0x947446:shades[(i+seed)%5];
        for(int k=1;k<=4;k++){
            const double t=k*.2;
            V c=craft::bezier(start,out,mid,tip,t);
            V edge=c+up*(.018*std::sin(t*4.)),wid=side*std::sin(t*3.);
            RGB color=flora::tint(leaf,.61+t*.51);
            craft::patch(hardware,left,last,c,edge-wid,color);
            craft::patch(hardware,last,right,edge+wid,c,flora::tint(color,.89));
            left=edge-wid;last=c;right=edge+wid;
        }
        craft::facet(hardware,left,last,tip,leaf);craft::facet(hardware,last,right,tip,flora::tint(leaf,.861));
    }
    for(int j=0;j<24;j++){
        const int tile=(j+variant)%2?1:2;
        double a=2.39996*j;
        V start=p(a,.15,.83),c=p(a,.21+.538*rng.next(),1.24+.455*rng.next()+.114*variant);
        V right=craft::radial(a+turn)*(.204+.221*rng.next());
        auto vert=[&](V q,int u,int v){
            RGB color=flora::tint(variant?0x879454:0x739264,v?.41:.86+.214*rng.next());
            return Vertex{q,(q-p(0,0,.635)).unit(),flora::flex(color,v?6:35),packedUV(((tile&1)+u)*.5,((tile>>1)+v)*.5)};
        };
        auto l=vert(start-right,0,1),r=vert(start+right,1,1),t=vert(c+right,1,0),b=vert(c-right,0,0);
        leaves.data.insert(leaves.data.end(),{l,r,t,l,t,b});
    }
}
// Catenary of small opal lamps. The wires use chord segments and a
// parabolic sag. Duplicating these as point lights is too expensive on iOS.
void festoon(V a,V b,int count,double sag){
    auto point=[&](int n){
        double t=double(n)/count;
        return a+(b-a)*t-V(0,0,4.*sag*t*(1.-t));
    };
    for(int k=1;k<=count;k++){
        V p=point(k);
        hardware.pole(point(k-1),p,.012,0x161f22,4);
        if(k==count)break;
        hardware.pole(p,p-V(0,0,.128),.025,0x20252b,4);
        craft::turn(lamps,p,{0,0,1},6,{{-.227,0,0xffdfa7},{-.215,.033,0xffdfa7},
            {-.181,.044,0xffdfa7},{-.152,.032,0xffdfa7},{-.126,.021,0xffdfa7},{-.126,0}});
    }
}
// A steamed Dungeness. The shell widens toward the lateral spines. The
// legs curl inward and the pale mobile fingers close against each claw.
void steamedCrab(const Elevation& stall,V o,double angle,double size,RGB hue){
    using namespace craft;
    Mesh& m=fittings;
    auto along=stall.axis*std::cos(angle)+stall.face*std::sin(angle);
    auto across=stall.face*std::cos(angle)-stall.axis*std::sin(angle);
    const V up(0,0,1);
    auto pt=[&](double a,double d,double h){
        return o+(along*a+across*d+up*(h+.163*d))*size;
    };
    auto glaze=[](RGB tint,double strength){return 0x68000000|flora::tint(tint,strength);};
    auto joint=[&](V a,V b,double thick,double thin,RGB color){
        V v=b-a;
        craft::turn(m,a,v,5,{{0,thick*size,color},{std::sqrt(dot(v,v)),thin*size}});
    };
    struct Slice {double r,z,slope;};
    constexpr Slice shell[]={{.72,-.012,-1.32},{1.,.022,-.59},{.982,.032,.33},{.824,.052,.782},{.499,.069,1.192},{.226,.076,1.406}};
    constexpr int steps=22;
    auto vertex=[&](int j,int k,RGB color){
        const Slice q=shell[k];
        const double theta=j*(2.*pi/steps),s=std::sin(theta),c=std::cos(theta);
        double r=q.r*(1.+.03*std::cos(6.*theta)+.021*std::sin(theta*3.));
        double h=q.z+.004*s+.003*std::cos(4.*theta)*std::sin(q.r*pi);
        V n=normal((along*c+across*s)*std::cos(q.slope)+(up-across*.163)*std::sin(q.slope));
        return Vertex{pt(c*r*(.108+.018*s),s*r*.082,h),n,color};
    };
    for(int j=0;j<steps;j++){
        for(int k=0;k<5;k++){
            RGB col=k==0?0x799c4628:k==1?0x62f2904b:glaze(hue,.959+.064*std::sin(5.*j+2.*k+angle));
            auto a=vertex(j,k,col),b=vertex(j+1,k,col),c=vertex(j+1,k+1,col),d=vertex(j,k+1,col);
            m.data.insert(m.data.end(),{a,b,c,a,c,d});
            if(k==4)m.data.insert(m.data.end(),{d,c,{pt(0,0,.078),up,col}});
            if(k==0)facet(m,b.pos,a.pos,pt(0,0,-.016),0x9cc37444);
        }
    }
    for(int s:{-1,1}){
        V eye=pt(s*.036,.075,.03);
        rod(m,eye,eye+across*.012,.0052,0x572c1915,6);
        // Serrated leading edge of the carapace.
        for(int k=0;k<8;k++){
            double a=.015+k*.138;
            auto edge=[&](double t,double r){return pt(s*r*std::cos(t)*(.108+.018*std::sin(t)),r*.082*std::sin(t),.027);};
            facet(m,edge(a,.951),edge(a+.05,k?1.065:1.156)+up*.003,edge(a+.13,.951),0x67ec9048);
        }
        for(int j=0;j<4;j++){
            double x=.153-.016*j+.005*std::sin(j+angle*7),y=.024-.039*j;
            V knee=pt(s*x,y,.027+.009*std::sin(j*3.+angle));
            V heel=pt(s*(x+.012),y-.046,.013);
            joint(pt(s*.068,.023-.021*j,.012),knee,.014,.009,glaze(hue,1.08));
            joint(knee,heel,.011,.008,0x6eee8240);
            joint(heel,pt(s*(x-.021),y-.063,-.014),.008,.0017,0x72de9e63);
        }
        V elbow=pt(s*.138,.083,.016),wrist=pt(s*.111,.112,.014),claw=pt(s*.072,.131,.008);
        joint(pt(s*.062,.027,.008),elbow,.017,.014,glaze(hue,.82));
        joint(elbow,wrist,.018,.021,glaze(hue,1.04));
        V d=claw-wrist;
        double l=std::sqrt(dot(d,d));
        craft::turn(m,wrist,d,9,{{0,.017,0x60e65b23},{l*.36,.026,0x65ef7634},
            {l*.82,.025,0x65f08d4a},{l,.019,0x67f3ad72},{l,0}});
        for(int j:{-1,1}){
            V q=claw+across*(j*.011);
            bend(m,q,pt(s*.056,.133+j*.024,.014),pt(s*.041,.125+j*.019,.009),
                 pt(s*.031,.112+j*.006,.009),.0063,0x6df2c692,5,5);
        }
        for(int k=0;k<4;k++){
            V q=wrist+d*(.32+k*.14)+up*.022;
            facet(m,q-along*.004,q+up*.008,q+along*.004,0x73ffd285);
        }
    }
}
// Rolled rims, steam vents, riveted handles and a brushed return on the
// lid stay visible looking down from the eye-height walk camera.
void cooktop(const Elevation& b,double u,bool tall){
    using namespace craft;
    Mesh& m=fittings;
    constexpr RGB tin=0x42b0b4af,lip=0x30d0d3c9,pan=0x53505853,
        recess=0x803c3936,heat=0x817c5437,cast=0x55323638,grip=0x93231e1b;
    const V up(0,0,1),p=b.pos(u,.539,1.346);
    const double h=tall?.563:.475;
    shell(m,p,b.axis,b.face,.786,.746,.057,{{0,.018,cast},{.012,.006,pan},
        {.066,.006,tin},{.073,.013,lip},{.075,.061,recess},{.071,.074,cast}},3);
    craft::turn(m,p,up,24,{{.07,.24,heat},{.078,.261,pan},{.087,.264,cast},{.098,.264,cast},{.098,0}});
    craft::turn(m,p,up,32,{{.098,.199,heat},{.104,.234,heat},{.112,.252,pan},
        {.124,.262,tin},{.14,.265,tin},{h-.027,.265,pan},{h-.023,.268,tin},
        {h-.014,.268,lip},{h-.009,.275,lip},{h+.001,.275,recess},{h+.003,.27,recess},{h+.004,0}});
    craft::turn(m,p,up,32,{{h+.004,.273,pan},{h+.008,.28,lip},{h+.015,.281,tin},
        {h+.019,.274,tin},{h+.019,.253,pan},{h+.024,.248,lip},{h+.031,.244,tin},
        {h+.049,.192,tin},{h+.067,.122,tin},{h+.075,.077,tin},{h+.075,0}});
    for(int s:{-1,1}){
        V lug=p+up*(h-.107)+b.axis*(s*.252);
        V raised=lug+up*.044+b.axis*(s*.106);
        for(int t:{-1,1}){
            V stud=lug+b.face*(t*.066);
            rod(m,stud,stud+b.axis*(s*.016),.021,pan,10);
            bend(m,stud,stud+b.axis*(s*.061),raised+b.face*(t*.114),raised+b.face*(t*.056),.009,lip,8);
            V handle=p+b.axis*(s*.075)+up*(h+.073);
            if(t>0){
                rod(m,handle,handle+up*.012,.018,pan);
                bend(m,handle,handle+up*.033,handle+up*.061,handle+up*.061-b.axis*(s*.029),.009,tin,6);
            }
        }
        rod(m,raised-b.face*.056,raised+b.face*.056,.012,pan);
        V dial=p+b.face*.37+b.axis*(.266*s)+up*.038;
        craft::turn(m,dial,b.face,12,{{0,.028,lip},{.008,.028,grip},{.04,.024,pan},{.043,.019,grip},{.043,0}});
        rod(m,dial+b.face*.043,dial+b.face*.043+up*.016,.0026,lip,5);
    }
    V handle=p+up*(h+.134);
    rod(m,handle-b.axis*.05,handle+b.axis*.05,.014,grip,10);
    for(int i=0;i<4;i++){
        V vent=p+b.face*.089+b.axis*(.163+.016*(i%2))+up*(h+.053-.006*(i%2));
        rod(m,vent-b.axis*(.033*(i/2)),vent-b.axis*(.033*(i/2))+up*.004,.005,cast,6);
    }
    for(int j=-2;j<=2;j++)b.rect(lamps,u+.054*j,.917,1.383,.031,.009,j?0xa33a0f:0xff7821);
    // Two crossed wisps from the lid vents. Their motion and density are
    // sampled in the material, with no per-frame CPU or particle updates.
    const auto phase=RGB((tall?0x006900:0x00a800)|((int(std::abs(u)*53.)*19&255)<<16)|0x000083);
    V vent=p+b.face*.089+b.axis*.151+up*(h+.044);
    for(V axis:{b.axis,b.face}){
        auto pt=[&](double x,double y)->Vertex{
            V q=vent+axis*((x-.5)*.434)+up*(.476*y)+b.axis*(.123*y*y);
            return {q,axis.cross(up),phase,packedUV(x,y)};
        };
        auto a=pt(0,0),b0=pt(1,0),c=pt(1,1),d=pt(0,1);
        steam.data.insert(steam.data.end(),{a,b0,c,a,c,d});
    }
    // Long-handled tongs resting alongside the pot.
    for(int s:{-1,1}){
        V a=p+b.axis*(-.33+s*.007)-b.face*.221+up*.099;
        V d=p+b.axis*(-.317+s*.025)+b.face*.221+up*.091;
        bend(m,a,a+b.face*.22,d-b.face*.061,d,.006,lip,6);
        rod(m,d,d+b.face*.04,.013,tin);
    }
}
void stockShelf(const Elevation& b,double u,int bay,int side){
    using namespace craft;
    Mesh& m=fittings;
    const V up(0,0,1);
    constexpr RGB porcelain=0xa8f2e5cf,white=0xc9fff7e5,ink=0x9027464a,lip=0x41c0bcb5;
    shell(m,b.pos(u,.36,1.625),b.axis,b.face,1.17,.358,.034,{{0,.012,ink},{.007,0,lip},{.038,0,lip},{.045,.009,0x63979e99}},3);
    for(int k=-3;k<=3;++k){
        const V c=b.pos(u+.141*k,.391+.024*std::sin(k*1.7+side),1.669);
        if((bay==0 || bay*side<0) && k<1){
            RGB color=(k+side)%2?0x7fc13924:0x7fdaa12c;
            craft::turn(m,c,up,12,{{0,.038,color},{.009,.046,color},{.156,.046,color},
                {.166,.044,color},{.178,.034,white},{.181,.037,white},{.199,.037,white},
                {.202,.018,porcelain},{.215,.013,porcelain},{.253,.004,ink},{.253,0}});
            if(k%2)print::text(printLayer,c+b.face*.047+up*.094,b.axis,"HOT",.047,.024,0xffe2a8,false,print::Sans);
        }else{
            int size=(k+4+3*bay+side+18)%4;
            double top=.109+.024*size;
            craft::turn(m,c,up,12,{{0,.041,porcelain},{.005,.042,porcelain},{.034,.046,ink},
               {.038,.047,porcelain},{.074,.051,ink},{.079,.052,porcelain},
               {.094,.054,white},{top,.061,porcelain},{top+.006,.059,ink},{top+.006,.054,porcelain},
               {top-.033,.051,0xaaa19682},{top-.033,0}});
            for(int j=0;j<size;j++)
                craft::turn(m,c,up,12,{{.095+j*.024,.056,white},{.1+j*.024,.061,porcelain},{.106+j*.024,.056}});
            print::text(printLayer,c+b.face*.052+up*.058,b.axis,"SF",.054,.026,0xa43b26,false,print::Slab);
        }
    }
}
void icePan(const Elevation& b,double u,int seed){
    using namespace craft;
    Mesh& m=fittings;
    const V at=b.pos(u,.556,1.346),up(0,0,1);
    constexpr RGB rim=0x32dbd7c8,tin=0x49a0adaf,well=0x516a7779;
    shell(m,at,b.axis,b.face,.804,.786,.058,{{0,.056,well},{.021,.043,tin},
        {.099,.023,tin},{.109,.017,rim},{.112,.003,tin},{.122,.002,rim},{.129,.009,rim},
        {.129,.032,tin},{.119,.043,well},{.101,.044,0x84b6c9ca}},4,false);
    flora::Random rng(seed);
    // Hand-packed crushed ice catches different facets of the sky.
    for(int k=0;k<138;++k){
        V p=at+b.axis*(.341*rng.signedUnit())+b.face*(.34*rng.signedUnit())+up*.117;
        V x=radial(6.28*rng.next())*(.018+.023*rng.next());
        V y=up.cross(x)*(.78+.4*rng.next()),t=p+up*(.008+.018*rng.next())+x*.16;
        facet(m,p-x,p-y,t,0x7192bec7);facet(m,p-y,p+x,t,0x66d1dedc);
        facet(m,p+x,p+y,t,0x849db5bc);facet(m,p+y,p-x,t,0x63edf3ef);
    }
    // Parsley fronds and quartered lemon wedges along the rim.
    for(int s:{-1,1})for(int j:{-1,1}){
        const V c=at+b.axis*(.302*s)+b.face*(j*.293)+up*.144;
        for(int k=0;k<11;k++){
            V x=radial(k*2.4)*(.052+.033*rng.next()),y=up.cross(x)*.21;
            V tip=c+x+up*(.014+.038*rng.next()),mid=(tip+c)*.5+up*.016;
            for(int f:{-1,1})patch(m,c,mid+y*f,tip,mid,k%3?0x904d7128:0x907c942f);
        }
        const V x=radial(s*2.13+j*.4),y=up.cross(x),center=c+up*.029;
        for(int k=0;k<8;k++){
            auto p=[&](int i){double t=(i-4)*pi/8.;return center+x*(.048*std::sin(t))-up*(.045*std::cos(t));};
            V a=p(k),d=p(k+1);
            patch(m,a,d,d+y*.033,a+y*.033,0x80e2a721);
            facet(m,center,a,d,k%2?0x82ffed9c:0x82f2c85c);
            facet(m,center+y*.033,d+y*.033,a+y*.033,0x84ffe69b);
        }
        patch(m,center-x*.048,center+x*.048,center+x*.048+y*.033,center-x*.048+y*.033,0x84ffe49c);
    }
}
void counterDisplay(const Elevation& b,double u,int index){
    constexpr RGB trim=0x384749,white=0xffedc5,silver=0x6bb0b7b5,card=0x193439;
    // Tiled backsplash and pass-through windows. Offset in front of
    // the old block wall so the counter has real reveals and shadows.
    // A real service recess at the centre of each stall. The back
    // wall is 38 cm behind the server. Sides leave room for both arms.
    for(int s:{-1,1}){
        b.box(u+2.061*s,.097,2.128,2.829,.192,2.218,trim);
        b.box(u+.641*s,.131,1.816,.036,.221,2.978,0x6d7b7b);
    }
    b.box(u,.097,2.927,1.311,.192,.62,trim);
    b.box(u,.059,1.401,1.253,.039,2.443,0x34403d);
    for(int k=0;k<7;k++)b.rect(solid,u,.081,1.351+.184*k,1.244,.008,0x253031);
    b.rect(lamps,u,.084,2.469,.874,.038,0xffd68e);
    print::text(printLayer,b.pos(u,.096,2.302),b.axis,index<0?"ORDER HERE":"Pick Up",.844,.133,white,false,index<0?print::Narrow:print::Italic,.033);
    print::text(printLayer,b.pos(u,.097,2.157),b.axis,index<0?"GUARDINO'S":"SABELLA & LA TORRE",.835,.045,0xecc687,false,print::Grotesk,.116);
    for(int j=-2;j<=2;++j){
        double v=u+j*1.319;
        if(!j)continue;
        b.rect(panes,v,.201,2.179,1.252,1.69,j%2?0x425754:0x25404a);
        b.box(v,.22,2.694,1.31,.105,.066,silver);
        b.rect(lamps,v,.211,2.823,1.102,.056,0xffcd7f);
        if(std::abs(j)==1){
            kitchenCard(b,v,index,j);
        }else{
            stockShelf(b,v,j,index);
        }
    }
    for(int k:{-1,1})b.box(u+3.316*k,.459,1.724,.137,.382,3.101,trim);
    b.box(u,.657,2.983,6.594,.254,.121,trim);
    for(int k=-1;k<=1;k++)b.rect(lamps,u+2.06*k,.793,2.971,1.936,.033,0xffe9af);
    for(int sideSign:{-1,1})b.box(u+sideSign*1.871,1.103,1.307,2.891,.046,.046,silver);
    b.box(u,1.029,.199,6.518,.054,.12,trim);
    for(int k=-6;k<=6;++k)if(k)b.rect(solid,u+.492*k,1.019,.699,.011,1.012,0x102737);
    b.rect(solid,u,1.068,.84,.731,.221,card);
    b.lettering(solid,index<0?"ORDER HERE":"PICK UP",u,1.072,.84,.641,.081,white);
    for(int j=-3;j<=3;j++){
        const double v=u+.847*j;
        if(!j)continue; // Keep the 84 cm pass clear for the hands.
        if(j==1 || j==-3){
            cooktop(b,v,j==1);
        }else{
            const int seed=int(u*19.+j+100.);
            flora::Random r(seed);
            icePan(b,v,seed);
            for(int row:{-1,1})for(int col:{-1,1}){
                V q=b.pos(v+.167*row+.022*r.signedUnit(),.557+.145*col+.016*r.signedUnit(),1.481+.008*r.next());
                steamedCrab(b,q,.587*r.signedUnit()+j*.11,.847+.159*r.next(),r.next()<.5?0xe04d1d:0xef7230);
            }
            if(j%3==0)steamedCrab(b,b.pos(v,.514,1.533),-.47,1.1,0xd53812);
            if(j%2==0){
                b.box(v,.948,1.478,.379,.032,.164,0x354142);
                b.rect(solid,v,.966,1.478,.357,.141,0xf5e9cc);
                print::text(printLayer,b.pos(v,.975,1.505),b.axis,j<0?"Dungeness":"Fresh Crab",.33,.049,0x912214,false,print::Script,0.);
                print::text(printLayer,b.pos(v,.974,1.443),b.axis,"MARKET PRICE",.32,.021,0x193148,false,print::Grotesk,.142);
            }
        }
    }
}
#include "WharfStands.inl"
void seafoodRow(){
    constexpr RGB navy=0x1c3960,ivory=0xfbeccc,blue=0xe01f5286;
    auto side=elevation(-7.25,-16.5,-turn);
    // Scalloped valance, stainless service counters, heat lamps, bins.
    auto awning=[&](const Elevation& b,double span,double high,double reach){
        const int n=int(span/.437);
        const double h=high-.61;
        for(int k=0;k<n;k++){
            double l=span*(double(k)/n-.5),r=l+span/n;
            auto pt=[&](double u,double z){return b.pos(u,reach,z);};
            RGB c=k%3?blue:0xe028598b;
            solid.quad(b.pos(l,.15,high),b.pos(r,.15,high),pt(r,h),pt(l,h),c);
            b.rect(solid,(l+r)*.5,reach,h-.121,span/n,.242,c);
            for(int j=0;j<5;j++){
                auto curve=[&](int i){return pt((r+l)*.5+.5*(r-l)*std::cos(i*pi/5.),h-.24-.114*std::sin(i*pi/5.));};
                solid.tri(pt((l+r)*.5,h-.231),curve(j+1),curve(j),c);
            }
            if(k%5==0)hardware.pole(b.pos(l,.12,h-.27),pt(l,h),.019,0x29363a,5);
        }
    };
    fishStandRoof(side);
    for(int index:{-1,1}){
        double u=3.59*index;
        for(int s:{-1,1}){
            double x=u+s*1.835;
            const RGB paint=index>0?0x234577:s<0?0x812631:0x224334;
            side.box(x,.513,.743,2.83,.991,1.206,0x56878f8d);
            side.box(x,.52,1.26,2.87,1.117,.176,0x4e9bacae);
            side.rect(solid,x,1.017,.753,2.457,.61,paint);
            for(int k:{-1,1}){
                side.rect(solid,x,1.02,.753+.267*k,2.396,.009,ivory);
                side.rect(solid,x+k*1.198,1.02,.753,.009,.54,ivory);
                side.box(x+k*1.336,1.018,.703,.03,.026,.874,0x4e99a6a7);
            }
            const char* product=index>0?(s>0?"Crab Cocktails":"Fresh Oysters"):(s>0?"Clam Chowder":"FRESH CRAB");
            print::text(printLayer,side.pos(x,1.03,.816),side.axis,product,2.166,.203,ivory,false,index>0?print::Book:s>0?print::Italic:print::Slab,.008);
            print::text(printLayer,side.pos(x,1.03,.594),side.axis,index>0?"SABELLA  &  LA TORRE":s>0?"THE CRAB STATION":"GUARDINO'S",2.064,.059,0xf1ce85,false,print::Gothic,.202);
        }
        // Deck + 1.036 m. The server stands behind the half-door, not
        // inside a full-depth counter. Its lip is 70 cm from their hips.
        side.box(u,.978,.636,.84,.168,.992,navy);
        craft::shell(fittings,side.pos(u,.996,1.123),side.axis,side.face,.841,.285,.023,
                     {{0,.005,0x7290958d},{.006,0,0x4f989e9a},{.044,0,0x58a5a8a2},
                      {.053,.009,0x61a3aaa8}},4);
        side.box(u,.402,.097,.84,.968,.086,0x303938);
        counterDisplay(side,u,index);
    }
    grotto();
    awning(elevation(-8.47,-55.67,-turn+.173),24.3,4.103,1.803);
    awning(elevation(-19.15,-43.5,0.),25.22,4.312,1.24);
}
    #include "WharfPicnic.inl"
void aliotosPlaza(){
    seafoodRow();
    constexpr RGB blue=0x153953,ivory=0xf9e7c1;
    for(double dir:{-1.,1.}){
        for(double y:{-25.,-30.8,-35.2,-41.9}){
            const auto p=V(dir*4.85,y,.14);
            hardware.pole(p,p+V(0,0,1.02),.083,steel,9);
            hardware.pole(p+V(0,0,.891),p+V(0,0,.954),.085,0xd5ceb6,9);
        }
        for(double y:{-38.74,-27.26})hardware.box({dir*4.51,y,.093},.222,7.89,.173,0xa63427);
        hardware.box({dir*4.94,-33.,.145},.914,2.803,.012,0xb78a29);
        for(int j=-6;j<=6;j++)for(int k=0;k<4;k++)
            hardware.box({dir*(4.63+k*.204),-33.+j*.198,.156},.064,.079,.012,0xebb649);
    }
    for(int k=0;k<9;k++)street.box({k-4.,-33,.009},.535,3.148,.013,0xe7e6da);
    for(double y:{-3.2,3.2})street.box({y,-29.82,.01},2.24,.358,.011,0xdad8c7);
    // Fluted mint and cream gateway. Offset the apostrophe so it hangs
    // from the O instead of occupying an entire line.
    auto blade=elevation(-6.46,-29.75,-turn);
    blade.box(0,0,2.977,1.347,.436,5.68,blue);
    blade.box(0,0,.33,1.512,.648,.385,0x827c6e);
    for(double angle:{-turn,turn}){
        auto face=elevation(-6.46,-29.75,angle);
        face.rect(solid,0,.233,3.094,1.225,5.324,0x8fc0b2);
        face.rect(solid,0,.238,3.326,1.018,4.538,ivory);
        if(angle<0.)face.box(-.613,0,5.401,.637,.539,.632,0x7c4930);
        face.lettering(solid,"8",angle<0.?-.612:.612,.289,5.41,.491,.473,ivory);
        const char* copy="ALIOTOS";
        for(int k=0;k<7;k++)
            print::text(printLayer,face.pos(0,.257,5.129-.595*k),face.axis,std::string_view(copy+k,1),.683,.488,blue,false,print::Serif);
        face.lettering(solid,"'",.328,.261,2.06,.16,.369,blue);
        face.lettering(solid,"PLAZA",0,.267,.75,1.117,.249,ivory);
    }
    // Sheet-pile cap along the edge of the lagoon and a bank of timber
    // benches looking west at the charter boats.
    hardware.box({-31.773,-33.75,.456},.403,19.5,.69,0x817e72);
    hardware.box({-31.773,-33.75,.826},.471,19.55,.085,0xc8bba2);
    for(double y:{-27.,-32.7,-38.4})quaySeat(elevation(-29.86,y,turn));
    int number=0;
    for(double x:{-12.,-16.4,-20.8,-25.2})
        for(double y:{-37.15,-40.59})picnic(x,y,number++);
    // Sinuous slat bench on a recessed plinth. Parallel arcs on the
    // concrete give the seating area its own paving pattern.
    for(int i=0;i<=98;i++){
        double u=i/9.8;
        const double y=-29.68-.81*std::sin(u*.81),a=std::atan(.6561*std::cos(u*.81));
        solid.box({-13.-u,y,.623},.095,1.18,.179,i%5?0x94684b:0xa37751,a);
        hardware.box({-13.-u,y,.349},.127,.884,.407,0x48463e,a);
    }
    for(double radius:{1.76,1.97,2.32,2.46,2.63})for(int k=0;k<49;k++){
        auto ring=[&](int i,double r){
            double a=2.*pi*i/49.;
            return V(-17.+r*std::cos(a),-31.1+r*std::sin(a),.149);
        };
        paving.quad(ring(k,radius),ring(k,radius+.069),ring(k+1,radius+.069),ring(k+1,radius),0xbd8d49);
    }
    for(double x:{-26.8,-9.1})for(double y:{-28.95,-41.6})plazaPot(x,y,1.,int(-x-y));
    // Back of the fish stalls. Pipes and sash frames stand proud of
    // the old wall and break up the long joint behind the concession.
    auto back=elevation(-27.25,-23.75,pi);
    back.box(0,.067,3.14,39.96,.13,6.13,0xbfb7a8);
    for(int i=-6;i<=6;i++){
        double u=i*2.98;
        back.box(u,.162,4.781,2.356,.147,1.67,0xdfd4bf);
        back.rect(panes,u,.255,4.78,2.188,1.529,0x35464e);
        for(int j=-1;j<=1;j++)back.box(u+.548*j,.296,4.783,.051,.093,1.537,ivory);
        back.box(u,.301,4.921,2.261,.078,.061,ivory);
        back.box(u,.223,3.952,2.44,.369,.105,0x695144);
        if(i%3==0)hardware.pole(back.pos(u-1.336,.298,.15),back.pos(u-1.336,.298,6.119),.058,zinc,6);
    }
    back.box(0,.228,5.993,40.125,.488,.222,0x835540);
    back.box(0,.156,1.04,39.999,.198,1.792,0x647676);
    for(double u:{-1.,3.,7.,11.,15.}){
        back.box(u,.257,1.496,2.03,.293,2.71,0x516270);
        back.box(u,.343,2.912,2.182,.497,.125,blue);
        for(int j=-5;j<=5;j++)back.box(u,.415,1.98+.079*j,1.712,.05,.038,zinc);
        back.box(u+.591,.44,1.244,.352,.116,.052,zinc);
        shopLight(back,u,.234,3.102);
    }
    auto kiosk=elevation(-12.1,-25.62,pi);
    kiosk.box(0,0,1.499,6.213,2.132,2.697,0x476461);
    kiosk.box(0,0,2.909,6.47,2.336,.17,blue);
    for(int j=-18;j<=18;j++)kiosk.box(.164*j,1.08,.648,.138,.062,.949,0x94684b);
    kiosk.rect(panes,0,1.079,1.876,4.36,1.364,0x272e27);
    kiosk.box(0,1.216,1.183,4.801,.49,.103,0xaf9a72);
    kiosk.lettering(solid,"WOODS",0,1.127,2.689,3.297,.241,ivory);
    #include "WharfWoodsCounter.inl"
    for(int i=0;i<7;i++){
        const double x=-10.-i*3.21;
        festoon({x,-23.78,5.28},{x-1.093,-43.59,5.62},17,.884);
        if(i<6)festoon({x-3.21,-23.78,5.28},{x-1.093,-43.59,5.62},17,.884);
    }
}


// Former Tarantino's. The Port identifies two levels and a roll-up
// opening in its Feb 2026 condition report. Trim is an interpretation.
void tarantinos(){
    constexpr RGB board=0x725a44,base=0x354a49,trim=0x375251,accent=0x834932,
                  letters=0xdbc488,ivory=0xdbd3bf;
    const auto b=elevation(-37.25,-9.25,0.);
    b.box(0,-7.53,3.911,19.992,13.94,7.822,0xbfb7a8);
    b.box(0,-.217,5.71,20.,.681,4.398,0xbfb7a8);
    b.box(0,-.066,7.901,20.24,.832,.246,accent);
    b.box(0,-.091,7.682,20.442,1.15,.213,board);
    b.box(0,.183,4.878,20.179,.954,.213,board);
    b.box(0,.345,4.151,20.,.845,1.219,base);
    b.box(0,.606,3.514,20.082,.592,.173,0x80583c);
    b.rect(solid,0,.778,4.157,19.698,1.002,0x264240);
    print::text(printLayer,b.pos(0,.795,4.167),b.axis,"Tarantino's",8.672,.829,letters,false,print::Script,.002);
    for(int dir:{-1,1}){
        b.lettering(solid,dir>0?"SAN FRANCISCO":"FISHERMAN'S WHARF",dir*7.081,.792,4.113,4.406,.218,ivory);
        for(double z:{3.768,4.543})b.rect(solid,dir*7.102,.799,z,4.568,.023,letters);
    }
    for(int j=-4;j<=4;j++){
        double u=j*2.167;
        b.box(u,.16,6.22,2.049,.214,2.106,board);
        b.rect(panes,u,.274,6.231,1.899,1.942,j%3?0x36444a:0x242f30);
        b.box(u,.32,6.235,.064,.122,1.969,trim);
        b.box(u,.335,6.71,1.975,.142,.103,trim);
        b.box(u,.36,5.208,2.095,.519,.14,0xac926e);
        if(j%2==0)shopLight(b,u,.521,4.82);
    }
    for(double u:{-9.836,-6.403,-2.901,3.17,6.571,9.816}){
        b.box(u,-.193,1.875,.321,.863,3.44,board);
        b.box(u,-.194,.457,.409,.93,.626,0x6a6d65);
        b.box(u,.018,3.152,.452,.452,.422,trim);
    }
    for(double u:{-8.161,-4.68,4.89,8.215}){
        b.box(u,-.432,1.824,3.242,.297,3.456,base);
        b.rect(panes,u,-.261,1.868,3.013,2.461,0x283535);
        for(double v:{-.5,.5})b.box(u+v,-.19,1.86,.054,.155,2.484,trim);
        for(double z:{.611,2.679,3.141})b.box(u,-.19,z,3.168,.246,.114,trim);
        for(int i=-1;i<=1;++i){
            const double x=u+1.002*i;
            RGB tan=(int(u)+i)%2?0x89765e:0x7a6850;
            b.rect(solid,x,-.241,1.636,.935,1.928,tan);
            for(double sign:{-1,1})b.rect(solid,x,-.22,1.658+sign*.863,.828,.024,0xbba87e);
        }
        if(u<0.)b.box(u,.062,.514,3.208,.682,.735,0x936458);
    }
    b.box(.134,-.433,1.838,5.814,.282,3.494,0x343b39);
    for(int i=0;i<35;i++){
        double z=.209+i*.09;
        b.box(.134,-.224,z,5.687,.144,.079,0x65716e);
        b.rect(hardware,.134,-.148,z+.027,5.687,.01,0x95938d);
    }
    b.box(.134,-.13,.233,5.718,.171,.155,trim);
    b.box(.134,.012,3.416,5.989,.571,.292,board);
    b.rect(solid,-1.717,-.112,1.853,.625,.791,0xe6dfcf);
    b.lettering(solid,"NOTICE",-1.717,-.102,2.078,.557,.084,accent);
    for(int j=0;j<10;++j)b.rect(solid,-1.729,-.097,1.96-.041*j,.437+.023*(j%3),.01,0x544d42);
    // The Taylor plaza study shows a large light roof panel with
    // green lettering behind the crab counters and a projecting blade.
    // Retain the old fixtures as unlit period details.
    auto roofSign=elevation(-29.09,-15.75,-turn);
    for(int k=-3;k<4;k++){
        const double v=k*1.817;
        hardware.pole(roofSign.pos(v,.12,7.696),roofSign.pos(v,.12,11.344),.061,steel,5);
        hardware.pole(roofSign.pos(v,.12,10.613),roofSign.pos(v,-1.737,7.711),.053,steel,5);
        if(k<3)hardware.pole(roofSign.pos(v,.13,8.017),roofSign.pos(v+1.817,.13,9.489),.042,steel,4);
    }
    roofSign.box(0,.262,10.386,12.397,.241,1.971,0x457963);
    roofSign.rect(solid,0,.397,10.386,12.23,1.815,0xe2d9b9);
    print::text(printLayer,roofSign.pos(0,.421,10.396),roofSign.axis,"Tarantino's",11.152,1.143,0x306455,false,print::Script,-.012);
    b.box(9.862,.461,6.238,.215,1.278,5.173,0x32725f);
    for(double yaw:{turn,-turn}){
        auto blade=elevation(-27.388,-8.789,yaw);
        blade.box(0,0,8.794,2.742,.347,.904,0x347563);
        print::text(printLayer,blade.pos(0,.189,8.794),blade.axis,"Tarantino's",2.534,.382,ivory,false,print::Script,-.011);
        const char* word="SEAFOOD";
        for(int i=0;i<7;i++)
            print::text(printLayer,blade.pos(0,.133,7.989-i*.521),blade.axis,std::string_view(word+i,1),.563,.397,ivory,false,print::Narrow);
    }
    // Return glazing seen when approaching from the fishing basin.
    const auto wrap=elevation(-47.26,-16.52,turn);
    wrap.box(0,.173,7.73,14.694,.917,.312,board);
    wrap.box(0,.069,4.774,14.533,.657,.285,trim);
    for(int i=-3;i<=3;i++){
        double v=i*1.985;
        wrap.box(v,.047,6.248,1.896,.123,2.26,board);
        wrap.rect(panes,v,.122,6.246,1.782,2.146,0x374444);
        wrap.box(v,.176,6.24,.083,.168,2.198,trim);
        wrap.box(v,.157,6.777,1.831,.183,.082,trim);
    }
    wrap.box(0,.078,1.04,14.483,.184,1.768,0x936458);
    for(double v:{-5.911,5.911})
        hardware.pole(wrap.pos(v,.345,.156),wrap.pos(v,.345,7.663),.074,0x6c726b,8);
}

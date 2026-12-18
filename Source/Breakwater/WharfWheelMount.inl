// The posts are lashed as one bundle. The rope follows a rounded
// rectangle around them. Offset the outer braid diagonally, varying
// the size and hue of the raised strands along each course.
auto binding=[&](double bottom,int turns,double height){
    const double pitch=height/turns;
    const int knots=turns>20?52:32;
    constexpr RGB sand[]={0xa58d72,0xa1937e,0xa9987e,0xb1a286,0x9d8b76,0xb0a08a};
    auto point=[&](int j,int k,int channel){
        const double t=k+channel*.522+.242*std::sin(j*.834);
        const double a=t*2.*pi/knots;
        const double high=channel==1?.027:0.;
        const double ridged=high*(k%2?.537:1.)+.004*std::cos(2.32*j+a*4.);
        const double w=.628+ridged,d=.352+ridged;
        auto curve=[](double n){return std::copysign(std::pow(std::abs(n),.761),n);};
        const double z=bottom+pitch*(j+channel*.5)+.018*std::sin(a*2.+j*.149)+.007*std::cos(a*6.+j*.366);
        const V pos=ground+right*(curve(std::cos(a))*w)+out*(curve(std::sin(a))*d)+up*z;
        const V n=craft::normal(right*std::cos(a)*.74+out*std::sin(a)+up*(channel-1)*.684
                 +(out*std::cos(a)-right*std::sin(a))*(k%2?.295:-.193));
        RGB dye=sand[(j*17+3*k+k/4)%6];
        if(channel==0)dye=k%2?0x483f36:0x736448;
        else if(channel==2)dye=k%2?0x403a32:0x695642;
        else if(k%2)dye=(j+k)%3?0x695944:0x716454;
        if(j<3 || j+1==turns)dye=flora::tint(dye,j==0?.58:.82);
        return Vertex{pos,n,dye};
    };
    for(int j=0;j<turns;j++)for(int k=0;k<knots;k++){
        auto a=point(j,k,0),b=point(j,k+1,0),c=point(j,k+1,1),d=point(j,k,1);
        auto e=point(j,k+1,2),g=point(j,k,2);
        e.pos=point(j+1,k+2,0).pos;g.pos=point(j+1,k+1,0).pos;
        solid.data.insert(solid.data.end(),{a,b,c,a,c,d,d,c,e,d,e,g});
    }
};
binding(.822,45,3.679);
binding(8.13,14,1.16);
// Structural cleats tie the illuminated housings together.
for(double dz:{-1.111,0.,1.111})
    solid.box(hub+up*dz,1.304,.836,.127,0x5234393a);
for(int faceSign:{-1,1}){
    const V r=right*faceSign,f=out*faceSign;
    auto base=[&](double u,double d,double h){return ground+r*u+f*d+up*h;};
    // Raised bronze plate. The fine historical caption is an original
    // summary of the 2013 project, not a transcription of donor names.
    const V plate=base(0,.394,2.105);
    craft::shell(solid,plate,r*(-1),up,.481,.661,.017,
                 {{-.057,0,0x423229},{.011,0,bronze},{.027,.011,0x896b45},
                  {.031,.018,0x724d2a},{.026,.025,0x473126}},1);
    for(int dir:{-1,1})for(double z:{1.817,2.393}){
        const V bolt=base(dir*.197,.421,z);
        craft::turn(solid,bolt,f,8,{{-.004,.015,bronze},{.007,.015,brass},{.011,.011,brass},{.014,0}});
        solid.box(bolt+f*.012,.014,.005,.002,iron);
        solid.box(base(dir*.21,.368,z),.213,.051,.044,0x342c25);
    }
    auto plaque=[&](std::string_view title,double z,double h,bool large=false){
        wharf::print::text(printLayer,base(0,.427,z),r,title,.364,h,large?0xd0ac79:0xc5a47a,
                           false,large?wharf::print::Roman:wharf::print::Fine,.052);
    };
    plaque("FISHERMAN'S WHARF",2.361,.024,true);
    plaque("SAN FRANCISCO",2.313,.017,true);
    plaque("The Crab Wheel",2.222,.024,true);
    plaque("First erected at the corner of",2.171,.014);
    plaque("Jefferson and Taylor in 1968",2.136,.014);
    plaque("Restored in July 2013 by the",2.069,.014);
    plaque("Fisherman's Wharf Community",2.034,.014);
    plaque("Benefit District in partnership",1.999,.014);
    plaque("with the Merchants Association",1.964,.014);
    plaque("and the Port of San Francisco",1.929,.014);
    for(double z:{2.276,1.881})solid.box(base(0,.425,z),.321,.005,.005,brass);

    // Forged stock anchor hung at a slight angle. Chamfer the shank,
    // sweep two palms and tie the top eye to the short chain.
    const V stem=craft::normal(up+r*.316),beam=craft::normal(r-up*.316);
    const V heel=base(-.142,.471,2.571),head=heel+stem*.893;
    const RGB cast=0x44332a, scuffed=0x705241;
    craft::turn(solid,heel,stem,8,{{-.024,0,cast},{.015,.057,cast},
                {.122,.05,scuffed},{.193,.043,cast},{.682,.037,cast},
                {.734,.063,bronze},{.818,.061,cast},{.854,.032,scuffed},{.857,0}},true);
    const V stock=head-stem*.111;
    craft::turn(solid,stock,beam,8,{{-.333,0,scuffed},{-.317,.049,cast},
                {-.272,.047,bronze},{-.261,.032,cast},{.253,.034,bronze},
                {.272,.049,cast},{.317,.049,scuffed},{.333,0}});
    for(int s:{-1,1}){
        const V ray=beam*s,topPoint=heel+ray*.351+stem*.232;
        craft::bend(solid,heel,heel+ray*.182,heel+ray*.267+stem*.104,topPoint,.037,cast,6,6);
        const V tip=heel+ray*.377+stem*.324;
        const V a=topPoint-ray*.123-stem*.042,b=topPoint+ray*.044-stem*.136;
        const V peak=(a+b+tip)*(1./3.);
        for(int dir:{-1,1}){
            V relief=peak+f*(dir*.039);
            const V l=dir*s>0?b:a,d=dir*s>0?a:b;
            craft::facet(solid,l,d,relief,cast);
            craft::facet(solid,d,tip,relief,bronze);
            craft::facet(solid,tip,l,relief,scuffed);
        }
    }
    const V eye=head+stem*.033;
    craft::hoop(solid,eye,beam*.067,stem*.073,.025,bronze,12,5);
    for(int i=0;i<8;i++){
        const V link=eye+up*(.085+i*.079)-r*(.024*i);
        const V lateral=i%2?r:f;
        craft::hoop(solid,link,lateral*.029,up*.058-r*.015,.012,i%3?cast:scuffed,8,4);
    }
}
// A few mineral streaks and hairline cracks run from the capstone
// into the weathered faces of the rectangular foundation.
for(int j=0;j<4;j++){
    const V u=right*std::cos(j*turn)+out*std::sin(j*turn),v=up.cross(u);
    auto at=[&](double offset,double z){return ground+u*offset+v*.836+up*z;};
    for(int k=0;k<16;k++){
        const double spread=(k-7.5)*.101;
        const double w=.021+.018*std::sin(4.32*k+j),drop=.28+.214*std::cos(2.11*k+j);
        const RGB wet=k%3?0x93877a:0x877c71;
        const Vertex a{at(spread-w,.646),v,wet},b{at(spread,.646-drop),v,0x998e83},c{at(spread+w,.646),v,wet};
        solid.data.insert(solid.data.end(),{c,b,a});
    }
    V last=at(.536,.635);
    for(int k=1;k<=7;k++){
        const V pt=at(.526+.036*std::sin(k*1.83+j)-.033*k,.635-.077*k);
        craft::facet(solid,last-u*.005,last+u*.003,pt,0x756b5f);
        last=pt;
    }
}

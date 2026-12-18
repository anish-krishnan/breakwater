// Pressed joints, springs and dirt have a preferred direction. Keep
// the heaviest road grime below the rub rail and under the nose.
flora::Random wear(boston?1059:1040);
#include "WharfPCCApron.inl"
auto dusty=[&](RGB coat,double amount){
    auto channel=[&](int bit,int mud){return RGB(limit(double((coat>>bit)&255)*(1.-amount)+mud*amount,0.,255.))<<bit;};
    return channel(0,54)|channel(8,64)|channel(16,73);
};
for(int s:{-1,1}){
    const V outward(0,double(s),0),horiz(double(s),0,0);
    // Ventilating louvers on the equipment cabinet. They stop short
    // of the curve into the wheel recess and the folding doors.
    const double px=s<0?-1.789:1.771;
    const V service(px,s*1.359,.464);
    solid.box(service,1.561,.042,.238,flora::tint(enamel,.78));
    for(int j=0;j<6;j++){
        const double z=.364+.038*j;
        flank(solid,s,px-.747,px+.747,1.395,1.379,z,z+.027,flora::tint(enamel,1.09));
        flank(solid,s,px-.747,px+.747,1.381,1.395,z-.011,z,0x453c34);
    }
    for(double off:{-.761,-.449,.449,.761}){
        solid.box(service+V(off,0,0)+outward*.031,.056,.022,.245,enamel);
        for(double dz:{-.086,.086})
            craft::nut(solid,service+V(off,0,dz)+outward*.041,outward,.009,sill,4);
    }
    // Curved front access door and its bright latch on the blind side.
    if(s<0){
        const V access(5.983,-1.37,1.098);
        craft::shell(solid,access,ahead,vertical,.384,.425,.057,
                   {{0,.001,sill},{.004,.002,iron},{.009,.011,apron},{.013,.026,apron}},2,false);
        solid.box(access+V(-.106,-.017,.122),.078,.016,.028,nickelled);
    }
    for(double x:{-6.242,-3.067,-1.669,.089,2.994,4.617}){
        const RGB paint=x>3.55?apron:enamel;
        const RGB shade=flora::tint(paint,.727);
        flank(solid,s,x,x+.009,1.374,1.374,.659,1.354,shade);
        flank(solid,s,x+.009,x+.017,1.375,1.375,.661,1.353,flora::tint(paint,1.071));
        for(int j=0;j<5;j++){
            V q(x+.027,s*1.376,.714+j*.141);
            // Four-sided pressed rivets. Their tiny silhouette is lit by
            // the existing paint material, no separate metal draw call.
            V tip=q+outward*.007;
            V a=q+horiz*.008,b=q+vertical*.008,c=q-horiz*.008,d=q-vertical*.008;
            craft::facet(solid,b,a,tip,paint);craft::facet(solid,c,b,tip,paint);
            craft::facet(solid,d,c,tip,shade);craft::facet(solid,a,d,tip,shade);
        }
    }
    // Thin oxide trails from sash fasteners and stone chips below.
    for(int j=0;j<36;j++){
        const double x=-6.22+12.44*wear.next();
        if(s>0 && ((x>-1.61 && x<.05)||x>4.68))continue;
        const RGB paint=x>3.55?apron:enamel;
        const double w=.003+.011*wear.next(),h=.023+.22*wear.next();
        const V p(x,s*1.373,1.348);
        const auto tint=flora::tint(paint,.73+.15*wear.next());
        const Vertex a{p-horiz*w,outward,tint},b{p+horiz*w,outward,tint},
                  d{p-vertical*h+horiz*.005,outward,paint};
        solid.data.insert(solid.data.end(),{a,b,d});
        if(wear.next()<.63){
            const V nick=p-vertical*(.57+.083*wear.next());
            craft::facet(solid,nick-horiz*w,nick+horiz*(w*2.),nick-vertical*.009,
                         dusty(paint,.63));
        }
    }
    // Rear markers sit directly against their rounded backs.
    const V marker(-6.856,.823*s,2.491);
    solid.pole(marker+ahead*.029,marker-ahead*.032,.056,nickelled,8);
    // Low oval hatch on the passenger side and lightweight threshold scuffs.
    if(s>0){
        craft::turn(solid,{.289,1.371,.812},outward,14,
                    {{0,.083,iron},{.003,.079,enamel},{.008,.069,enamel},{.008,0}});
        for(double x:{-.8115,5.5005}){
            for(int j=0;j<4;j++){
                const double at=x+(j-1.5)*.39;
                for(int k=0;k<5;k++){
                    const double nickSpan=.031+.084*wear.next();
                    const double pos=at-.113+.171*wear.next();
                    const V scratch(pos,1.462,.306+.034*wear.next());
                    craft::facet(solid,scratch,scratch+ahead*nickSpan,scratch-vertical*.014,k%2?sill:bright);
                }
                solid.box({at,1.423,1.308},.092,.021,.034,0x201f1e);
                for(double z:{.441,1.303,2.184}){
                    const V hinge(at+.139,1.413,z);
                    solid.pole(hinge-vertical*.042,hinge+vertical*.042,.018,sill,5);
                }
            }
            for(int loc:{-1,1}){
                const V handle(x+loc*.646,1.449,1.407);
                solid.box(handle,.227,.021,.034,nickelled);
            }
        }
    }
}
// Salt, wash marks and brake dust. This is a single deterministic pass
// at mesh construction, with no texture lookups or frame-time updates.
for(size_t i=firstCoat;i<solid.data.size();i++){
    auto& v=solid.data[i];
    const auto p=v.pos;
    if(std::abs(p.y)<1.289 && std::abs(p.x)<6.371 && p.z>.641 && p.z<2.52)continue;
    const double phase=p.x*1.731+p.y*4.3+(boston?1.:3.);
    const double ripple=std::sin(phase*2.07)+std::sin(phase*.421)*.62;
    const double low=limit((.903-p.z)*1.42,0.,1.);
    const double powder=low*(.196+.071*ripple);
    const double residue=std::abs(p.z-1.36)<.019?.062:std::abs(p.z-1.46)<.027?.038:0.;
    const double cloud=1.-residue+.021*ripple+.011*std::sin(phase*7.07);
    v.rgb=dusty(flora::tint(v.rgb,cloud),powder);
    if(std::abs(p.y)>1.29 && std::abs(p.x)<6.38 && std::abs(v.n.y)>.931 && p.z<1.357){
        v.n=craft::normal(v.n+V(.0081*std::sin(p.x*2.17),0,.0056*ripple));
    }
}

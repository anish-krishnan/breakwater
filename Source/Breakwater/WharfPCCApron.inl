// The two broad lacquer panels either side of the entrance take
// dark streaking beneath fittings and stone chips near the street.
// Project each drip along the underlying curvature of the apron.
auto scuff=[&](double y,double z,double reach,double w,RGB paint){
    auto point=[&](double acrossBias,double drop,double shade){
        const double u=y+acrossBias,v=z-drop;
        const V pt(skinAt(1,u,v)+.003,u,v);
        return Vertex{pt,craft::normal({1.,u*.446,-.043}),flora::tint(paint,shade)};
    };
    const auto a=point(-w,0.,.902),b=point(w,0.,.911),
               c=point(w*.46,reach*.37,.937),d=point(-w*.63,reach*.37,.948),
               e=point(w*.24,reach,.993);
    solid.data.insert(solid.data.end(),{b,a,d,b,d,c,c,d,e});
};
for(int s:{-1,1}){
    for(int i=0;i<7;i++){
        const double y=s*(.908+wear.next()*.181);
        scuff(y,1.191,.022+wear.next()*.083,.002+wear.next()*.006,apron);
    }
    for(int i=0;i<3;i++)
        scuff(s*(.656+wear.next()*.08),1.357,.034+wear.next()*.077,.002+.006*wear.next(),enamel);
    // A few bolt heads along the underside of the polished bumper.
    for(int i=1;i<7;i++){
        const double theta=s*(.148+i*.181);
        const V pt(end+.741*std::cos(theta),1.409*std::sin(theta),.613);
        const V n=craft::normal({std::cos(theta),.54*std::sin(theta),0});
        craft::nut(solid,pt,n,.014,boston?0x574e46:trim,4);
        // Bare nickel at heel-height, mostly darkened under the cove.
        const V tangent=vertical.cross(n);
        const V chip=pt+vertical*(.035*wear.signedUnit())+n*.005;
        craft::facet(solid,chip-tangent*.023,chip+tangent*(.026+.03*wear.next()),chip+vertical*.007,
                     boston?0x695c50:0x5f5c58);
    }
    // Water weeps out from under the headlight gasket.
    scuff(.129*s,.957,.059+.072*wear.next(),.008,apron);
    scuff(.112*s,.936,.044+.046*wear.next(),.004,apron);
    // The centre pin has a short safety line clipped back to the eye.
    const V eye=V(7.145,.157*s,.664),toe=V(7.215,.017*s,.471);
    craft::rod(solid,eye-ahead*.042,eye,.022,sill,5);
    craft::bend(solid,eye,eye+V(.118,.028*s,.021),toe+V(.021,.075*s,-.038),toe,
                .009,boston?0xc1a255:0xe0b75f,7,4);
}
craft::rod(solid,{7.215,-.017,.471},{7.215,.017,.471},.009,0xb89e58,5);
craft::rod(solid,{7.215,0,.471},{7.176,0,.481},.009,iron,4);

// Narrow vertical stencil at the right hand entrance plus a blue
// boarding symbol, following contemporary photos of 1059. The outer
// corner is curved sharply even over the width of this one placard.
if(signs && boston){
    constexpr std::string_view text="ENTRANCE";
    for(size_t i=0;i<text.size();i++)
        type::text(*signs,{6.348,1.378,1.288-i*.073},ahead,text.substr(i,1),.064,.059,0x341d17,
                   false,type::Slab);
    auto decal=[&](double dx,double dz,double offset){
        const double x=6.467+dx;
        const double a=(x-end)/.67;
        return V(x,half*std::sqrt(1.-a*a)+offset,1.213+dz);
    };
    auto strip=[&](double extent,double d,RGB tone){
        for(int i=-2;i<2;i++){
            double l=extent*i*.5,u=extent*(i+1)*.5;
            solid.quad(decal(l,-extent,d),decal(l,extent,d),decal(u,extent,d),decal(u,-extent,d),tone);
        }
    };
    constexpr RGB decalWhite=0xe5e4d6;
    strip(.079,.004,decalWhite);
    strip(.073,.007,0x275995);
    auto at=[&](double dx,double dz){return decal(dx,dz,.011);};
    for(int i=0;i<12;i++){
        const double a=i*2*pi/12,b=(i+1)*2*pi/12;
        auto wheelPoint=[&](double t,double sz){return at(-.017+std::cos(t)*sz,-.023+std::sin(t)*sz);};
        if(i<1 || i>3)solid.quad(wheelPoint(a,.039),wheelPoint(a,.029),wheelPoint(b,.029),
                                  wheelPoint(b,.039),decalWhite);
        auto headPoint=[&](double t){return at(-.027+.014*std::cos(t),.046+.014*std::sin(t));};
        craft::facet(solid,at(-.027,.046),headPoint(b),headPoint(a),decalWhite);
    }
    solid.quad(at(-.018,-.008),at(-.026,.044),at(-.013,.043),at(-.004,-.008),decalWhite);
    solid.quad(at(-.018,-.008),at(-.018,.004),at(.023,.004),at(.023,-.008),decalWhite);
    solid.quad(at(.038,-.048),at(.012,.002),at(.023,.004),at(.052,-.045),decalWhite);
}

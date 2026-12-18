// Original enamel Dungeness study. The walking legs are swept along
// separate hinged arcs. The large pincer opens towards the other one.
// Thin indigo tips, coral edges and amber pools pick up the sky light.
constexpr RGB coral=0xdf7757, honey=0xeaa04a, burnt=0xb74b3d,
              indigo=0x452938, glaze=0xf1a479, wine=0x7c3433;
auto shell=[&](double u,double h,double d){return face+r*u+up*h+f*d;};
auto knuckleArc=[&](V a,V b,V c,V d,double w,double w2,double swell,RGB tint){
    constexpr int steps=4, facets=6;
    auto path=[&](double t){return craft::bezier(a,b,c,d,t)*.85+a*(.15*(1.-t))+d*(.15*t);};
    auto vertex=[&](int i,int k){
        const double t=double(i)/steps,theta=k*2.*pi/facets;
        const V along=craft::normal(d-a);
        const V across=craft::normal(f.cross(along)),normal=along.cross(across);
        const double width=.96*(w*(1.-t)+w2*t)+.73*swell*std::sin(t*pi);
        const V radial=across*(-std::sin(theta))+normal*std::cos(theta);
        const V e=craft::normal(radial+along*((w-w2)-swell*std::cos(t*pi)));
        // Width greater than depth. Dark rolled edges under the glaze.
        const RGB finish=(i==0 || i==steps)?(tint==indigo?indigo:0xa64636):
                         std::cos(theta)<-.2?burnt:(e.z>.5?glaze:tint);
        return Vertex{path(t)+radial*width-normal*(.34*width*std::cos(theta)),e,finish};
    };
    for(int i=0;i<steps;i++)for(int k=0;k<facets;k++){
        auto q=vertex(i,k),s=vertex(i,k+1),t=vertex(i+1,k+1),u=vertex(i+1,k);
        solid.data.insert(solid.data.end(),{q,s,t,q,t,u});
        if(!i)craft::facet(solid,a,s.pos,q.pos,burnt);
        if(i==steps-1)craft::facet(solid,d,u.pos,t.pos,indigo);
    }
};
for(int sign:{-1,1}){
    auto part=[&](double u,double h,double d){return shell(sign*u,h,d);};
    // Swept upper limbs, shorter back pair. Bend each terminal claw
    // into the next negative space and change the bend on either side.
    for(int j=0;j<4;j++){
        const double nudge=.009*std::sin(2.2*j+sign);
        const double z=-.04-.067*j+nudge;
        const double extension=j*.035+.018*j*j;
        V a=part(.313-.046*j,z+.037*j,.061);
        V b=part(.561-.61*extension,z+.039-.024*j,.073);
        V c=part(.704-extension,z+.127-.083*j,.052);
        constexpr double tx[]={.768,.747,.662,.166},ty[]={.306,.094,-.112,-.501};
        V tip=part(tx[j],ty[j]+nudge,.04);
        knuckleArc(a,a+r*(.132*sign)+up*.05,b-r*(.05*sign)-up*.037,b,.028,.033,.038,coral);
        knuckleArc(b,b+r*(.041*sign)-up*.021,c-r*(.022*sign),c,.034,.021,.021,j%2?honey:coral);
        knuckleArc(c,c+r*((j==3?-.073:.073)*sign),tip-r*((j==3?.042:.003)*sign)-up*(j==3?.012:.073),tip,.027,.002,.005,indigo);
    }
    const double offset=.015*sign;
    V elbow=part(.614,.197+offset,.069);
    V wrist=part(.425,.396+offset,.058);
    knuckleArc(part(.292,.114,.064),part(.367,.142,.078),part(.586,.12,.068),elbow,.036,.051,.054,honey);
    knuckleArc(elbow,part(.656,.273,.066),part(.531,.307,.091),wrist,.042,.033,.045,coral);
    const V knuckle=part(.242,.502+offset,.089);
    knuckleArc(wrist,part(.373,.474,.101),part(.289,.448,.098),knuckle,.041,.076,.031,honey);
    const V point=part(.116,.532+offset,.065);
    knuckleArc(knuckle,part(.228,.537,.102),part(.174,.548,.063),point,.066,.014,.019,glaze);
    knuckleArc(point,part(.083,.52,.063),part(.053,.506,.063),part(.042,.484+offset,.048),.019,.002,.001,indigo);
    const V lower=part(.123,.436+offset,.063);
    knuckleArc(knuckle-up*.035,part(.172,.43,.087),part(.159,.447,.073),lower,.042,.018,.013,coral);
    knuckleArc(lower,part(.094,.447,.06),part(.078,.445,.055),part(.061,.457+offset,.048),.021,.002,.004,wine);
}
// Rolled shell with a scalloped edge. Raise the two lobes above a
// darker rim, change the pigment from amber to pink towards the tail.
constexpr int ribs=40;
auto shield=[&](int k,int j){
    const double a=(k%ribs)*2*pi/ribs,span=std::sin(a),rise=std::cos(a);
    const double t=1.-j*.2;
    const double lip=(k%2?.013:0.)*std::pow(t,5.);
    const double x=t*span*(.472+.108*rise+lip);
    const double y=t*rise*(.305+lip)-.012;
    const double z=.054+.097*std::sqrt(1.-t*t)+.032*(span*span)*t*(1.+rise);
    const V n=craft::normal(r*(x*.94)+up*(y*1.61)+f*(.061+.79*(1.-t)));
    RGB tint=j==0?wine:j==1?(rise>.19?burnt:0xd77b66):
                y>.065 && std::abs(x)>.054?honey:std::abs(x)>.116 && y>-.068?0xe68452:0xd96d59;
    return Vertex{shell(x,y,z),n,tint};
};
for(int k=0;k<ribs;k++){
    for(int j=0;j<5;j++){
        auto a=shield(k,j),b=shield(k+1,j),c=shield(k+1,j+1),d=shield(k,j+1);
        solid.data.insert(solid.data.end(),{a,b,c});
        if(j<4)solid.data.insert(solid.data.end(),{a,c,d});
        if(!j)solid.quad(b.pos,a.pos,a.pos-f*.045,b.pos-f*.045,0x8d4937);
    }
}
for(int sign:{-1,1}){
    auto bead=shell(sign*.071,.224,.105);
    craft::turn(solid,bead,f,9,{{-.014,.023,glaze},{.021,.02,indigo},
                {.029,.014,wine},{.033,.006,0xffdda4},{.04,0}});
    // Small salt-white flecks in the glaze, skimming the convex face.
    for(int i=0;i<18;i++){
        const int k=sign*(3+(i*7)%14)+ribs;
        const int j=1+(i*23)%3;
        const auto a=shield(k,j),b=shield(k+1,j),c=shield(k+1,j+1);
        V p=a.pos*.41+b.pos*.16+c.pos*.43+f*.004;
        const double w=.0041+.0015*(i%4);
        craft::facet(solid,p-r*w,p+up*w,p+r*w,i%3?0xf4be80:0xbc5234);
    }
}

// Small original two- and three-ink pictures screen printed onto the
// taut chest. Bleached and dark colours share the fabric shader.
// No rear faces or separate draw batches for this artwork.
const RGB accent=sample==0 || sample==14?0xffbc61:0xcf5238;
auto paint=[&](double x,double y,double w,double h,RGB color,double depth=.036){
    card(x,t-.256+y,w,h,knit(color,.964),depth);
};
auto label=[&](std::string_view name,double x,double y,double w,double h,RGB color,type::Face font,double track=.039){
    const auto first=printLayer.data.size();
    type::text(printLayer,pt(x,t-.256+y,.041),axis,name,w,h,color,false,font,track);
    for(size_t i=first;i<printLayer.data.size();i++){
        auto& q=printLayer.data[i];
        const V p=q.pos-centre;
        const double pitch=6.872*(p.x*axis.x+p.y*axis.y-u);
        q.rgb=0x08000000|flora::tint(color,.939+.046*std::sin(pitch*4.+code));
        q.n=(face+axis*(.092*std::sin(pitch*5.+code))).unit();
    }
};
auto postcard=[&](double x,double z,double r,RGB hue){
    const auto c=pt(x,t-.256+z,.034);
    auto ray=[&](int i){return axis*(r*std::sin(i*pi/7.))+V(0,0,r*std::cos(i*pi/7.));};
    for(int j=0;j<14;j++)wall.tri(c,c+ray(j),c+ray(j+1),knit(hue,.96));
};
if(style==0 || style==4){
    // Bridge struts and cables across the evening sun.
    postcard(.051,.015,.059,0xe99b53);
    paint(0,-.016,.296,.007,thread);
    paint(0,-.025,.197,.005,accent);
    for(int s:{-1,1}){
        paint(.087*s,.011,.016,.112,accent,.038);
        for(int j=-1;j<2;j++)paint(.087*s,.027+j*.024,.007,.014,dye,.039);
        V old;
        for(int j=0;j<=5;j++){
            const double x=j*.0294,dx=x/.087;
            const V p=pt(x*s,t-.257+(j>3?.061-(j-3)*.024:.005+.056*dx*dx),.037);
            if(j){
                const V thick(0,0,.005);
                if(s>0)wall.quad(old,old+thick,p+thick,p,knit(thread,.89));
                else wall.quad(p,p+thick,old+thick,old,knit(thread,.89));
            }
            old=p;
        }
    }
    label("SAN FRANCISCO",0,-.071,.296,.042,thread,type::Gothic);
}else if(style==1 || style==5){
    const auto start=printLayer.data.size();
    label(style==1?"SAN FRANCISCO":"CALIFORNIA",0,.047,.291,.049,thread,type::Slab);
    for(size_t i=start;i<printLayer.data.size();i++){
        V& p=printLayer.data[i].pos;
        const V local=p-centre;
        const double offset=local.x*axis.x+local.y*axis.y-u;
        p.z+=.026-1.6*offset*offset;
    }
    label("49",0,-.034,.143,.109,thread,type::Display);
    for(int i:{-1,1}){
        paint(.104*i,-.022,.067,.012,accent);
        paint(.099*i,-.039,.056,.009,thread);
        paint(.094*i,-.054,.045,.007,accent);
    }
}else if(style==2 || style==6){
    label(style==6?"California":"San Francisco",0,.025,.292,.069,thread,type::Script,.004);
    paint(.007,-.032,.229,.012,accent);
    paint(-.009,-.05,.194,.009,0xe6b85b);
    paint(-.034,-.064,.142,.006,0x76a3a0);
}else{
    postcard(-.047,.028,.073,0xe08144);
    constexpr double skyline[]={.024,.049,.021,.074,.056,.105,.061,.045,.038};
    for(int k=0;k<9;k++)paint((k-4)*.027,-.023+skyline[k]*.5,.026,skyline[k],0x1d3e4b);
    label("SAN FRANCISCO",0,-.051,.265,.039,thread,type::Grotesk);
    label("CALIFORNIA",0,-.092,.162,.017,thread,type::Grotesk,.178);
}
if(close && code%3!=2){
    // Cotton swing tag and eyelet on a waxed cord.
    const int s=code%2?1:-1;
    const V start=pt(s*.15,t-.083,.045),end=pt(s*.186,t-.193,.047);
    wall.quad(end,start,start+axis*.003,end+axis*.003,0x977951);
    card(s*.184,t-.231,.052,.086,0xbda377,.048);
    card(s*.184,t-.233,.042,.059,0xede7d8,.049);
    card(s*.184,t-.197,.009,.006,0x635544,.05);
    type::text(printLayer,pt(s*.184,t-.224,.051),axis,"SF",.036,.015,0x3b3933,false,type::Slab);
    for(int j=0;j<6;j++)card(s*.184+.005*(j-2.5),t-.249,.0021+.001*(j%2),.012,iron,.051);
}

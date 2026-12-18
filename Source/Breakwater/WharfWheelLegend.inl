// Deep claret faces over a thin brass return, with a contrasting edge.
// The actual sign reads FISHERMANS with no apostrophe. Set type by
// measured letter advances rather than fitting each glyph independently.
// Pull the serif pairings together and spread the narrow uprights slightly.
auto legend=[&](std::string_view title,bool top){
    namespace type=wharf::print;
    constexpr auto font=type::Slab;
    auto space=[&](size_t i){
        const char c=title[i],next=i+1<title.size()?title[i+1]:0;
        if(c==' ')return .456;
        const double kern=(c=='W' && next=='H') || (c=='F' && next=='R')?-.091:
                          (c=='A' && next=='R') || (c=='M' && next=='A')?-.054:
                          c=='I' || next=='I'?.047:0.;
        return type::advance(font,c,next,.121)+kern;
    };
    double total=0;
    for(size_t i=0;i<title.size();i++)total+=space(i);
    total-=.121;
    const double dir=top?1.:-1.;
    const double pitch=(top?3.028:2.914)/total;
    const double radius=top?1.245:1.249;
    const double height=top?.331:.324;
    double dist=-total*.5;
    for(size_t i=0;i<title.size();++i){
        const char ch=title[i];
        const double startAngle=dist;
        dist+=space(i);
        if(ch==' ')continue;
        // Project the four corners of the atlas cell onto concentric
        // arcs. A constant cap height keeps the counters open at a tilt.
        auto stroke=[&](double dx,double dy,double depth,RGB ink){
            const size_t start=printLayer.data.size();
            type::glyph(printLayer,{},right,up,ch,font,ink|(depth>.03?0x68000000u:0x36000000u));
            for(size_t k=start;k<printLayer.data.size();k++){
                auto& v=printLayer.data[k];
                const double a=(top?0.:pi)+dir*(startAngle+v.pos.x)*pitch;
                v.pos=face+spoke(a)*(radius+dir*height*(v.pos.z-.5))+r*dx+up*dy+f*depth;
                v.n=f;
            }
        };
        stroke(.007,-.016,.004,0xb0a088);
        stroke(.002,-.011,.012,0x816043);
        stroke(.003,-.005,.019,0xc4995f);
        stroke(-.004,.002,.024,0xf0cf91);
        stroke(.001,.001,.032,top?0x591c20:0x531c20);
    }
};
legend("FISHERMANS WHARF",true);
legend("OF SAN FRANCISCO",false);
for(int sign:{-1,1}){
    const V stud=face+r*(1.246*sign)-up*.043;
    craft::turn(solid,stud,f,12,{{0,.037,brass},{.023,.037,0xb08c64},{.031,.031,0x5a1c20},{.035,0}});
}

// Keep the downtown and Boston tribute identities distinct. Paint
// on the skirt is flush with the sheet, not luminous plastic lettering.
const V axis(double(s),0,0),sideOut(0,double(s),0);
const V decal(boston?2.067:-3.933,1.378*s,boston?.897:1.146);
if(signs){
    namespace letter=wharf::print;
    letter::text(*signs,decal,axis,boston?"1059":"1040",.433,.119,boston?0x271c19:bone,
                 false,boston?letter::Roman:letter::Book,.058);
    if(boston){
        // The two words rise in a shallow arch over a straight baseline.
        // Modern kerning sets the pitch; the backing uses the orange panel.
        const V paint(-4.683,s*1.377,.907);
        const auto start=signs->data.size();
        letter::text(*signs,paint,axis,"BOSTON ELEVATED",1.564,.151,0x382420,false,letter::Grotesk,.037);
        for(size_t k=start;k<signs->data.size();k++){
            auto& v=signs->data[k];
            const double t=(v.pos.x-paint.x)*.653;
            const double curveSize=1.531-(paint.z-v.pos.z);
            v.pos.x=paint.x+curveSize*std::sin(t);
            v.pos.z=paint.z+.206+curveSize*std::cos(t)-1.531;
        }
        letter::text(*signs,paint-verticalPCC*.039,axis,"RAILWAY",.793,.137,0x382420,false,letter::Grotesk,.058);
    }
    if(s>0)for(int i=0;i<2;i++){
        // The changing roller blinds of the upper sash sit above eye level.
        // Centre the small entrance/exit card on the inside of the glazing.
        const double x=i?4.317:-2.0;
        const V label(x,1.348,1.687);
        solid.box(label,.442,.017,.108,0x1f2522);
        letter::text(*signs,label+sideOut*.012,axis,i?"ENTER":"EXIT ONLY",.396,.058,bone,false,letter::Grotesk);
        if(!clear){
            solid.box(label+sideOut*.054,.442,.015,.108,0x1f2522);
            letter::text(*signs,label+sideOut*.066,axis,i?"ENTER":"EXIT ONLY",.396,.058,bone,false,letter::Grotesk);
        }
    }
}else number(decal,axis,.13,boston?iron:bone);
if(!boston){
    // Cream wing roots meet a two-colour circular enamelled badge.
    // Use the city initials in ordinary type, no copied logo artwork.
    const V badge(3.513,1.372*s,1.017);
    craft::turn(solid,badge,sideOut,24,{{0,.249,bone},{.012,.249,0x345b3e},
                {.016,.211,0x345b3e},{.016,.199,bone},{.016,0}});
    if(signs){
        namespace letter=wharf::print;
        const V at=badge+sideOut*.021;
        letter::text(*signs,at+verticalPCC*.032,axis,"SF",.198,.113,0x335236,false,letter::Roman,.071);
        letter::text(*signs,at-verticalPCC*.058,axis,"MUNICIPAL",.311,.026,0x345b3e,false,letter::Roman,.082);
        letter::text(*signs,at-verticalPCC*.101,axis,"RAILWAY",.237,.031,0x345b3e,false,letter::Roman,.091);
    }else word(solid,badge+sideOut*.025,axis,"SF",.115,enamel);
}

// Raked, inset lights in the pilothouse. Shorter trollers retain a
// working deck aft. A longer house and wider side windows shelter passengers.
const bool bridge=charter && (id==0 || id==8 || (id>=12 && id%4==1));
const double fore=crab?2.82:charter?2.76:2.56+.093*(id%4);
const double aft=charter?-3.134:crab?-.219:-1.096+.152*(id%3);
const double span=fore-aft,cx=(fore+aft)*.5;
const double top=(charter?3.056:crab?3.278:2.892)+.076*(id%4);
const double rake=crab?.258:charter && !bridge?.189:id%2?-.254:-.389;
const double header=top-.141;
box(cx,0,1.467,span,2.586,1.098,buff);
box(cx,0,1.821,span+.025,2.616,.106,stripe);
box(cx,0,2.022,span+.082,2.677,.086,frames);
if(near){
    box(cx,0,1.746,span+.031,2.619,.023,muted(stripe,.64));
    box(cx,0,1.976,span+.103,2.694,.024,0x45443e);
}
auto sill=[&](int corner,bool roof){
    const double x=(corner==0||corner==3)?aft:fore+(roof?rake:0.);
    const double w=roof?(crab?1.224:1.151):1.267;
    return p(x,corner<2?-w:w,roof?header:2.055);
};
for(int j=0;j<4;j++){
    const int k=(j+1)%4;
    const V a=sill(j,false),b=sill(k,false),c=sill(k,true),d=sill(j,true);
    const V normal=craft::normal((b-a).cross(d-a));
    const int count=j%2?3:charter?(bridge?5:6):crab?3:(id%2?4:3);
    if(!near){
        panes.quad(a,b,c,d,j==1?0x466274:0x314751);
        for(int i=0;i<count;i++){
            double t=i/double(count);
            rod(m,a+(b-a)*t,d+(c-d)*t,i==0?.097:.052,frames);
        }
        continue;
    }
    m.quad(a,b,c,d,buff);
    for(int i=0;i<count;i++){
        // Cut corners, black neoprene and a rolled alloy lip. Pull the
        // rear glazing back either side of the sliding cabin door.
        if(j==3 && i==1)continue;
        const double gap=.038+(j==1?.011:0.);
        const double first=(i+gap+(i==0?.037:0.))/count;
        const double last=(i+1.-gap-(i==count-1?.037:0.))/count;
        auto pane=[&](double u,double v,double bias){
            const double t=first+(last-first)*u;
            return (a+(b-a)*t)*(1.-v)+(d+(c-d)*t)*v+normal*bias;
        };
        auto corner=[&](int index,bool inside){
            constexpr double at[][2]={{.067,.063},{.933,.063},{1.,.147},{1.,.858},
                                      {.933,.942},{.067,.942},{0.,.858},{0.,.147}};
            const auto& xy=at[index%8];
            return pane(.5+(xy[0]-.5)*(inside?.933:1.),.5+(xy[1]-.5)*(inside?.921:1.),inside?.024:.006);
        };
        const RGB reflected=(i+j+id)%3==0?0x263944:j==1?0x3f5660:0x314649;
        for(int l=0;l<8;l++){
            m.quad(corner(l,false),corner(l+1,false),corner(l+1,true),corner(l,true),l==0?nickel:gasket);
            panes.tri(corner(l,true),corner(l+1,true),pane(.5,.5,.024),reflected);
        }
        if(j==1){
            // Wiper rests above the wheelhouse sash, on the same rake.
            V pivot=pane(.188,.953,.059),link=pane(.706,.248,.051);
            rod(m,pivot,link,.013,rubber,4);
            rod(m,pane(.621,.128,.039),pane(.889,.649,.039),.016,iron,4);
        }else if(j%2==0 && i%2==0){
            rod(m,pane(.53,.077,.038),pane(.53,.924,.038),.019,nickel);
        }
    }
}
if(near){
    // A solid coaming above the glazing, weather lip, and curved fascia.
    craft::shell(m,p(cx+rake*.5,0,header-.011),axis,side,(span+rake+.476)*lx,2.957*by,.208,
        {{0,.063,gasket},{.041,.012,stripe},{.136,.003,muted(stripe,.83)},
         {.149,.01,buff},{.203,.061,buff}},2);
    // Glazed sliding door, teak toe kicks, brass runners and vertical pull.
    box(aft-.023,0,1.932,.063,.916,1.999,frames);
    box(aft-.065,0,1.563,.026,.771,.94,id%2?0x875c42:buff);
    box(aft-.065,0,(2.038+header)*.5,.027,.796,header-2.051,gasket);
    panes.box(p(aft-.086,0,(2.038+header)*.5),.016,.721*by,header-2.163,0x31454e,angle);
    box(aft-.112,0,1.117,.042,.824,.074,nickel);
    box(aft-.088,0,header-.024,.073,1.518,.063,iron);
    rod(m,p(aft-.133,.339,1.543),p(aft-.133,.339,1.958),.031,brass,6);
    for(double z:{1.543,1.958})box(aft-.094,.339,z,.114,.065,.052,iron);

    // The boat name is painted onto the transom above its home port.
    // Port lettering uses the same glyph atlas as the waterfront shop signs.
    const RGB ink=(boat.topsides>>16)>142?0x223846:0xede7d5;
    if(lettering){
        wharf::print::text(*lettering,p(-6.012,0,.849),side,boat.name,1.563*by,.283,ink,false,
                           wharf::print::Book,.086);
        wharf::print::text(*lettering,p(-6.012,0,.578),side,"SAN FRANCISCO",1.756*by,.103,ink,false,
                           wharf::print::Sans,.092);
        if(!bridge && !crab){
            const RGB insignia=(stripe>>16)>159 && ((stripe>>8)&255)>142?gasket:stripe;
            // A small raised crown carrying the name over the forward lights.
            box(fore+rake+.033,0,top+.141,.173,1.641,.219,buff);
            wharf::print::text(*lettering,p(fore+rake+.126,0,top+.142),side*(-1),
                               boat.name,1.407*by,.14,insignia,false,wharf::print::Book,.108);
        }
    }else{
        int count=0;
        while(boat.name[count])++count;
        for(int i=0;i<count;i++)
            port_arch::letter(m,p(-6.023,0,.835)+side*((i+.5-count*.5)*.189),side,.175,boat.name[i],ink);
    }
}else box(cx+rake*.5,0,top-.043,span+rake+.381,2.85,.217,stripe);
if(bridge){
    // Canvas bimini over a separate open helm. Bow the crown over the
    // hoops so that the silhouette catches sky between the cabin levels.
    const RGB cloth=id%3==0?0xce9434:canvas;
    const double canopy=top+2.087;
    if(near){
        // Recessed instruments, pedestal chair and wheel keep the helm
        // readable from the sides when the boat is bow-on to Jefferson.
        craft::shell(m,p(1.976,0,top+.022),axis,side,.979*lx,2.071*by,.216,
                     {{0,.034,buff},{.514,.034,stripe},{.583,.023,buff},
                      {.684,.01,gasket},{.727,.014,steel}},2,false);
        const V chair=p(.823,0,top+.025);
        rod(m,chair,chair+up*.56,.109,nickel,6);
        craft::shell(m,chair+up*.508,axis,side,.492,.605,.094,
                     {{0,.022,gasket},{.067,0,canvas},{.155,.027,canvas}},2);
        box(.637,0,top+.898,.131,.594,.531,canvas);
        box(.637,0,top+1.094,.134,.598,.044,buff);
        const V hub=p(1.316,0,top+.884);
        rod(m,hub,p(1.675,0,top+.572),.064,iron,6);
        const V tilt=craft::normal(axis*.482+up);
        craft::hoop(m,hub,side*.199,tilt*.199,.021,timber,12,4);
        for(int j=0;j<3;j++){
            const double t=j*(2.*pi/3.);
            rod(m,hub,hub+side*(.196*std::cos(t))+tilt*(.196*std::sin(t)),.014,nickel);
        }
        for(int k:{-1,1}){
            box(1.702,k*.356,top+.854,.302,.443,.25,iron);
            box(1.544,k*.356,top+.854,.025,.353,.196,0x364854);
        }
        rod(m,p(2.456,0,top+.705),p(2.231,0,top+1.19),.024,nickel);
        if(lettering){
            wharf::print::text(*lettering,p(2.449,0,top+.332),side*(-1),
                               boat.name,1.399*by,.232,stripe,false,wharf::print::Book,.132);
        }
    }else{
        box(1.976,0,top+.386,.979,2.071,.67,buff);
        box(.843,0,top+.574,.382,.548,1.052,canvas);
    }
    panes.quad(p(2.45,-1.044,top+.704),p(2.45,1.044,top+.704),
               p(2.231,.982,top+1.188),p(2.231,-.982,top+1.188),0x344e5d);
    rod(m,p(2.231,-1.,top+1.188),p(2.231,1.,top+1.188),.035,nickel);
    for(int k:{-1,1}){
        rod(m,p(.563,k*1.077,top),p(.714,k*1.077,canopy+.051),.037,steel);
        rod(m,p(2.392,k*1.043,top),p(2.171,k*1.065,canopy+.051),.038,steel);
        rod(m,p(.657,k*1.079,top+1.),p(2.254,k*1.043,top+1.),.034,nickel);
        rod(m,p(2.23,k*.983,top+1.19),p(2.45,k*1.044,top+.705),.032,steel);
    }
    auto clothPoint=[&](int j,double x){
        double t=j/3.-1.;
        return p(x,t*1.253,canopy+.132-.16*t*t);
    };
    for(int j=0;j<6;j++){
        V a=clothPoint(j,.331),b=clothPoint(j,2.483),c=clothPoint(j+1,2.483),d=clothPoint(j+1,.331);
        m.quad(a,b,c,d,cloth);m.quad(d,c,b,a,muted(cloth,.67));
        m.quad(a,d,d-up*.117,a-up*.117,cloth);
        m.quad(c,b,b-up*.117,c-up*.117,cloth);
    }
    for(int j:{0,6}){
        V a=clothPoint(j,.331),b=clothPoint(j,2.483);
        m.quad(a-up*.115,b-up*.115,b,a,cloth);
        m.quad(a,b,b-up*.115,a-up*.115,cloth);
    }
}

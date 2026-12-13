#pragma once
#include "Frontages.h"

// Hand-placed fittings for the boulevard. Keep these in separate buffers until
// the static blocks and windows have received their baked irradiance.
namespace bw {
namespace port_detail {
constexpr RGB brass=0x47ae8054, enamel=0x58253335;
inline void caption(Mesh& mesh,V p,V axis,const char* text,double size,RGB ink){
    int n=0;
    while(text[n])++n;
    for(int i=0;i<n;++i)
        port_arch::letter(mesh,p+axis*((i-.5*(n-1))*.97*size),axis,size,text[i],ink);
}

// Half-hardy trailing vines. Unequal reaches, thick clustered bracts and
// folded, tapering leaves break up the outline of the balcony at street level.
inline void cascade(Mesh& mesh,V base,int face,int seed,RGB flower){
    constexpr RGB greens[]={0x384832,0x547033,0x7c883f,0x496135,0x889850};
    for(int j=-8;j<=8;++j){
        const double a=seed*1.13+j*2.41;
        V root=base+V(.088*j,.076*std::sin(a),0);
        V arch=root+V(.096*std::cos(a),face*(.227+.058*std::sin(a*4)),.144+.143*std::cos(a*3));
        V tip=arch+V(.167*std::cos(a),.109*face,-.49-.355*std::sin(a*1.43));
        auto stem=[&](double t){
            return root*((1-t)*(1-t))+arch*(2*t*(1-t))+tip*(t*t);
        };
        for(int k=0;k<6;k++){
            const int sign=(k%2?1:-1)*face;
            V p=stem(k/6.), q=stem((k+1)/6.);
            V side(.018*face,0,0);
            mesh.quad(p-side,p+side,q+side,q,0x344730);
            V edge=p+V(sign*(.127+.038*std::cos(a+k)),face*.056,.143-.057*k);
            V ridge=(p+edge)*.5+V(0,.042*face,.017);
            V crossLeaf=(edge-p).cross(V(0,face,0)).unit()*.067;
            mesh.tri(p,ridge+crossLeaf,edge,greens[(j+8+k)%5]);
            mesh.tri(p,edge,ridge-crossLeaf,greens[(j+9+k)%5]);
            if(k==2 && (j+seed)%3!=0){
                V bud=edge+V(0,.018*face,0);
                for(int i=0;i<4;i++){
                    auto petal=[&](int l){
                        double t=a+l*pi*.5;
                        return bud+V(.093*face*std::sin(t),face*(l%2?.044:.063),.091*std::cos(t));
                    };
                    mesh.tri(bud,petal(i),petal(i+1),i%2?flower:0xf19174);
                }
            }
        }
    }
}

inline void festoon(Mesh& mesh,Mesh& lit,V p){
    // Enclose the flat-ended stock diffuser with an opal globe and ferrule.
    V up(0,0,1);
    mesh.pole(p-up*.135,p-up*.066,.056,brass,7);
    constexpr double profile[][2]={{.108,.047},{.13,.079},{.189,.094},{.241,.078},{.273,.042}};
    auto ring=[&](int i,int j){
        double t=i*pi/4;
        return p+V(profile[j][1]*std::cos(t),profile[j][1]*std::sin(t),-profile[j][0]);
    };
    constexpr RGB tint[]={0xb9662c,0xf7a553,0xffd796,0xffeab1};
    for(int i=0;i<8;i++){
        for(int j=0;j<4;j++)
            lit.quad(ring(i,j),ring(i,j+1),ring(i+1,j+1),ring(i+1,j),tint[j]);
        lit.tri(ring(i,4),p-up*.283,ring(i+1,4),0xffe7b0);
    }
}

// On approach the end of the bar is seen before the long fascia. Reeded
// cedar shades the back counter. A spun brass bezel stands off the slats,
// carrying a jumping fish at Salt and a scallop at Reef.
inline void marketReturn(Mesh& m,Mesh& lit,double x,int face,bool salt){
    const V up(0,0,1),out(face,0,0),u(0,-face,0);
    V center(x,17.676,2.123);
    for(int k=-5;k<=5;k++){
        V post=center+u*(k*.186)-up*.465;
        m.box(post,.157,.133,3.117,k%3?0x925136:0x643327);
        m.box(post+out*.084,.023,.089,3.096,k%3?0xb47c59:0x8a523b);
    }
    for(double z:{.241,1.125,3.14})m.box({x,17.676,z},.215,2.117,.127,enamel);
    // Knee brace under the cantilever over the service hatch.
    V foot(x,16.612,2.153);
    m.pole(foot,foot+V(0,-1.19,1.084),.092,0x824932,5);
    m.pole(foot+up*.291,foot+V(0,-.88,1.062),.037,brass,5);
    auto p=[&](double a,double b,double d){return center+u*a+up*b+out*d;};
    auto rim=[&](int j,double r,double d){
        const double a=j*pi/16.;
        return p(r*std::cos(a),r*std::sin(a),d);
    };
    for(int j=0;j<32;j++){
        m.quad(rim(j,.895,.069),rim(j,.895,.214),rim(j+1,.895,.214),rim(j+1,.895,.069),brass);
        m.quad(rim(j,.895,.214),rim(j,.809,.247),rim(j+1,.809,.247),rim(j+1,.895,.214),brass);
        lit.quad(rim(j,.809,.247),rim(j,.784,.247),rim(j+1,.784,.247),rim(j+1,.809,.247),0xffca84);
        m.tri(p(0,0,.247),rim(j+1,.784,.247),rim(j,.784,.247),salt?0x234c51:0x2e4158);
    }
    if(salt){
        auto fish=[&](double a,double b){return p(.948*a-.318*b,.318*a+.948*b,.272);};
        // A forked tail, swept dorsal and an engraved bronze gill slit.
        for(int k=0;k<14;k++){
            auto edge=[&](int j,int s){
                double t=j/14.;
                return fish(-.395+1.076*t,s*(.068*(1.-t)+.217*std::sin(pi*t)));
            };
            lit.tri(fish(.18,0),edge(k,1),edge(k+1,1),0xeeb96d);
            lit.tri(fish(.18,0),edge(k+1,-1),edge(k,-1),0xc68644);
        }
        lit.tri(fish(-.395,.068),fish(.18,0),fish(-.395,-.068),0xd59e58);
        lit.tri(fish(-.614,.278),fish(-.304,0),fish(-.477,0),0xeeb96d);
        lit.tri(fish(-.477,0),fish(-.304,0),fish(-.614,-.278),0xc68644);
        lit.tri(fish(-.205,.132),fish(.006,.397),fish(.302,.16),0xde9a51);
        V eye=fish(.487,.071);
        m.pole(eye,eye+out*.028,.049,enamel,7);
        m.tri(fish(.37,.181)+out*.017,fish(.419,-.146)+out*.017,fish(.318,.018)+out*.017,brass);
    }else{
        for(int j=-5;j<=5;j++){
            double angle=j*.177;
            auto rib=[&](double a,double len){return p(std::sin(a)*len,-.398+std::cos(a)*len,.263);};
            double r=1.023-.049*std::abs(j);
            V base=rib(angle,.031),tip=rib(angle,r+.04)+out*.05;
            lit.tri(base,rib(angle-.083,r),tip,0xf4bb74);
            m.tri(base,tip,rib(angle+.083,r),0xc18245);
        }
        m.quad(p(-.195,-.467,.274),p(-.097,-.361,.274),p(.097,-.361,.274),p(.195,-.467,.274),brass);
    }
}

inline void market(Mesh& m,Mesh& lit,Mesh& glasswork,double start,int count){
    const double mid=start+2.275*count;
    const bool salt=count==6;
    for(int side:{-1,1})marketReturn(m,lit,mid+side*(2*count+.067),side,salt);
    const V up(0,0,1), right(-1,0,0);
    const char* specials[][4]={{"CATCH","SNAPPER","MULLET","SOLE"},{"TACOS","SHRIMP","FISH","CRAB"},
        {"ICE","LEMON","MANGO","LIME"},{"JUICE","BANANA","PAPAYA","PLUM"},{"TEA","MATCHA","MINT","CHAI"}};
    for(int i=0;i<count;i++){
        for(int j=0;j<7;j++){
            double t=j/7.;
            festoon(m,lit,{start+4.55*(i+t),10.54,4.292-1.82*t*(1-t)});
        }
        const double x=mid-2*count+4*i;
        if(!(i%2)){
            const auto& words=specials[(salt?0:3)+i/2];
            V board(x+2.866,16.136,2.517);
            m.box(board,.829,.043,1.157,0x1e302d);
            caption(m,board+V(0,-.029,.389),right,words[0],.147,0xfaae64);
            m.box(board+V(0,-.027,.222),.648,.012,.017,0xc69355);
            for(int k=0;k<3;k++)
                caption(m,board+V(0,-.029,.069-.209*k),right,words[k+1],.097,0xefe7c8);
            glasswork.box({x+2.433,16.171,1.522},.361,.016,.266,0x27454b);
        }
        // Shaded under-counter line, brass foot rail and turned stand-offs.
        lit.box({x+2,15.897,1.103},3.995,.023,.018,0x98491e);
        m.pole({x,15.627,.323},{x+4,15.627,.323},.039,brass,8);
        for(int k=0;k<3;++k){
            double a=x+.64+k*1.33;
            m.pole({a,15.903,.323},{a,15.627,.323},.023,brass,5);
            m.pole({a,15.627,.113},{a,15.627,.323},.022,brass,5);
            m.pole({a,15.627,.104},{a,15.627,.133},.074,brass,6);
        }
        // Framed mirror with a top cove and upright bronze mullions.
        for(int k=-1;k<=1;++k){
            m.box({x+2+1.721*k,18.55,1.968},.056,.111,1.89,brass);
            m.box({x+2+1.146*k,18.486,2.837},1.081,.064,.048,enamel);
            lit.box({x+2+1.146*k,18.469,2.796},.877,.053,.035,0xffc47c);
        }
        // Join the hanging shades to the ceiling below the roof overhang.
        V drop(x+1.18,15.78,3.176);
        m.box(drop+V(0,.241,0),.095,.752,.082,enamel);
        m.pole(drop-up*.094,drop,.094,brass,7);
        m.pole(drop-up*.687,drop-up*.643,.255,brass,12);
        if(std::abs(x+2-mid)>(salt?3.9:2.)){
            V pot(x+2.04,15.411,3.929);
            m.box(pot,1.665,.443,.184,0x754335);
            m.box(pot-up*.293,1.51,.389,.441,0x884b38);
            cascade(m,pot+V(0,-.115,.091),-1,i+2,salt?0xd93750:0xe68132);
        }
    }
}

// A public entrance with a deep metal frame, projecting pivot pulls and
// reflected sidelights. The lights pick out the true depth behind the awning.
inline void entry(Mesh& m,Mesh& lit,Mesh& glasswork,double x,int i){
    const V up(0,0,1),out(0,1,0);
    const bool hotel=i==2||i==5||i==9;
    RGB metal=hotel||i==4?brass:enamel;
    for(int k:{-1,1}){
        V jamb(x+k*.801,-12.648,1.317);
        m.box(jamb,.091,.165,2.361,metal);
        V grip(x+k*.073,-12.573,1.29);
        m.pole(grip-up*.254,grip+up*.254,.024,brass,7);
        for(double z:{-.211,.211})
            m.pole(grip+up*z,grip+up*z-out*.133,.019,brass,6);
        // Fluted opal sconces bolted to the front stiles of each entrance.
        double pitch=i==6?1.465:1.402;
        V fixture(x+k*pitch,-9.79,1.984);
        m.box(fixture-out*.11,.123,.116,.56,metal);
        lit.pole(fixture-up*.208,fixture+up*.208,.067,hotel?0xffd4a2:0xefab68,8);
        for(int side:{-1,1}){
            V cap=fixture+up*(.212*side);
            m.pole(cap-up*.032,cap+up*.032,.085,metal,8);
        }
        for(double dx:{-.049,.049})
            m.box(fixture+V(dx,.053,0),.012,.013,.392,metal);
        if(hotel){
            V panel(x+k*1.047,-12.715,1.317);
            glasswork.box(panel,.38,.067,2.355,0x453632);
            for(int r=-2;r<=2;++r)
                m.box(panel+V(.068*r,.056,0),.027,.041,2.36,brass);
        }
    }
    m.box({x,-12.647,2.462},1.704,.171,.115,metal);
    lit.box({x,-12.618,2.395},1.48,.053,.021,0xffbf7f);
    if(i!=4){
        const char* labels[]={"FRUIT","LOBBY","STUDIO","BAIT","","CAFE","MARKET","LOBBY","OFFICE","LOBBY","LOBBY","DELI"};
        m.box({x,-12.599,1.924},1.015,.069,.309,metal);
        m.box({x,-12.555,1.924},.984,.026,.275,0x1e3032);
        for(int k:{-1,1})
            m.box({x+k*.367,-12.606,2.254},.013,.016,.36,brass);
        caption(lit,{x,-12.532,1.924},{1,0,0},labels[i],.144,hotel?0xf9cc86:0xffeac4);
    }
}

// Small equipment at the Dune cafe. The recesses face the road, so the
// illuminated pastry shelves catch the eye from the opposite pavement too.
inline void cafeBay(Mesh& m,Mesh& lit,Mesh& glasswork,double x,int bay){
    const V up(0,0,1),axis(1,0,0);
    V p(x,-11.073,1.242);
    if(bay==-1||bay==2){
        m.box(p+up*.062,1.004,.546,.124,enamel);
        for(int k:{-1,1}){
            m.box(p+V(k*.472,-.038,.343),.041,.461,.448,brass);
            m.box(p+V(k*.472,.198,.343),.024,.033,.448,enamel);
        }
        m.box(p+V(0,-.239,.339),.931,.032,.443,0x663927);
        m.box(p+up*.578,1.006,.494,.057,enamel);
        for(int j=0;j<2;j++){
            V tray=p+up*(.128+.218*j);
            m.box(tray,.945,.446,.027,0xe6c69c);
            lit.box(tray+V(0,.201,.198),.916,.033,.021,0xffb75e);
            for(int k=-2;k<=2;k++){
                V cake=tray+V(.175*k,.068,.014);
                m.pole(cake,cake+up*.083,.082,j?0xcd7849:0x88492e,7);
                m.pole(cake+up*.083,cake+up*.104,.071,j?0xeabb83:0xf4dfc9,7);
                m.pole(cake+up*.104,cake+up*.132,.026,0xc74935,5);
            }
        }
    }else{
        // Espresso machine with twin groups, brass manifold and stacked cups.
        m.box(p+up*.064,.831,.519,.121,brass);
        m.box(p+V(0,.138,.26),.821,.249,.328,enamel);
        m.box(p+up*.453,.864,.538,.164,bay<0?0x793537:0x49605a);
        glasswork.box(p+V(0,.276,.451),.747,.028,.125,0x243839);
        caption(lit,p+V(0,.296,.451),axis,"DUNE",.083,0xefbe91);
        for(int k:{-1,1}){
            V group=p+V(k*.207,-.142,.345);
            m.pole(group-up*.036,group+up*.044,.076,brass,7);
            m.pole(group,group+V(.061*k,-.238,0),.021,enamel,6);
            for(int j=0;j<(k==1?3:2);++j){
                V cup=p+V(.205*k,.058,.538+.065*j);
                m.pole(cup,cup+up*.084,.061,0xe0d5c3,7);
                m.pole(cup,cup+up*.015,.065,0xbda889,7);
            }
        }
    }
    for(int k:{-1,1}){
        V pail=p+V(k*1.08,.106,0);
        m.pole(pail,pail+up*.145,.099,0xc89568,9);
        for(int q=-2;q<=2;++q)
            m.pole(pail+up*.121,pail+V(.042*q,.061*std::cos(q*3.),.29+.035*std::sin(q)),.012,
                   q%2?0xe8dbbe:0x365449,4);
    }
}

// Shallow masonry arches between the café counter windows. The reveals
// have real depth so a pedestrian sees the dark underside and a warm strip
// of light, with the tiled spandrel on the outside under the deep canopy.
inline void arcade(Mesh& m,Mesh& light,double x,bool cafe){
    const V up(0,0,1);
    constexpr double pitch=2.804, spring=2.314;
    const RGB plaster=cafe?0xe1c59f:0xa7bfb6, trim=cafe?0xa55e41:0x336467;
    const RGB stone=cafe?0xf1dec0:0xdedccd;
    for(int i=-2;i<=2;i++){
        const V center(x+pitch*i,-9.737,spring);
        auto arc=[&](double step,double radius,double offset){
            const double a=(step/14.-.5)*pi;
            return center+V((1.262+radius)*std::sin(a),offset,(.407+radius)*std::cos(a));
        };
        for(int k=0;k<14;k++){
            const V a=arc(k,0,0),b=arc(k+1,0,0),p=arc(k,.14,0),q=arc(k+1,.14,0);
            V c(p.x,p.y,3.022),d(q.x,q.y,3.022);
            m.quad(p,c,d,q,plaster);
            m.quad(a,p,q,b,0x705642);
            // On each voussoir the narrow mortar joints converge towards
            // the spring line, with a projecting lip along the inner edge.
            m.quad(arc(k+.04,.017,.018),arc(k+.04,.132,.018),
                   arc(k+.96,.132,.018),arc(k+.96,.017,.018),k%2?stone:trim);
            m.quad(a,b,arc(k+1,0,-.279),arc(k,0,-.279),0x5a4938);
            m.quad(a,arc(k,.028,.047),arc(k+1,.028,.047),b,brass);
            light.quad(arc(k,-.006,-.041),arc(k+1,-.006,-.041),
                       arc(k+1,-.006,-.078),arc(k,-.006,-.078),0xe6a964);
        }
        V key=center+up*.529;
        m.box(key,.16,.153,.303,stone);
        m.box(key+V(0,.078,.009),.058,.029,.19,brass);
    }
    for(int k=0;k<6;k++){
        V foot(x+(k-2.5)*pitch,-9.874,.12);
        // Keep the opal door lights exposed on the narrow inner piers.
        const bool inside=k==2 || k==3;
        m.box(foot+up*1.086,inside?.143:.231,inside?.106:.259,2.17,plaster);
        m.box(foot+up*.227,.264,.274,.461,trim);
        m.box(foot+up*.466,.281,.319,.054,brass);
        if(!inside)for(int j=-1;j<=1;j++){
            V a=foot+V(.056*j,.139,.502),b=a+up*1.592;
            m.quad(a,b,b+V(.025,0,0),a+V(.025,0,0),trim);
        }
        m.box(foot+up*2.17,.293,.345,.114,stone);
        m.box(foot+up*2.235,.325,.386,.039,brass);
        m.box(foot+up*2.547,.282,.255,.638,plaster);
    }
}

// Beach towels hang over the balcony glass. Each follows a folded path
// across the rail and falls in shallow, asymmetric pleats on both sides.
inline void linen(Mesh& m,V rail,int seed){
    constexpr RGB fabric[]={0xb56342,0x317b87,0xeee0c8,0x46678c,0xc48c42};
    const RGB color=fabric[seed%5];
    const RGB stripe=seed%5==2?0x4b6972:0xf7e4c7;
    auto point=[&](int k,int step){
        const double u=(k-4)*.091,fold=.027*std::sin(k*2.29+seed);
        const double hem=.43+.106*std::cos(seed)+u*.173;
        const double profile[][2]={{-.125,-.36},{-.073,.003},{-.035,.056},{.034,.056},
            {.064,.012},{.088,-hem+.097},{.094,-hem+.062},{.101,-hem+.043},{.11,-hem}};
        const double weight=step==0?.79:step<4?.26:1.;
        return rail+V(u,profile[step][0]+weight*fold,profile[step][1]+.019*std::sin(k+seed));
    };
    for(int j=0;j<8;j++)for(int k=0;k<8;k++){
        RGB cloth=j==5 || j==7 || (seed%3==0 && k==1)?stripe:color;
        m.quad(point(k,j),point(k+1,j),point(k+1,j+1),point(k,j+1),cloth);
    }
}

inline void balcony(Mesh& m,int i,double x){
    for(int level=0;level<3;level++){
        for(int j=0;j<4;j++){
            int style=(i*17+j*7+level*13)%19;
            if(style==4 || style==8 || style==14){
                // Outside the furnished bays, privacy screens and planters.
                linen(m,{x+(j-1.5)*3.485+.437,-8.736,5.08+3.17*level},i*11+j+level);
            }
            if(style%3!=0)continue;
            // Follow the existing trough placements, adding a drip moulding
            // plus curved leaves over the straight concrete returns.
            V p(x+(j-1.5)*3.485,-8.725,5.08+3.17*level);
            m.box(p,1.659,.422,.058,0xc69975);
            cascade(m,p+V(0,.084,.027),1,style+i,i==5?0xd7424c:0xb04165);
        }
    }
}

} // namespace port_detail

inline void facadeDetail(Mesh& metal,Mesh& light,Mesh& glasswork){
    port_detail::market(metal,light,glasswork,26.2,6);
    port_detail::market(metal,light,glasswork,115.9,4);
    for(int i=0;i<12;i++){
        double x=i==6?69.93:-21.+14.7*i;
        if(i!=1)port_detail::entry(metal,light,glasswork,x,i); // Azure has its own walk-in lobby.
        if(i==2||i==5||i==9)port_detail::balcony(metal,i,x);
        if(i==5||i==9)port_detail::arcade(metal,light,x,i==5);
        if(i==5)for(int j:{-2,-1,1,2})
            port_detail::cafeBay(metal,light,glasswork,x+j*2.804,j);
    }
}
} // namespace bw

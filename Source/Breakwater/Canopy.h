#pragma once
#include "Street.h"

namespace bw {
namespace flora {
struct Random {
    std::uint32_t seed;
    explicit Random(int index):seed((std::uint32_t(index)^0x831154ddu)*0x9e3779b9u){}
    double next(){
        seed=seed*1664525u+1013904223u;
        return double(seed>>8)/16777216.;
    }
    double signedUnit(){return 2.*next()-1.;}
};
inline RGB tint(RGB color,double k){
    auto channel=[&](int shift){return RGB(limit(((color>>shift)&255)*k,0.,255.))<<shift;};
    return channel(16)|channel(8)|channel(0);
}
// M_Fronds reads compliance from vertex alpha. Zero anchors the grates,
// fruit and petiole sockets. Quantise from sample indices, independent of
// world-space rounding, since this byte participates in the lighting hash.
inline RGB flex(RGB color,int weight){
    return color | (RGB(std::min(weight,255))<<24);
}
// The two sides shade independently across the central vein. Across each
// half the normals are continuous, even at the silhouette of a curved blade.
inline void blade(Mesh& m,V root,V span,V rise,V axis,double width,RGB hue,double arch,
                  double turnAngle,int tear){
    const V up(0,0,1);
    auto point=[&](double t){return root+span*t+rise*t+up*(arch*t*(1.-t));};
    const V direction=(span+rise).unit();
    const V bend=direction.cross(axis);
    for(int sign:{-1,1}){
        Vertex vein{},margin{};
        for(int i=0;i<=5;i++){
            const double t=i*.2;
            const V mid=point(t);
            const double sweep=turnAngle*t+.12*std::sin(5.*t);
            const V lateral=axis*std::cos(sweep)+bend*std::sin(sweep);
            const V tangent=(span+rise+up*(arch*(1.-2*t))).unit();
            const V face=tangent.cross(lateral).unit();
            const double w=std::pow(std::max(0.,std::sin(pi*t)),.54);
            const double curl=.22+.27*std::cos(4.*t);
            const auto offset=(lateral*sign+face*curl)*(width*w);
            const V edge=mid+offset+tangent*(width*w*.21);
            const V normal=(face-lateral*(sign*curl)).unit();
            const RGB color=tint(hue,(.66+.31*t+.14*std::sin(t*pi))*(sign<0?.95:1.));
            Vertex v{mid,face,tint(color,1.14)},e{edge,normal,color};
            // Remove the narrow wedge where the margin has split in the wind.
            if(i>0){
                Vertex split=margin;
                if(i*sign==tear)split.pos=margin.pos+(e.pos-margin.pos)*.39;
                auto fan=[&](const Vertex& a,const Vertex& b){
                    if(sign>0)m.data.insert(m.data.end(),{vein,a,b});
                    else m.data.insert(m.data.end(),{vein,b,a});
                };
                if(i<5)fan(v,e);
                if(i>1)fan(e,split);
            }
            vein=v; margin=e;
        }
    }
}

// Shell ginger planted behind the low ground cover. Stagger the sheaths
// up the cane and wrap three ranks of overlapping bracts around the tip.
// The entire clump inherits the same wind profile as the palmettos.
inline void ginger(Mesh& foliage,V root,V out,double height,int seed){
    const V up(0,0,1),side(-out.y,out.x);
    const V cane=(up+out*.124+side*(.092*std::sin(seed)))*height;
    const V head=root+cane;
    foliage.pole(root,head,.014,0x737438,4);
    for(int k=0;k<6;k++){
        double angle=seed*.613+k*2.38;
        V d=out*std::cos(angle)+side*std::sin(angle);
        V along(-d.y,d.x,0);
        const double reach=(.404-.026*k)*height;
        V joint=root+cane*(.18+.119*k);
        blade(foliage,joint,d*reach,up*(.04+.029*k),along,.086-.004*k,
              k%2?0x527539:0x365e35,.46,.37*std::sin(k+seed),k%2?-3:4);
    }
    for(int k=0;k<13;k++){
        const double az=k*2.4+seed,t=k/13.;
        V d=out*std::cos(az)+side*std::sin(az);
        V w=V(-d.y,d.x,0)*(.036-.023*t);
        V base=head+cane*(.178*t),rim=base+d*(.058-.032*t)+up*.043;
        V tip=rim+up*.061-d*.012;
        V fold=rim+d*.015-up*.011;
        RGB hue=k<4?0xad3e27:seed%3?0xdf532f:0xf59a28;
        for(int sign:{-1,1}){
            V edge=rim+w*sign;
            if(sign>0){
                foliage.tri(base,edge,fold,hue);
                foliage.tri(fold,edge,tip,tint(hue,1.18));
            }else{
                foliage.tri(base,fold,edge,tint(hue,.76));
                foliage.tri(fold,tip,edge,hue);
            }
        }
    }
}

// Open some sectors of the cast grating for underplanting. The walking
// surface outside the ring stays clear, with only leaf tips over the curb.
inline void palmBed(Mesh& leaves,V center,int index,double phase){
    Random rng(index+2183);
    const V up(0,0,1);
    const bool avenue=index<7;
    constexpr RGB sage[]={0x407365,0x708953,0x5a8258,0x88a368,0x517864};
    for(int clump=0;clump<(avenue?4:3);++clump){
        double az=phase+(clump-1.5)*.67+.076*rng.signedUnit();
        V out(std::cos(az),std::sin(az),0),across(-out.y,out.x,0);
        V root=center+out*(.394+.033*rng.signedUnit());
        double size=(clump==1?1.11:.74)+.18*rng.signedUnit();
        if(avenue && clump!=(index+9)%4){
            const int key=index*13+clump;
            ginger(leaves,root+out*.067,out,.774+.165*std::sin(1.94*key),key);
        }
        // A low rosette. Leaf bases are broad and shaded. The two folded
        // faces lighten towards the tip and separate at different angles.
        for(int k=0;k<10;k++){
            const double a=k*2.4+az, age=k/10.;
            V d(std::cos(a),std::sin(a),0),side(-d.y,d.x,0);
            V span=(d*.78+out*.36)*((.31-.21*age)*size);
            V fold=root+span*.47+up*(size*(.16+.073*age));
            V tip=root+span+up*(size*(.076+.39*age+.068*rng.signedUnit()));
            V mid=fold-up*(.033*size), w=side*(size*(.055+.016*rng.next()));
            RGB hue=sage[(clump+k)%5];
            for(int sign:{-1,1}){
                V edge=fold+w*sign;
                V normal=(tip-root).cross(edge-mid).unit()*sign;
                Vertex start{root,normal,tint(hue,.45)},rim{edge,normal,tint(hue,1.28)},
                       rib{mid,normal,tint(hue,.90)},end{tip,normal,tint(hue,1.17)};
                if(sign>0)leaves.data.insert(leaves.data.end(),{start,rib,rim,rib,end,rim});
                else leaves.data.insert(leaves.data.end(),{start,rim,rib,rib,rim,end});
            }
        }
        if(!avenue || clump==0 || clump==3)continue;
        // Dwarf palmetto blades have a pleated, joined inner fan. Each
        // segment splits into its own flexible finger at the outer edge.
        for(int fan=0;fan<3;++fan){
            double yaw=az+(fan-1)*1.08+.31*rng.signedUnit();
            V d(std::cos(yaw),std::sin(yaw),0),side(-d.y,d.x,0);
            double lift=.48+.35*fan+.15*rng.signedUnit();
            V reach=d*std::cos(lift)+up*std::sin(lift);
            V front=d*std::sin(lift)-up*std::cos(lift);
            V head=root+(up*(.21+.23*lift)+d*(.22-.085*lift))*size;
            leaves.quad(root-across*.018,root+across*.018,head+side*.009,head-side*.009,0x807932);
            RGB leaf=fan==1?0x718f3d:fan==2?0x899e49:0x486e41;
            auto ray=[&](double j){
                double ang=(j-5.5)*.21;
                return (reach*std::cos(ang)+side*std::sin(ang))*size;
            };
            for(int j=0;j<11;++j){
                V a=head+ray(j)*.235,b=head+ray(j+1)*.235;
                V ridge=head+ray(j+.5)*.256+front*(size*.023);
                V tip=head+ray(j+.5)*(.356+.084*rng.next())-up*(size*.077*rng.next());
                RGB light=tint(leaf,1.17+.17*rng.next());
                leaves.tri(head,ridge,a,tint(leaf,.82));
                leaves.tri(head,b,ridge,leaf);
                leaves.tri(a,ridge,tip,leaf);
                leaves.tri(ridge,b,tip,light);
            }
        }
    }
}
}

// Bird of paradise. Oblong blades rise from a basal fan. The boat-shaped
// spathe and the bright sepals grow on a separate, much stiffer stalk.
inline void strelitzia(Mesh& m,V root,double scale,int seed){
    flora::Random random(seed);
    const V up(0,0,scale);
    const double azimuth=random.next()*2.*pi;
    const int count=9+int(3.*random.next());
    constexpr RGB foliage[]={0x386747,0x527b46,0x42765a,0x507346,0x568664};
    for(int i=0;i<count;++i){
        const double f=double(i)/count;
        const double a=azimuth+pi*(i%2)+.98*random.signedUnit()+2.14*f;
        const V d(std::cos(a),std::sin(a),0),across(-d.y,d.x,0);
        const V start=root+d*(.055*scale);
        const V neck=start+up*(.22+.42*f+.06*random.signedUnit())+d*(scale*(.14-.11*f));
        const V band=across*(.012*scale);
        m.quad(start-band,start+band,neck+band*.48,neck-band*.48,0x638048);
        m.tri(start-d*(.013*scale),neck,start+d*(.013*scale),0x536734);
        const RGB hue=flora::tint(foliage[i%5],.84+.25*random.next()+.17*f);
        const double len=.39+.083*random.signedUnit();
        const double inclination=.14+1.19*f+.19*random.signedUnit();
        const int tear=random.next()<.4?(i%2?1:-1)*(2+i%3):0;
        flora::blade(m,neck,d*(scale*len*std::cos(inclination)),up*(len*std::sin(inclination)),
                     across,scale*(.066+.036*random.next()),hue,scale*(.21-.101*f),
                     .81*random.signedUnit(),tear);
    }
    const int flowers=int(2.6*random.next()+.38);
    for(int i=0;i<flowers;i++){
        const double a=azimuth+i*2.8+.35*random.signedUnit();
        const V d=V(std::cos(a),std::sin(a),0)*scale,s=V(-d.y,d.x,0);
        const V head=root+up*(1.01+.117*random.signedUnit()-.15*i)+d*.142;
        m.quad(root-s*.012,root+s*.012,head+s*.009,head-s*.009,0x79823a);
        m.quad(root-d*.012,root+d*.012,head+d*.009,head-d*.009,0x5e702e);
        const V beak=head+d*.19+up*.045,base=head-d*.081+up*.068;
        for(double flip:{-1.,1.}){
            V fold=head+s*(.023*flip)+up*.04;
            m.tri(head,beak,fold,0x943f2e);
            m.tri(base,fold,beak,0x627829);
            m.tri(base,head,fold,0x545626);
        }
        for(int j=0;j<3;j++){
            const V toe=head+up*.045+d*(.032*j-.027);
            const V end=toe+d*(.085*j-.071)+up*(.128+.044*random.next()-.019*j)+s*(.024*random.signedUnit());
            const V knee=(toe+end)*.5;
            m.quad(toe,knee-d*.024+s*.012,end,knee+d*.027-s*.015,j==1?0xffaa2b:0xf67025);
        }
        m.tri(head+up*.054,beak+up*.067,head+up*.098,0x6251bd);
    }
}

// All positions are in metres. Two-sided blades share an atlas-free leaf
// material, so the whole grove can be batched independently of the stems.
inline void coconut(Mesh& bark,Mesh& leaves,double x,double y,int j,bool broadCrown){
    flora::Random random(j);
    auto sample=[&](){return random.next();};
    auto vary=[&](){return random.signedUnit();};
    using flora::tint;
    const V up(0,0,1);
    const double phase=2.*pi*sample(), height=6.72+4.38*sample();
    const double lean=(broadCrown?.662:1.85)*vary(), bend=(broadCrown?.112:.56)*vary();
    // A curved lower bole that gradually rights itself toward the crown.
    auto stem=[&](double t){
        return V(x+lean*t*(1.78-.78*t)+bend*std::sin(t*pi),
                 y+.34*t*std::cos(phase)+.107*std::sin(2.*pi*t),height*t);
    };
    const V top=stem(1.);
    const double girth=(broadCrown?.283:.167)+.045*sample();
    const double tone=.89+.25*sample();
    constexpr int sides=10;
    // Sand and cast drain slots at the base of every street tree. The dark
    // interior and raised rim keep the trunk seated in the pavers when unlit.
    auto circle=[&](double n,double r,double h){
        const double a=2*pi*n/sides;
        return V(x+r*std::cos(a),y+r*std::sin(a),h);
    };
    // The sixth well backs onto the bench at 112 m. Keep its full grate.
    const bool planted=j<7 ? j!=5 : j%4==1;
    const int bedStart=(j+11)*7%sides;
    for(int n=0;n<sides;n++){
        leaves.tri({x,y,.141},circle(n,.53,.141),circle(n+1,.53,.141),0x30271c);
        leaves.quad(circle(n,.53,.138),circle(n,.551,.165),circle(n+1,.551,.165),circle(n+1,.53,.138),0x64645a);
        leaves.quad(circle(n,.55,.165),circle(n,.572,.12),circle(n+1,.572,.12),circle(n+1,.55,.165),0x4e4d43);
        if(planted && (n+sides-bedStart)%sides<5)continue;
        leaves.quad(circle(n,.307,.155),circle(n,.527,.155),circle(n+1,.527,.155),circle(n+1,.307,.155),0x433f32);
        for(double t:{.11,.61})
            leaves.quad(circle(n+t,.374,.161),circle(n+t,.492,.161),
                        circle(n+t+.24,.492,.161),circle(n+t+.24,.374,.161),0x211e19);
    }
    if(planted){
        const auto start=leaves.data.size();
        flora::palmBed(leaves,{x,y,.141},j,2*pi*(bedStart+2.5)/sides);
        for(auto i=start;i<leaves.data.size();++i){
            auto& v=leaves.data[i];
            v.rgb=flora::flex(v.rgb,int(39*std::max(0.,double(v.pos.z)-.15)));
        }
    }
    Vertex last[sides],now[sides];
    // Each leaf scar passes through a narrow dark recess into a pale lip.
    // Vary spacing and pitch independently of the bend in the trunk.
    auto ring=[&](double t,double offset,double light,double tilt,int band,bool first){
        const double r=girth*(1.-.25*t+.88*std::exp(-32.*t)+.37*std::pow(t,16.))+offset;
        const V center=stem(t),axis=(stem(t+.01)-stem(t-.01)).unit();
        const RGB barkColor=broadCrown?(t>.77?0x59432d:t<.089?0x493e29:0x70604d):
                            t>.88?0x7f6b49:t<.036?0x655544:0xa39783;
        for(int n=0;n<sides;++n){
            const double angle=phase+n*2.*pi/sides;
            const V radial(std::cos(angle),std::sin(angle),0);
            const V normal=(axis.cross(radial.cross(axis))+axis*tilt).unit();
            const double scar=.013*std::sin(3.*angle+band*.45)+.021*std::sin(angle+band*.91);
            const V p=center+radial*(r*(1.+.043*std::cos(4.*angle+.29*band)))+up*scar;
            now[n]={p,normal,tint(barkColor,tone*light*(1.+.067*vary()))};
        }
        if(!first)for(int n=0;n<sides;++n){
            const int b=(n+1)%sides;
            for(const Vertex& v:{last[n],last[b],now[b],last[n],now[b],now[n]})bark.data.push_back(v);
        }
        for(int n=0;n<sides;++n)last[n]=now[n];
    };
    ring(0.,0.,.64,.32,0,true);
    ring(.032,.007,.78,.16,0,false);
    const int bands=broadCrown?int(height*3.6):11+int(.6*(height-6.));
    for(int i=0;i<bands;i++){
        const double t=.072+.89*(i+.13*vary())/bands;
        const double balance=.95+.08*vary();
        ring(t-.051/height,.002,balance,.075,i,false);
        ring(t,-.006,.60*balance,.15,i,false);
        ring(t+.026/height,.008,1.08*balance,-.24,i,false);
    }
    ring(1.,0.,.69,0.,bands,false);
    bark.pole(top-up*.125,top+up*.145,.177,0x695035,8);
    if(broadCrown){
        // Remnant leaf bases form interleaving diamond-shaped courses.
        // Use a second random sequence so crown age can change without
        // changing the bark pattern on neighbouring stems.
        flora::Random scars(257+j);
        for(int level=0;level<29;level++){
            const double t=.044+.0316*level;
            if(t<.65 && scars.next()<.43)continue;
            const double rr=girth*(1.-.25*t+.88*std::exp(-32.*t)+.37*std::pow(t,16.));
            for(int i=0;i<8;i++){
                if(t<.66 && scars.next()<.26)continue;
                double a=phase+2*pi*i/8.+level*.41+.081*scars.signedUnit();
                const V radial(std::cos(a),std::sin(a)),crossScar(-radial.y,radial.x);
                const double growth=limit((t-.42)*1.98,0.,1.);
                const V foot=stem(t)+radial*(rr+.005);
                const V topScar=foot+up*(.104+.072*scars.next())+radial*(.008+.027*growth);
                const V low=foot-up*.133-radial*.031;
                const V l=foot-crossScar*(.404*rr)-radial*.016,r=foot+crossScar*(.404*rr)-radial*.016;
                const V ridge=foot+up*.044+radial*(.041+growth*.059);
                const RGB pigment=tint(t<.24?0x685944:0x8d7352,.72+.43*scars.next());
                bark.tri(l,low,ridge,tint(pigment,.72));
                bark.tri(low,r,ridge,tint(pigment,.80));
                bark.tri(r,topScar,ridge,pigment);
                bark.tri(topScar,l,ridge,tint(pigment,1.15));
            }
        }
    }
    // Leaf bases cut back at irregular heights; old fibres hug the growing tip.
    for(int i=0;i<14;++i){
        const double a=phase+2.399963*i;
        V outward(std::cos(a),std::sin(a),0),across(-outward.y,outward.x,0);
        V foot=top-up*(.89-.047*i)+outward*.112;
        V rim=foot+outward*(.104+.06*sample())+up*(.19+.095*sample());
        RGB fiber=tint(0x84653f,.71+.44*sample());
        bark.quad(foot-across*.068,foot+across*.068,rim+across*.079,rim-across*.079,fiber);
        bark.tri(rim-across*.079,rim+across*.079,rim+up*.085+outward*.012,0xb48e5d);
    }
    // A compact cluster of green and amber fruit below the oldest petioles.
    const int fruitCount=broadCrown?0:3+int(4.*sample());
    for(int i=0;i<fruitCount;++i){
        const double a=phase+i*.62;
        const double drop=.29+.16*(i%2)+.05*sample();
        const V p=top+V(std::cos(a),std::sin(a),0)*(.31+.065*(i%2))-up*drop;
        const double r=.097+.03*sample();
        leaves.pole(top,p+up*r,.019,0x726131,4);
        RGB hull=sample()>.38?0x858232:0xb47c2c;
        auto fruitRing=[&](int n){return p+V(std::cos(n*2.*pi/5.),std::sin(n*2.*pi/5.),0)*r;};
        for(int n=0;n<5;++n){
            V a0=fruitRing(n),a1=fruitRing(n+1);
            leaves.tri(a0,a1,p+up*(1.6*r),hull);
            leaves.quad(a0-up*.061,a1-up*.061,a1,a0,hull);
            leaves.tri(a1-up*.061,a0-up*.061,p-up*(1.38*r),tint(hull,.79));
        }
    }

    // Spiral phyllotaxis: young leaves stand nearly upright in the centre.
    // Mature leaves sweep outward and the oldest hang below the crown.
    const double spread=.907+.213*sample();
    const double breeze=.24+.62*sample();
    const int spent=int(3.*sample());
    const int frondCount=(broadCrown?27:19)+int(6.*sample());
    // Exposed crowns grow downwind. On a sheltered tree the emerging
    // spear leaves are straighter and the crown has a rounder outline.
    const double exposure=.19*(breeze-.24);
    const double sag=.13*vary();
    using flora::flex;
    // A tightly furled spear and two opening blades fill the socket above
    // the fruit. A second sequence leaves the older fronds independent.
    flora::Random weather(j+3109);
    for(int i=0;i<3;++i){
        const double a=phase+i*2.4;
        const V d(std::cos(a),std::sin(a),0),spearWidth(-d.y,d.x,0);
        const V root=top+d*.043,fold=root+up*(1.28+.35*weather.next())+d*(.08+.24*i);
        const V tip=fold+up*(1.18-.29*i)+d*(.23+.32*i)+V(.15,0,0);
        const V rib=fold-d*.054;
        for(int s:{-1,1}){
            const V edge=fold+spearWidth*(s*(.05+.052*i));
            const V normal=(edge-rib).cross(tip-root).unit()*s;
            const Vertex base{root,normal,0x596430},point{tip,normal,flex(0xc2be6a,129)},
                         rim{edge,normal,flex(0x98aa4f,47)},mid{rib,normal,flex(0x80973a,47)};
            if(s>0)leaves.data.insert(leaves.data.end(),{base,rim,mid,mid,rim,point});
            else leaves.data.insert(leaves.data.end(),{base,mid,rim,mid,point,rim});
        }
    }
    for(int k=0;k<frondCount;++k){
        const double age=double(k)/(frondCount-1);
        const bool dry=k>=frondCount-spent;
        const double a=phase+2.399963*k+.24*vary();
        const V forward(std::cos(a),std::sin(a),0),crosswise(-forward.y,forward.x,0);
        const V root=top+up*(.24-.48*age)+forward*.065;
        const double launch=1.47-(broadCrown?1.:1.15)*age+.212*vary()-(dry?.45:0.)-exposure*forward.x;
        const double curve=.62+(broadCrown?1.19:1.37)*std::sin(1.93*age)+.19*vary()+sag-(dry?.56:0.);
        const double reach=spread*(4.21+.73*vary())*(k<3?.71+.08*k:dry?.62:1.);
        const double twist=1.04*vary(), drift=.66*vary();
        const double width=(k<3?.39:dry?.51:broadCrown?.648:.801)+.095*vary();
        const double bright=tone*(.88+.19*sample());
        const RGB hue=broadCrown?(dry?0x886732:k<5?0x89964c:k<13?0x667a42:k<20?0x506b43:0x4a5b38):
                      dry?0x997947:k<4?0x9aad59:k<11?0x718d46:k<16?0x517445:0x66743c;
        // Integrate the tangent of the drooping spine. Arc length stays
        // approximately constant even when a leaflet curls back on itself.
        auto spine=[&](double t){
            const double theta=launch-curve*t;
            return root+(forward*(std::sin(launch)-std::sin(theta))
                         +up*(std::cos(theta)-std::cos(launch)))*(reach/curve)
                       +(crosswise*drift+V(breeze,-.08,0))*(t*t);
        };
        auto compliance=[](double t){return int(177.*t*t);};
        auto stemEdge=[&](double t,int s){
            const V p=spine(t);
            const V tangent=spine(t+.01)-spine(t-.01);
            const V n=tangent.cross(crosswise).unit();
            const RGB c=t<.24?0x978340:tint(hue,1.11);
            return Vertex{p+crosswise*(s*(.06-.052*t)),n,flex(c,compliance(t))};
        };
        for(int n=0;n<12;++n){
            const double t=n/12.,q=(n+1)/12.;
            const auto a0=stemEdge(t,-1),a1=stemEdge(q,-1),b0=stemEdge(t,1),b1=stemEdge(q,1);
            leaves.data.insert(leaves.data.end(),{a0,a1,b1,a0,b1,b0});
        }
        // Alternate a curved cluster of pinnae with a narrow split blade.
        // Broad shoulders hold their coverage in motion while the tips droop
        // under gravity. Both use the same opaque, two-sided foliage batch.
        const int count=int((dry?20.:k<3?25.:broadCrown?42.:31.)+2.*vary());
        const double dt=.822/count;
        for(int s:{-1,1}){
            const double start=.132+.024*sample();
            const double shoulder=.16*sample();
            const double ripple=2.*pi*sample();
            // Pinnae clump in uneven groups. A storm tear usually removes
            // several adjacent tips on one side, leaving the midrib intact.
            const int torn=weather.next()<(dry?.84:.25)?int(count*(.27+.55*weather.next())):-8;
            const double kink=weather.signedUnit()*.117;
            for(int n=0;n<count;++n){
                const double t=start+(n+.08*vary())*dt;
                const double f=(n+.5)/count;
                const double theta=launch-curve*t;
                const V tangent=forward*std::cos(theta)+up*std::sin(theta);
                const V face=forward*(-std::sin(theta))+up*std::cos(theta);
                const double group=std::sin(23.*f+ripple)+.39*std::sin(44.*f-ripple);
                const double roll=twist*t*t+.14*group+.063*vary();
                const V lateral=(crosswise*std::cos(roll)+face*std::sin(roll))*s;
                const double envelope=.116+.884*std::sin(pi*(.103+.89*f));
                const double w=width*envelope*(1.+.092*group+.098*vary());
                const double curl=.21+.38*age+.074*vary()+shoulder+(dry?.38:0.);
                const double sweep=.31+.55*f+.04*vary()+kink*group+(k<3?.38:0.);
                const bool split=(n%2 || sample()<(dry?.32:.048));
                const double next=t+dt*((broadCrown?(split?.811:1.014):(split?1.09:1.46))+.096*vary());
                const V p=spine(t),q=spine(next);
                const V chord=q-p;
                const V span=(lateral+tangent*sweep)*w;
                const V bow=up*(curl*w);
                const bool broken=sample()<(dry?.27:.038);
                const bool frayed=std::abs(n-torn)<2;
                const double intact=broken?.38+.36*sample():frayed?.26+.44*weather.next():1.;
                const V blade=(span-bow)*intact;
                const V tip=p+chord*.5+blade;
                const RGB green=tint(hue,bright*(.86+.22*sample()));
                const RGB base=tint(green,.71+.22*f);
                const RGB tipColor=tint(green,1.+.22*sample());
                const int flexWeight=compliance(t);
                const RGB end=flex(frayed || (broken && age>.55)?0xb49256:tipColor,flexWeight+int(74*intact));
                auto normal=[&](V v){return (chord.cross(v)*s).unit();};
                auto triangle=[&](Vertex a0,Vertex a1,Vertex a2){
                    if(s>0)leaves.data.insert(leaves.data.end(),{a0,a1,a2});
                    else leaves.data.insert(leaves.data.end(),{a1,a0,a2});
                };
                const V mid=normal(blade);
                const RGB left=flex(base,flexWeight),right=flex(base,compliance(next));
                if(split){
                    triangle({p,mid,left},{q,mid,right},{tip,mid,end});
                    continue;
                }
                // Soft bend along the leaf, with tangent continuity across
                // the shoulder. Scale the bow on storm-shortened leaves.
                const V knee=blade*.55+mid*(curl*w*intact*(.22+.08*group)*mid.z);
                const V neck=normal(knee),point=normal(blade-knee);
                const Vertex a0{p,neck,left},a1{q,neck,right};
                const RGB shoulderColor=flex(green,flexWeight+int(24*intact));
                const Vertex b0{p+knee+chord*.159,mid,shoulderColor},b1{q+knee-chord*.159,mid,shoulderColor};
                triangle(a0,a1,b1);
                triangle(a0,b1,b0);
                if(!broken && !frayed && weather.next()<.33){
                    // A narrow V cut in the distal blade. Keep a shared
                    // shoulder so the split does not tear open in the wind.
                    const Vertex notch{p+knee+chord*.5,mid,shoulderColor};
                    triangle(b0,notch,{tip-chord*.14,point,end});
                    triangle(notch,b1,{tip+chord*.14-blade*.083,point,end});
                }else triangle(b0,b1,{tip,point,end});
            }
        }
    }
}
}

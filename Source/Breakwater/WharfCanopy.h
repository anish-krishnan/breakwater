#pragma once
#include "Street.h"
#include "WharfCraft.h"

namespace bw::wharf {
// Branch sprays use a dedicated masked material. Store two 12-bit UV
// coordinates in the otherwise unused irradiance field on this layer.
inline RGB packedUV(double u,double v){
    return (RGB(limit(u,0.,1.)*4095.+.5)<<12) | RGB(limit(v,0.,1.)*4095.+.5);
}
inline void streetTrees(Mesh& stems,Mesh& leaves,Mesh& fronds,Mesh& rims){
    const V up(0,0,1);
    int palmIndex=0;
    for(const auto& tree:wharfTrees){
        const V origin(tree.x,tree.y,.14);
        const auto kind=tree.family;
        if(kind==WharfTree::Palm){
            const int variant=52+3*palmIndex++;
            const auto start=stems.data.size(),first=fronds.data.size();
            coconut(stems,fronds,tree.x,tree.y,variant,true);
            double crown=0.;
            for(size_t j=first;j<fronds.data.size();j++)crown=std::max(crown,double(fronds.data[j].pos.z));
            auto height=[&](V& p){p.z+=float((tree.height-crown)*limit((p.z-.4)/(crown-4.),0.,1.));};
            for(size_t j=start;j<stems.data.size();j++)height(stems.data[j].pos);
            for(size_t j=first;j<fronds.data.size();j++)height(fronds.data[j].pos);
            continue;
        }
        flora::Random rng(tree.inventory);
        const double scale=tree.height/6.,breadth=std::sqrt(scale);
        const int tile=kind==WharfTree::Plane?0:kind==WharfTree::Ficus?1:kind==WharfTree::Boxwood?2:3;
        constexpr RGB hues[]={0xa6b368,0x748c4e,0x8d9b63,0x628152};
        const double warm=.81+.26*rng.next();
        const double widthFactor=(tile==0?1.17:tile==1?1.09:.99)*(.92+.17*rng.next());
        const RGB barkColor=kind==WharfTree::Plane?0x796f60:0x5b5146;
        // Pruned forks and branch collars. The trunk flares into a
        // cast-iron square tree grate at grade.
        const double bore=std::max(.182,.205*breadth*(tile==0?.86:1.13));
        const V seat=origin+up*.009;
        rims.box(origin,.998,.998,.009,0x291f18);
        constexpr RGB iron=0x78434039,worn=0x825c564b;
        for(int sign:{-1,1}){
            rims.box(origin+V(.51*sign,0,.011),.047,1.07,.022,worn);
            rims.box(origin+V(0,.51*sign,.011),.986,.047,.022,worn);
        }
        // Two split castings with radial slots. The square perimeter and
        // round clearance for root growth follow the actual trunk diameter.
        const int n=32;
        for(int k=0;k<n;k++){
            auto p=[&](double i,double fraction,double z){
                V dir=craft::radial((k+i)*2*pi/n);
                double edge=.491/std::max(std::abs(dir.x),std::abs(dir.y));
                return seat+dir*(bore+(edge-bore)*fraction)+up*z;
            };
            for(double t:{0.,.51,.92}){
                const double w=t<.1?.12:t<.8?.054:.08;
                craft::patch(rims,p(0,t,.009),p(0,t+w,.009),p(1,t+w,.009),p(1,t,.009),worn);
            }
            const double f=k%4?.29:.17;
            craft::patch(rims,p(f,.09,.006),p(f,.96,.006),p(1-f,.96,.006),p(1-f,.09,.006),iron);
            craft::patch(rims,p(f,.09,-.005),p(f,.96,-.005),p(f,.96,.006),p(f,.09,.006),0x2c2823);
            if(k%8==4)craft::nut(rims,p(.5,.96,.009),up,.012,0x6c787568);
        }
        auto limb=[&](V a,V b,double w,double h,int n){
            V dir=(b-a).unit(),right=dir.cross(std::abs(dir.z)<.95?up:V(1,0,0)).unit();
            V other=dir.cross(right);
            auto axis=[&](int i){return right*std::cos(2.*pi*i/n)+other*std::sin(2.*pi*i/n);};
            // Cylindrical bark coordinates meet at an explicit seam. Box
            // projection at individual normals used to stretch the scan across
            // half a trunk. Stems never consume a baked irradiance layer.
            auto uv=[&](int j,double z){
                unsigned u=unsigned(32767.*j/n+.5);
                unsigned v=unsigned(limit(8.-z/1.27,0.,8.)*8191.+.5);
                return 0x80000000u|(u<<16)|v;
            };
            for(int j=0;j<n;j++){
                const V x=axis(j),y=axis(j+1);
                // Roots are darker where rain and silt sit in the grate.
                const RGB col=flora::tint(barkColor,.76+.34*rng.next());
                const RGB foot=flora::tint(col,limit(.55+a.z*.64,.5,1.));
                const Vertex a0{a+x*w,x,foot,uv(j,a.z)},a1{a+y*w,y,foot,uv(j+1,a.z)},
                             b0{b+x*h,x,col,uv(j,b.z)},b1{b+y*h,y,col,uv(j+1,b.z)};
                stems.data.insert(stems.data.end(),{a0,a1,b1,a0,b1,b0});
            }
        };
        const double thick=.105*breadth*(tile==0?.85:1.13);
        const V mid=origin+V(.057*rng.signedUnit(),.047*rng.signedUnit(),.34);
        const V knee=origin+V(.095*rng.signedUnit(),.083*rng.signedUnit(),1.12);
        const V split=origin+V(.23*rng.signedUnit(),.15*rng.signedUnit(),1.83+.49*rng.next());
        limb(origin-up*.04,mid,thick*1.65,thick*1.06,9);
        limb(mid-up*.025,knee,thick*1.09,thick*.92,9);
        limb(knee-up*.035,split+up*.032,thick*.94,thick*.82,9);
        limb(split-up*.11,split+up*.39,thick*.85,thick*.35,8);
        // Each bent pair of sprays carries a custom outward normal. This
        // avoids dark, flat diagonals as the camera circles a rounded crown.
        const V heart=origin+V(.25*rng.signedUnit(),.18*rng.signedUnit(),tree.height*.688);
        // Keep the two plane trees below the projecting marquee at 145
        // Jefferson clear of its low braces and blade. Preserve the planted
        // position, height and street-facing spread. Shorten the outer
        // shoots gradually on the glass side, leaving a rounded crown.
        const bool besideTruss=tree.inventory==134951 || tree.inventory==134952;
        auto pruned=[&](V p){
            if(besideTruss && p.y>origin.y){
                const double d=p.y-origin.y;
                p.y=origin.y+1.15*std::tanh(d/1.15);
            }
            if(tree.inventory==134951 && p.x<origin.x)
                p.x=origin.x-1.39*std::tanh((origin.x-p.x)/1.39);
            return p;
        };
        auto spray=[&](V base,V tip,double roll){
            const V d=(tip-base).unit();
            const V a=d.cross(std::abs(d.z)<.95?up:V(1,0,0)).unit();
            V right=(a*std::cos(roll)+d.cross(a)*std::sin(roll))*breadth*(.47+.38*rng.next());
            const V center=tip+(tip-base)*.15;
            const V rib=(base+center)*.5+up*(.119+.09*rng.signedUnit());
            const double exposure=.79+.41*rng.next();
            auto vertex=[&](V p,double x,double y){
                const V normal=(p-heart+up*.65).unit();
                p=pruned(p);
                const double factor=warm*exposure*limit(.86+.22*(p.z-heart.z)/scale,.54,1.17);
                RGB c=flora::tint(hues[tile],factor);
                return Vertex{p,normal,flora::flex(c,int((1.-y)*154.+18.)),packedUV(((tile&1)+x)*.5,((tile>>1)+y)*.5)};
            };
            Vertex a0=vertex(base-right*.8,0,1),a1=vertex(base+right*.8,1,1);
            Vertex b0=vertex(rib-right,0,.5),b1=vertex(rib+right,1,.5);
            Vertex c0=vertex(center-right,0,0),c1=vertex(center+right,1,0);
            leaves.data.insert(leaves.data.end(),{a0,a1,b1,a0,b1,b0,b0,b1,c1,b0,c1,c0});
        };
        const double phase=2.*pi*rng.next();
        for(int i=0;i<8;i++){
            double a=phase+2.39996*i,f=i/7.;
            const V outward(std::cos(a),std::sin(a),0),cross(-outward.y,outward.x,0);
            V elbow=split+outward*(.36+.37*rng.next())+up*(.6*scale+.30*i*scale);
            V start=split+up*(.044*i-.083)-outward*.014;
            V fork=start+(elbow-start)*.47+cross*(.126*rng.signedUnit())+outward*.073;
            limb(pruned(start),pruned(fork),thick*(.43+.24*rng.next()),.043,5);
            limb(pruned(fork-(elbow-fork).unit()*.021),pruned(elbow),.046,.029,5);
            for(int k=-1;k<=1;k++){
                const V ray=outward*((1.39-.64*f)*widthFactor+.24*rng.signedUnit())+cross*(.68*k);
                const V end=heart+ray*breadth+up*scale*((f-.5)*1.94+.41*rng.signedUnit());
                V twig=elbow+(end-elbow)*.47+cross*(.103*rng.signedUnit());
                limb(pruned(elbow),pruned(twig),.032,.014,4);
                for(int j=0;j<3;j++){
                    const V tip=end+(ray*(.39*rng.signedUnit())+cross*(.62*rng.signedUnit())
                       +up*(.42+.61*rng.signedUnit()))*breadth;
                    spray(elbow+(twig-elbow)*(.46+.54*rng.next()),tip,pi*(j*.333+.37*rng.next()));
                }
            }
        }
    }
}
}

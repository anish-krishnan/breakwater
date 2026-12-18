#pragma once
#include "Expression.h"
#include <array>

namespace bw::face {
// Fit a pair of corneal caps and surrounding lid folds to an intact scan.
// Bind once to the anterior surface. Gaze moves over the caps while the
// upper and lower margins meet over them, without stretching the iris.
struct Eyes {
    static constexpr int columns=25,rows=19,count=columns*rows*2;
    struct Anchor {float depth=0; V normal;};
    struct Strip {Anchor anchor[5]; double y,z,dx,upper,lower;};
    struct Sample {V position,normal,color;double u,v,wet;};
    Strip strips[2*columns];
    int identity=0;

    // All distances in this section are millimetres. Sample a small set of
    // horizontal coordinates in the actual head instead of assuming a sphere.
    bool fit(int id,const std::vector<V>& points,const std::vector<int>& tris){
        identity=id;
        const auto& f=cast[id];
        constexpr double tilt[]={.082,.018,.035,.079,.04,.10,.02,.060,.022,.05};
        constexpr double width[]={14.3,13.7,14.1,14.7,13.5,14.6,14.,15.1,13.5,14.};
        for(int i=0;i<columns*2;i++){
            auto& s=strips[i];
            const double side=i<columns?-1.:1.;
            const double t=2.*(i%columns)/(columns-1)-1.;
            s.dx=t*width[id];
            s.y=(side<0?f.left:f.right)+s.dx;
            s.z=(side<0?f.zLeft:f.zRight)+s.dx*side*tilt[id];
            const double arch=std::pow(1.-t*t,.83);
            s.upper=f.opening*arch*(.816-.136*t*side)+.06;
            s.lower=-f.opening*arch*(.687+.12*t*side)-.06;
        }
        for(size_t i=0;i<tris.size();i+=3){
            const V a=points[tris[i]]*1000.,b=points[tris[i+1]]*1000.,c=points[tris[i+2]]*1000.;
            if(std::max({a.x,b.x,c.x})<45 || std::max({a.z,b.z,c.z})<f.zLeft-14 ||
               std::min({a.z,b.z,c.z})>f.zLeft+14)continue;
            const V p=b-a,q=c-a;
            const double det=p.y*q.z-p.z*q.y;
            if(std::abs(det)<1.e-6)continue;
            const auto normal=p.cross(q).unit()*(det<0?-1.:1.);
            for(auto& s:strips){
                if(s.y<std::min({a.y,b.y,c.y}) || s.y>std::max({a.y,b.y,c.y}))continue;
                for(int k=0;k<5;k++){
                    const double y=s.y-a.y,z=s.z+5.*(k-2)-a.z;
                    const double u=(y*q.z-z*q.y)/det,v=(z*p.y-y*p.z)/det;
                    if(u<0. || v<0. || u+v>1.)continue;
                    const double x=a.x+p.x*u+q.x*v;
                    if(x>s.anchor[k].depth)s.anchor[k]={float(x),normal};
                }
            }
        }
        for(auto& s:strips)for(auto& a:s.anchor)if(a.depth<45.f)return false;
        return true;
    }
    static std::vector<int> indices(){
        std::vector<int> out;
        out.reserve(12*(columns-1)*(rows-1));
        for(int col=0;col<2*columns;col++){
            if(col%columns==columns-1)continue;
            for(int r=0;r<rows-1;r++){
                const int i=col*rows+r;
                out.insert(out.end(),{i,i+1,i+rows,i+rows,i+1,i+rows+1});
            }
        }
        return out;
    }
    template<class Emit>
    void pose(const Motion& action,Emit emit)const{
        // Linear reflectance matched to the lid and temple regions in each
        // colour atlas. Darker edges define the lash roots and tear duct.
        const V skin[]={{.61,.418,.33},{.104,.055,.054},{.52,.237,.165},
                        {.595,.250,.16},{.367,.164,.117},{.723,.458,.351},
                        {.41,.21,.13},{.092,.034,.022},{.72,.37,.269},{.373,.177,.116}};
        const V temple[]={{.673,.478,.389},{.089,.042,.042},{.486,.207,.131},
                          {.624,.258,.159},{.226,.091,.058},{.456,.236,.162},
                          {.41,.21,.13},{.101,.034,.020},{.646,.295,.201},{.389,.191,.117}};
        const V cheek[]={{.618,.416,.334},{.156,.095,.093},{.58,.286,.223},
                         {.69,.306,.198},{.418,.183,.139},{.657,.363,.273},
                         {.41,.21,.13},{.077,.032,.023},{.735,.411,.329},{.484,.244,.183}};
        const V tint[]={{.72,.71,.73},{.54,.50,.50},{.72,.63,.54},
                        {.8,.68,.61},{.60,.59,.62},{.73,.78,.79},
                        {.57,.53,.51},{.353,.306,.287},{.627,.549,.496},{.686,.723,.73}};
        // Relax the upper lid on the wider street scans. Let it lift
        // with the brow when the subject notices a sudden approach.
        const bool deep=identity==4 || identity==5 || identity==7;
        const double rest=identity==4?.91:identity==5?1.18:identity==7?.83:0.;
        const double aperture=action.streetLight?rest*(1.-.65*limit(action.brow,0.,1.)):0.;
        const double irisScale=action.streetLight && deep?.938:1.;
        for(int col=0;col<columns*2;col++){
            const auto& s=strips[col];
            const double side=col<columns?-1.:1.;
            const double t=2.*(col%columns)/(columns-1)-1.;
            const double width=1.-t*t;
            const double meet=.55*s.lower;
            // A lifted cheek pulls up the lower lash line. Follow the iris
            // more closely at the upper lid, returning to a fixed blink seam.
            const double free=width*(1.-action.blink);
            const double outer=1.+.23*t*side+.047*side;
            const double bottom=s.lower+(meet-.018-s.lower)*action.blink
                +free*(.15*action.elevation+.43*action.smile+.11*aperture);
            const double top=s.upper+(meet+.018-s.upper)*action.blink
                +free*(.54*action.elevation-.16*action.smile-aperture*outer);
            const double socket=.72+.28*width;
            const auto under=cheek[identity]*(1.-(identity==5?.55:.17)*std::max(0.,t*side));
            const auto above=temple[identity]*(1.-(identity==5?.43:.11)*std::max(0.,t*side));
            const auto lid=skin[identity]*socket;
            const double gaze=1.85*action.glance-action.vergence*side;
            auto point=[&](int r,double z,double lift,V color,double wet){
                const double k=limit(z/5.+2.,0.,4.);
                const int lo=std::min(3,int(k));
                const auto& a=s.anchor[lo];
                const auto& b=s.anchor[lo+1];
                const double f=k-lo;
                const double base=a.depth+(b.depth-a.depth)*f;
                const double x=s.dx-gaze;
                const double edge=life::smooth(width*4.);
                const double dome=.45+width*(1.46-.014*z*z);
                double raised=dome+lift;
                // Tuck the patch just under the scan at its edge. Approach
                // with shallow slopes to avoid a hard rim in profile.
                if(r==0 || r==18)raised=-.39;
                if(r==1 || r==17)raised=.42;
                raised=raised*edge-(1.-edge)*.28;
                const auto n=a.normal*(1.-f)+b.normal*f;
                // The corneal normal follows gaze. Lid edges have a separate
                // rolling normal and remain in the same place during saccades.
                const double vertical=z-action.elevation;
                const V optic=V(1.,x*.068,(vertical-.6)*.079).unit();
                const V fold=V(1.,t*.19,r<5?-.26:.34);
                const double roll=(r<=1 || r>=17)?.14:.74;
                const V normal=(n*.60+optic*(.88*wet)+fold*(roll*(1.-wet))).unit();
                emit(col*rows+r,Sample{{(base+raised)*.001,s.y*.001,(s.z+z)*.001},
                    normal,color,limit(.5+irisScale*x/40.,.02,.98),
                    limit(.5-irisScale*vertical/20.,.02,.98),wet});
            };
            // Retain warm, reflected light inside the iris. The exposed
            // white falls into shadow sooner at the deep corners and
            // under the upper lid, especially on a downward look.
            auto grade=tint[identity];
            if(action.streetLight){
                const double sclera=life::smooth((std::abs(s.dx-gaze)-3.7)/2.62);
                const double shadow=.083+(deep?.297:.113)*sclera+
                    .062*std::max(0.,-action.elevation/2.76);
                grade=grade*(1.-shadow);
                const double green=(identity==3 || identity==5 || identity==9)?.094:.021;
                grade=grade+V(.011,green,green*.74)*(1.-sclera);
            }
            const double d=.61+.39*width;
            point(0,bottom-4.3*d,0.,under,0);
            point(1,bottom-2.9*d,0.,under*.94,0);
            point(2,bottom-1.32*d,.11,under*.83,0);
            point(3,bottom-.62*d,.43,lid*.45,0);
            point(4,bottom-.19*d,.31,lid*.84+V(.043,.019,.012),0);
            for(int r=5;r<=13;r++){
                const double h=(r-5)*.125,z=bottom+(top-bottom)*h;
                const double shade=(1.04-.76*life::smooth((h-.47)/.53))*
                    (.36+.64*life::smooth(width*1.72))*(1.-.7*action.blink);
                auto color=grade*shade;
                if(side*t<-.74)color=color+V(.08,.013,.008)*life::smooth((-side*t-.74)/.26);
                point(r,z,0.,color,1.);
            }
            const double makeup=(identity==0 || identity==3 || identity==5)?.055:.115;
            point(14,top+.17*d,.49,lid*makeup,0);
            point(15,top+.9*d,.58,lid*(makeup+.065),0);
            // The upper lid unrolls into the opening during a blink, keeping
            // the orbital crease anchored near the brow.
            point(16,top+1.88*d+action.blink*width*2.3,.25,lid*(.79+.075*aperture),0);
            point(17,s.upper+3.25*d,0.,above*(.75-.088*aperture),0);
            point(18,s.upper+4.55*d,0.,above,0);
        }
    }
};
}

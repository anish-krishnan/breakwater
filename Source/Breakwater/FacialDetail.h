#pragma once
#include "Eyelids.h"

namespace bw::face {
// Reuse the eye section's dry vertex-colour path. The narrow oral opening
// rides on the measured lip seam, with the lower border following the jaw.
// The original textured lips stay visible around it, even at rest.
struct FacialDetail {
    static constexpr int columns=41,rows=7,lashCount=2*(Eyes::columns-4);
    static constexpr int mouth=Eyes::count,count=mouth+columns*rows+lashCount*5;
    struct Anchor { V point; Shape shape; };
    std::array<Anchor,columns> seam{};
    int identity=0;
    bool fit(int id,const std::vector<V>& points,const std::vector<int>& tris){
        identity=id;
        const auto& f=cast[id];
        constexpr double width[]={20.,22.,22.,22.5,20.,19.5,22.,26.,23.,18.};
        for(int i=0;i<columns;i++){
            const double t=2.*i/(columns-1)-1.;
            const double y=t*width[id];
            const double curve=id==3?.3-.40*std::cos(y*.36)-.0021*y*y:
                              id==7?1.68*t*t:id==9?.95*t*t:-.65*t*t;
            seam[i].point={0.,.001*(f.mouthY+y),.001*(f.mouthZ+curve)};
        }
        for(size_t k=0;k<tris.size();k+=3){
            const auto a=points[tris[k]],b=points[tris[k+1]],c=points[tris[k+2]];
            if(std::max({a.x,b.x,c.x})<.043 || std::min({a.z,b.z,c.z})>.001*f.mouthZ+.002 ||
               std::max({a.z,b.z,c.z})<.001*f.mouthZ-.002)continue;
            const V p=b-a,q=c-a;
            const double det=p.y*q.z-p.z*q.y;
            if(std::abs(det)<1.e-12)continue;
            for(auto& v:seam){
                const V d=v.point-a;
                const double u=(d.y*q.z-d.z*q.y)/det,w=(p.y*d.z-p.z*d.y)/det;
                if(u<0. || w<0. || u+w>1.)continue;
                v.point.x=std::max(v.point.x,float(a.x+p.x*u+q.x*w));
            }
        }
        for(auto& v:seam){
            if(v.point.x<.043f)return false;
            v.shape=bind(v.point,id);
        }
        return true;
    }
    static std::vector<int> indices(){
        auto out=Eyes::indices();
        for(int col=0;col<columns-1;col++)for(int j=0;j<rows-1;j++){
            const int i=mouth+col*rows+j;
            out.insert(out.end(),{i,i+1,i+rows,i+rows,i+1,i+rows+1});
        }
        for(int j=0;j<lashCount;j++){
            const int i=mouth+columns*rows+j*5;
            out.insert(out.end(),{i,i+2,i+1,i+1,i+2,i+3,i+2,i+4,i+3});
        }
        return out;
    }
    template<class Emit>
    void pose(const Eyes& eyes,const Motion& action,Emit emit)const{
        eyes.pose(action,[&](int index,Eyes::Sample s){
            const int column=index/Eyes::rows;
            const int local=column%Eyes::columns;
            const double side=column<Eyes::columns?-1.:1.;
            const double t=side*(2.*local/(Eyes::columns-1)-1.);
            if(index%Eyes::rows==4){
                // Wet lower lid margin. Sample the sclera side of the atlas.
                s.wet=.29*(1.-t*t)*(1.-action.blink);
                s.v=.94;
            }
            emit(index,s);
            if(index%Eyes::rows!=15 || local<2 || local>=Eyes::columns-2)return;
            const int j=(column/Eyes::columns)*(Eyes::columns-4)+local-2;
            const double span=(.52+.48*life::smooth((t+.8)/1.1))*(1.-.48*t*t);
            const double length=.0052*span*(.79+.19*std::sin(j*4.7));
            const double rise=.38-.84*action.blink+.11*t;
            const V direction=V(.75,side*(.32+.26*t),rise).unit();
            const V across=V(-.23*side,1.,.08*side).unit()*(.00044*span);
            const V root=s.position+V(-.00016,0.,-.00029);
            const V middle=root+direction*(.48*length);
            const V tip=root+direction*length+V(0.,side*.00042,.00089*span);
            const V p[]={root-across,root+across,middle-across*.54,middle+across*.54,tip};
            for(int k=0;k<5;k++)emit(mouth+columns*rows+j*5+k,
                Eyes::Sample{p[k],s.normal,{.024,.014,.012},.1,.1,0.});
        });
        Motion smile=action;
        smile.jaw=0.;
        for(int i=0;i<columns;i++){
            const double t=2.*i/(columns-1)-1.;
            const double arch=1.-t*t;
            const auto& a=seam[i];
            const auto lip=a.point+a.shape.offset(smile);
            const double open=action.jaw*arch;
            const double height=.00009+.0051*open;
            const double depth=-.00055+.00125*life::smooth(open/.23);
            const double enamel=life::smooth((open-.30)/.47)*(.84+.16*std::sin(i*1.02)*std::sin(i*1.02));
            const V shade(.043,.009,.012);
            const V teeth=shade+V(.39,.319,.249)*enamel;
            const V color[]={shade,V(.071,.015,.017),V(.023,.005,.009),shade,teeth,teeth*.72,shade};
            constexpr double level[]={0.,.13,.33,.51,.58,.89,1.};
            const auto tangent=seam[std::min(i+1,columns-1)].point-seam[std::max(i-1,0)].point;
            const auto normal=V(tangent.y,-tangent.x,0.).unit();
            for(int j=0;j<rows;j++){
                const double h=level[j];
                const auto p=lip+V(depth-.00081*open*(1.-h),0.,height*(h-.82));
                emit(mouth+i*rows+j,Eyes::Sample{p,normal,color[j],.1,.1,0.});
            }
        }
    }
};
}

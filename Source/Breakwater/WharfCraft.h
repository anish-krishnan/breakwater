#pragma once
#include "Street.h"
#include <initializer_list>

// Workshop geometry in metres. Keep the normals continuous around a curved
// casting, split them along a return, and never collapse a quad at a pole.
namespace bw::craft {
inline double dot(V a,V b){return double(a.x)*b.x+double(a.y)*b.y+double(a.z)*b.z;}
inline V normal(V a){return a*(1./std::sqrt(std::max(1.e-22,dot(a,a))));}
inline V radial(double t){return {std::cos(t),std::sin(t),0};}
inline V perpendicular(V n){return normal((std::abs(n.z)<.9?V(0,0,1):V(0,1,0)).cross(n));}
inline void facet(Mesh& mesh,V a,V b,V c,RGB tone){
    const V n=normal((b-a).cross(c-a));
    for(V p:{a,b,c})mesh.data.push_back({p,n,tone});
}
inline void patch(Mesh& mesh,V a,V b,V c,V d,RGB tone){
    facet(mesh,a,b,c,tone);facet(mesh,a,c,d,tone);
}
// Each knot specifies the finish of the next strip. Walk up the outside
// and back down the bore. A zero-radius knot closes the end.
struct Knot {double h,r;RGB finish=0;};
inline void turn(Mesh& mesh,V origin,V axis,int count,std::initializer_list<Knot> path,bool faceted=false){
    const V up=normal(axis),u=perpendicular(up),v=up.cross(u);
    auto ring=[&](int k){double t=k*(2*pi/count);return u*std::cos(t)+v*std::sin(t);};
    auto slope=[](const Knot& a,const Knot& b){return normal({b.h-a.h,a.r-b.r});};
    auto blend=[](V a,V b){return dot(a,b)>.48?normal(a+b):a;};
    const Knot* first=path.begin(),*last=path.end()-1;
    for(auto it=first;it!=last;++it){
        const Knot a=*it,b=*(it+1);
        const V n=slope(a,b);
        const V lo=it==first?n:blend(n,slope(*(it-1),a));
        const V hi=it+1==last?n:blend(n,slope(b,*(it+2)));
        auto vertex=[&](Knot k,V dir,V tangent,V g)->Vertex{
            const V side=k.r?normal(tangent*g.x+up*g.y):up*(g.y<0?-1.:1.);
            return {origin+up*k.h+dir*k.r,side,a.finish};
        };
        V p=ring(0);
        for(int j=1;j<=count;j++){
            V q=ring(j%count),s=faceted?normal(p+q):p,t=faceted?s:q;
            auto A=vertex(a,p,s,lo),B=vertex(a,q,t,lo),C=vertex(b,q,t,hi),D=vertex(b,p,s,hi);
            if(a.r)mesh.data.insert(mesh.data.end(),{A,B,C});
            if(b.r)mesh.data.insert(mesh.data.end(),{A,C,D});
            p=q;
        }
    }
}
inline void rod(Mesh& m,V a,V b,double r,RGB color,int sides=8){
    double len=std::sqrt(dot(b-a,b-a));
    turn(m,a,b-a,sides,{{0,0,color},{0,r,color},{len,r,color},{len,0}});
}
// Transport a circular cross section along a bent wire. Reproject the
// previous normal at each step so the tube won't flip on vertical spans.
template<class Curve>
inline void wire(Mesh& m,Curve path,double r,RGB color,int steps=12,int sides=6,V guide={}){
    std::vector<Vertex> old(sides),next(sides);
    for(int i=0;i<=steps;i++){
        const double t=i/double(steps);
        const V center=path(t),dir=normal(path(t+.0005)-path(t-.0005));
        if(dot(guide,guide)<.01 || std::abs(dot(guide,dir))>.999)guide=perpendicular(dir);
        const V v=normal(dir.cross(guide));guide=v.cross(dir);
        for(int j=0;j<sides;j++){
            const double a=j*(2*pi/sides);
            V n=guide*std::cos(a)+v*std::sin(a);
            next[j]={center+n*r,n,color};
        }
        if(i)for(int j=0;j<sides;j++){
            int k=(j+1)%sides;
            m.data.insert(m.data.end(),{old[j],old[k],next[k],old[j],next[k],next[j]});
        }
        old.swap(next);
    }
}
inline void hoop(Mesh& m,V c,V u,V v,double r,RGB finish,int steps=16,int sides=6){
    wire(m,[&](double t){return c+u*std::cos(t*2*pi)+v*std::sin(t*2*pi);},r,finish,steps,sides,normal(u.cross(v)));
}
inline V bezier(V a,V b,V c,V d,double t){
    const double q=1.-t;
    return a*(q*q*q)+b*(3*q*q*t)+c*(3*q*t*t)+d*(t*t*t);
}
inline void bend(Mesh& m,V a,V b,V c,V d,double r,RGB color,int steps=10,int sides=6){
    wire(m,[&](double t){return bezier(a,b,c,d,t);},r,color,steps,sides);
}
inline void nut(Mesh& m,V base,V axis,double radius,RGB color,int sides=6){
    turn(m,base,axis,sides,{{0,radius,color},{.56*radius,radius,color},{.73*radius,radius*.8,color},{.73*radius,0}},true);
}
// Pressed housings and trays. Widths describe the envelope. Each strip
// can curl back into the recess by using a positive inset and reducing h.
struct Fold {double h,inset;RGB finish=0;};
inline void shell(Mesh& m,V origin,V x,V y,double w,double depth,double radius,
                  std::initializer_list<Fold> folds,int arcs=4,bool floor=true,bool cap=true){
    const V z=normal(x.cross(y));
    const int count=4*(arcs+1);
    auto point=[&](int j,Fold f){
        const int q=(j%count)/(arcs+1),s=j%(arcs+1);
        const double a=(q+s/double(arcs))*pi*.5;
        const double r=std::max(.0015,radius-f.inset);
        return origin+x*((q==0||q==3?1:-1)*(w*.5-f.inset-r)+std::cos(a)*r)
                     +y*((q<2?1:-1)*(depth*.5-f.inset-r)+std::sin(a)*r)+z*f.h;
    };
    for(auto it=folds.begin();it+1<folds.end();++it){
        const Fold a=*it,b=*(it+1);
        for(int j=0;j<count;++j){
            V p=point(j,a),q=point(j+1,a),r=point(j+1,b),s=point(j,b);
            patch(m,p,q,r,s,a.finish);
            if(floor && it==folds.begin())facet(m,origin+z*a.h,q,p,a.finish);
            if(cap && it+2==folds.end())facet(m,origin+z*b.h,s,r,b.finish);
        }
    }
}
}

#pragma once
#include "WharfVisitors.h"

// Only the articulated right hands touching the counter, phones and
// cups need discrete fingers. Their source scans have a single fused
// surface. Reuse those vertex slots and the original skin atlas. Keep
// the wrist in forearm space and the contact pads in object space.
namespace bw::visitors {
struct Grasp {
    struct Sample {
        V arm,object,armNormal,objectNormal,flex;
        float weight,light;
        int index;
        float flush=0.f,nail=0.f;
    };
    std::vector<Sample> points;
    int texel=-1;

    static V wrist(int scan){
        return {scan==3?.007:.015,scan==3?.190:.201,scan==7?.804:scan==3?.874:.881};
    }
    // Tuck the retained cuff triangles under the heel of the palm.
    // This also closes the cut at duplicated UV seam vertices.
    static V cuff(V p,int scan){
        const auto origin=wrist(scan);
        const auto d=p-origin;
        const double inset=1.-life::smooth(d.z/.047);
        return origin+V(d.x*(1.-.55*inset),d.y*(1.-.59*inset),
                        d.z+inset*(std::max(0.,-.008-d.z)+.008));
    }
    // Rebuild just this instance's index list. Keep triangles crossing
    // the wrist and all their UV seams. A fallback leaves the original
    // hand intact if a replacement scan lacks enough free vertices.
    template<class Read>
    bool fit(int id,int n,Read read,const int* triangles,int size,std::vector<int>& indices){
        if(id<0 || id>=count)return false;
        const auto& site=places[id];
        const bool server=site.activity==Activity::Serve;
        const bool cup=site.activity==Activity::Coffee;
        if(!server && !carries(site.activity))return false;
        const auto center=wrist(site.look);
        std::vector<uint8_t> remove(n),spare(n);
        double best=100.;
        for(int i=0;i<n;i++){
            auto [p,weight]=read(i);
            if(p.z>=center.z || weight<.97)continue;
            remove[i]=spare[i]=1;
            const auto d=p-(center+V(-.004,.022,-.043));
            const double dist=d.x*d.x+d.y*d.y+d.z*d.z;
            if(dist<best){best=dist;texel=i;}
        }
        indices.clear();
        indices.reserve(size+2100);
        for(int i=0;i<size;i+=3){
            int a=triangles[i],b=triangles[i+1],c=triangles[i+2];
            if(remove[a] && remove[b] && remove[c])continue;
            spare[a]=spare[b]=spare[c]=0;
            indices.insert(indices.end(),{a,b,c});
        }
        std::vector<int> slots;
        for(int i=0;i<n;i++)if(spare[i])slots.push_back(i);
        constexpr int palmSides=10,sides=7;
        constexpr int capacity=6*palmSides+5*(7*sides+1);
        if(int(slots.size())<capacity){indices.clear();return false;}
        points.reserve(capacity);
        auto point=[&](V a,V o,V an,V on,V flex,double mix,double light){
            const int index=slots[points.size()];
            points.push_back({a,o,an,on,flex,float(mix),float(light),index});
        };
        auto tri=[&](int a,int b,int c){
            indices.insert(indices.end(),{slots[a],slots[c],slots[b]});
        };
        auto bridge=[&](int width){
            const int start=int(points.size())-2*width;
            for(int i=0;i<width;i++){
                const int a=start+i,b=start+(i+1)%width;
                tri(a,b,b+width);tri(a,b+width,a+width);
            }
        };
        const double dz=cup?0.:-.023;
        // The palm is broad across the metacarpals, with a narrower
        // heel overlapping the cuff. Only the heel tracks wrist roll.
        struct Band {double t,width,depth,light;};
        const Band palm[]={{0.,.028,.020,.98},{.12,.035,.024,.98},
            {.39,.039,.024,.99},{.69,.042,.020,.97},{.91,.040,.016,.94},{1.,.033,.010,.87}};
        for(int i=0;i<6;i++){
            const auto b=palm[i];
            for(int j=0;j<palmSides;j++){
                const double theta=2.*pi*j/palmSides;
                const double u=std::cos(theta),v=std::sin(theta);
                // Feather the palm into the retained forearm. A slight arch
                // and higher index knuckle break up the line across the grip.
                const double arch=.0025*u+.003*(1.-u*u);
                const auto from=center+V(b.width*u,-b.depth*v,.041-.119*b.t-arch*b.t);
                const auto to=V(.012+arch,.049-b.depth*v,dz+b.width*u);
                const auto a=V(u*.62,-v,i==5?-.51:0.).unit();
                const auto o=V(i==5?.49:0.,-v,u*.56).unit();
                point(from,to,a,o,{},server?0.:b.t,b.light);
            }
            if(i)bridge(palmSides);
        }
        for(int j=1;j<palmSides-1;j++){
            tri(0,j+1,j);
            const int k=5*palmSides;
            tri(k,k+j,k+j+1);
        }
        // Anatomical length and girth taper from middle to little
        // finger. The thumb opposes the other fingers on the screen.
        constexpr double radius[]={.0091,.0095,.0088,.0077,.0109};
        constexpr double length[]={.069,.076,.071,.055,.062};
        for(int finger=0;finger<5;finger++){
            const bool thumb=finger==4;
            const double r=radius[finger],len=length[finger];
            constexpr double rows[]={.0275,.0075,-.0105,-.0275};
            const double row=thumb?0.:rows[finger];
            V joint[4];
            if(server){
                if(thumb){
                    joint[0]=center+V(.029,-.004,-.023);
                    joint[1]=center+V(.044,-.014,-.043);
                    joint[2]=center+V(.047,-.026,-.060);
                    joint[3]=center+V(.041,-.036,-.075);
                }else{
                    const V start=center+V(row,0.,-.061+.002*finger);
                    joint[0]=start;
                    // The relaxed little and ring fingers curl first.
                    joint[1]=start+V(row*.038,-.003-.001*finger,-.46*len);
                    joint[2]=start+V(row*.064,-.012-.003*finger,-.77*len);
                    joint[3]=start+V(row*.083,-.023-.0049*finger,-(.92-.058*finger)*len);
                }
            }else if(cup){
                const double z=row-.005;
                const double rad=.046+.096*z;
                for(int k=0;k<4;k++){
                    const double angle=thumb?-.63*k-.076:.131+(.567-.02*finger)*k*len/.07;
                    // Stagger the pads. The index climbs the taper and
                    // the little finger rests lower on the cardboard.
                    const double slope=finger==0?.0032:finger==1?.0007:finger==2?.0002:-.0012;
                    joint[k]={rad*std::sin(angle),rad*std::cos(angle),
                              thumb?.013+.009*k:z+slope*k-.001*k*(3-k)};
                }
            }else if(thumb){
                joint[0]={-.018,.053,-.021};
                joint[1]={-.022,.042,-.000};
                joint[2]={-.019,.025,.012};
                joint[3]={-.014,.006,.017};
            }else{
                const double z=dz+row;
                joint[0]={.008,.051,z};
                joint[1]={.016,.032,z+.002};
                joint[2]={.015,.032-.36*len,z+.004-.0012*finger};
                joint[3]={.012,.032-.73*len,z+.007-.0027*finger};
            }
            const int start=int(points.size());
            // Centres at the knuckles with shallow constrictions on
            // either side. The final ring rounds over into the pad.
            const V path[7]={joint[0],joint[0]*.27+joint[1]*.73,joint[1],
                joint[1]*.52+joint[2]*.48,joint[2],joint[2]*.31+joint[3]*.69,joint[3]};
            constexpr double width[]={1.18,1.012,1.,.907,.92,.835,.605};
            constexpr double light[]={.76,.91,1.,.85,.96,1.,.92};
            V along;
            const V flex=server?V(0,-.004,.003):thumb && !cup?V(0.,-.005,.005):V{};
            for(int k=0;k<7;k++){
                along=(path[std::min(6,k+1)]-path[std::max(0,k-1)]).unit();
                const V across=along.cross(server?V(1,0,0):V(0,0,1)).unit();
                const V up=along.cross(across).unit();
                for(int j=0;j<sides;j++){
                    const double t=j*2.*pi/sides;
                    const V axis=across*std::cos(t)+up*std::sin(t);
                    // A shallow, flatter nail bed on the back of the tip.
                    const V dorsal=server?V(0.,1.,0.):cup?V(path[k].x,path[k].y,0.).unit():V(thumb?-1.:1.,0.,0.);
                    const double nail=k<5?0.:life::smooth((axis.x*dorsal.x+axis.y*dorsal.y-.35)/.51);
                    const V p=path[k]+axis*(r*width[k]);
                    const V normal=(axis+along*(k==6?.83:k==5?.21:0.)+dorsal*(.74*nail)).unit();
                    const double tone=light[k]+.212*nail-(k==4?.071:0.);
                    point(p,p,normal,normal,flex*life::smooth(k/6.),server?0.:1.,tone);
                    // Colour at the knuckles and the free edge of each nail
                    // uses the same skin masks as the cheek and lip.
                    points.back().nail=float(nail);
                    points.back().flush=float((1.-nail)*(k==2 || k==4?.49:k>=5?.31:.13));
                }
                if(k)bridge(sides);
            }
            const V tip=path[6]+along*(r*.36);
            point(tip,tip,along,along,flex,server?0.:1.,.84);
            for(int j=0;j<sides;j++){
                tri(start+6*sides+j,start+6*sides+(j+1)%sides,start+7*sides);
                if(j>0 && j<sides-1)tri(start,start+j+1,start+j);
            }
        }
        return true;
    }

    template<class Emit>
    void pose(const Gesture& g,double time,int id,Emit emit)const{
        const double t=time+id*1.784;
        const double tap=g.serving?.54+.46*std::sin(t*2.71):
            g.reading*life::smooth(1.47*std::sin(t*2.87)-.42);
        for(const auto& v:points){
            const double w=v.weight;
            V p,n;
            if(w<1.){
                p=(g.lower.apply(v.arm+v.flex*tap)+g.elbow)*(1.-w);
                n=g.lower.apply(v.armNormal)*(1.-w);
            }
            if(w>0.){
                p=p+(g.item.apply(v.object+v.flex*tap)+g.prop)*w;
                n=n+g.item.apply(v.objectNormal)*w;
                if(w<1.)n=n.unit();
            }
            emit(v.index,p,n);
        }
    }
};
}

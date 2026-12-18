#pragma once
#include "Life.h"
#include "BindPose.h"
#include <unordered_map>

namespace bw::visitors {
// An authored place, activity and look stay together through reseeding,
// loading and window reflections. X/Y are metres from Jefferson at Taylor.
// The numbered partner, when present, shares the same conversation clock.
enum class Activity { Menu, Talk, Phone, Photo, Coffee, Stop, Look, Serve };
enum class Seat { None, Table, Quay };
struct Customer {
    double x,y,yaw;
    int look;
    Activity activity;
    int partner=-1;
    Seat seat=Seat::None;
    int customer=-1;
};
inline constexpr Customer places[]={
    // Crab counter, coffee kiosk and the first picnic table.
    {-5.39,-12.06,pi+.26,5,Activity::Menu},
    {-4.97,-19.24,pi+.57,7,Activity::Phone,2},
    {-4.96,-20.19,pi-.88,6,Activity::Coffee,1},
    {-10.58,-27.49,pi-.51,4,Activity::Talk,4},
    {-11.57,-27.73,turn-.35,9,Activity::Talk,3},
    {-10.12,-36.39,-1.07,2,Activity::Talk,6},
    {-9.97,-37.58,1.71,5,Activity::Talk,5},
    // Waiting by the curved bench, looking toward the fishing fleet.
    {-18.48,-27.79,-.91,1,Activity::Talk,8},
    {-17.46,-28.07,pi+.29,0,Activity::Talk,7},
    {-30.89,-29.55,pi+.24,5,Activity::Look,10},
    {-30.78,-30.47,pi-.49,8,Activity::Photo,9},
    // Boudin display. The passing hoodie belongs to a different track.
    {65.38,-10.46,-turn+.14,9,Activity::Menu,12},
    {66.42,-10.18,-turn-.69,1,Activity::Menu,11},
    // Behind the yellow strip, leaving the signed entrance clear.
    {29.12,-7.88,turn-.52,9,Activity::Stop,14},
    {30.33,-7.90,turn+.69,3,Activity::Stop,13},
    // On the Taylor apron looking toward Chowder Hut.
    {6.47,-31.60,-1.08,3,Activity::Coffee,16},
    {6.81,-32.60,1.69,5,Activity::Talk,15},
    // Marina rail, west of the main pedestrian crossing.
    {-84.51,-10.34,-turn+.31,8,Activity::Photo,18},
    {-83.33,-10.39,-turn-.49,1,Activity::Look,17},
    // Beach streetcar waiting area. Stay in front of the shelter bench.
    {111.67,111.58,-turn+.35,7,Activity::Phone,20},
    {112.96,111.65,-turn-.51,2,Activity::Stop,19},
    // Under the Taylor arcade with the central path open.
    {-8.46,74.59,pi-.62,5,Activity::Menu,22},
    {-8.53,75.74,pi+.83,3,Activity::Talk,21},
    // Camera pointed up toward the ship's wheel sign.
    {11.81,-12.53,2.46,8,Activity::Photo},
    // Beach at the Codmother and the west stretch of Jefferson.
    {-120.93,97.53,-turn+.62,4,Activity::Talk,25},
    {-119.79,97.48,-turn-.78,9,Activity::Talk,24},
    {-29.92,-6.03,.97,3,Activity::Coffee},
    // Two friends clear of the fleet-side benches.
    {-21.49,-32.42,.08,3,Activity::Talk,28},
    {-20.34,-32.72,pi-.38,2,Activity::Talk,27},
    // Feet point under the tabletops, between the pairs of steel legs.
    // These anchors occupy already blocked furniture, not walking lanes.
    {-16.65,-37.933,turn,2,Activity::Talk,30,Seat::Table},
    {-16.15,-36.367,-turn,9,Activity::Talk,29,Seat::Table},
    {-25.45,-41.373,turn,5,Activity::Talk,32,Seat::Table},
    {-24.95,-39.807,-turn,1,Activity::Talk,31,Seat::Table},
    {-29.86,-38.4,pi,8,Activity::Phone,-1,Seat::Quay},
    // Fish market staff inside the two closed stands. The final index
    // points to a customer across the counter, not a speaking partner.
    {-6.824,-12.91,0.,3,Activity::Serve,-1,Seat::None,0},
    {-6.824,-20.09,0.,8,Activity::Serve,-1,Seat::None,2}
};
inline constexpr int count=int(sizeof(places)/sizeof(places[0]));

inline bool carries(Activity a){return a==Activity::Coffee || a==Activity::Photo || a==Activity::Phone;}
// Keep every hand-bound vertex out of the rigid lower-body path,
// including the red long-sleeve scan when carrying a cup.
inline double fixedHeight(bool loose,bool holding){return loose || holding?.62:.89;}
struct Gesture {
    double yaw=0.,pitch=0.,tilt=0.,speaking=0.,smile=0.,reading=0.,contact=0.,incline=0.,turnBody=0.;
    life::Basis upper{},lower{},item{};
    V shoulder,elbow,prop;
    bool holding=false,serving=false;
    bool usesArm()const{return holding || serving;}
    int handset=0;

    void reach(double lift,double bend,double rotation,double twist=0.){
        upper=life::yaw(-.093)*life::pitch(lift);
        lower=life::yaw(rotation)*life::pitch(bend);
        if(twist!=0.)lower=lower*life::yaw(twist);
        const V joint(.014,.193,1.424),hinge(.014,.206,1.117);
        shoulder=joint-upper.apply(joint);
        elbow=upper.apply(hinge)+shoulder-lower.apply(hinge);
    }
    // The thumb starts open in the scans. Draw its distal pad toward
    // the near edge of the glass, respecting each scan's web height.
    // This runs only on right-hand vertices for phone activities.
    V pinch(V rest,V palmPoint)const{
        if(!handset || rest.z>.92f || rest.x<.016f || rest.y>.204f)return {};
        const double end=handset==7?.758:.824;
        const double pad=life::smooth((rest.x-.019)/.03)*life::smooth((.202-rest.y)/.017)*
                         life::smooth((rest.z-end+.028)/.024)*life::smooth((end+.073-rest.z)/.052);
        const double gap=-.006-item.inverse().apply(palmPoint-prop).x;
        const double reach=handset==7?.024:.051;
        return item.apply({limit(gap,0.,reach),handset==7?-.023:-.011,.004})*pad;
    }
};

// Analytic poses let a guest resume mid-action after a long camera cut.
// Partners share pauses but take turns speaking. Hands and props use
// the same wrist transform even at a reduced animation update rate.
inline Gesture moment(double time,int id,double interruption){
    Gesture g{};
    if(id<0 || id>=count)return g;
    const auto& site=places[id];
    const int pair=site.partner<0?id:std::min(id,site.partner);
    const double t=time+1.741*id;
    const double free=1.-life::smooth(interruption);
    const double check=life::smooth(.88+.94*std::sin(.53*t));
    if(site.partner>=0){
        const auto& other=places[site.partner];
        const double angle=std::remainder(std::atan2(other.y-site.y,other.x-site.x)-site.yaw,2.*pi);
        // Both halves of the pair agree on the irregular length and pause
        // of each turn. A listener occasionally nods near the end of a
        // phrase. A speaker glances away before picking up the next one.
        const double shared=time+1.783*pair;
        const double phase=shared*(.61+.044*(pair%5))+.48*std::sin(.65*shared)
                         +.32*std::sin(.27*shared);
        const double beat=(pair==id?1.:-1.)*std::sin(phase);
        const double listening=life::smooth((-beat-.18)/.52);
        const double nod=life::smooth(.47+.71*std::sin(1.63*t))*listening*
                         std::pow(std::max(0.,std::sin(t*(4.24+.19*(id%4)))),4.);
        g.speaking=life::smooth((beat-.14)/.42)*free;
        g.smile=(.15+.18*listening)*life::smooth(.64-.56*std::sin(1.26*t))*free;
        g.pitch=-.103*nod+.024*std::sin(t*3.2)*g.speaking;
        g.contact=(1.-life::smooth((.6-check)*2.1)*(1.-.81*listening))*free;
        g.yaw=limit(angle,-.68,.68)*(.44+.56*g.contact);
        if(!carries(site.activity))g.turnBody=limit(angle-g.yaw,-.19,.19);
        g.tilt=.048*std::sin(1.1*t)+.046*listening*(id%2?1.:-1.);
        g.incline=free*(-.030*listening-.014*std::sin(t*1.41)*g.speaking);
    }
    switch(site.activity){
        case Activity::Serve:{
            // Deliberate reaches above the counter alternate with brief
            // exchanges with the customer. A greeting or impact interrupts
            // the reach, leaving the forearm safely over the work surface.
            const auto& guest=places[site.customer];
            const bool cashier=site.look==3;
            const double phase=t*(cashier?.81:.59)+.29*std::sin(t*.93);
            const double listen=life::smooth(.54+1.1*std::sin(phase));
            const double speak=life::smooth(-.31+1.46*std::sin(phase-1.17));
            const double order=life::smooth(.54+.77*std::sin(phase-.39));
            const double work=life::smooth(.12+.91*std::sin((cashier?2.82:2.21)*t));
            const double extend=free*work*(1.-.73*order);
            const double indicate=free*speak*(.53+.47*std::sin(4.4*t));
            g.serving=true;
            g.speaking=free*speak;
            g.smile=free*(.31*listen+.14*speak);
            g.contact=free*order;
            g.incline=free*(-.028-.04*extend);
            g.yaw=(std::atan2(guest.y-site.y,guest.x-site.x)*order+
                   (.16+.087*std::sin(1.81*t))*(1.-order));
            g.pitch=(-.39-.076*work)*(1.-order)-.057*listen*std::sin(3.68*t);
            g.tilt=.052*std::sin(1.3*t);
            g.reach(.21+(cashier?.34:.26)*extend+.11*indicate,
                    1.84-.071*extend+.22*indicate+.026*std::sin(t*2.12)+.16*(1.-free),
                    (cashier?-.31:-.11)-.23*extend+.14*indicate,
                    (cashier?-.39:-.57)*(1.-order)+.21*indicate);
            break;
        }
        case Activity::Menu:
            g.yaw=g.yaw*(1.-check)+check*.19*std::sin(1.2*t);
            g.pitch+=.19*check-.055;
            break;
        case Activity::Stop:case Activity::Look:
            g.yaw=g.yaw*(1.-check)+check*.41*std::sin(.63*t);
            g.pitch+=.068*std::sin(.91*t);
            break;
        case Activity::Talk:break;
        case Activity::Photo:case Activity::Phone:case Activity::Coffee:{
            // Right arm. The articulated scans are fitted to the same
            // skeleton but their palms meet the case at different heights.
            const bool cup=site.activity==Activity::Coffee;
            const bool photo=site.activity==Activity::Photo;
            const double reading=cup?0.:photo?1.:check;
            const double frame=photo?life::smooth(.43+1.18*std::sin(.48*t))*free:0.;
            g.yaw+=(.068-g.yaw)*reading;
            g.pitch+=(-.45+.498*frame-g.pitch)*reading;
            g.speaking*=1.-.86*reading;
            g.holding=true;g.reading=reading*free;g.handset=cup?0:site.look;
            const double sway=.034*std::sin(1.36*t)+.018*std::sin(2.4*t);
            // Lift both segments when reading. This keeps the phone in
            // sight without over-flexing the neck or rotating the grip.
            const double readLift=(site.look==8?.19:.047)*reading*(1.-frame);
            const double lift=readLift+(cup?.134:.13+.16*reading+.65*frame)+sway;
            const double bend=.68*readLift+(cup?1.66:1.73+.35*reading+.476*frame)+.052*std::sin(t*1.27);
            g.reach(lift,bend,cup?-.19:-.414-.135*frame);
            const V palm(.015,site.look==3?.182:.201,site.look==7?.775:.828);
            g.item=life::yaw(.068)*life::pitch(cup?.031*std::sin(t):.41-.468*frame+sway);
            const V grip=site.look==8?V(.022,-.052,.050):
                         site.look==7?V(.034,-.061,.038):V(.027,-.060,.038);
            g.prop=g.lower.apply(palm)+g.elbow+g.item.apply(cup?V(.015,-.061,site.look==3?-.012:.016):grip);
            break;
        }
    }
    if(site.activity==Activity::Menu || site.activity==Activity::Look || site.activity==Activity::Stop)
        g.contact*=1.-check;
    g.contact*=1.-g.reading;
    g.turnBody*=g.contact;
    g.yaw*=free;g.pitch*=free;g.tilt*=free;
    return g;
}
// Ease the raised arm into the torso along surface edges. The sideways
// swing weights alone stretch the shirt into the inner elbow. Keep all
// UV islands sharing a position together and leave the cuff pinned.
// One pass at bind time per articulated scan, never per character tick.
struct Sleeve {
    struct Vertex {V point;float weight;int root;};
    struct Edge {int a,b;float bias;};
    std::vector<Vertex> vertices;
    std::vector<Edge> edges;
    std::unordered_map<std::uint64_t,int> roots;
    void add(V p,double weight){
        int root=int(vertices.size());
        if(p.z>1.04 && p.z<1.51 && p.y>.025){
            // 10 micrometre bins. Bind coordinates are below two metres.
            auto q=[](double d){return std::uint64_t(std::round((d+2.)*100000.));};
            root=roots.emplace((q(p.x)<<40)|(q(p.y)<<20)|q(p.z),root).first->second;
        }
        vertices.push_back({p,float(weight),root});
    }
    void edge(int a,int b){
        a=vertices[a].root;b=vertices[b].root;
        const V p=vertices[a].point;
        if(p.z<1.086 || p.z>1.46 || p.y<.058)return;
        const V v=p-vertices[b].point;
        edges.push_back({a,b,1.f/std::max(.006f,std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z))});
    }
    void triangle(int a,int b,int c){
        edge(a,b);edge(b,a);edge(a,c);edge(c,a);edge(b,c);edge(c,b);
    }
    std::vector<float> solve()const{
        std::vector<float> alpha,sum(vertices.size()),weight(vertices.size());
        std::vector<int> active;
        alpha.reserve(vertices.size());
        for(const auto& v:vertices)alpha.push_back(v.weight);
        for(auto e:edges){
            if(weight[e.a]==0.f)active.push_back(e.a);
            weight[e.a]+=e.bias;
        }
        for(int i=0;i<36;i++){
            for(auto e:edges)sum[e.a]+=alpha[e.b]*e.bias;
            for(int j:active){
                alpha[j]=.24f*alpha[j]+.76f*sum[j]/weight[j];
                sum[j]=0.f;
            }
        }
        for(int i=0;i<int(alpha.size());i++)alpha[i]=alpha[vertices[i].root];
        return alpha;
    }
};

struct Chair {
    // In local bind space, lower the body to the slats, then solve both
    // thighs to put the heels back on the pavement. The measured fabric
    // under the hip differs between jeans and loose jackets.
    double drop,seat,edge;
    bool bench;
    struct Transform {
        life::Basis rotation;
        V offset;
        V point(V p)const{return offset+rotation.apply(p);}
    };
    Transform leg[12];
    static double cushion(int look){
        constexpr double pad[]={.097,.069,.084,.10,.07,.076,.087,.091,.083,.094};
        return .910-pad[look];
    }
    static double lower(int look,double height,bool quay){
        return cushion(look)-((quay?.623:.6245)-.14)/height;
    }
    Chair(int look,double height,bool quay,int variant):bench(quay){
        seat=cushion(look);
        drop=lower(look,height,quay);
        edge=quay?.242:.162;
        for(auto& b:leg)b={life::yaw(0.),{}};
        for(int i=0;i<2;++i){
            const int thigh=1+i,shin=5+i,boot=9+i;
            const auto turnOut=life::yaw((i?.14:-.13)+(variant%3-1)*.025);
            const double flex=(variant+i)%2?.098:-.138;
            const auto calf=turnOut*life::pitch(flex);
            const double bend=std::acos((.91-(drop+.077+.414*std::cos(flex)))/.419);
            const auto upper=turnOut*life::pitch(bend);
            const auto hip=bindPoint(thigh),knee=bindPoint(shin),ankle=bindPoint(boot);
            leg[thigh]={upper,hip-upper.apply(hip)};
            leg[shin]={calf,leg[thigh].point(knee)-calf.apply(knee)};
            leg[boot]={turnOut,leg[shin].point(ankle)-turnOut.apply(ankle)};
        }
        if(quay){
            const auto upper=life::yaw(-.08)*life::pitch(.205);
            const auto lower=life::yaw(.174)*life::pitch(1.020);
            const auto shoulder=bindPoint(3),elbow=bindPoint(7);
            leg[3]={upper,shoulder-upper.apply(shoulder)};
            leg[7]={lower,leg[3].point(elbow)-lower.apply(elbow)};
        }
        const V centre(0.,0.,.91);
        leg[0].rotation=life::pitch(.32);
        leg[0].offset=centre-leg[0].rotation.apply(centre);
    }
    template<class Indices,class Weights>
    V pose(V source,const Indices& joints,const Weights& weights,V& normal,V& tangent)const{
        if(source.z>(bench?1.51:1.145))return source;
        V p,n,t;
        for(int k=0;k<4 && weights[k]>0.f;k++){
            const auto& bone=leg[joints[k]];
            p=p+bone.point(source)*weights[k];
            n=n+bone.rotation.apply(normal)*weights[k];
            t=t+bone.rotation.apply(tangent)*weights[k];
        }
        normal=n.unit();
        tangent=normal.cross(t).unit().cross(normal);
        if(source.z>.47 && p.x<edge+.135){
            double bottom=seat+(bench?.645*std::min(.0586,double(p.x*p.x)):0.);
            const auto fade=life::smooth((source.z-.47)/.10)*(1.-life::smooth((p.x-edge)/.135));
            if(p.z<bottom)p.z+=(bottom-p.z)*fade;
        }
        return p;
    }
};

inline Mesh prop(int id){
    Mesh item;
    if(id<0 || id>=count || !carries(places[id].activity))return item;
    if(places[id].activity==Activity::Coffee){
        constexpr RGB paper=0xbcf4eada,sleeve=0xd0a56b38,lid=0x7e353336;
        life::loft(item,12,{{-.070,0,0,.026,.026,paper},{-.035,0,0,.031,.031,sleeve},
            {-.033,0,0,.033,.033,sleeve},{.025,0,0,.040,.040,sleeve},
            {.028,0,0,.039,.039,paper},{.063,0,0,.044,.044,lid},
            {.065,0,0,.046,.046,lid},{.071,0,0,.046,.046,lid},{.078,0,0,.041,.041,lid}});
        item.box({-.034,0,.078},.012,.023,.006,lid);
    }else{
        // A satin aluminium frame and its inset screen share the same
        // draw call as the optics. +X faces the street, -X the owner.
        const RGB shell=id%2?0x8443545e:0x8e614737;
        constexpr RGB frame=0x58404a50,rim=0x45484b51,glassLens=0x1f0b1723;
        auto outline=[](int i,double x,double inset){
            const int corner=(i%16)/4;
            const double angle=corner*turn+(i%4)*turn/3.;
            const double r=.010-inset;
            return V(x,(corner==0 || corner==3?.0275:-.0275)+r*std::cos(angle),
                       (corner<2?.0635:-.0635)+r*std::sin(angle));
        };
        for(int i=0;i<16;i++){
            const auto a=outline(i,-.0045,0.),b=outline(i+1,-.0045,0.);
            const auto c=outline(i+1,.0045,0.),d=outline(i,.0045,0.);
            item.quad(a,b,c,d,frame);
            item.tri({.0045,0,0},d,c,shell);
            item.tri({-.0045,0,0},b,a,glassLens);
            item.tri({-.0049,0,0},outline(i+1,-.0049,.0038),outline(i,-.0049,.0038),0x19354a56);
        }
        item.box({0,.0376,.012},.0048,.0027,.018,0x45677682);
        item.box({0,-.0376,.021},.0048,.0027,.029,0x45677682);
        item.box({.0056,-.0165,.050},.0029,.030,.036,frame);
        auto disc=[&](double y,double z,double radiusM,RGB ink){
            const V center(.0096,y,z);
            auto point=[&](int i){return center+V(0,std::cos(i*pi/4.),std::sin(i*pi/4.))*radiusM;};
            for(int i=0;i<8;i++)item.tri(center,point(i),point(i+1),ink);
        };
        for(int k:{-1,1}){
            const double z=.050+k*.0081;
            item.pole({.006,-.0215,z},{.0092,-.0215,z},.0074,rim);
            disc(-.0215,z,.0062,glassLens);
        }
        disc(-.0085,.050,.0042,0x75eee1c7);
        // A dark navigation screen, with a route and a map pin. Small
        // differences in depth avoid fighting on a grazing side view.
        auto line=[&](double x,double y,double z,double dy,double dz,double width,RGB ink){
            const V a(x,y,z),b=a+V(0,dy,dz);
            const auto edge=V(0,-dz,dy).unit()*(.5*width);
            item.quad(a+edge,b+edge,b-edge,a-edge,ink);
        };
        if(places[id].activity==Activity::Photo){
            // Viewfinder, harbour silhouette, focus brackets and shutter.
            constexpr RGB focus=0x46ead595;
            line(-.0051,-.033,.028,.066,0,.045,0x295b8eae);
            line(-.0052,-.033,-.017,.066,0,.044,0x29335960);
            item.tri({-.0053,-.033,.004},{-.0053,.033,.004},{-.0053,-.016,.024},0x3e444948);
            for(int s:{-1,1})for(int t:{-1,1}){
                line(-.0054,s*.014,.005+t*.015,-s*.007,0,.002,focus);
                line(-.0054,s*.014,.005+t*.015,0,-t*.007,.002,focus);
            }
            const V center(-.0052,0,-.054);
            auto key=[&](int k){return center+V(0,.007*std::cos(k*pi/4.),-.007*std::sin(k*pi/4.));};
            for(int k=0;k<8;k++)item.tri(center,key(k),key(k+1),0x4af2ebe2);
        }else{
            for(int k:{-1,0,1})line(-.0051,-.027,-.022+k*.021,.054,.013,.0025,0x3876909b);
            line(-.0052,-.020,-.040,.018,.060,.0048,0x3a739db4);
            line(-.0054,.018,-.041,-.012,.024,.005,0x3854c7dc);
            line(-.0054,.006,-.017,-.022,.016,.005,0x3854c7dc);
            line(-.0054,-.016,-.001,.012,.031,.005,0x3854c7dc);
            line(-.0056,-.004,.027,0,.008,.009,0x44eda655);
            line(-.0054,-.023,.052,.046,0,.012,0x50347075);
            line(-.0055,-.012,.052,.031,0,.0026,0x50d2e6d6);
            line(-.0053,-.011,-.061,.022,0,.002,0x472b363d);
        }
    }
    return item;
}
}

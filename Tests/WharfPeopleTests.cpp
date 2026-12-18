#include "Reactions.h"
#include "Wardrobe.h"
#include "Expression.h"
#include "Grasp.h"
#include <cassert>
#include <fstream>
#include <string>
#include <cstdio>

using namespace bw;

// Reconstruct the support edge after IK. A shoe pivots about its heel
// during loading, lies flat, then rolls off the toe before the swing.
static V soleAnchor(const Gait& g,int leg){
    V origin{g.root.x,g.root.y,g.ground};
    auto frame=life::yaw(g.root.yaw);
    for(int j:{0,1+leg,5+leg,9+leg}){
        const auto& b=g.bones[j];
        origin=origin+frame.apply(b.offset);
        frame=frame*life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*life::roll(b.roll/life::degrees);
    }
    const double pivot=frame.x.z>=0.?-.076:.168;
    return origin+frame.apply({pivot,0.,-life::ankle})-V(frame.x.x,frame.x.y,0.).unit()*pivot;
}
static void checkCast(bool replay){
    Drive d;
    d.wharf=true;
    d.reset(replay);
    d.showcase=true;
    life::wharfPatrons();
    assert(!patrons().empty());
    for(const auto& guest:patrons()){
        const auto p=guest.pose;
        const auto& site=visitors::places[d.guests.size()];
        const bool publicPath=site.seat==visitors::Seat::None && site.activity!=visitors::Activity::Serve;
        assert(wharfClear(p.x,p.y)==publicPath);
        assert(wharfCurb(p.x,p.y)>.3);
        assert(guest.z==wharfGround(p.x,p.y));
        for(auto prior:d.guests)assert((physics::at(p)-prior).magnitude()>.81);
        d.addGuest(p);
    }
    assert(d.peopleCount()==Drive::walkerTotal);
    V last[Drive::walkerTotal][2]{};
    double slip=0.,floorError=0.;
    int plants=0,turns=0;
    for(int t=0;t<30*(replay?120:15);t++){
        d.update({});d.update({});
        for(int i=0;i<d.peopleCount();i++){
            const auto g=personGait(d,i);
            const auto root=d.personPose(i);
            // The six market actors originally snapped to Harbor even on
            // the Wharf. A rendered person and their collision must match.
            assert(g.root.x==root.x && g.root.y==root.y && g.root.yaw==root.yaw);
            assert(g.ground==d.personGround(i));
            for(auto guest:d.guests)assert((physics::at(root)-guest).magnitude()>.8);
            if(!replay)continue;
            const double future=d.personRoute(i,d.time+.115).yaw;
            const double change=std::remainder(future-g.root.yaw,2.*pi);
            assert(std::abs(g.turnLead-limit(change*life::degrees,-15.,15.))<.001);
            if(std::abs(change)>.01)++turns;
            for(int leg:{0,1}){
                const double cycle=life::cycle(i,d.time)+leg*.5;
                const double phase=cycle-std::floor(cycle);
                if(phase>.6)continue;
                auto& previous=last[i][leg];
                const auto anchor=soleAnchor(g,leg);
                if(t && phase>.043){
                    const auto diff=anchor-previous;
                    slip=std::max<double>(slip,std::hypot(diff.x,diff.y,diff.z));
                    ++plants;
                }
                floorError=std::max(floorError,std::abs(anchor.z-wharfGround(anchor.x,anchor.y)));
                previous=anchor;
            }
        }
    }
    if(replay){
        std::printf("Wharf cast %d walkers + %zu guests, %d turning poses, %d stance checks, max slip %.6fm, grade error %.6fm\n",
            d.peopleCount(),d.guests.size(),turns,plants,slip,floorError);
        assert(turns>200 && plants>100000);
        assert(slip<.0001 && floorError<.0001);
    }
    patrons().clear();
}
static void animationBudget(){
    // Conservative straight chase camera at 30 Hz, all 40 active.
    Drive d;
    d.wharf=true;d.reset(true);d.showcase=true;
    PoseSchedule schedule[Drive::walkerTotal]{};
    int initial=0,scheduled=0;
    for(int frame=1;frame<=30*90;frame++){
        d.update({});d.update({});
        const auto heading=physics::heading(d.car);
        const auto eye=physics::at(d.car)-heading*7.25;
        for(int i=0;i<d.peopleCount();i++){
            auto& clock=schedule[i];
            const auto delta=physics::at(d.personPose(i))-eye;
            const double r2=delta.dot(delta),depth=delta.dot(heading)*std::cos(-6.9*pi/180.);
            initial+=updateStride(frame,i,r2,depth);
            const bool tick=clock.sample(frame,i,r2,depth,true);
            scheduled+=tick;
            if(frame==1)assert(tick);
            if(depth>=.62*std::sqrt(r2)-3.){
                if(r2<30.*30.)assert(tick);
                assert(frame-clock.posed<6);
            }
        }
    }
    assert(scheduled<initial*.75);
    PoseSchedule cut;
    for(int frame=1;frame<100;frame++){
        const bool enabled=frame%2==1;
        // Deliberately put the return on an off-beat frame.
        assert(cut.sample(frame,4,95.*95.,enabled?95.:-95.,true)==enabled);
    }
    std::printf("Wharf 90s pose scheduling with 40 visible and hidden walkers: %d / %d\n",scheduled,initial);
}
struct ResidentVertex {
    V point,normal;
    float u,v;
    uint8_t joints[4];
    float weights[4];
};
static_assert(sizeof(ResidentVertex)==52);

static double edgeLength(V v){return std::hypot(v.x,v.y,v.z);}

// Validate generated hands on the fitted character meshes as well as
// the unmodified fallbacks. Object-space pads must not slip as the
// forearm rotates. The two servers need room to work above the counter.
static void workingHand(int id,const std::vector<ResidentVertex>& vertices,
                        const std::vector<int32_t>& original,const std::vector<float>& weights){
    visitors::Grasp hand;
    std::vector<int> triangles;
    auto read=[&](int i){return std::make_pair(vertices[i].point,weights[i]);};
    assert(hand.fit(id,int(vertices.size()),read,original.data(),int(original.size()),triangles));
    assert(hand.texel>=0 && weights[hand.texel]>.97);
    assert(!hand.points.empty() && hand.points.size()<=350 && triangles.size()%3==0);
    assert(triangles.size()<=original.size()+3*200);
    std::vector<V> points(vertices.size()),normal(vertices.size());
    std::vector<bool> used(vertices.size());
    for(const auto& v:hand.points){
        assert(!used.at(v.index) && weights.at(v.index)>.97);
        assert(v.nail>=0. && v.nail<=1. && v.flush>=0. && v.flush<=.5);
        assert(v.light>=.6 && v.light<1.22);
        used[v.index]=true;
    }
    for(int index:triangles)assert(index>=0 && index<int(vertices.size()));
    double low=2.,reach=0.,lateral=0.,minArea=1.,maxEdge=0.,contact=0.;
    int wrong=0;
    const auto frame=wardrobe::GuestFrame(id);
    for(int i=0;i<180;i++){
        const double time=i*.203;
        const double interrupted=i%7==0?1.:0.;
        const auto g=visitors::moment(time,id,interrupted);
        double distance=1.;
        hand.pose(g,time,id,[&](int k,V p,V n){
            assert(std::abs(edgeLength(n)-1.)<.001);
            points[k]=p;normal[k]=n;
            if(g.serving){
                const V spine(0,0,1.045);
                const auto turn=life::yaw((i%2?1.:-1.)*(.075+.27*interrupted));
                const auto torso=turn*life::pitch(g.incline-.023-.025*interrupted);
                const auto q=frame.point(spine+torso.apply(p-spine))-frame.origin;
                if(q.x>.39)low=std::min<double>(low,q.z-.01*interrupted);
                reach=std::max<double>(reach,q.x);
                lateral=std::max<double>(lateral,std::abs(q.y));
            }else{
                const auto local=g.item.inverse().apply(p-g.prop);
                if(std::abs(local.y)<.036 && std::abs(local.z)<.063){
                    const double d=g.handset?std::abs(double(local.x))-.0045:
                        std::hypot(local.x,local.y)-(.037+.11*local.z);
                    distance=std::min(distance,std::abs(d));
                }
            }
        });
        if(!g.serving)contact=std::max(contact,distance);
        for(size_t j=0;j<triangles.size();j+=3){
            const auto a=triangles[j],b=triangles[j+1],c=triangles[j+2];
            if(!used[a] && !used[b] && !used[c])continue;
            assert(used[a] && used[b] && used[c]);
            const auto u=points[b]-points[a],v=points[c]-points[a];
            const auto area=u.cross(v);
            minArea=std::min(minArea,edgeLength(area));
            maxEdge=std::max({maxEdge,edgeLength(u),edgeLength(v)});
            const auto N=normal[a]+normal[b]+normal[c];
            if(area.x*N.x+area.y*N.y+area.z*N.z>.1*edgeLength(area)*edgeLength(N))++wrong;
        }
    }
    assert(!wrong && minArea>1.e-7 && maxEdge<.071);
    if(visitors::places[id].activity==visitors::Activity::Serve){
        assert(low>1.051 && low<1.19 && reach>.427 && reach<.62 && lateral<.374);
    }else assert(contact<.0015);
}

// Exercise the actual arm weights and all three hand-held objects.
// Ensure a grip stays in contact and no sleeve bridge stretches away.
static void grip(int scan,const std::vector<ResidentVertex>& vertices,const std::vector<int32_t>& triangles){
    visitors::Sleeve sleeve;
    for(auto& v:vertices){
        double w=0.;
        for(int j=0;j<4;j++)if(v.joints[j]==4 || v.joints[j]==8)w+=v.weights[j];
        sleeve.add(v.point,w);
    }
    for(size_t i=0;i<triangles.size();i+=3)sleeve.triangle(triangles[i],triangles[i+1],triangles[i+2]);
    const auto weights=sleeve.solve();
    double stretch=0.;
    for(int id=0;id<visitors::count;++id){
        const auto& site=visitors::places[id];
        const bool staff=site.activity==visitors::Activity::Serve;
        if(site.look!=scan || (!staff && !visitors::carries(site.activity)))continue;
        workingHand(id,vertices,triangles,weights);
        const auto prop=staff?Mesh{}:visitors::prop(id);
        assert((staff || !prop.data.empty()) && prop.data.size()<=3*240);
        const auto frame=wardrobe::GuestFrame(id);
        double lowest=2.,reach=0.,extent=0.;
        for(const auto& vertex:prop.data){
            assert(std::abs(edgeLength(vertex.n)-1.)<.001);
            const auto p=vertex.pos;
            assert(std::abs(p.z)<.085f && std::abs(p.y)<.049f);
            if(site.activity!=visitors::Activity::Coffee)assert(std::abs(p.x)<.01f);
        }
        for(int step=0;step<(staff?85:19);step++){
            const double alarm=staff && step%5==4?1.:0.;
            const auto pose=visitors::moment(step*(staff?.37:.93),id,alarm);
            assert(pose.usesArm() && pose.serving==staff);
            std::vector<V> points;
            points.reserve(vertices.size());
            double closest=1.;
            for(size_t j=0;j<vertices.size();j++){
                const auto p=vertices[j].point;
                const bool fixed=p.z<=visitors::fixedHeight(scan>=6 && scan<=8,pose.usesArm());
                if(fixed)assert(weights[j]<.001);
                const double w=fixed?0.:weights[j],u=w*life::smooth((p.z-1.055)/.132);
                assert(w>=0. && w<1.001);
                const V palm=pose.lower.apply(p)+pose.elbow;
                const V q=p*(1.-w)+(pose.upper.apply(p)+pose.shoulder)*u+
                          (palm+pose.pinch(p,palm))*(w-u);
                points.push_back(q);
                if(staff && p.z<.96 && w>.99){
                    // Include a forward lean, maximal turn away from
                    // danger and reserve several centimetres for sway.
                    for(double sign:{-1.,1.}){
                        const auto body=life::yaw(sign*(.075+.27*alarm))*
                            life::pitch(pose.incline-.023-.025*alarm);
                        const V spine(0.,0.,1.045);
                        const auto hand=frame.point(spine+body.apply(q-spine))-frame.origin;
                        lowest=std::min<double>(lowest,hand.z-.01*alarm);
                        reach=std::max<double>(reach,hand.x);
                        extent=std::max<double>(extent,std::abs(hand.y));
                    }
                }else if(p.z<.89 && w>.99){
                    const auto local=pose.item.inverse().apply(q-pose.prop);
                    const auto gap=site.activity==visitors::Activity::Coffee?
                        std::abs(std::hypot(local.x,local.y)-.036):std::abs(std::abs(double(local.x))-.005);
                    if(std::abs(local.y)<.037 && std::abs(local.z)<.064)closest=std::min(closest,gap);
                }
            }
            if(!staff)assert(closest<.01);
            for(size_t i=0;i<triangles.size();++i){
                const int a=triangles[i],b=triangles[i%3==2?i-2:i+1];
                const double rest=edgeLength(vertices[a].point-vertices[b].point);
                stretch=std::max(stretch,edgeLength(points[a]-points[b])-rest);
            }
        }
        if(staff){
            std::printf("Seafood staff %d, lowest palm %.3f m, reach %.3f m, lateral %.3f m\n",
                        id,lowest,reach,extent);
            assert(lowest>1.036+.015 && lowest<1.18);
            assert(reach>.36 && reach<.66 && extent<.38);
        }
    }
    std::printf("Wharf guest %d, maximum added edge length %.1f mm\n",scan,stretch*1000.);
    assert(stretch<.037);
}

// Seated guests are anchored in already blocked furniture footprints.
// Reconstruct the deformed trousers and both shoes at their final scale
// and check the plank tops, deck, table edges and steel leg clearances.
static void seating(){
    int diners=0,bench=0;
    for(int id=0;id<visitors::count;++id){
        const auto& site=visitors::places[id];
        if(site.seat==visitors::Seat::None)continue;
        const bool quay=site.seat==visitors::Seat::Quay;
        if(quay){
            ++bench;
            assert(site.x==-29.86 && site.y==-38.4 && site.yaw==pi);
        }else{
            ++diners;
            const auto& mate=visitors::places[site.partner];
            const double u=.5*(site.x+mate.x),v=.5*(site.y+mate.y);
            assert(std::min(std::abs(u+16.4),std::abs(u+25.2))<1.e-5);
            assert(std::min(std::abs(v+37.15),std::abs(v+40.59))<1.e-5);
            assert(std::abs(v-site.y-.783*std::sin(site.yaw))<1.e-5);
        }
        const int scan=site.look,outfit=id+16;
        const auto fit=wardrobe::fit(scan,outfit);
        const double scale=.957+.014*(outfit%7);
        const double height=fit.height*scale;
        visitors::Chair chair(scan,height,quay,id);
        std::ifstream file("Content/Crowd/Walker"+std::to_string(scan)+".bwc",std::ios::binary);
        uint32_t count[2]{};
        file.read(reinterpret_cast<char*>(count),sizeof(count));
        assert(file && count[0]>10000 && count[1]%3==0);
        std::vector<ResidentVertex> vertices(count[0]);
        std::vector<int32_t> triangles(count[1]);
        file.read(reinterpret_cast<char*>(vertices.data()),sizeof(ResidentVertex)*vertices.size());
        file.read(reinterpret_cast<char*>(triangles.data()),sizeof(int32_t)*triangles.size());
        assert(file);
        double floor[2]={100.,100.},seat=100.,stretch=0.;
        std::vector<V> posed;
        for(const auto& v:vertices){
            V n=v.normal,t=n.cross(std::abs(n.z)<.8?V(0,0,1):V(1,0,0)).unit();
            const auto point=scan==9?wardrobe::clasp(v.point):v.point;
            auto p=chair.pose(point,v.joints,v.weights,n,t);
            assert(std::abs(edgeLength(n)-1.)<.001 && std::abs(edgeLength(t)-1.)<.001);
            posed.push_back(p);
            p.z=.14+(p.z-chair.drop)*height;
            p.x*=scale;p.y*=scale*fit.breadth;
            auto& foot=floor[p.y>0];
            foot=std::min(foot,double(p.z));
            if(quay){
                if(std::abs(p.x)<.239 && p.z<.79)
                    seat=std::min(seat,double(p.z)-.623-.55*p.x*p.x);
                assert(p.x>-.223 || p.z>1.04);
            }else{
                if(std::abs(p.x)<.161)
                    seat=std::min(seat,double(p.z)-.6245);
                assert(p.z<.865 || p.x<.341);
                assert(std::abs(p.y)<.44);
            }
        }
        for(size_t i=0;i<triangles.size();i++){
            const int a=triangles[i],b=triangles[i%3==2?i-2:i+1];
            stretch=std::max(stretch,edgeLength(posed[a]-posed[b])-edgeLength(vertices[a].point-vertices[b].point));
        }
        std::printf("Seated guest %d floor %.3f/%.3f seat gap %.3f m, stretch %.3f m\n",
                    id,floor[0],floor[1],seat,stretch);
        for(double heel:floor)assert(heel>.139 && heel<.149);
        assert(seat>-.003 && seat<.005 && stretch<.036);
    }
    assert(diners==4 && bench==1);
}

static void streetGaze(){
    // Direct sampling at 120 Hz exposes discontinuities across each
    // fixation cycle, independent of the on-device pose scheduler.
    int blinks=0,fixations=0,saccades=0;
    for(int id=0;id<Drive::walkerTotal+visitors::count;id++){
        const int style=id<Drive::walkerTotal?id:id-Drive::walkerTotal+89;
        auto previous=face::street(0.,style,0.);
        for(int i=1;i<=120*30;i++){
            auto m=face::street(i/120.,style,0.);
            assert(m.blink>=0. && m.blink<=1.);
            assert(std::abs(m.glance)<1. && std::abs(m.elevation)<1.2);
            const double step=std::abs(m.glance-previous.glance);
            assert(step<.24 && std::abs(m.elevation-previous.elevation)<.23);
            if(step<.001)++fixations;
            if(step>.055)++saccades;
            if(m.blink>.9 && previous.blink<=.9)++blinks;
            previous=m;
        }
    }
    assert(blinks>400 && blinks<760 && fixations>214000 && saccades>1600);
    for(int id=0;id<visitors::count;++id)for(bool glass:{true,false}){
        bool left=false,right=false,down=false;
        V prior=face::targetOffset(0.,id,0.,glass);
        for(int i=1;i<=120*12;i++){
            const auto ray=face::targetOffset(i/120.,id,0.,glass);
            const auto talk=face::targetOffset(i/120.,id,1.,glass);
            assert(std::abs(ray.y)<(glass?.012:.029) && std::abs(ray.z)<(glass?.019:.063));
            assert(edgeLength(ray-prior)<.013);
            if(!glass)assert(std::abs(talk.z)<.016);
            left|=ray.y<-.009;
            right|=ray.y>.009;
            down|=ray.z<(glass?-.016:-.058);
            prior=ray;
        }
        assert(left && right && down);
    }
    face::Motion phone{},companion{},distant{},behind{};
    face::fixate(phone,{.34,-.06,-.21},1.);
    face::fixate(companion,{1.2,.12,.06},1.);
    face::fixate(distant,{5.,0.,0.},1.);
    face::fixate(behind,{-1.,.2,.1},1.);
    assert(phone.glance<-.9 && phone.elevation<-2.7 && phone.vergence>.8);
    assert(companion.glance>.5 && companion.elevation>.5);
    assert(phone.vergence>companion.vergence && companion.vergence>distant.vergence);
    assert(!behind.glance && !behind.elevation);
    int contacts=0,lapses=0;
    for(int id=0;id<visitors::count;id++){
        const auto& site=visitors::places[id];
        const int partner=site.partner;
        if(partner<0)continue;
        // Include drop to the seat, stature, instance size and elevation.
        const auto eye=wardrobe::partnerEyes(id);
        const auto target=wardrobe::GuestFrame(partner).point(wardrobe::eyeCentre(partner));
        assert(edgeLength(wardrobe::GuestFrame(id).point(eye)-target)<.00005);
        for(int frame=0;frame<24*60;frame++){
            const auto g=visitors::moment(frame/60.,id,0.);
            assert(g.contact>=0. && g.contact<=1. && g.contact+g.reading<=1.0001);
            assert(std::abs(g.turnBody)<=.19 && std::abs(g.incline)<.045);
            if(g.holding)assert(g.turnBody==0.);
            if(site.activity!=visitors::Activity::Talk)continue;
            if(g.contact>.92){
                ++contacts;
                // A turn of the shoulders and head must put the other
                // person's face within comfortable horizontal eye travel.
                const auto to=life::yaw(-g.turnBody-g.yaw).apply(eye);
                assert(std::abs(std::atan2(to.y,to.x))<.34);
            }
            if(g.contact<.2)lapses++;
        }
        const auto flinch=visitors::moment(3.,id,1.);
        assert(!flinch.contact && !flinch.incline && !flinch.turnBody);
    }
    assert(contacts>5400 && lapses>720);
    std::printf("Wharf gaze, %d blinks, %d steady frames, %d rapid eye movements, %d partner frames\n",
                blinks,fixations,saccades,contacts);
}

static void carriage(){
    // Differentiate the upper body without modifying a leg or a
    // supporting arm, including right after an incident.
    int distinct=0;
    for(int id=0;id<Drive::walkerTotal;id++){
        Drive::Pedestrian p{};
        auto g=gait(id,.2);
        auto pose=g;
        life::carriage(pose,p,id,1.);
        if(std::abs(g.bones[11].pitch-pose.bones[11].pitch)>.15)++distinct;
        for(int leg:{0,1})assert(edgeLength(soleAnchor(g,leg)-soleAnchor(pose,leg))<.000001);
        if(id<8)assert(g.lookPitch==pose.lookPitch);
        p.brace=.73;
        auto impact=g;
        life::carriage(impact,p,id,1.);
        assert(impact.lookPitch==g.lookPitch && impact.bones[4].pitch==g.bones[4].pitch);
        g.plant=1.;p.brace=0.;
        pose=g;
        life::carriage(pose,p,id,1.);
        assert(edgeLength(plantedPalm(g)-plantedPalm(pose))<.000001);
    }
    assert(distinct>=25);
}
static void activities(){
    int carrying=0,speakers=0,counter=0;
    for(int id=0;id<visitors::count;id++){
        const auto& site=visitors::places[id];
        const auto mate=site.partner;
        if(mate>=0){
            assert(mate<visitors::count && visitors::places[mate].partner==id);
            assert(site.look!=visitors::places[mate].look);
        }
        const bool staff=site.activity==visitors::Activity::Serve;
        if(staff){
            ++counter;
            assert(site.customer>=0 && site.customer<visitors::count && mate<0);
            assert(!wharfClear(site.x,site.y) && site.yaw==0. && site.seat==visitors::Seat::None);
            assert(wardrobe::partnerEyes(id).x>1.);
        }
        int serving=0,answers=0;
        bool speaks=false;
        V previous;
        double lift=0.,lower=2.,previousPitch=0.;
        int reading=0,onScreen=0;
        for(int i=0;i<60*24;i++){
            const auto pose=visitors::moment(i/60.,id,0.);
            if(mate>=0){
                assert(visitors::moment(i/60.,mate,0.).speaking*pose.speaking==0.);
                if(pose.speaking>.6)speaks=true;
            }
            assert(pose.holding==visitors::carries(site.activity));
            if(staff){
                assert(pose.serving && !pose.holding && !pose.handset);
                if(pose.pitch<-.32 && pose.contact<.15)++serving;
                if(pose.speaking>.55 && pose.contact>.5)++answers;
            }
            assert(std::abs(pose.yaw)<.75 && std::abs(pose.pitch)<.56);
            if(!pose.holding)continue;
            assert(site.look==3 || (site.look>=6 && site.look<=8));
            assert(pose.prop.x>.26 && pose.prop.x<.56 && pose.prop.z>1.02 && pose.prop.z<1.72);
            if(i)assert(edgeLength(pose.prop-previous)<.015);
            previous=pose.prop;
            const double pitch=wardrobe::readingPitch(pose,id);
            assert(std::abs(pitch)<.68);
            if(i)assert(std::abs(pitch-previousPitch)<.02);
            previousPitch=pitch;
            if(pose.reading>.99){
                ++reading;
                // With the head rotated about the base of the neck, the
                // eye ray must still reach the screen in the lowered pose.
                const V neck(.005,0,1.49);
                const auto head=life::yaw(pose.yaw)*life::pitch(pitch)*life::roll(pose.tilt);
                const auto to=head.inverse().apply(wardrobe::screen(pose)-neck)+neck-wardrobe::eyeCentre(id);
                auto motion=face::street(i/60.,id+89,0.);
                face::fixate(motion,to,1.);
                const double down=std::atan2(to.z,std::hypot(to.x,to.y));
                const double across=std::atan2(to.y,to.x);
                if(std::abs(motion.elevation/11.3-down)<.05 && std::abs(motion.glance/6.1-across)<.05)
                    ++onScreen;
            }
            lift=std::max(lift,double(pose.prop.z));lower=std::min(lower,double(pose.prop.z));
        }
        if(site.activity==visitors::Activity::Photo || site.activity==visitors::Activity::Phone)
            assert(reading>180 && onScreen>.9*reading);
        if(site.activity==visitors::Activity::Photo)assert(lift>1.50 && lower<1.39);
        if(staff)assert(serving>180 && answers>110);
        if(visitors::carries(site.activity))++carrying;
        if(speaks)++speakers;
        const auto alert=visitors::moment(.5,id,1.);
        assert(!alert.speaking && !alert.yaw && !alert.pitch);
    }
    assert(visitors::count>=36 && speakers>=18 && carrying>=8 && counter==2);
    std::printf("Wharf guests with phones or cups %d, taking turns speaking %d\n",carrying,speakers);
}

// Validate the new packed files and sample their actual elbow deformation.
// Measurements use the same local transform order as FBWPerson::Palette.
static void binding(int scan,int walker){
    std::ifstream file("Content/Crowd/Walker"+std::to_string(scan)+".bwc",std::ios::binary);
    uint32_t count[2]{};
    file.read(reinterpret_cast<char*>(count),sizeof(count));
    assert(file && count[0]>11000 && count[0]<15000 && count[1]%3==0 && count[1]<=60000);
    std::vector<ResidentVertex> vertices(count[0]);
    std::vector<int32_t> triangles(count[1]);
    file.read(reinterpret_cast<char*>(vertices.data()),sizeof(ResidentVertex)*vertices.size());
    file.read(reinterpret_cast<char*>(triangles.data()),sizeof(int32_t)*triangles.size());
    assert(file && file.peek()==std::ifstream::traits_type::eof());
    for(int32_t k:triangles)assert(k>=0 && k<int32_t(vertices.size()));
    int fingers[2]{};
    for(const auto& v:vertices){
        assert(std::abs(std::hypot(v.normal.x,v.normal.y,v.normal.z)-1.)<.001);
        assert(std::isfinite(v.u) && std::isfinite(v.v));
        assert(v.point.z>=0 && v.point.z<1.82 && std::abs(v.point.y)<.35);
        double sum=0.;
        for(int j=0;j<4;j++){
            assert(v.joints[j]<12 && v.weights[j]>=0. && v.weights[j]<=1.);
            sum+=v.weights[j];
        }
        assert(std::abs(sum-1.)<.0001);
        if(v.point.z<.87 && v.weights[0]>.98 && (v.joints[0]==7 || v.joints[0]==8))
            ++fingers[v.joints[0]-7];
    }
    if(scan!=9)grip(scan,vertices,triangles);
    if(scan==7 || scan==9){
        // Check the projected sample band on the real fitted crown and
        // nape. Keep the long fibre axis away from the yoke in T_Tailor.
        int rear=0;
        double minimum=1.,maximum=0.;
        for(const auto& v:vertices){
            const auto p=v.point;
            const auto ribbon=wardrobe::locks(p,scan);
            if(p.z<1.)assert(ribbon.weight==0.);
            if(p.z<1.56 || p.x>-.065)continue;
            assert(ribbon.weight>.98 && ribbon.v>.39 && ribbon.v<.53);
            minimum=std::min(minimum,ribbon.u);
            maximum=std::max(maximum,ribbon.u);
            ++rear;
        }
        assert(rear>50 && maximum-minimum>.11);
        // Both parted hairstyles cross the frontal pole of the cylindrical
        // projection. Catch UV jumps on the actual high-coverage triangles.
        double rearRate=0.;
        int rearEdges=0;
        for(size_t i=0;i<triangles.size();++i){
            const auto a=vertices[triangles[i]].point,b=vertices[triangles[i%3==2?i-2:i+1]].point;
            if(a.z<1.57 || b.z<1.57)continue;
            const auto aLock=wardrobe::locks(a,scan),bLock=wardrobe::locks(b,scan);
            if(aLock.weight<.90 || bLock.weight<.90)continue;
            const auto d=b-a;
            const double length=std::hypot(d.x,d.y,d.z);
            if(length<.0001)continue;
            const double gradient=std::abs(aLock.u-bLock.u)/length;
            assert(gradient<5.);
            if(a.x<-.05 && b.x<-.05){rearRate+=gradient;++rearEdges;}
        }
        assert(rearEdges>100 && rearRate/rearEdges>(scan==7?.8:.5));
        assert(wardrobe::locks({.115,0.,1.62},scan).weight==0.);
    }
    if(scan==9){
        // Clasped hands follow the torso at a fixed guest location.
        assert(!fingers[0] && !fingers[1]);
        return;
    }
    assert(fingers[0]>100 && fingers[1]>100);
    struct Joint { V at; life::Basis axis; };
    double front[2]{},back[2]{};
    for(int k=0;k<36;k++){
        const auto g=gait(walker,(k/36.-walker*.371)*life::stride(walker)/life::pace(walker));
        Joint palette[12]{};
        for(int j:{0,11,1,2,3,4,5,6,7,8,9,10}){
            const auto& b=g.bones[j];
            const int parent=parentBone(j);
            const auto a=parent<0?Joint{{},life::yaw(0.)}:palette[parent];
            palette[j]={a.at+a.axis.apply(b.offset),
                a.axis*life::yaw(b.yaw/life::degrees)*life::pitch(b.pitch/life::degrees)*life::roll(b.roll/life::degrees)};
        }
        double hands[2]{};
        for(const auto& vertex:vertices){
            V q;
            for(int j=0;j<4 && vertex.weights[j]>0.;j++){
                int b=vertex.joints[j];
                const auto& transform=palette[b];
                q=q+(transform.at+transform.axis.apply(vertex.point-bindPoint(b)))*vertex.weights[j];
            }
            assert(q.z>-.012f && q.z<1.86f && std::abs(q.y)<.47f && std::abs(q.x)<.7f);
            if(vertex.point.z<.87 && vertex.weights[0]>.98 && (vertex.joints[0]==7 || vertex.joints[0]==8))
                hands[vertex.joints[0]-7]+=q.x;
        }
        for(int j:{0,1}){
            front[j]=std::max(front[j],hands[j]/fingers[j]);
            back[j]=std::min(back[j],hands[j]/fingers[j]);
        }
    }
    for(int j:{0,1})assert(front[j]-back[j]>.15);
    std::printf("Walker %d, %zu triangles, hand swing %.3f / %.3f m\n",
        scan,triangles.size()/3,front[0]-back[0],front[1]-back[1]);
}

// The crown should contain every head vertex above the cap band.
// Raycast radially to the actual generated triangles. A positive gap
// at both forehead and nape catches a cap shifted too far either way.
static void checkCap(int scan,bool brim,double pitch=0.){
    const auto cap=wardrobe::headwear(scan,brim?26:39,brim);
    std::ifstream file("Content/Crowd/Walker"+std::to_string(scan)+".bwc",std::ios::binary);
    int n,m;
    file.read(reinterpret_cast<char*>(&n),4);file.read(reinterpret_cast<char*>(&m),4);
    assert(file && n>10000 && m>0);
    auto dot=[](V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    int samples=0;
    double closest=1.;
    for(int j=0;j<n;j++){
        ResidentVertex vertex;
        file.read(reinterpret_cast<char*>(&vertex),sizeof(vertex));
        assert(file);
        if(vertex.point.z<1.7)continue;
        // Reconstruct the scalp in the child component's coordinates.
        // Head rotation and non-uniform body scaling do not commute.
        const auto origin=wardrobe::centre(brim?wardrobe::Item::BallCap:wardrobe::Item::WatchCap,scan,false);
        const auto body=wardrobe::fit(scan,brim?26:39);
        const auto rotation=life::yaw(.07)*life::pitch(pitch);
        const auto delta=rotation.apply(vertex.point-origin);
        const auto scaled=rotation.inverse().apply({delta.x,delta.y*body.breadth,delta.z*body.height});
        const V p=pitch==0.?vertex.point:origin+V(scaled.x,scaled.y/body.breadth,scaled.z/body.height);
        ++samples;
        const V dir=V(p.x-.04,p.y,0).unit();
        double gap=-1.;
        for(size_t i=0;i<cap.data.size();i+=3){
            const V a=cap.data[i].pos,r=cap.data[i+1].pos-a,s=cap.data[i+2].pos-a;
            const V q=dir.cross(s),v=p-a;
            const double det=dot(r,q);
            if(std::abs(det)<1.e-12)continue;
            const double u=dot(v,q)/det,w=dot(dir,v.cross(r))/det;
            if(u<0. || w<0. || u+w>1.)continue;
            gap=std::max(gap,dot(s,v.cross(r))/det);
        }
        closest=std::min(closest,gap);
    }
    assert(samples>300 && closest>.001);
    std::printf("Cap %d clears %d scalp vertices by at least %.2f mm\n",scan,samples,closest*1000.);
}

static void checkOutfits(){
    using namespace wardrobe;
    int counts[5]={},assigned[castCount]={};
    life::wharfPatrons();
    const auto styles=patronLooks();
    for(int i=0;i<Drive::walkerTotal+int(styles.size());i++){
        const bool guest=i>=Drive::walkerTotal;
        const int outfit=guest?16+i-Drive::walkerTotal:i;
        const int original=guest?styles[i-Drive::walkerTotal]:walkerLook(i);
        assert(districtLook(i,original,false)==original);
        const int scan=districtLook(i,original,true);
        assert(scan>=0 && scan<castCount);
        ++assigned[scan];
        if(i<=7 || (!guest && original==3))assert(scan==original);
        const auto body=fit(scan,outfit);
        assert(body.height>=.87 && body.height<1.06 && body.breadth>.96 && body.breadth<1.06);
        assert(dye(scan,i,{.015,.057,1.644},false).strength==0.);
        assert(dye(scan,i,{.018,.087,.047},false).strength==0.);
        const auto item=choose(scan,outfit);
        ++counts[int(item)];
        if(item==Item::None)continue;
        const bool bag=item==Item::Daypack;
        const auto mesh=item==Item::Shades?sunglasses():bag?pack(scan,outfit):headwear(scan,outfit,item==Item::BallCap);
        assert(!mesh.data.empty() && mesh.data.size()<=3*600 && mesh.data.size()%3==0);
        for(auto v:mesh.data){
            assert(std::abs(std::hypot(v.n.x,v.n.y,v.n.z)-1.)<.001);
            assert(std::abs(v.pos.y)<.195 && v.pos.x>-.37 && v.pos.x<.23);
            assert(bag?(v.pos.z>1.03 && v.pos.z<1.58):(v.pos.z>1.63 && v.pos.z<1.88));
        }
    }
    patrons().clear();
    for(int count:assigned)assert(count>0);
    for(int count:counts)assert(count>0);
    assert(counts[0]>=Drive::walkerTotal/2);
    assert(dye(0,19,{.193,.031,.946},false).strength==0.);
    assert(dye(3,16,{.022,.19,.892},true).strength==0.);
    assert(dye(2,19,{.114,0,1.45},false).strength>.9);
    const V chest(.115,0.,1.287);
    assert(fit(3,50,false).height<.95 && fit(3,50,true).height>1.);
    assert(dye(3,50,chest,false,false).color!=dye(3,50,chest,false,true).color);
    for(int a:{26,29,39,49}){
        assert(dye(8,a,chest,false).strength>.92);
        assert(dye(8,a,{.03,.19,.85},false).strength==0.);
        for(int b:{26,29,39,49})if(a!=b)assert(dye(8,a,chest,false).color!=dye(8,b,chest,false).color);
    }
    assert(dye(8,39,{.0,-.08,1.558},false).strength>.92);
    assert(dye(8,26,{.070,.035,1.520},false).strength>.92);
    assert(dye(7,17,{.0,.086,1.496},false).strength>.92);
    assert(dye(7,17,chest,false).color!=dye(7,35,chest,false).color);
    std::printf("Wardrobe checks passed for %d fitted knit caps, %d baseball caps, %d daypacks and %d sunglasses\n",
                counts[1],counts[2],counts[3],counts[4]);
}
// Two close pairs from the actual editor review cameras. Perspective
// selection must exclude a patron behind us, even when they are closer.
static void guestTiming(){
    life::wharfPatrons();
    struct View { double x,y,dx,dy; int guest; };
    for(const auto view:{View{-2.50,-16.11,-3.11,-3.65,1},View{68.12,-8.22,-2.65,-2.71,11}}){
        GuestFocus focus;
        for(int i=0;i<int(patrons().size());++i){
            const auto p=patrons()[i].pose;
            const double x=p.x-view.x,y=p.y-view.y;
            focus.consider(i,x*x+y*y,(x*view.dx+y*view.dy)/std::hypot(view.dx,view.dy),false);
        }
        assert(focus.has(view.guest) && focus.has(view.guest+1));
    }
    patrons().clear();
    GuestFocus focus;
    focus.consider(0,4.,-2.,false);
    focus.consider(1,9.,3.,false);
    focus.consider(2,12.,3.,true);
    focus.consider(3,11.,3.,false);
    focus.consider(4,43.,6.,true);
    assert(focus.first==1 && focus.second==2);

    // Drive time advances in fixed ticks. Count actual mesh uploads, not
    // render calls. Phase staggering is stable even at 120 Hz.
    for(int hz:{30,60,120}){
        GuestSchedule a,b,distant;
        int countA=0,countB=0,farCount=0;
        for(int frame=1;frame<=hz*10;++frame){
            const double t=(frame*60/hz)/60.;
            const bool left=a.sample(t,frame,1,true,false,9.);
            const bool right=b.sample(t,frame,2,true,false,12.);
            if(frame==1)assert(left && right);
            else if(hz>=60)assert(!left || !right);
            countA+=left;countB+=right;
            farCount+=distant.sample(t,frame,3,false,false,196.);
        }
        assert(std::abs(countA-300)<=1 && std::abs(countB-300)<=1 && std::abs(farCount-40)<=1);
    }
    GuestSchedule clock;
    assert(!clock.sample(1.,1,0,false,false,100.));
    assert(clock.sample(1.,2,0,false,true,100.)); // first response
    assert(!clock.sample(1.,3,0,false,true,100.));
    assert(clock.sample(1.,4,0,true,true,16.));  // first close view
    assert(clock.sample(1.,40,0,true,true,16.)); // offscreen and back
    assert(clock.sample(.15,41,0,true,true,16.));// reset
    double peak=0.;
    int tick=9,count=0;
    for(int frame=42;frame<642;++frame){
        tick+=frame%4==0?2:1;
        const double t=tick/60.,previous=clock.last;
        if(clock.sample(t,frame,0,true,false,9.)){
            peak=std::max(peak,t-previous);
            ++count;
        }
    }
    assert(peak<.051 && std::abs(count-375)<=1);
    Drive d;
    d.wharf=true;d.reset(false);
    d.parked=true;d.greetedGuest=2;d.greetingTime=1.;d.time=1.24;
    assert(guestWelcome(d,18)==1. && guestWelcome(d,17)==0.);
    d.incidentTime=d.time;
    assert(guestWelcome(d,18)==0.);
    d.time=6.;
    assert(guestWelcome(d,18)==0.);
    puts("Wharf guest focus, greetings, 30/60/120 Hz and variable-step upload budgets passed");
}

// Ambient customers use the original low-resolution faces, without
// portrait tessellation. Check that both lids move and that the coarse
// triangles stay correctly oriented through the full expression.
static void guestEyes(int scan){
    std::ifstream file("Content/Crowd/Walker"+std::to_string(scan)+".bwc",std::ios::binary);
    uint32_t count[2]{};
    file.read(reinterpret_cast<char*>(count),sizeof(count));
    assert(file && count[0]>0 && count[1]%3==0);
    std::vector<ResidentVertex> vertices(count[0]);
    std::vector<int32_t> triangles(count[1]);
    file.read(reinterpret_cast<char*>(vertices.data()),sizeof(ResidentVertex)*vertices.size());
    file.read(reinterpret_cast<char*>(triangles.data()),sizeof(int32_t)*triangles.size());
    assert(file);
    if(scan==3)grip(scan,vertices,triangles);
    for(double sign:{-1.,1.}){
        std::vector<V> moved;
        int lids[2]{};
        for(auto v:vertices){
            const auto shape=face::bind(v.point,scan);
            const V delta=shape.offset({.86,.62*sign,.4,.65,0.,.12});
            if(shape.lid<-1.)++lids[v.point.y>0];
            if(v.point.z<1.50)assert(delta.x==0 && delta.y==0 && delta.z==0);
            moved.push_back(v.point+delta);
        }
        assert(lids[0]>0 && lids[1]>0);
        for(size_t i=0;i<triangles.size();i+=3){
            const auto a=triangles[i],b=triangles[i+1],c=triangles[i+2];
            if(vertices[a].point.z<1.45)continue;
            const auto n=(vertices[b].point-vertices[a].point).cross(vertices[c].point-vertices[a].point);
            const auto m=(moved[b]-moved[a]).cross(moved[c]-moved[a]);
            assert(m.x*n.x+m.y*n.y+m.z*n.z>=0.);
        }
    }
}

int main(){
    guestTiming();
    streetGaze();
    carriage();
    activities();
    seating();
    for(int id=0;id<wardrobe::portraits;id++)guestEyes(id);
    binding(6,36);binding(7,9);binding(8,8);binding(9,0);
    animationBudget();
    checkOutfits();
    for(int scan:{1,2,8})for(bool brim:{true,false})checkCap(scan,brim);
    checkCap(8,true,-.667);checkCap(8,false,-.667);
    for(auto v:wardrobe::watch().data)assert(std::abs(edgeLength(v.n)-1.)<.001 && v.pos.z>1.01 && v.pos.z<1.155);
    checkCast(true);
    checkCast(false);
}

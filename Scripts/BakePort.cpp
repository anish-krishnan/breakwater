// Standalone deterministic diffuse visibility and color bleed baker.
// All wrapping, geometry and normals come from the game in metre coordinates.
#include "PortLight.h"
#include "Wharf.h"
#include "LightProbes.h"
#include "SolarVisibility.h"
#include "FacadeDetail.h"
#include "Runoff.h"
#include <array>
#include <atomic>
#include <fstream>
#include <thread>
#include <cstdio>
#include <map>
#include <unordered_map>
using namespace bw;
namespace {
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float axis(V a,int k){return k==0?a.x:k==1?a.y:a.z;}
V mul(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
V min3(V a,V b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
V max3(V a,V b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
V color(RGB rgb){return V((rgb>>16)&255,(rgb>>8)&255,rgb&255)*(1./255);}
uint8_t byte(float x){return uint8_t(limit(x*255.+.5,0,255));}
V sun(.8997,.4006,.1736);
struct Triangle { V p,a,b,mid;RGB rgb;bool emissive; };
struct Node{
    V lo{1e5,1e5,1e5},hi{-1e5,-1e5,-1e5};
    int start=0,end=0,left=-1,right=-1,split=0;
    bool visible(V origin,V inverse,float bound)const{
        const V a=mul(lo-origin,inverse),b=mul(hi-origin,inverse),l=min3(a,b),h=max3(a,b);
        return std::max(std::max(l.x,l.y),std::max(0.f,l.z))<=std::min(std::min(h.x,h.y),std::min(h.z,bound));
    }
};
std::vector<Node> tree;
std::vector<Triangle> faces;
void add(const Mesh& m,bool emissive=false){
    for(size_t j=0;j<m.data.size();j+=3){
        auto* t=m.data.data()+j;
        V a=t[0].pos,b=t[1].pos,c=t[2].pos;
        faces.push_back({a,b-a,c-a,(a+b+c)*(1./3.),t[0].rgb,emissive});
    }
}
int build(int begin,int end){
    int id=int(tree.size());
    tree.emplace_back();
    Node node;
    node.start=begin;node.end=end;
    for(int j=begin;j<end;j++){
        auto& t=faces[j];
        V a=t.p,b=a+t.a,c=a+t.b;
        node.lo=min3(node.lo,min3(a,min3(b,c)));
        node.hi=max3(node.hi,max3(a,max3(b,c)));
    }
    if(end>begin+6){
        V size=node.hi-node.lo;
        int k=size.x>size.y?0:1;
        if(size.z>axis(size,k))k=2;
        node.split=k;
        int mid=(begin+end)/2;
        std::nth_element(faces.begin()+begin,faces.begin()+mid,faces.begin()+end,[=](const Triangle& a,const Triangle& b){return axis(a.mid,k)<axis(b.mid,k);});
        node.left=build(begin,mid);
        node.right=build(mid,end);
    }
    tree[id]=node;
    return id;
}
struct Ray{
    V origin,dir,inv;
    float dist;
    int index=-1;
    Ray(V o,V d,float r):origin(o),dir(d),dist(r){
        auto reciprocal=[](float x){return 1.f/(std::abs(x)>1.e-9f?x:1.e-9f);};
        inv={reciprocal(d.x),reciprocal(d.y),reciprocal(d.z)};
    }
    template<bool any=false> void trace(int j=0){
        auto& n=tree[j];
        if(!n.visible(origin,inv,dist))return;
        if(n.left>=0){
            bool swap=axis(dir,n.split)<0;
            trace<any>(swap?n.right:n.left);
            if(any && index>=0)return;
            trace<any>(swap?n.left:n.right);
            return;
        }
        for(int k=n.start;k<n.end;k++){
            const auto& t=faces[k];
            V p=dir.cross(t.b);
            float det=dot(t.a,p);
            if(std::abs(det)<1.e-8f)continue;
            V delta=origin-t.p;
            float u=dot(delta,p)/det;
            // Both triangles can round just outside their shared diagonal.
            // Allow a small barycentric overlap to close those light leaks.
            constexpr float edge=1.e-6f;
            if(u< -edge || u>1+edge)continue;
            V q=delta.cross(t.a);
            float v=dot(dir,q)/det;
            if(v< -edge || v+u>1+edge)continue;
            float d=dot(t.b,q)/det;
            if(d>.004f&&d<dist){dist=d;index=k;if(any)return;}
        }
    }
};
template<class Func> void parallel(int total,Func fn){
    std::atomic<int> next{0};
    std::vector<std::thread> workers;
    for(int i=0;i<7;i++)workers.emplace_back([&](){
        for(;;){
            int a=next.fetch_add(128);
            if(a>=total)break;
            for(int j=a;j<std::min(a+128,total);j++)fn(j);
        }
    });
    for(auto& t:workers)t.join();
}
using Light=std::array<uint8_t,3>;
using Key=std::array<int,6>;
struct Hash{
    size_t operator()(const Key& v)const{
        size_t h=0;
        for(int i:v)h=(h*16777619U)^uint32_t(i);
        return h;
    }
};
// Sample actual luminous surfaces separately. Hemisphere rays alone miss
// small fixtures, particularly the narrow strips beneath shelves. Split long
// emitters, then gather their flux into a sparse grid of area-weighted points.
struct Lamp { V pos,flux;float area=0; };
using Cell=std::array<int,3>;
Cell cell(V p,double scale){
    return {int(std::floor(p.x*scale)),int(std::floor(p.y*scale)),int(std::floor(p.z*scale))};
}
void collect(std::map<Cell,Lamp>& grid,V a,V b,V c,V radiance,int depth=0){
    V ab=b-a,bc=c-b,ca=a-c;
    float x=dot(ab,ab),y=dot(bc,bc),z=dot(ca,ca);
    if(std::max({x,y,z})>.65f && depth<9){
        if(y>x && y>=z){V tmp=a;a=b;b=c;c=tmp;}
        else if(z>x && z>y){V tmp=c;c=b;b=a;a=tmp;}
        V mid=(a+b)*.5;
        collect(grid,a,mid,c,radiance,depth+1);
        collect(grid,mid,b,c,radiance,depth+1);
        return;
    }
    V cross=ab.cross(bc);
    float area=.5f*std::sqrt(dot(cross,cross));
    if(area<1.e-8f)return;
    V p=(a+b+c)*(1./3.);
    auto& light=grid[cell(p,2.)];
    light.area+=area;
    light.flux=light.flux+radiance*area;
    light.pos=light.pos+p*area;
}
using LightGrid=std::map<Cell,std::vector<Lamp>>;
LightGrid lights;
void gatherLights(){
    std::map<Cell,Lamp> grid;
    for(const auto& t:faces)if(t.emissive){
        V rgb=color(t.rgb);
        // Pendants light a whole room. The small opal underside radiates
        // more into it than a decorative sign of the same surface area.
        const bool shade=t.rgb==0xc4b596 || t.rgb==0xe9aa69 || t.rgb==0xf4c48a;
        const double power=t.rgb==0xffeab4?8.:shade?4.5:1.;
        collect(grid,t.p,t.p+t.a,t.p+t.b,mul(rgb,rgb)*power);
    }
    lights.clear();
    for(auto item:grid){
        Lamp l=item.second;
        l.pos=l.pos*(1./l.area);
        // A four-metre support radius. Pre-expand coarse cells to require
        // just one lookup per vertex, even in the distant skyline.
        auto lo=cell(l.pos-V(4,4,4),.25),hi=cell(l.pos+V(4,4,4),.25);
        for(int x=lo[0];x<=hi[0];++x)
            for(int y=lo[1];y<=hi[1];++y)
                for(int z=lo[2];z<=hi[2];++z)
                    lights[{x,y,z}].push_back(l);
    }
    printf("%zu local area light samples\n",grid.size());
}
V practicals(const LightGrid& grid,V p,V n,bool spherical=false){
    const auto found=grid.find(cell(p,.25));
    if(found==grid.end())return {};
    V energy;
    for(const auto& l:found->second){
        V delta=l.pos-p;
        float d2=dot(delta,delta);
        if(d2>=16 || d2<1.e-8f)continue;
        float d=std::sqrt(d2),fade=1-d2/16;
        // For an actor probe there is no fixed surface normal. Average the
        // projected emitter over a rounded, vertically oriented subject.
        float cosine=spherical?(.43f*d+.14f*std::max(delta.z,0.f)):dot(n,delta);
        if(cosine<=0)continue;
        // A finite emitter footprint regularizes the near field. Compare
        // occluder distance only up to the visible shell of a globe or strip.
        V flux=l.flux*(1.52*cosine*fade*fade/(d*(d2+.085+.68*l.area)));
        if(std::max({flux.x,flux.y,flux.z})<.004f)continue;
        Ray line(p,delta*(1./d),d-.018f);
        line.trace();
        if(line.index>=0 && !(faces[line.index].emissive && line.dist>d-.25f))continue;
        energy=energy+flux;
    }
    // Compress only the added spill so clustered fixtures retain their hue.
    return energy*(1./(1.+std::max({energy.x,energy.y,energy.z})*.98));
}

// The runtime skylight already provides the unoccluded hemisphere. Normalize
// by its directional estimate below to avoid double-lighting exposed surfaces.
V environment(V d){
    float sky=std::max(0.f,d.z),ground=std::max(0.f,-d.z);
    float facing=std::max(0.f,dot(d,sun));
    float lobe=facing*facing; lobe*=lobe;
    return V(.86,.90,.96)+V(-.12,.09,.36)*sky
           +V(-.27,-.37,-.49)*ground+V(.83,.37,.075)*(lobe*lobe);
}
// Secondary paths use a separate low-discrepancy sequence. Reuse the
// sequence across receivers so adjacent probes do not flicker between hues.
V cosineSample(int i){
    const double u=std::fmod(.5+(i+1)*.569840290998,1.);
    const double angle=2*pi*(i+1)*.754877666247;
    return {std::sqrt(u)*std::cos(angle),std::sqrt(u)*std::sin(angle),std::sqrt(1.-u)};
}
V hemisphere(V normal,V sample){
    V x=normal.cross(std::abs(normal.z)<.9?V(0,0,1):V(1,0,0)).unit();
    return x*sample.x+normal.cross(x)*sample.y+normal*sample.z;
}
float falloff(float distance,float range){
    float t=distance/range;
    return (1-t*t)/(1+1.42f*t);
}
struct SurfaceHit {
    V point,normal,albedo;
    bool emissive;
    explicit SurfaceHit(const Ray& r){
        const auto& t=faces[r.index];
        normal=t.a.cross(t.b).unit();
        if(dot(normal,r.dir)>0)normal=normal*(-1.);
        point=r.origin+r.dir*r.dist+normal*.015;
        V c=color(t.rgb);
        albedo=mul(c,c);
        emissive=t.emissive;
    }
    float sunlit()const{
        float incidence=dot(normal,sun);
        if(incidence<=.04f || emissive)return 0;
        Ray shadow(point,sun,110);
        shadow.trace<true>();
        return shadow.index<0?incidence:0.f;
    }
};
V sunColor(1.1,.76,.44);
// One cosine-weighted path per primary sample. A wall in shade can still
// receive warm light from a sunlit return, or from a fixture around a corner.
// The fixture grid already estimates direct emission at the receiver.
V bounce(const SurfaceHit& hit,V sample){
    constexpr float radius=6.f;
    V d=hemisphere(hit.normal,sample);
    V incident=mul(environment(d),V(.22,.235,.26));
    Ray path(hit.point,d,radius);
    path.trace();
    if(path.index>=0){
        SurfaceHit other(path);
        V source=other.emissive?other.albedo*1.35:
            mul(other.albedo,V(.18,.20,.24)*(.83+.36*other.normal.z)+sunColor*other.sunlit());
        incident=incident+(source-incident)*falloff(path.dist,radius);
    }
    return incident;
}
V blockedLight(const Ray& ray,V sky,float range,V sample){
    SurfaceHit hit(ray);
    // Reserve diffuse transport for real reflectors. Emissive triangles
    // already contribute through the visibility-tested area light pass.
    V returned;
    if(!hit.emissive){
        V incident=bounce(hit,sample)+sunColor*hit.sunlit();
        returned=mul(hit.albedo,incident);
    }
    return (sky-returned)*falloff(ray.dist,range);
}
struct Direction { V primary,secondary; };
V indirect(V p,V n,const std::vector<Direction>& basis,float range,float strength){
    V x=n.cross(std::abs(n.z)<.9?V(0,0,1):V(1,0,0)).unit(),y=n.cross(x);
    V reference,loss;
    float contact=0;
    for(auto& path:basis){
        V w=path.primary;
        V d=x*w.x+y*w.y+n*w.z;
        V sky=environment(d);
        reference=reference+sky;
        Ray ray(p,d,range);
        ray.trace();
        if(ray.index<0)continue;
        loss=loss+blockedLight(ray,sky,range,path.secondary);
        // Short-range occlusion under lips and between adjacent surfaces.
        // Emissive fixtures should brighten their own mounts.
        if(ray.dist<.45f && !faces[ray.index].emissive){
            const float nearWeight=1.f-ray.dist/.45f;
            contact+=nearWeight*nearWeight;
        }
    }
    V blocked(loss.x/reference.x,loss.y/reference.y,loss.z/reference.z);
    const float cavity=basis.empty()?1.f:1.f-.24f*contact/basis.size();
    return (V(1,1,1)-blocked*strength)*cavity+practicals(lights,p,n);
}
void bake(const char* label,Mesh& m,int samples,float radiusLimit,float strength){
    std::unordered_map<Key,int,Hash> coords;
    std::vector<int> unique,indices;
    for(const auto& v:m.data){
        Key key={};
        for(int k=0;k<3;k++){
            key[k]=int(std::round(axis(v.pos,k)*400));
            key[k+3]=int(std::round(axis(v.n,k)*96));
        }
        auto [it,fresh]=coords.emplace(key,int(unique.size()));
        if(fresh)unique.push_back(int(indices.size()));
        indices.push_back(it->second);
    }
    std::vector<Light> buf(unique.size());
    std::vector<Direction> basis;
    for(int k=0;k<samples;k++){
        double a=k*2.3999632297,r=std::sqrt((k+.5)/samples);
        basis.push_back({V(r*std::cos(a),r*std::sin(a),std::sqrt(1.-r*r)),cosineSample(k)});
    }
    parallel(int(unique.size()),[&](int k){
        auto& point=m.data[unique[k]];
        V n=point.n.unit(),origin=point.pos+n*.023;
        V lit=indirect(origin,n,basis,radiusLimit,strength)*(lightingWhite/255.);
        buf[k]={byte(lit.x),byte(lit.y),byte(lit.z)};
    });
    std::string path=std::string("Content/Lighting/")+label+".bwl";
    std::ofstream out(path,std::ios::binary);
    for(uint32_t q:{lightingVersion,topology(m)})for(int i=3;i>=0;i--)out.put(char(q>>(8*i)));
    for(int i:indices)out.write(reinterpret_cast<const char*>(buf[i].data()),3);
    out.close();
    std::ifstream f(path,std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
    if(!applyLighting(m,bytes.data(),bytes.size()))std::abort();
    double total=0;
    for(auto& c:buf)total+=c[1]/lightingWhite;
    printf("%s: %zu samples x %d rays. Mean green irradiance %.3f\n",label,unique.size(),samples,total/unique.size());
    fflush(stdout);
}
// One small local reflection atlas, sampled by the glazed surfaces in the
// foreground. The analytic sun remains in the light, outside the atlas.
void panorama(bool bay=false,bool sf=false){
    constexpr int w=1024;
    const int h=bay?1024:512;
    std::ifstream file(sf?"Build/Lighting/T_WharfSky.tga":"Build/T_Sunset.tga",std::ios::binary);
    std::vector<uint8_t> sky(3072*1024*3);
    file.seekg(18);file.read(reinterpret_cast<char*>(sky.data()),sky.size());
    if(!file)std::abort();
    std::vector<Light> img(w*h);
    parallel(w*h,[&](int index){
        V avg;
        for(double du:{.25,.75})for(double dv:{.25,.75}){
            double u=(index%w+du)/w,v=(index/w+dv)/h;
            double a=(u-.5)*2*pi,e=(.5-v)*pi;
            V d(std::cos(a)*std::cos(e),std::sin(a)*std::cos(e),std::sin(e));
            if(bay){
                // Inverse of the shader's stereographic projection. Pad the
                // horizon on every side to avoid a hard border in lower mips.
                const double x=(u-.5)/.47,y=(v-.5)/.47,r2=x*x+y*y;
                d=V(2*x,2*y,std::max(0.,1.-r2)).unit();
                u=.5+std::atan2(d.y,d.x)/(2*pi);
                e=std::asin(limit(d.z,0.,1.));
            }
            const auto center=sf?(bay?V(-93.,-15.,-.85):V(40.,1.,1.95)):
                                 (bay?V(60.,-50.,-1.50):V(35.,1.,1.95));
            Ray ray(center,d,bay?880:360);
            ray.trace();
            int pixel=(std::min(1023,int((turn-e)/(turn+.2)*1024))*3072+int(u*3072)%3072)*3;
            V rgb=V(sky[pixel+2],sky[pixel+1],sky[pixel])*(1./255);
            if(d.z<0)rgb=V(.218,.247,.266);
            if(ray.index>=0){
                const auto& surface=faces[ray.index];
                V n=surface.a.cross(surface.b).unit();
                if(dot(n,d)>0)n=n*(-1);
                const V p=ray.origin+d*ray.dist;
                Ray shadow(p+n*.018,sun,85);
                shadow.trace<true>();
                double sunlit=shadow.index<0?std::max(0.f,dot(n,sun)):0.;
                double ambient=.62+.14*n.z;
                rgb=mul(color(surface.rgb),V(ambient+.62*sunlit,ambient+.52*sunlit,ambient+.35*sunlit+.065));
                if(surface.emissive)rgb=color(surface.rgb)*1.48;
                if(surface.rgb==glass)rgb=rgb+V(.12,.16,.21);
                rgb=rgb+V(.43,.48,.51)*limit(ray.dist/(bay?1650.:650.),0.,.48);
            }
            avg=avg+rgb*.25;
        }
        img[index]={byte(avg.z),byte(avg.y),byte(avg.x)};
    });
    std::ofstream out(sf?(bay?"Build/Lighting/T_WharfBay.tga":"Build/Lighting/T_WharfMarina.tga"):
                          (bay?"Build/Lighting/T_Bay.tga":"Build/Lighting/T_Marina.tga"),std::ios::binary);
    uint8_t header[18]={0,0,2};
    header[13]=w/256;header[15]=h/256;header[16]=24;header[17]=32;
    out.write(reinterpret_cast<const char*>(header),18);
    out.write(reinterpret_cast<const char*>(img.data()),img.size()*3);
    if(!out)std::abort();
}
#include "ActorLight.inl"
#include "SolarVisibility.inl"
#include "StreetLight.inl"
#include "WharfMirror.inl"
}
int main(int argc,char** argv){
    const bool mirrors=argc==2 && std::string(argv[1])=="--wharf-mirror";
    if(mirrors || (argc==2 && std::string(argv[1])=="--wharf")){
        sun=SolarVisibility::axis(true);
        // Brighter afternoon key for indirect light and reflected surfaces.
        sunColor=V(1.25,1.09,.90);
        bw::wharf::Scene district;
        district.build();
        for(auto* part:{&district.solid,&district.panes,&district.hardware,&district.paving,&district.street})add(*part);
        add(district.stems);
        add(district.fronds);
        // The raster shadow pass tests every leaf texel. Only take one
        // in six sprays as an opaque proxy in the diffuse hemisphere.
        Mesh subset;
        for(size_t i=0;i<district.leaves.data.size();i+=72)
            subset.data.insert(subset.data.end(),district.leaves.data.begin()+i,district.leaves.data.begin()+i+12);
        add(subset);
        add(district.lamps,true);
        build(0,int(faces.size()));
        bakeWharfMirror();
        if(mirrors)return 0;
        gatherLights();
        bake("WharfSolid",district.solid,32,8.5f,.84f);
        bake("WharfHardware",district.hardware,20,5.f,.76f);
        bake("WharfStreet",district.street,36,9.f,.75f);
        bake("WharfPaving",district.paving,32,6.f,.73f);
        bake("WharfPanes",district.panes,16,4.f,.67f);
        panorama(false,true);
        panorama(true,true);
        bakeStreet(false,true);
        bakeStreet(true,true);
        bakeSun(true);
        bakeActors(true);
        return 0;
    }
    const bool waterOnly=argc==2 && std::string(argv[1])=="--water-only";
    const bool roadOnly=argc==2 && std::string(argv[1])=="--road-only";
    if(argc!=1 && !waterOnly && !roadOnly)return 2;
    Mesh stems,leaves,walls,lamps,windows,yard,coastline,beacons,glasswork;
    // Build the reflection environment without the central island. Reuse
    // the horizon for the standard bake after clearing the temporary BVH.
    buildHorizon(coastline,beacons,glasswork);
    if(!roadOnly){
        add(coastline);add(glasswork);add(beacons);
        build(0,int(faces.size()));
        panorama(true);
        if(waterOnly)return 0;
        faces.clear();tree.clear();
    }
    Mesh island=street(false,false,&stems,&leaves);
    Mesh hardware,roomGlass;
    buildBlock(walls,lamps,windows,yard,&roomGlass);
    facadeDetail(hardware,lamps,windows);
    // The transparent room layer does not block daylight or reflection rays.
    for(const auto* mesh:{&island,&stems,&leaves,&walls,&windows,&yard,&coastline,&glasswork,&hardware})add(*mesh);
    add(lamps,true);
    build(0,int(faces.size()));
    bakeStreet();
    if(roadOnly)return 0;
    bakeSun();
    gatherLights();
    bakeActors();
    bakeStreet(true);
    printf("Scene: %zu triangles, %zu BVH nodes\n",faces.size(),tree.size());
    panorama();
    bake("Island",island,48,4.7f,.73f);
    bake("Stems",stems,22,3.5f,.62f);
    bake("Leaves",leaves,14,2.8f,.54f);
    bake("Blocks",walls,56,8.5f,.86f);
    bake("Hardware",hardware,44,7.f,.82f);
    bake("Windows",windows,22,3.8f,.68f);
    bake("Coast",coastline,18,18.f,.68f);
    bake("Bays",glasswork,16,14.f,.56f);
    return 0;
}

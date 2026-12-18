// Offline Mac geometry review. Uses the exact district meshes, camera positions
// in metres and the local sunset, material maps and lighting if present. This
// software renderer is for visual checks, never a benchmark for Unreal or iOS.
// clang++ -O3 -std=c++17 -ISource/Breakwater Scripts/WharfPreview.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o BuildOutput/Wharf/preview
// Run from project root: BuildOutput/Wharf/preview [width] [single view name]
#include "Wharf.h"
#include "WharfPCC.h"
#include "PortLight.h"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <thread>

namespace {
using bw::V;
using bw::Mesh;
using bw::RGB;
using std::vector;
const V light=V(-.746733,.466608,.473991).unit();
const V white(1,1,1),up(0,0,1);
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V mul(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
V mix(V a,V b,float t){return a+(b-a)*t;}
float sat(float x){return std::clamp(x,0.f,1.f);}
float sq(float t){return t*t;}
float pow5(float f){return sq(sq(f))*f;}
V rgb(RGB c){return V((c>>16)&255,(c>>8)&255,c&255);}
unsigned hash(unsigned x,unsigned y){
    unsigned a=x*0x85ebca6bU+y*0x9e3779b9U;
    a^=a>>16;a*=0x7feb352dU;a^=a>>15;
    return a;
}
float noise(float x,float y){
    int i=int(std::floor(x)),j=int(std::floor(y));
    float u=x-i,v=y-j;
    u=u*u*(3-2*u);v=v*v*(3-2*v);
    return ((1-v)*((1-u)*hash(i,j)+u*hash(i+1,j))+v*((1-u)*hash(i,j+1)+u*hash(i+1,j+1)))/4294967296.f;
}

CFURLRef url(const std::string& path){
    return CFURLCreateFromFileSystemRepresentation(nullptr,reinterpret_cast<const UInt8*>(path.c_str()),path.size(),false);
}
struct Map {
    int w=0,h=0;
    vector<uint8_t> bytes;
    bool read(const std::string& path){
        auto file=url(path);
        auto source=CGImageSourceCreateWithURL(file,nullptr);
        CFRelease(file);
        if(!source)return false;
        auto image=CGImageSourceCreateImageAtIndex(source,0,nullptr);
        CFRelease(source);
        if(!image)return false;
        w=std::min<size_t>(CGImageGetWidth(image),3072);
        h=std::min<size_t>(CGImageGetHeight(image),2048);
        bytes.resize(w*h*4);
        auto color=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(bytes.data(),w,h,8,4*w,color,kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(color);
        CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
        CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
        CGContextRelease(ctx);CGImageRelease(image);
        return true;
    }
    V sample(float u,float v)const{
        if(!w)return {128,128,128};
        int i=int((u-std::floor(u))*w)%w,j=int((v-std::floor(v))*h)%h;
        const auto* p=&bytes[(j*w+i)*4];
        return V(p[0],p[1],p[2]);
    }
    float detail(float u,float v)const{
        if(!w)return 1.f;
        return std::clamp(1.f+(sample(u,v).y-mean)*.007f,.44f,1.46f);
    }
    float mean=128;
    void surface(const std::string& name){
        if(!read("Build/Surfaces/T_"+name+"_Color.jpg"))return;
        double sum=0;
        for(size_t i=1;i<bytes.size();i+=4)sum+=bytes[i];
        mean=float(4*sum/bytes.size());
    }
    bool write(const std::string& path)const{
        auto file=url(path);
        auto dest=CGImageDestinationCreateWithURL(file,CFSTR("public.png"),1,nullptr);
        CFRelease(file);
        if(!dest)return false;
        auto provider=CGDataProviderCreateWithData(nullptr,bytes.data(),bytes.size(),nullptr);
        auto color=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto image=CGImageCreate(w,h,8,24,w*3,color,kCGImageAlphaNone,provider,nullptr,false,kCGRenderingIntentDefault);
        CGImageDestinationAddImage(dest,image,nullptr);
        bool ok=CGImageDestinationFinalize(dest);
        CGImageRelease(image);CGColorSpaceRelease(color);CGDataProviderRelease(provider);CFRelease(dest);
        return ok;
    }
} sunset,pavers,road,plaster;
V sky(V dir){
    const float a=std::atan2(dir.y,dir.x),h=std::asin(std::clamp(dir.z,-1.f,1.f));
    V c=sunset.sample(.5+a/(2*bw::pi),(.5*bw::pi-std::max(-.19f,h))/(bw::pi*.5+.2))*(1./255.);
    float glare=std::max(0.f,dot(dir,light));
    return mul(c,c)*1.38+V(1.,.78,.52)*(std::pow(glare,400.f)*.44+std::pow(glare,28500.f)*5.);
}
V fog(V c,V dir,float dist){
    const float f=1.f-std::exp(-.0022f*dist);
    return mix(c,mix(V(.47,.52,.65),V(.93,.60,.42),pow5(sat(dot(dir,light)))),f);
}

enum Kind{Building,Hardware,Pane,Window,Street,Walk,Water,Emission,Coach};
struct Tri {
    const bw::Vertex* v;
    V a,b,c,mid,normal,albedo;
    Kind kind;
};
vector<Tri> triangles;
void put(const Mesh& mesh,Kind kind){
    for(size_t i=0;i+2<mesh.data.size();i+=3){
        const auto* v=&mesh.data[i];
        V a=v[0].pos,b=v[1].pos,c=v[2].pos,color=rgb(v[0].rgb)*(1./255.);
        V n=(b-a).cross(c-a);
        if(dot(n,n)<1.e-17f)continue;
        triangles.push_back({v,a,b-a,c-a,(a+b+c)*(1./3.),n.unit(),mul(color,color),kind});
    }
}
void readLight(Mesh& mesh,const std::string& name){
    std::ifstream in("Content/Lighting/Wharf"+name+".bwl",std::ios::binary);
    vector<uint8_t> bytes(mesh.data.size()*3+8);
    bool valid=in.read((char*)bytes.data(),bytes.size()) && in.peek()==EOF && bw::applyLighting(mesh,bytes.data(),bytes.size());
    std::printf("%s: %zu faces, %s\n",name.c_str(),mesh.data.size()/3,valid?"baked":"preview ambient");
}

// Secondary rays for cast shadows and first-bounce reflections. Transparent
// window triangles participate in screen coverage but never block the sun.
float nth(V v,int k){return k==0?v.x:k==1?v.y:v.z;}
V smaller(V a,V b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
V larger(V a,V b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
struct Bounds {
    V lo{1e6,1e6,1e6},hi{-1e6,-1e6,-1e6};
    int first=0,last=0,left=-1,right=-1,axis=0;
};
vector<Bounds> nodes;
int divide(int first,int last){
    Bounds node;
    int index=int(nodes.size());
    nodes.push_back(node);
    for(int i=first;i<last;i++){
        const Tri& t=triangles[i];
        node.lo=smaller(node.lo,smaller(t.a,smaller(t.a+t.b,t.a+t.c)));
        node.hi=larger(node.hi,larger(t.a,larger(t.a+t.b,t.a+t.c)));
    }
    if(last-first<7){node.first=first;node.last=last;}
    else {
        V size=node.hi-node.lo;
        int k=size.x>size.y?0:1;
        if(size.z>nth(size,k))k=2;
        int mid=(first+last)/2;
        std::nth_element(triangles.begin()+first,triangles.begin()+mid,triangles.begin()+last,
                         [k](const Tri& a,const Tri& b){return nth(a.mid,k)<nth(b.mid,k);});
        node.left=divide(first,mid);
        node.right=divide(mid,last);
        node.axis=k;
    }
    nodes[index]=node;
    return index;
}
struct Ray {
    V o,d,inv;
    float dist;
    int id=-1;
    Ray(V origin,V dir,float range):o(origin),d(dir),dist(range){
        auto r=[](float f){return std::abs(f)<1.e-10f?1.e10f:1.f/f;};
        inv=V(r(d.x),r(d.y),r(d.z));
    }
    template<bool shadow> void trace(int idx=0){
        const Bounds& n=nodes[idx];
        V a=mul(n.lo-o,inv),b=mul(n.hi-o,inv),l=smaller(a,b),h=larger(a,b);
        if(std::max(std::max(l.x,l.y),std::max(0.f,l.z))>std::min(std::min(h.x,h.y),std::min(h.z,dist)))return;
        if(n.left>=0){
            bool flip=nth(d,n.axis)<0;
            trace<shadow>(flip?n.right:n.left);
            if(shadow && id>=0)return;
            trace<shadow>(flip?n.left:n.right);
            return;
        }
        for(int i=n.first;i<n.last;++i){
            const Tri& t=triangles[i];
            if(t.kind==Window || t.kind==Water)continue;
            V p=d.cross(t.c);
            float det=dot(t.b,p);
            if(std::abs(det)<1.e-9f)continue;
            V a=o-t.a;
            float u=dot(a,p)/det;
            if(u<0||u>1)continue;
            V q=a.cross(t.b);
            float v=dot(d,q)/det;
            if(v<0||u+v>1)continue;
            float z=dot(t.c,q)/det;
            if(z>.001f && z<dist){dist=z;id=i;if(shadow)return;}
        }
    }
};
V reflection(V origin,V direction){
    Ray ray(origin,direction,230.f);
    ray.trace<false>();
    if(ray.id<0)return sky(direction);
    auto& t=triangles[ray.id];
    float intensity=t.kind==Emission?2.f:.31f+.58f*std::max(0.f,dot(t.normal,light));
    return fog(t.albedo*intensity,direction,ray.dist);
}

struct View{const char* name;V eye,target;float degrees;};
struct Pixel{float inverse=0,u=0,v=0;int id=-1;};
struct Projected{V pos;float u,v;};
struct Image {
    int w,h;
    float focal;
    V eye,dir,right,top;
    vector<Pixel> opaque,windows;
    Image(int width,int height,const View& cam):w(width),h(height),eye(cam.eye),opaque(w*h),windows(w*h){
        focal=.5f*w/std::tan(cam.degrees*bw::pi/360);
        dir=(cam.target-eye).unit();
        right=up.cross(dir).unit();
        top=dir.cross(right);
    }
    V coord(V p)const{
        V delta=p-eye;
        return {dot(delta,right),dot(delta,top),dot(delta,dir)};
    }
    V direction(int x,int y)const{
        return dir+right*((x+.5-w*.5)/focal)+top*((h*.5-y-.5)/focal);
    }
    V screen(V p)const{
        return {w*.5+focal*p.x/p.z-.5,h*.5-focal*p.y/p.z-.5,1.f/p.z};
    }
    void fill(Projected a,Projected b,Projected c,int id){
        V p=screen(a.pos),q=screen(b.pos),r=screen(c.pos);
        V lo=smaller(p,smaller(q,r)),hi=larger(p,larger(q,r));
        int x0=std::max(0,int(std::ceil(lo.x))),x1=std::min(w-1,int(std::floor(hi.x)));
        int y0=std::max(0,int(std::ceil(lo.y))),y1=std::min(h-1,int(std::floor(hi.y)));
        if(x1<x0 || y1<y0)return;
        const float area=(q.y-r.y)*(p.x-r.x)+(r.x-q.x)*(p.y-r.y);
        if(std::abs(area)<1.e-8f)return;
        auto& layer=triangles[id].kind==Window?windows:opaque;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            float pa=((q.y-r.y)*(x-r.x)+(r.x-q.x)*(y-r.y))/area;
            float pb=((r.y-p.y)*(x-r.x)+(p.x-r.x)*(y-r.y))/area;
            float pc=1-pa-pb;
            if(std::min(pa,std::min(pb,pc))<-.000002f)continue;
            Pixel& dst=layer[y*w+x];
            pa*=p.z;pb*=q.z;pc*=r.z;
            float inv=pa+pb+pc;
            if(inv<=dst.inverse)continue;
            dst={inv,(pa*a.u+pb*b.u+pc*c.u)/inv,(pa*a.v+pb*b.v+pc*c.v)/inv,id};
        }
    }
    void raster(){
        // Clip against the near plane in eye space, carrying the original
        // vertex weights through the cut for perspective-correct irradiance.
        constexpr float near=.08f;
        for(size_t i=0;i<triangles.size();++i){
            const auto* t=triangles[i].v;
            Projected v[]={{coord(t[0].pos),0,0},{coord(t[1].pos),1,0},{coord(t[2].pos),0,1}},poly[4];
            int n=0;
            for(int j=0;j<3;++j){
                auto a=v[j],b=v[(j+1)%3];
                if(a.pos.z>=near)poly[n++]=a;
                if((a.pos.z>=near)!=(b.pos.z>=near)){
                    float t=(near-a.pos.z)/(b.pos.z-a.pos.z);
                    poly[n++]={mix(a.pos,b.pos,t),a.u+t*(b.u-a.u),a.v+t*(b.v-a.v)};
                }
            }
            for(int k=2;k<n;++k)fill(poly[0],poly[k-1],poly[k],int(i));
        }
    }

    float ao(int x,int y,V n,V delta,float z)const{
        // Local contact occlusion. Reject coplanar samples and disocclusions.
        float radius=std::clamp(.75f*focal/z,2.f,96.f),sum=0;
        static constexpr int taps=12;
        static const auto kernel=[](){
            std::array<V,taps> k;
            for(int i=0;i<taps;++i){
                double a=i*2.39996;
                k[i]=V(std::cos(a),std::sin(a),0)*(.06+.94*sq((i+.5)/taps));
            }
            return k;
        }();
        for(V k:kernel){
            int xx=x+int(std::round(k.x*radius)),yy=y+int(std::round(k.y*radius));
            if(xx<0||xx>=w||yy<0||yy>=h)continue;
            float q=opaque[yy*w+xx].inverse;
            if(q<=0)continue;
            V d=direction(xx,yy)*(1.f/q)-delta;
            float d2=dot(d,d);
            if(d2>1.f || d2<.000004f)continue;
            sum+=sat(dot(n,d)/std::sqrt(d2)-.065f)*(1.f-d2);
        }
        return std::max(.34f,1.f-2.1f*sum/taps);
    }

    V shade(int x,int y)const{
        const Pixel& hit=opaque[y*w+x];
        const Pixel& glass=windows[y*w+x];
        V vec=direction(x,y),ray=vec.unit(),col;
        if(hit.id<0)col=sky(ray);
        else{
            const Tri& t=triangles[hit.id];
            float z=1.f/hit.inverse;
            V delta=vec*z,p=eye+delta,n=t.normal;
            if(dot(n,ray)>0)n=n*-1;
            float dist=dot(delta,ray);
            if(t.kind==Water){
                float a=p.x*.64f+p.y*.31f,b=p.y*3.3f-p.x*.48f;
                V normal=V(.09*(noise(a,b)-.5)+.045*(noise(3*a,4*b)-.5),
                           .21*(noise(a+2,b+.46)-.5)+.07*(noise(a*4+1,b*7)-.5),1).unit();
                float cosI=sat(-dot(normal,ray));
                V reflected=reflection(p+up*.015,ray+normal*(2*cosI));
                col=mix(V(.027,.121,.143),mul(reflected,V(.81,.92,1)),.26+.67*pow5(1-cosI));
            }else if(t.kind==Emission){
                col=t.albedo*2.25;
            }else{
                auto irradiance=[&](int i){
                    RGB c=t.v[i].irradiance;
                    return rgb(c)*bw::irradianceScale(c);
                };
                V indirect=irradiance(0)*(1-hit.u-hit.v)+irradiance(1)*hit.u+irradiance(2)*hit.v;
                float contact=ao(x,y,n,delta,z);
                V lit=mul(indirect,V(.43,.46,.56))*(contact*(.96+.21*n.z));
                float nl=dot(n,light);
                if(nl>0){
                    Ray test(p+n*.004,light,180);
                    test.trace<true>();
                    if(test.id<0)lit=lit+V(1.26,.88,.57)*nl;
                }
                V albedo=t.albedo;
                if(dist<110.f){
                    float fine=1.f;
                    if(t.kind==Street)fine=road.detail(p.x/4.2,p.y/4.2);
                    else if(t.kind==Walk)fine=pavers.detail(p.x/4.1,p.y/4.1);
                    else if(t.kind==Building)fine=plaster.detail((p.x+p.y)/4.2,(std::abs(n.z)>.7?p.y:-p.z)/4.2);
                    albedo=albedo*(1+(fine-1)*sat(1.4f-dist*.014f));
                }
                col=mul(albedo,lit);
                bool pane=t.kind==Pane || (t.kind==Coach && t.v->rgb==bw::glass);
                if(pane || (t.kind==Coach && t.v->rgb==0xe75b28)){
                    float f=pow5(1.f+dot(ray,n));
                    col=mix(col,reflection(p+n*.007,ray-n*(2*dot(n,ray))),(pane?.3:.06)+.56*f);
                }
            }
            col=fog(col,ray,dist);
        }
        if(glass.inverse>hit.inverse){
            const Tri& pane=triangles[glass.id];
            V n=pane.normal;
            if(dot(ray,n)>0)n=n*-1;
            V point=eye+vec*(1.f/glass.inverse);
            float reflectance=.17f+.66f*pow5(1+dot(n,ray));
            V image=reflection(point+n*.008,ray-n*(2*dot(n,ray)));
            col=mix(mul(col,V(.76,.86,.91)),image,reflectance)+pane.albedo*.047;
        }
        return col;
    }

    Map finish(int factor)const{
        Map dst;
        dst.w=w/factor;dst.h=h/factor;
        dst.bytes.resize(dst.w*dst.h*3);
        std::atomic<int> row(0);
        auto worker=[&](){
            for(int y;(y=row.fetch_add(1))<dst.h;)for(int x=0;x<dst.w;++x){
                V c;
                for(int j=0;j<factor;++j)for(int i=0;i<factor;++i)c=c+shade(x*factor+i,y*factor+j);
                float radius=sq(float(x)/dst.w-.5f)+sq(float(y)/dst.h-.5f);
                c=c*((1.-.36*radius)/(factor*factor));
                float dither=(hash(x,y)&255)/256.f;
                auto encode=[&](float v){
                    v=std::max(v,0.f);
                    float film=v*(1.68f*v+.59f)/(v*(1.55f*v+.88f)+.51f);
                    return uint8_t(255.f*std::sqrt(sat(film))+dither);
                };
                auto p=&dst.bytes[3*(y*dst.w+x)];
                p[0]=encode(c.x);p[1]=encode(c.y);p[2]=encode(c.z);
            }
        };
        std::thread a(worker),b(worker),c(worker);
        worker();a.join();b.join();c.join();
        return dst;
    }
};
} // namespace

int main(int argc,char** argv){
    const int width=argc>1?std::clamp(std::atoi(argv[1]),320,1920):1440;
    const int height=width*9/16;
    const int samples=width<1000?1:2;
    const std::string folder="BuildOutput/Wharf/";
    std::filesystem::create_directories(folder);
    if(!sunset.read("Build/Lighting/T_WharfSky.tga")){std::fprintf(stderr,"Missing sunset texture\n");return 2;}
    road.surface("Road015C");pavers.surface("PavingStones149");plaster.surface("Plaster001");
    bw::wharf::Scene scene;
    scene.build();
    readLight(scene.solid,"Solid");readLight(scene.hardware,"Hardware");readLight(scene.panes,"Panes");
    readLight(scene.street,"Street");readLight(scene.paving,"Paving");
    put(scene.solid,Building);put(scene.glass,Window);put(scene.panes,Pane);
    put(scene.hardware,Hardware);put(scene.street,Street);put(scene.paving,Walk);
    put(scene.stems,Hardware);put(scene.fronds,Hardware);
    put(scene.lamps,Emission);put(scene.water,Water);
    Mesh car=bw::coupe();
    for(auto& vertex:car.data)vertex.pos=V(86-vertex.pos.x,-1.45-vertex.pos.y,vertex.pos.z+bw::wharfGrade(86.,-1.45));
    put(car,Coach);
    Mesh carBody,carLamps,carPanes;
    bw::wharfPCC(carBody,carLamps,carPanes);
    for(auto* mesh:{&carBody,&carLamps,&carPanes})for(auto& vertex:mesh->data)
        vertex.pos=V(-149.6-vertex.pos.y,85+vertex.pos.x,vertex.pos.z+bw::wharfGrade(-149.6,85.+vertex.pos.x));
    put(carBody,Coach);put(carLamps,Emission);put(carPanes,Pane);
    divide(0,int(triangles.size()));
    const View views[]={
        {"Taylor",{-4,5.7,1.74},{6,-9,5.08},64},
        {"Bakery",{61,6,1.76},{86,-11.5,5.25},73},
        {"Shops",{.1,-4.6,1.81},{24,9,4.86},71},
        {"Jefferson",{93,-1.45,2.37},{73,-1.45,1.55},77},
        {"Lagoon",{-104,-38,1.88},{-78,-21,1.86},69},
        {"Jones",{-155,102,1.75},{-149.6,85,1.72},66},
        {"District",{-196,-227,164},{3,37,.1},66}
    };
    bool rendered=false;
    for(const auto& view:views){
        if(argc>2 && std::string(argv[2])!=view.name)continue;
        const auto start=std::chrono::steady_clock::now();
        Image frame(width*samples,height*samples,view);
        frame.raster();
        auto img=frame.finish(samples);
        if(!img.write(folder+view.name+".png"))return 3;
        double duration=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        std::printf("%s.png | %d x %d | %.2fs software render\n",view.name,width,height,duration);
        std::fflush(stdout);
        rendered=true;
    }
    return rendered?0:4;
}

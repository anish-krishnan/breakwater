// Offline reflection figures. Run from the project root on macOS.
// clang++ -std=c++17 -O2 -ISource/Breakwater Scripts/WharfFigures.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o BuildOutput/Wharf/figures
// BuildOutput/Wharf/figures
//
// Tile = model*96 + pose*8 + view, in top-left row order. Tile 0 of each
// view set is the unmodified stance. Walk samples are taken at normalized
// bw::life::cycle phase (pose-1)/8. The left heel lands at phase zero.
// Eight directions starting at +X, increasing toward +Y. No mirror here.
// Illumination is a soft approximation for shop glass. The cast's original
// clothes are retained, without per-instance dye, accessories or gestures.
#include "Life.h"
#include "BindPose.h"
#include "Wardrobe.h"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <array>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>

namespace {
using bw::V;
using Byte=std::uint8_t;
using Pixel=std::array<Byte,4>;
using std::vector;
constexpr int width=2048,height=4096,cols=32,tileW=64,tileH=128;
constexpr int samples=4,w=tileW*samples,h=tileH*samples;
constexpr int cast=bw::wardrobe::castCount;
static_assert(cast==10 && width==cols*tileW && height==32*tileH);
constexpr float halfWidth=.72f,top=1.96f,bottom=-.10f;
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V rgbProduct(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
float sat(float a){return std::clamp(a,0.f,1.f);}
void require(bool ok,const std::string& what){
    if(!ok)throw std::runtime_error(what);
}

struct Color {
    float linear[256];
    Color(){
        for(int i=0;i<256;i++){
            float t=i/255.f;
            linear[i]=t<=.04045f?t/12.92f:std::pow((t+.055f)/1.055f,2.4f);
        }
    }
    static Byte srgb(float t){
        return Byte(255.f*(t<=.0031308f?12.92f*t:1.055f*std::pow(t,1.f/2.4f)-.055f)+.5f);
    }
};
const Color transfer;

struct Image {
    int sx,sy;
    vector<Pixel> rgba;
    explicit Image(const std::string& path){
        auto url=CFURLCreateFromFileSystemRepresentation(nullptr,
            reinterpret_cast<const UInt8*>(path.data()),path.size(),false);
        require(url,path);
        auto source=CGImageSourceCreateWithURL(url,nullptr);
        CFRelease(url);
        require(source,path);
        auto image=CGImageSourceCreateImageAtIndex(source,0,nullptr);
        CFRelease(source);
        require(image,path);
        sx=int(CGImageGetWidth(image));
        sy=int(CGImageGetHeight(image));
        if(sx<1 || sy<1 || sx>4096 || sy>4096){
            CGImageRelease(image);
            throw std::runtime_error("unexpected dimensions in "+path);
        }
        rgba.resize(sx*sy);
        auto color=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(rgba.data(),sx,sy,8,4*sx,color,kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(color);
        if(ctx)CGContextDrawImage(ctx,CGRectMake(0,0,sx,sy),image);
        CGImageRelease(image);
        require(ctx,path);
        CGContextRelease(ctx);
    }
    // glTF and these JPEG rows both start at the top. Four samples on
    // each pixel axis retain small details across seams in the UV islands.
    const Pixel& at(float u,float v)const{
        return rgba[std::clamp(int(v*sy),0,sy-1)*sx+std::clamp(int(u*sx),0,sx-1)];
    }
};

struct Vertex {
    V p,n;
    float u,v;
    Byte bones[4];
    float weight[4];
};
static_assert(sizeof(Vertex)==52);
struct Model {
    vector<Vertex> vertices;
    vector<std::uint32_t> indices;
    Image color,orm;
    explicit Model(const std::string& name):
        color("Build/Crowd/T_"+name+".jpg"),orm("Build/Crowd/T_"+name+"_ORM.jpg"){
        std::ifstream file("Content/Crowd/"+name+".bwc",std::ios::binary);
        std::uint32_t n=0,m=0;
        file.read(reinterpret_cast<char*>(&n),4).read(reinterpret_cast<char*>(&m),4);
        require(n && m && m%3==0 && n<=100000 && m<=600000,name+" mesh header");
        vertices.resize(n);
        indices.resize(m);
        file.read(reinterpret_cast<char*>(vertices.data()),n*sizeof(Vertex));
        file.read(reinterpret_cast<char*>(indices.data()),m*4);
        require(file.good() && file.peek()==EOF,name+" mesh length");
        for(auto i:indices)require(i<n,name+" triangle index");
        for(auto& v:vertices){
            float sum=0.;
            for(int j=0;j<4;++j){
                require(v.bones[j]<12 && v.weight[j]>=0.f && v.weight[j]<=1.001f,name+" joint");
                sum+=v.weight[j];
            }
            require(sum>0.f && std::isfinite(v.u+v.v+dot(v.p,v.n)),name+" vertex");
            for(float& weight:v.weight)weight/=sum;
        }
    }
};

// Match the game's parent order and fold the inverse bind into each bone.
// Solve for local stride time so the style offset does not enter twice.
struct Joint {bw::life::Basis r; V t;};
vector<Vertex> skin(const Model& mesh,int style,int pose){
    auto result=mesh.vertices;
    if(!pose)return result;
    using namespace bw;
    const double phase=(pose-1)*.125;
    const double time=(phase-life::cycle(style,0.))*life::stride(style)/life::pace(style);
    Drive::Pedestrian straight{};
    const auto walk=gait(style,time,&straight);
    Joint joints[12];
    for(int k:{0,11,1,2,3,4,5,6,7,8,9,10}){
        const auto& a=walk.bones[k];
        auto r=life::yaw(a.yaw/life::degrees)*life::pitch(a.pitch/life::degrees)*life::roll(a.roll/life::degrees);
        int p=parentBone(k);
        if(p<0)joints[k]={r,a.offset};
        else joints[k]={joints[p].r*r,joints[p].t+joints[p].r.apply(a.offset)};
    }
    for(int k=0;k<12;k++)joints[k].t=joints[k].t-joints[k].r.apply(bindPoint(k));
    const auto head=life::yaw(.86*walk.bones[0].yaw/life::degrees)*
                    life::pitch(walk.lookPitch/life::degrees)*life::roll(-.6*walk.bones[11].roll/life::degrees);
    const V neck=joints[11].t+joints[11].r.apply({.005,0,1.49});
    float foot=10.f;
    for(auto& v:result){
        V p,n;
        for(int j=0;j<4;++j){
            if(!v.weight[j])continue;
            const auto& bone=joints[v.bones[j]];
            p=p+(bone.r.apply(v.p)+bone.t)*v.weight[j];
            n=n+bone.r.apply(v.n)*v.weight[j];
        }
        if(v.p.z>1.455f){
            double blend=life::smooth((v.p.z-1.455)/.113);
            p=p+(neck+head.apply(p-neck)-p)*blend;
            n=n+(head.apply(n)-n)*blend;
        }
        v.n=n.unit();
        v.p=p;
        foot=std::min(foot,p.z);
    }
    // Different shoe profiles can miss the analytic heel by a few mm.
    for(auto& v:result)v.p.z-=foot;
    return result;
}

// Orthographic z buffer. Depth grows toward the observer. Preserve both
// sides of the original scans, just as the two-sided crowd material does.
struct Screen {float x,y,z;};
struct Sample {float depth=-10.; V linear;};
struct Atlas {
    vector<Pixel> pixels=vector<Pixel>(width*height);
    vector<Sample> buffer=vector<Sample>(w*h);
    int rimX=tileW,rimY=tileH,filled=0;
    float crown=0;
    void draw(const Model& mesh,const vector<Vertex>& verts,int id,int view){
        const double angle=view*bw::pi/4.;
        const V eye(std::cos(angle),std::sin(angle),0),right(eye.y,-eye.x,0);
        vector<Screen> screen;
        screen.reserve(verts.size());
        for(const auto& v:verts){
            const auto& p=v.p;
            float x=dot(p,right),y=p.z;
            if(std::abs(x)>=halfWidth || y>top || y<bottom)
                throw std::runtime_error("cropped figure in tile "+std::to_string(id));
            crown=std::max(crown,y);
            screen.push_back({(x+halfWidth)*(w/(2*halfWidth))-.5f,(top-y)*(h/(top-bottom))-.5f,dot(p,eye)});
        }
        std::fill(buffer.begin(),buffer.end(),Sample{});
        const V key=V(.37,-.47,.81).unit();
        for(size_t i=0;i<mesh.indices.size();i+=3){
            const auto* tri=mesh.indices.data()+i;
            const Screen a=screen[tri[0]],b=screen[tri[1]],c=screen[tri[2]];
            const float det=(b.x-a.x)*(c.y-a.y)-(c.x-a.x)*(b.y-a.y);
            if(std::abs(det)<1.e-7f)continue;
            const int left=int(std::ceil(std::min({a.x,b.x,c.x})));
            const int east=int(std::floor(std::max({a.x,b.x,c.x})));
            const int north=int(std::ceil(std::min({a.y,b.y,c.y})));
            const int south=int(std::floor(std::max({a.y,b.y,c.y})));
            const auto& aa=verts[tri[0]];
            const auto& bb=verts[tri[1]];
            const auto& cc=verts[tri[2]];
            const float inv=1.f/det;
            for(int y=north;y<=south;++y)for(int x=left;x<=east;++x){
                const float q=((x-a.x)*(c.y-a.y)-(y-a.y)*(c.x-a.x))*inv;
                const float r=((y-a.y)*(b.x-a.x)-(x-a.x)*(b.y-a.y))*inv;
                const float p=1-q-r;
                if(q<-.00001f || r<-.00001f || p<-.00001f)continue;
                auto& pixel=buffer[y*w+x];
                const float depth=a.z*p+b.z*q+c.z*r;
                if(depth<=pixel.depth)continue;
                pixel.depth=depth;
                const float u=aa.u*p+bb.u*q+cc.u*r,v=aa.v*p+bb.v*q+cc.v*r;
                const auto& albedo=mesh.color.at(u,v);
                const auto& surface=mesh.orm.at(u,v);
                const V cloth(transfer.linear[albedo[0]],transfer.linear[albedo[1]],transfer.linear[albedo[2]]);
                const V normal=(aa.n*p+bb.n*q+cc.n*r).unit();
                // Overcast fill, a broad warm key, and the scan's baked
                // occlusion. Keep contrast moderate for the pane material.
                const float fill=.63f+.17f*normal.z;
                const float sun=.47f*sat(.15f+.85f*dot(normal,key));
                const float ao=.28f+.72f*surface[0]/255.f;
                const V light=V(.957,1.,1.063)*fill+V(1.053,.957,.851)*sun;
                pixel.linear=rgbProduct(cloth,light)*ao;
            }
        }
        int count=0;
        for(int y=0;y<tileH;++y)for(int x=0;x<tileW;++x){
            V sum;
            int coverage=0;
            for(int j=0;j<samples;++j)for(int k=0;k<samples;++k){
                const auto& s=buffer[(y*samples+j)*w+x*samples+k];
                if(s.depth<=-10.f)continue;
                sum=sum+V(sat(s.linear.x),sat(s.linear.y),sat(s.linear.z));
                ++coverage;
            }
            if(!coverage)continue;
            // Uncovered subsamples contribute black in linear light.
            // Encode once after the coverage resolve. Alpha stays linear.
            constexpr int total=samples*samples;
            V premul=sum*(1./total);
            const int target=(id/cols*tileH+y)*width+id%cols*tileW+x;
            pixels[target]={Color::srgb(premul.z),Color::srgb(premul.y),Color::srgb(premul.x),
                            Byte((coverage*255+total/2)/total)};
            rimX=std::min({rimX,x,tileW-1-x});
            rimY=std::min({rimY,y,tileH-1-y});
            count++;
        }
        require(count>400,"empty or incomplete tile "+std::to_string(id));
        ++filled;
    }
    void write(const char* path)const{
        require(filled==cast*9*8 && rimX>=1 && rimY>=1,"invalid atlas coverage");
        std::ofstream file(path,std::ios::binary);
        const Byte header[18]={0,0,2,0,0,0,0,0,0,0,0,0,width&255,width>>8,height&255,height>>8,32,0x28};
        file.write(reinterpret_cast<const char*>(header),sizeof(header));
        file.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*sizeof(Pixel));
        file.close();
        require(file.good(),"could not write reflection atlas");
        std::printf("%s, %d tiles, minimum clear rim %d x %d texels, top %.3fm\n",path,filled,rimX,rimY,crown);
    }
};
} // namespace

int main(){
    try{
        Atlas atlas;
        for(int model=0;model<cast;++model){
            Model mesh("Walker"+std::to_string(model));
            for(int pose=0;pose<=8;pose++){
                auto verts=skin(mesh,model,pose);
                for(int view=0;view<8;view++)
                    atlas.draw(mesh,verts,model*96+pose*8+view,view);
            }
        }
        atlas.write("Build/Lighting/T_WharfFigures.tga");
    }catch(const std::exception& e){
        std::fprintf(stderr,"WharfFigures: %s\n",e.what());
        return 1;
    }
}

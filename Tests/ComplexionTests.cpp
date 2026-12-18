#include "Complexion.h"
#include "Wardrobe.h"
#include <cassert>
#include <cstdio>
#include <fstream>

using namespace bw;
int main(){
    for(int fps:{15,30,60,120}){
        face::HairMotion hair;
        for(int i=0;i<=fps;i++){
            const double t=double(i)/fps;
            const double offset=hair.update(t,std::remainder(3.+3.*t,2.*pi),0.);
            assert(offset<=0. && offset>-.010);
        }
        assert(std::abs(hair.offset+.0099)<.00001);
        assert(hair.update(3.,0.,.002)==.002);
        assert(hair.update(.1,2.,0.)==0.);
    }
    for(int id=0;id<wardrobe::castCount;id++){
        const auto& f=face::cast[id];
        const auto socket=face::pigment({.11,f.left*.001,(f.zLeft-5.)*.001},id);
        const auto lip=face::pigment({.11,f.mouthY*.001,f.mouthZ*.001},id);
        assert(socket.socket>.68 && lip.flush>.91 && lip.oil>.77);
        std::ifstream file("Content/Crowd/Walker"+std::to_string(id)+".bwc",std::ios::binary);
        int n,m;
        file.read((char*)&n,4);file.read((char*)&m,4);
        assert(file && n>0 && m>0);
        int flush=0,deep=0,roots=0,sculpted=0;
        for(int i=0;i<n;i++){
            V p,normal;
            file.read((char*)&p,12);file.read((char*)&normal,12);file.ignore(28);
            assert(file);
            if(p.z<1.5f)continue;
            const auto fold=face::relief(p,id);
            const auto slope=std::hypot(fold.slope.x,fold.slope.y,fold.slope.z);
            assert(slope<.38 && fold.shade>=.68-.0001 && fold.shade<=1.);
            if(fold.shade<.98 && slope>.03)++sculpted;
            if(p.x<0.f)assert(slope==0. && fold.shade==1.);
            const auto ink=face::pigment(p,id);
            assert(ink.socket>=0. && ink.socket<=1. && ink.flush>=0. && ink.flush<=1.);
            assert(ink.oil>=0. && ink.oil<=1.);
            if(ink.flush>.19)++flush;
            if(ink.socket>.19)++deep;
            if((id!=6 && id!=7 && id!=9) || i%2 || p.z<1.574f || wardrobe::locks(p,id).weight<.88)continue;
            face::Lock lock;
            if(!face::flyaway(lock,p,normal,id,i))continue;
            ++roots;
            for(V q:lock.points)assert(q.z>1.515f && q.z<1.85f);
        }
        // Hooded #4 has just seven shaded relief vertices. Others have at least 29.
        assert(flush>8 && deep>6 && sculpted>=(id==4?7:20));
        if(id==6 || id==7 || id==9)assert(roots>20 && roots<110);
        printf("Street head %d: %d cheek/lip, %d contour vertices, %d fine locks\n",id,flush,deep,roots);
    }
    for(int id=0;id<6;id++){
        const auto& f=face::cast[id];
        const double eye=.0005*(f.zLeft+f.zRight);
        const double center=.0005*(f.left+f.right);
        const auto nose=face::finish({.11,center,eye-.016},id);
        const auto cheek=face::finish({.098,center+.048,eye-.026},id);
        assert(nose.oil>.98 && cheek.oil<.09);
        assert(nose.hair==0. && cheek.hair<.08);
        assert(face::finish({.08,.11,1.381},id).hair==(id==0 || id==3?1.:0.));
        std::ifstream file("Content/Crowd/Walker"+std::to_string(id)+".bwc",std::ios::binary);
        int n,m;
        file.read((char*)&n,4);file.read((char*)&m,4);
        assert(file && n>0 && m>0);
        int hair=0,flush=0,oil=0,locks=0;
        for(int i=0;i<n;i++){
            V p,normal;
            file.read((char*)&p,12);
            file.read((char*)&normal,12);
            file.ignore(28);
            assert(file);
            face::Lock lock;
            if(face::flyaway(lock,p,normal,id,i)){
                ++locks;
                for(const auto q:lock.points){
                    const V d=q-p;
                    assert(d.x*d.x+d.y*d.y+d.z*d.z<.056*.056);
                }
                for(int j=0;j<15;j+=3){
                    const auto t=lock.triangles+j;
                    V a=lock.points[t[0]],b=lock.points[t[1]],c=lock.points[t[2]];
                    V area=(b-a).cross(c-a);
                    assert(area.x*normal.x+area.y*normal.y+area.z*normal.z>0.);
                }
            }
            const auto finish=face::finish(p,id);
            assert(finish.hair>=0 && finish.hair<=1 && finish.oil>=0 && finish.oil<=1);
            assert(std::isfinite(finish.u) && std::isfinite(finish.v));
            if(p.z<1.20f)assert(finish.hair==0.);
            if(p.z<1.51f)continue;
            // Check the analytical gradient used to transform the cross-strand
            // slope against the local projection sampled on every fitted head.
            for(auto step:{V(.001,0,0),V(0,.001,0),V(0,0,.001)}){
                const auto g=finish.across;
                const auto change=face::finish(p+step,id).u-face::finish(p-step,id).u;
                assert(std::abs(change-10.*(g.x*step.x+g.y*step.y+g.z*step.z))<.00001);
            }
            hair+=finish.hair>.85;
            oil+=finish.oil>.79;
            flush+=finish.oil<.22;
        }
        printf("Scan %d: %d hair candidates, %d flushed and %d glossy samples\n",id,hair,flush,oil);
        assert((id==4?hair==0:hair>50) && flush>5 && oil>5);
        printf("%d tapered hair groups, %d extra triangles\n",locks,5*locks);
        assert(id==4?locks==0:locks>25 && locks<400);
    }
    std::ifstream in("Build/Crowd/T_Groom.tga",std::ios::binary);
    unsigned char header[18];
    in.read((char*)header,18);
    assert(in && header[2]==2 && header[12]==0 && header[13]==2 &&
        header[14]==0 && header[15]==2 && header[16]==32 && header[17]==40);
    constexpr int size=512*512;
    double means[4]{},variance[4]{},along=0.,across=0.;
    std::vector<unsigned char> data(4*size);
    in.read((char*)data.data(),int(data.size()));
    assert(in && in.get()==EOF);
    for(int i=0;i<size;i++){
        for(int k=0;k<4;k++){
            const double val=data[4*i+k]/255.-.5;
            means[k]+=val/size;
            variance[k]+=val*val/size;
        }
        const int right=(i/512)*512+(i+1)%512,down=(i+512)%size;
        along+=std::abs(data[4*i+1]-data[4*down+1]);
        across+=std::abs(data[4*i+1]-data[4*right+1]);
    }
    for(int k=0;k<4;k++)assert(std::abs(means[k])<.01 && variance[k]>.005 && variance[k]<.05);
    assert(across>4.*along);
}

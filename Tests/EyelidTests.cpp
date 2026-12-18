#include "Eyelids.h"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace bw;
int main(){
    using face::Eyes;
    const auto triangles=Eyes::indices();
    assert(triangles.size()==(Eyes::columns-1)*(Eyes::rows-1)*12);
    for(int id=0;id<10;id++){
        if(id==6)continue; // Sunglasses
        std::ifstream file("Content/Crowd/Walker"+std::to_string(id)+".bwc",std::ios::binary);
        int n,m;
        file.read((char*)&n,4);file.read((char*)&m,4);
        assert(file && n>0 && m>0);
        std::vector<V> points(n);
        std::vector<int> indices(m);
        for(auto& p:points){file.read((char*)&p,12);file.ignore(40);}
        file.read((char*)indices.data(),4*m);
        assert(file);
        Eyes eyes{};
        assert(eyes.fit(id,points,indices));
        for(double blink:{0.,.1,.4,.7,.99,1.})for(double shift:{-1.,0.,1.}){
            std::array<Eyes::Sample,Eyes::count> verts{};
            eyes.pose({blink,shift,0.,0.},[&](int i,auto s){
                verts.at(i)=s;
                assert(s.u>0 && s.u<1 && s.v>0 && s.v<1);
                auto N=s.normal;
                assert(std::abs(1.-N.x*N.x-N.y*N.y-N.z*N.z)<.0001);
                for(auto c:{s.color.x,s.color.y,s.color.z})assert(c>=0 && c<=1);
            });
            for(size_t i=0;i<triangles.size();i+=3){
                auto p=verts.at(triangles[i]).position;
                auto a=verts.at(triangles[i+1]).position-p;
                auto b=verts.at(triangles[i+2]).position-p;
                assert(a.cross(b).x<0.);
            }
            for(int k:{0,1}){
                const int center=(k*Eyes::columns+Eyes::columns/2)*Eyes::rows;
                const double opening=verts[center+13].position.z-verts[center+5].position.z;
                assert(blink==1.?opening<.00004:blink>0. || opening>.0064);
                assert(std::abs((verts[center+13].v-verts[center+5].v)*.02+opening)<.000001);
            }
        }
        // The relaxed lid still opens for a raised brow. A blink must
        // always close completely, even at maximum convergence.
        for(double blink:{0.,.65,1.}){
            const auto gap=[&](double brow){
                face::Motion m{blink,.86,brow,.3,-.41,0.,1.09,true};
                std::array<V,Eyes::count> posed{};
                eyes.pose(m,[&](int i,auto s){posed.at(i)=s.position;});
                const int centre=(Eyes::columns/2)*Eyes::rows;
                return posed[centre+13].z-posed[centre+5].z;
            };
            const auto rest=gap(0.),alert=gap(1.);
            assert(rest>0. && rest<=alert);
            if(blink==1.)assert(alert<.00004);
            else if(id==4 || id==5 || id==7)assert(alert-rest>.0005*(1.-blink));
        }
        printf("Scan %d: cornea and lid arcs fitted at 50 columns, 24 gaze/blink poses\n",id);
    }
    std::ifstream tex("Build/Crowd/T_Cornea.tga",std::ios::binary|std::ios::ate);
    assert(tex && tex.tellg()==18+256*128*3);
}

#include "WharfType.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace bw;
using namespace bw::wharf::print;
int main(){
    // Verify the atlas against metrics, including the last row and the
    // pocket of padding around every glyph. TGA rows are top-first BGR.
    std::ifstream in("Build/Lighting/T_WharfType.tga",std::ios::binary);
    std::vector<unsigned char> atlas(18+4096*4096*3);
    assert(in.read(reinterpret_cast<char*>(atlas.data()),atlas.size()));
    assert(in.peek()==-1 && atlas[2]==2 && atlas[13]==16 && atlas[15]==16 && atlas[16]==24 && atlas[17]==32);
    int count=0;
    for(int f=Sans;f<=Number;f++){
        const Face font=static_cast<Face>(f);
        for(int k=0;k<96;k++){
            int key=f*96+k,left=102*(key%40),top=102*(key/40),bright=0;
            const auto g=metrics[f][k];
            assert(g.width>0 && g.height>0 && g.advance>0);
            for(int y=0;y<102;++y)for(int x=0;x<102;++x){
                int i=18+3*((top+y)*4096+left+x);
                assert(atlas[i]>=atlas[i+2]);
                if(x<4 || x>=98 || y<4 || y>=98)assert(atlas[i+2]==0);
                if(atlas[i+2]>128)bright++;
            }
            if(k==0||k==95){assert(!bright);continue;}
            assert(bright>30);
            Mesh m;
            glyph(m,V(),V(1,0,0),V(0,0,1),char(k+32),font,0xffabcd);
            assert(m.data.size()==6);
            for(auto v:m.data){
                const int u=int(v.irradiance>>12)-left,y=int(v.irradiance&4095)-top;
                assert((std::abs(u-6)<=1 || std::abs(u-96)<=1) && (std::abs(y-6)<=1 || std::abs(y-96)<=1));
                assert(v.n.y>.999);
            }
            ++count;
        }
    }
    assert(count==16*94);
    int last=-1;
    for(auto pair:spacingPairs){
        assert(pair.code>last && pair.delta!=0);
        assert(kern(Face(pair.code/(96*96)),char(32+pair.code/96%96),char(32+pair.code%96))==pair.delta/2048.);
        last=pair.code;
    }
    assert(measure("AV",Sans,0.)<measure("A",Sans,0.)+measure("V",Sans,0.));
    assert(!measure("",Italic,.12));
    assert(!kern(Sans,' ','V'));
    assert(measure("O",Narrow,0.)<measure("O",Block,0.));
    for(auto& path:shapes){
        assert(path.offset+path.length<=int(std::size(outlines)));
        assert(path.length>=4 && outlines[path.offset].x==-32768);
        for(int j=0;j<path.length;j++)if(outlines[path.offset+j].x==-32768){
            int k=j+1;
            while(k+1<path.length && outlines[path.offset+k+1].x!=-32768)k++;
            const auto a=outlines[path.offset+j+1],b=outlines[path.offset+k];
            assert(a.x==b.x && a.y==b.y);
        }
    }
    Mesh ink,metal;
    relief(ink,V(2,0,3),V(0,-1,0),"O & R",3.,.6,0x24477a,true,Slab,.053,.063,&metal);
    assert(ink.data.size()==36 && metal.data.size()>360);
    for(auto& v:metal.data){
        assert(std::abs(v.pos.x-2)<1e-4 || std::abs(v.pos.x-2.063)<1e-4);
        assert(std::abs(v.n.x)<.001 && std::hypot(v.n.y,v.n.z)>.997);
    }
    Mesh empty;
    text(empty,V(),V(1,0,0),"HI",0.,1.,0xffffff,false,Sans);
    assert(empty.data.empty());
    std::cout<<count<<" glyphs, "<<std::size(spacingPairs)<<" kerning pairs, "<<std::size(shapes)<<" channel profiles verified.\n";
}

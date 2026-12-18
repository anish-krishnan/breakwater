#pragma once
#include "WharfCanopy.h"
#include <string_view>
#include <algorithm>
namespace bw::wharf::print {
#include "WharfMetrics.inl"
// Same order as the 16 cuts in Scripts/WharfType.cpp.
enum Face { Sans, Book, Narrow, Slab, Serif, Gothic, Roman, Grotesk, Script,
            Block, Fine, Round, Italic, Western, Display, Number };
static_assert(sizeof(metrics)/sizeof(metrics[0])==Number+1);
inline Face faceFor(std::string_view title){
    if(title=="BOUDIN" || title=="BAKERY CAFE" || title=="SOURDOUGH" || title=="BAKERS HALL")return Grotesk;
    if(title=="CLEOPATRA INK" || title=="Z FINE ART")return Roman;
    if(title=="SUNGLASS SHACK")return Block;
    if(title=="SF PHONE SHOP")return Grotesk;
    if(title=="TOURS")return Number;
    if(title=="RIPLEY'S" || title=="SABELLA AND LA TORRE" || title=="GUARDINO'S")return Slab;
    if(title=="TOUR STORE" || title=="SUPREME CRAB" || title=="TICKETS")return Gothic;
    if(title=="IT'SUGAR" || title=="SOCK HARBOR" || title=="POLLO CAMPERO")return Round;
    if(title=="NATION'S" || title=="PIES" || title=="BELIEVE IT OR NOT")return Block;
    if(title=="TEXTURES" || title=="PEARL FACTORY" || title=="ZK GALLERY" || title=="CHOCOLATE STORE")return Roman;
    if(title=="WHARF CENTRAL" || title=="PACIFIC FAIR SHOPS")return Book;
    if(title=="APPLEBEE'S")return Serif;
    if(title=="ALIOTO'S" || title=="THE FRANCISCAN")return Roman;
    if(title=="FISHERMEN'S GROTTO" || title=="Fishermen's Grotto")return Italic;
    if(title=="RAISING CANE'S")return Display;
    if(title=="FRESH SEAFOOD" || title=="FISHERMAN'S WHARF")return Grotesk;
    return Sans;
}
inline int cell(char c){return c>=32 && c<=126?c-32:0;}
inline double kern(Face font,char a,char b){
    if(!cell(a)||!cell(b))return 0.;
    const int key=(int(font)*96+cell(a))*96+cell(b);
    const auto* end=spacingPairs+sizeof(spacingPairs)/sizeof(TypePair);
    auto* found=std::lower_bound(spacingPairs,end,key,[](const TypePair& l,int code){return l.code<code;});
    return found!=end && found->code==key?found->delta/2048.:0.;
}
inline void glyph(Mesh& ink,V base,V right,V up,char c,Face font,RGB color){
    if(!cell(c))return;
    const int index=int(font)*96+cell(c);
    const auto& g=metrics[int(font)][cell(c)];
    const V normal=up.cross(right).unit();
    auto corner=[&](double x,double y){
        const V point=base+right*(g.left+g.width*x)+up*(g.bottom+g.height*y);
        const double u=((index%40)*102+6+x*90.)/4096.;
        const double v=((index/40)*102+6+(1.-y)*90.)/4096.;
        return Vertex{point,normal,color,packedUV(u,v)};
    };
    const Vertex a=corner(0,0),b=corner(0,1),d=corner(1,0),e=corner(1,1);
    ink.data.insert(ink.data.end(),{a,b,e,a,e,d});
}
inline double advance(Face face,char ch,char next,double tracking){
    return metrics[face][cell(ch)].advance+tracking+kern(face,ch,next);
}
inline double measure(std::string_view textRun,Face font,double tracking){
    double result=0.;
    for(size_t i=0;i<textRun.size();++i)
        result+=advance(font,textRun[i],i+1<textRun.size()?textRun[i+1]:0,i+1<textRun.size()?tracking:0.);
    return result;
}
inline void run(Mesh& ink,V c,V axis,std::string_view name,double width,double cap,RGB color,
                Face font,double tracking,V up){
    const double em=measure(name,font,tracking);
    if(em<=0. || width<=0. || cap<=0.)return;
    const double h=std::min(cap,width/em*(font==Script?1.07:1.24));
    const double w=std::min(width/em,h);
    V start=c-up*(.5*h)-axis*(.5*w*em);
    for(size_t i=0;i<name.size();i++){
        glyph(ink,start,axis*w,up*h,name[i],font,color);
        start=start+axis*(w*advance(font,name[i],i+1<name.size()?name[i+1]:0,tracking));
    }
}
inline void text(Mesh& ink,V c,V axis,std::string_view name,double width,double cap,RGB rgb,bool lit,
                 Face font,double tracking=.047,V up={0,0,1}){
    run(ink,c,axis,name,width,cap,(rgb&0xffffff)|(lit?0xba000000:0x08000000),font,tracking,up);
}
inline const TypeShape* shape(Face font,char ch){
    const int code=int(font)*96+cell(ch);
    const auto* end=shapes+sizeof(shapes)/sizeof(TypeShape);
    const auto* item=std::lower_bound(shapes,end,code,[](const TypeShape& l,int key){return l.key<key;});
    return item!=end&&item->key==code?item:nullptr;
}
inline void returns(Mesh& shell,V c,V axis,V out,std::string_view name,double width,double cap,
                    RGB color,Face font,double tracking,double depth){
    const double em=measure(name,font,tracking);
    if(em<=0.||width<=0.||cap<=0.||depth<=0.)return;
    const double h=std::min(cap,width/em*1.24),w=std::min(width/em,h);
    V base=c-V(0,0,.5*h)-axis*(.5*w*em);
    const V pull=out*depth;
    for(size_t i=0;i<name.size();++i){
        if(const TypeShape* path=shape(font,name[i])){
            bool move=true;
            V last;
            for(int j=0;j<path->length;j++){
                const auto& point=outlines[path->offset+j];
                if(point.x==-32768){move=true;continue;}
                const V next=base+axis*(point.x*w/4096.)+V(0,0,point.y*h/4096.);
                if(!move){
                    const V n=pull.cross(next-last);
                    if(n.x*n.x+n.y*n.y+n.z*n.z>1.24e-10)
                        shell.quad(last,last+pull,next+pull,next,color);
                }
                move=false;last=next;
            }
        }
        base=base+axis*(w*advance(font,name[i],i+1<name.size()?name[i+1]:0,tracking));
    }
}
// Raised cut lettering. The back register projects just inside the rim
// and the enamel face sits proud of it. The bevel travels with the glyph.
inline void relief(Mesh& ink,V c,V axis,std::string_view name,double width,double cap,RGB rgb,bool lit,
                   Face font,double tracking,double depth,Mesh* sideWalls=nullptr){
    const V up(0,0,1),out=up.cross(axis).unit();
    const RGB darkEdge=0x36000000|flora::tint(rgb&0xffffff,.35);
    run(ink,c,axis,name,width,cap,darkEdge,font,tracking,up);
    if(sideWalls)returns(*sideWalls,c,axis,out,name,width,cap,0x57000000|flora::tint(rgb&0xffffff,.49),font,tracking,depth);
    else if(depth>.028)run(ink,c+out*(depth*.55),axis,name,width,cap,0x36000000|flora::tint(rgb&0xffffff,.56),font,tracking,up);
    run(ink,c+out*depth,axis,name,width,cap,(rgb&0xffffff)|(lit?0xf0000000:0x68000000),font,tracking,up);
}
inline void label(Mesh& ink,V c,V axis,std::string_view name,double width,double cap,RGB rgb,bool lit){
    const auto font=faceFor(name);
    const auto pitch=font==Narrow?.076:font==Serif?.056:font==Roman?.085:font==Italic?.007:font==Script?0.:.031;
    text(ink,c,axis,name,width,cap,rgb,lit,font,pitch);
}
}

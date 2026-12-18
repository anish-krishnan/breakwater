// Offline Core Text press. Render the same licensed faces on every Mac.
// Store optical advances and pair spacing beside the atlas, never in a
// platform font cache. Game and renderer consume no run-time font objects.
#include "WharfFonts.h"
#include <array>
#include <algorithm>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <string>
#include <cstdint>

namespace {
using wharfPress::faces;
using wharfPress::openFace;
constexpr int size=4096,step=102,cols=40,width=90,oversample=3;
static_assert(std::size(faces)*96<=cols*cols && step*cols<=size);
// Sample the original outline, including interior counters, for the
// returns of channel letters. Only capital cuts used in the street get
// volumetric profiles. Quantise to 1/4096 of cap height for repeatability.
struct Contour {
    struct Pt { int x,y; };
    double scale;
    std::vector<Pt> points;
    CGPoint last={},first={};
    void append(CGPoint p,bool start=false){
        Pt xy{int(std::round(p.x*scale)),int(std::round(p.y*scale))};
        if(start)points.push_back({-32768,0});
        else if(!points.empty()&&points.back().x==xy.x&&points.back().y==xy.y)return;
        points.push_back(xy);
    }
    void curve(CGPoint a,CGPoint b,CGPoint c,CGPoint d,int pass){
        const auto avg=[](CGPoint l,CGPoint r){return CGPoint{.5*(l.x+r.x),.5*(l.y+r.y)};};
        auto ab=avg(a,b),bc=avg(b,c),cd=avg(c,d);
        auto x=avg(ab,bc),y=avg(bc,cd),m=avg(x,y);
        double err=std::max(std::hypot(a.x-2*b.x+c.x,a.y-2*b.y+c.y),std::hypot(b.x-2*c.x+d.x,b.y-2*c.y+d.y));
        if(pass==5||err*scale<34.)append(d);
        else {curve(a,ab,x,m,pass+1);curve(m,y,cd,d,pass+1);}
    }
    static void visit(void* data,const CGPathElement* e){
        auto& s=*static_cast<Contour*>(data);
        const auto p=e->points;
        auto cubic=[](CGPoint a,CGPoint b){return CGPoint{(a.x+b.x*2.)/3.,(a.y+b.y*2.)/3.};};
        switch(e->type){
            case kCGPathElementMoveToPoint:s.append(s.first=s.last=p[0],true);break;
            case kCGPathElementAddLineToPoint:s.append(s.last=p[0]);break;
            case kCGPathElementAddQuadCurveToPoint:
                s.curve(s.last,cubic(s.last,p[0]),cubic(p[1],p[0]),p[1],0);s.last=p[1];break;
            case kCGPathElementAddCurveToPoint:
                s.curve(s.last,p[0],p[1],p[2],0);s.last=p[2];break;
            case kCGPathElementCloseSubpath:s.append(s.last=s.first);break;
        }
    }
};
struct Pair {int code,amount;};
void kerning(std::vector<Pair>& pairs,int face,CTFontRef font,double height,const std::array<double,96>& advances){
    int zero=0;
    auto off=CFNumberCreate(nullptr,kCFNumberIntType,&zero);
    const void* keys[]={kCTFontAttributeName,kCTLigatureAttributeName},*values[]={font,off};
    auto attrs=CFDictionaryCreate(nullptr,keys,values,2,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    for(int a=1;a<95;a++)for(int b=1;b<95;b++){
        UniChar chars[]={UniChar(a+32),UniChar(b+32)};
        auto word=CFStringCreateWithCharacters(nullptr,chars,2);
        auto str=CFAttributedStringCreate(nullptr,word,attrs);
        auto line=CTLineCreateWithAttributedString(str);
        double start=CTLineGetOffsetForStringIndex(line,1,nullptr);
        const int delta=int(std::round((start/height-advances[a])*2048.));
        if(std::abs(delta)>1 && std::abs(delta)<600)pairs.push_back({(face*96+a)*96+b,delta});
        CFRelease(line);CFRelease(str);CFRelease(word);
    }
    CFRelease(attrs);CFRelease(off);
}
}
int main(){
    std::vector<uint8_t> pixels(size*size*3,0);
    constexpr int tile=step*oversample;
    std::vector<uint8_t> mask(tile*tile);
    auto gray=CGColorSpaceCreateDeviceGray();
    auto g=CGBitmapContextCreate(mask.data(),tile,tile,8,tile,gray,kCGImageAlphaNone);
    if(!g)return 1;
    CGContextSetGrayFillColor(g,1.,1.);
    CGContextSetShouldAntialias(g,true);
    CGContextSetShouldSmoothFonts(g,false);
    std::ofstream metrics("Source/Breakwater/WharfMetrics.inl");
    metrics<<"// Generated cap-relative metrics. See Scripts/WharfType.cpp.\n"
           <<"struct TypeCell {float advance,left,bottom,width,height;};\n"
           <<"constexpr TypeCell metrics[][96]={\n";
    std::vector<Pair> pairs;
    std::vector<std::pair<int,Contour>> profiles;
    int f=0;
    for(auto cut:faces){
        auto font=openFace(cut);
        auto ps=CTFontCopyPostScriptName(font);
        char actual[128]={};
        CFStringGetCString(ps,actual,sizeof(actual),kCFStringEncodingUTF8);
        double h=CTFontGetCapHeight(font);
        if(h<=1.)return 4;
        std::array<double,96> advances{};
        metrics<<"  { // "<<actual<<" "<<cut.weight<<"\n";
        for(int k=0;k<96;k++){
            const int index=f*96+k;
            UniChar ch=UniChar(k==95?32:k+32);
            CGGlyph glyph;
            if(!CTFontGetGlyphsForCharacters(font,&ch,&glyph,1)){
                std::fprintf(stderr,"%s missing %c\n",actual,int(ch));return 5;
            }
            const bool caps=(ch>='A'&&ch<='Z') || ch=='&'||ch==39;
            if(((f<=7||f==9||f==11||f==15) && caps) || (f==13 && (caps || (ch>='a' && ch<='z')))){
                auto outline=CTFontCreatePathForGlyph(font,glyph,nullptr);
                if(!outline)return 7;
                Contour c{4096./h,{}};
                CGPathApply(outline,&c,Contour::visit);CFRelease(outline);
                profiles.emplace_back(index,std::move(c));
            }
            CGSize advance;
            CTFontGetAdvancesForGlyphs(font,kCTFontOrientationHorizontal,&glyph,&advance,1);
            CGRect box=CTFontGetBoundingRectsForGlyphs(font,kCTFontOrientationHorizontal,&glyph,nullptr,1);
            const double px=std::max(1.2,box.size.width*.048),py=std::max(1.2,box.size.height*.048);
            const double dx=(box.size.width+2*px)/width,dy=(box.size.height+2*py)/width;
            std::fill(mask.begin(),mask.end(),0);
            CGContextSaveGState(g);
            CGContextTranslateCTM(g,6*oversample,6*oversample);
            CGContextScaleCTM(g,oversample/dx,oversample/dy);
            CGPoint p={px-box.origin.x,py-box.origin.y};
            CTFontDrawGlyphs(font,&glyph,&p,1,g);
            CGContextRestoreGState(g);
            advances[k]=advance.width/h;
            char row[168]={};
            std::snprintf(row,sizeof(row),"    {%.6ff,%.6ff,%.6ff,%.6ff,%.6ff},\n",
                advances[k],(box.origin.x-px)/h,(box.origin.y-py)/h,width*dx/h,width*dy/h);
            metrics<<row;
            // Supersampled coverage, directional bevel and a two-pixel
            // enamel rim share a fetch. Guard bands keep mip bleed low.
            uint8_t image[step][step]={};
            for(int j=0;j<step;j++)for(int i=0;i<step;i++){
                int sum=0;
                for(int y=0;y<oversample;y++)for(int x=0;x<oversample;x++)
                    sum+=mask[(j*oversample+y)*tile+i*oversample+x];
                image[j][i]=uint8_t((sum+4)/9);
            }
            for(int j=3;j<step-3;j++)for(int i=3;i<step-3;i++){
                int pos=3*(((index/cols)*step+j)*size+(index%cols)*step+i);
                int rim=0;
                for(int y=-2;y<=2;++y)for(int x=-2;x<=2;x++)
                    if(x*x+y*y<=5)rim=std::max(rim,int(image[j+y][i+x]));
                const int dy2=image[j+2][i]-image[j-2][i],dx2=image[j][i+2]-image[j][i-2];
                pixels[pos]=uint8_t(rim);
                pixels[pos+1]=uint8_t(std::clamp(128+(dy2*3+dx2)/8,0,255));
                pixels[pos+2]=image[j][i];
            }
        }
        std::size_t first=pairs.size();
        kerning(pairs,f,font,h,advances);
        std::printf("%s weight %d, %zu spacing pairs\n",actual,cut.weight,pairs.size()-first);
        metrics<<"  },\n";CFRelease(ps);CFRelease(font);f++;
    }
    metrics<<"};\nstruct TypePair {int code,delta;};\nconstexpr TypePair spacingPairs[]={\n";
    for(auto pair:pairs)metrics<<"    {"<<pair.code<<","<<pair.amount<<"},\n";
    metrics<<"};\n";
    metrics<<"struct TypePoint {short x,y;};\nconstexpr TypePoint outlines[]={\n";
    for(auto& item:profiles){
        for(auto pt:item.second.points)metrics<<"{"<<pt.x<<","<<pt.y<<"},";
        metrics<<"\n";
    }
    metrics<<"};\nstruct TypeShape {int key,offset,length;};\nconstexpr TypeShape shapes[]={\n";
    size_t offset=0;
    for(auto& item:profiles){
        size_t count=item.second.points.size();
        metrics<<"    {"<<item.first<<","<<offset<<","<<count<<"},\n";
        offset+=count;
    }
    metrics<<"};\n";
    CGContextRelease(g);CGColorSpaceRelease(gray);
    unsigned char header[18]={0,0,2};
    header[13]=size/256;header[15]=size/256;header[16]=24;header[17]=32;
    std::ofstream out("Build/Lighting/T_WharfType.tga",std::ios::binary);
    out.write(reinterpret_cast<char*>(header),18);
    out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
    return (!out||!metrics)?6:0;
}

// Small, original travel illustrations for the postcard stand. Draw once
// into a tiled colour sheet. CoreText rasterizes the captions at bake time.
#include "WharfFonts.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <fstream>
namespace {
using Color=unsigned;
constexpr Color cream=0xffefc7,foam=0xd9eadb,deep=0x143443,red=0xc44127;
constexpr int N=1024,w=256,h=256;
struct Press {
    CGContextRef c;
    void paint(Color rgb){
        auto r=((rgb>>16)&255)/255.,g=((rgb>>8)&255)/255.,b=(rgb&255)/255.;
        CGContextSetRGBFillColor(c,r,g,b,1);
        CGContextSetRGBStrokeColor(c,r,g,b,1);
    }
    void rect(double x,double y,double dx,double dy,Color rgb){
        paint(rgb);CGContextFillRect(c,CGRectMake(x,y,dx,dy));
    }
    void disk(double x,double y,double radius,Color rgb){
        paint(rgb);CGContextFillEllipseInRect(c,CGRectMake(x-radius,y-radius,radius*2,radius*2));
    }
    void line(double x,double y,double u,double v,Color rgb,double width){
        paint(rgb);CGContextSetLineWidth(c,width);
        CGContextMoveToPoint(c,x,y);CGContextAddLineToPoint(c,u,v);CGContextStrokePath(c);
    }
    void text(CFStringRef words,double y,double size,Color rgb,int face=7){
        auto font=wharfPress::openFace(wharfPress::faces[face],size);
        const void* keys[]={kCTFontAttributeName,kCTForegroundColorFromContextAttributeName};
        const void* values[]={font,kCFBooleanTrue};
        auto attr=CFDictionaryCreate(nullptr,keys,values,2,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
        auto phrase=CFAttributedStringCreate(nullptr,words,attr);
        auto row=CTLineCreateWithAttributedString(phrase);
        paint(rgb);
        auto len=CTLineGetTypographicBounds(row,nullptr,nullptr,nullptr);
        double scale=std::min(1.,225./std::max(len,1.));
        CGContextSaveGState(c);
        CGContextScaleCTM(c,scale,1.);
        CGContextSetTextPosition(c,128./scale-len*.5,y);CTLineDraw(row,c);
        CGContextRestoreGState(c);
        CFRelease(row);CFRelease(phrase);CFRelease(attr);CFRelease(font);
    }
    void bridge(){
        for(int x:{76,207}){
            rect(x-8,35,16,99,red);rect(x-5,36,10,98,0x922c1a);
            for(int k=0;k<5;k++)rect(x-4,43+18*k,8,13,k>1?0xffc587:deep);
            rect(x-12,31,24,8,deep);
            for(int s:{-1,1})rect(x+s*7-1.5,76,3,62,red);
        }
        auto z=[](double x){return 90.+.0105*std::pow(std::remainder(x-141.5,131.),2.);};
        for(int x=0;x<256;x+=4){
            line(x,z(x),x+4,z(x+4),red,2.6);
            if(x%8==0)line(x,74,x,z(x),red,1.);
        }
        rect(0,69,256,6,red);rect(0,69,256,2,deep);
        for(int x=6;x<80;x++)rect(x,20,1,40.-.53*x,deep);
    }
    void car(){
        for(int s:{-1,1})line(128+s*62,-3,128+s*17,65,cream,4);
        rect(81,33,94,16,deep);rect(76,47,104,73,cream);
        rect(76,47,104,35,red);rect(72,47,112,6,deep);
        rect(68,119,120,7,deep);rect(84,126,88,6,red);
        for(int x:{82,114,146}){rect(x,88,28,27,deep);rect(x,91,25,23,0x6e918e);}
        for(int x:{65,191})line(x,48,x,125,deep,3);
        rect(56,42,144,6,deep);disk(128,68,10,deep);disk(128,68,7,cream);
        rect(95,115,66,10,deep);text(CFSTR("POWELL & HYDE"),117,8,cream);
    }
    void trawler(){
        rect(63,45,109,48,cream);rect(96,93,54,8,red);
        for(int x=68;x<167;x+=21)rect(x,68,16,19,deep);
        line(111,67,111,136,deep,3);line(109,124,34,60,deep,1.8);
        line(111,126,194,62,deep,1.7);line(111,105,204,129,deep,2.);
        for(int x=0;x<3;x++)line(204-x*5,129-x*1.35,204-x*5,87,deep,1);
        for(int y=29;y<59;y++)rect(42-(y-29)*.45,y,161+(y-29)*1.51,1.1,y<36?red:deep);
        for(int x=48;x<218;x+=26){disk(x,52,6,cream);disk(x,52,4,red);}
        for(int y=25;y<32;y+=3)rect(y*2-23,y,158,1.7,foam);
    }
    void skyline(){
        for(int i=0;i<21;i++){
            double x=(i*113)%246,hgt=35.+(i*71)%54;
            rect(x,47,20,hgt,deep);
            for(int j=0;j<hgt-9;j+=9)rect(x+2,50+j,13,2,0xfdb869);
        }
        for(int j=0;j<99;j++)rect(80+j*.121,52+j,28.-j*.242,1.1,cream);
        line(94,47,94,150,deep,1.5);
        for(int x:{23,36,168,191,228}){
            rect(x,28,10,76,deep);disk(x+5,105,10,deep);
            for(int i=-2;i<=2;i++)line(x+5,106,x+i*13+5,90+12*std::abs(i%2),deep,5);
        }
    }
    void card(int index){
        const Color colors[]={0x329aae,0xe98250,0x5c7c9f,0xeabb66};
        const int phase=index/4;
        rect(0,0,256,176,cream);CGContextClipToRect(c,CGRectMake(7,7,242,162));
        rect(0,0,256,176,colors[phase]);
        disk((index%2?174.:48.)+phase*4,109.,35.,phase==3?0xe76847:cream);
        for(int j=0;j<5;j++)rect((index*33+j*71)%242,81+j*11,41+(j*17)%49,2.2,foam);
        for(int x=0;x<256;x++)rect(x,0,1,70+11*std::sin(.03*x+index)+6*std::cos(.062*x),0x5c766f);
        rect(0,0,256,56,index%4==1?deep:0x185971);
        for(int j=0;j<24;j++)rect((index*33+j*71)%247,19+j*1.5,9+(j*17)%23,1.1,0x52a3a3);
        switch(index%4){case 0:bridge();break;case 1:car();break;case 2:trawler();break;default:skyline();break;}
        rect(0,141,256,35,phase==3?cream:deep);
        // Each series uses its own cover type, with smaller neutral captions.
        constexpr int covers[]={2,6,3,8};
        text(phase==3?CFSTR("San Francisco"):CFSTR("SAN FRANCISCO"),147.,phase==0?21:phase==3?25:23,
             phase==3?deep:cream,covers[phase]);
        rect(0,0,256,22,deep);
        const CFStringRef place[]={CFSTR("GOLDEN GATE BRIDGE"),CFSTR("CABLE CAR"),CFSTR("FISHERMAN'S WHARF"),CFSTR("CALIFORNIA")};
        text(place[index%4],10,12,cream);
    }
};
}
int main(){
    std::vector<uint8_t> pixels(N*N*4);
    auto space=CGColorSpaceCreateDeviceRGB();
    auto c=CGBitmapContextCreate(pixels.data(),N,N,8,N*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    if(!c)return 1;
    Press ink{c};
    for(int i=0;i<16;++i){
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,w*(i%4),N-h*(1+i/4));
        CGContextScaleCTM(c,1.,256./176.);
        ink.card(i);
        CGContextRestoreGState(c);
    }
    CGContextRelease(c);CGColorSpaceRelease(space);
    std::ofstream out("Build/Lighting/T_WharfPrints.tga",std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    const unsigned char header[]={0,0,2,0,0,0,0,0,0,0,0,0,0,N/256,0,N/256,24,32};
    out.write(reinterpret_cast<const char*>(header),18);
    uint32_t state=0xc0ffeeu;
    for(int i=0;i<N*N;++i){
        state=1664525u*state+1013904223u;
        int grain=int(state>>28)-8;
        for(int j:{2,1,0})out.put(char(uint8_t(std::clamp(int(pixels[i*4+j])+grain,0,255))));
    }
}

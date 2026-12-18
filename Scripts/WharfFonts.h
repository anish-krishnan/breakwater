#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <cstdio>
#include <cstdlib>
#include <string>

// Shared by offline artwork tools. Font data comes only from Build/Type.
namespace wharfPress {
struct Cut {const char* file;int weight;};
constexpr Cut faces[]={
    {"roboto",700},{"librebaskerville",700},{"anton",0},{"arvo",0},
    {"cormorantgaramond",700},{"oswald",500},{"cinzel",700},{"barlowsemicondensed",0},
    {"yellowtail",0},{"archivoblack",0},{"ebgaramond",500},{"fredoka",700},
    {"lora",700},{"rye",0},{"alfaslabone",0},{"bebasneue",0}
};
inline CTFontRef openFace(Cut cut,double pointSize=110.){
    const std::string path="Build/Type/"+std::string(cut.file)+".ttf";
    auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)path.data(),path.size(),false);
    auto bytes=CGDataProviderCreateWithURL(url);
    auto graphics=bytes?CGFontCreateWithDataProvider(bytes):nullptr;
    if(!graphics){std::fprintf(stderr,"Unable to load %s\n",path.c_str());std::exit(2);}
    auto original=CTFontCreateWithGraphicsFont(graphics,pointSize,nullptr,nullptr);
    CFRelease(url);CGDataProviderRelease(bytes);CGFontRelease(graphics);
    if(!cut.weight)return original;
    const int weightAxis=0x77676874; // OpenType wght
    auto key=CFNumberCreate(nullptr,kCFNumberIntType,&weightAxis);
    auto base=CTFontCopyFontDescriptor(original);
    auto desc=CTFontDescriptorCreateCopyWithVariation(base,key,cut.weight);
    CFRelease(base);
    auto face=CTFontCreateCopyWithAttributes(original,pointSize,nullptr,desc);
    auto active=CTFontCopyVariation(face);
    int actual=0;
    if(active && CFDictionaryGetValue(active,key))
        CFNumberGetValue((CFNumberRef)CFDictionaryGetValue(active,key),kCFNumberIntType,&actual);
    if(actual!=cut.weight){
        std::fprintf(stderr,"%s weight %d wanted %d\n",path.c_str(),actual,cut.weight);std::exit(3);
    }
    CFRelease(active);CFRelease(desc);CFRelease(key);CFRelease(original);
    return face;
}
}

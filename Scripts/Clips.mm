// Convert Unreal's deterministic captures into a silent WebM review clip.
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>
#include <vpx/vp8cx.h>
#include <vpx/vp8dx.h>
#include <vpx/vpx_decoder.h>
#include "InteractionRun.h"
#include "EncounterRun.h"
#include <vector>
#include <fstream>
#include <cstdio>
using Bytes=std::vector<uint8_t>;
static Bytes number(uint64_t n,int len=1){
    while(len<8 && n >= (1ULL<<(8*len)))++len;
    Bytes out(len);
    while(len){out[--len]=n&255;n>>=8;}
    return out;
}
static void append(Bytes& out,const Bytes& data){out.insert(out.end(),data.begin(),data.end());}
static Bytes element(unsigned id,const Bytes& data){
    Bytes out=number(id);
    int width=1;
    while(data.size()>=(1ULL<<(width*7))-1)++width;
    append(out,number((1ULL<<(width*7))|data.size(),width));
    append(out,data);
    return out;
}
static void add(Bytes& out,unsigned id,uint64_t n){append(out,element(id,number(n)));}
static void label(Bytes& out,unsigned id,const char* s){append(out,element(id,Bytes(s,s+strlen(s))));}
constexpr int width=1600,height=860;
struct Video {
    Bytes clusters,cluster,cues;
    int base=0,frames=0;
    void packet(const vpx_codec_cx_pkt_t& packet){
        const auto& f=packet.data.frame;
        int ms=(f.pts*1000+30)/60;
        bool key=f.flags&VPX_FRAME_IS_KEY;
        if(key){
            flush();base=ms;
            add(cluster,0xe7,base);
            Bytes pos,point;
            add(pos,0xf7,1);add(pos,0xf1,clusters.size());
            add(point,0xb3,base);append(point,element(0xb7,pos));
            append(cues,element(0xbb,point));
        }
        Bytes block={0x81,uint8_t((ms-base)>>8),uint8_t(ms-base),uint8_t(key?128:0)};
        auto p=static_cast<const uint8_t*>(f.buf);
        block.insert(block.end(),p,p+f.sz);
        append(cluster,element(0xa3,block));++frames;
    }
    void flush(){
        if(!cluster.empty())append(clusters,element(0x1f43b675,cluster));
        cluster.clear();
    }
    void begin(int ticks){
        Bytes info,video,track;
        add(info,0x2ad7b1,1000000);label(info,0x4d80,"Breakwater");label(info,0x5741,"libvpx");
        double length=ticks*1000./60;
        uint64_t bits;memcpy(&bits,&length,sizeof(bits));
        append(info,element(0x4489,number(bits,8)));
        append(clusters,element(0x1549a966,info));
        add(track,0xd7,1);add(track,0x73c5,1);add(track,0x83,1);label(track,0x86,"V_VP8");add(track,0x23e383,33333333);
        add(video,0xb0,width);add(video,0xba,height);
        append(track,element(0xe0,video));
        append(clusters,element(0x1654ae6b,element(0xae,track)));
    }
    bool finish(const char* path){
        flush();append(clusters,element(0x1c53bb6b,cues));
        Bytes header;
        add(header,0x4286,1);add(header,0x42f7,1);add(header,0x42f2,4);add(header,0x42f3,8);
        label(header,0x4282,"webm");add(header,0x4287,2);add(header,0x4285,2);
        auto webm=element(0x1a45dfa3,header);append(webm,element(0x18538067,clusters));
        return bool(std::ofstream(path,std::ios::binary).write((const char*)webm.data(),webm.size()).flush());
    }
};
static bool readFrame(NSString* path,CGContextRef ctx,vpx_image_t& img){
    auto source=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],nullptr);
    if(!source)return false;
    auto frame=CGImageSourceCreateImageAtIndex(source,0,nullptr);
    CFRelease(source);
    if(!frame)return false;
    CGContextDrawImage(ctx,CGRectMake(0,0,width,height),frame);
    CGImageRelease(frame);
    auto data=static_cast<const uint8_t*>(CGBitmapContextGetData(ctx));
    for(int y=0;y<height;y+=2)for(int x=0;x<width;x+=2){
        int r=0,g=0,b=0;
        for(int j=y;j<y+2;++j)for(int i=x;i<x+2;++i){
            auto p=data+4*(j*width+i);
            img.planes[0][j*img.stride[0]+i]=16+((66*p[0]+129*p[1]+25*p[2]+128)>>8);
            r+=p[0];g+=p[1];b+=p[2];
        }
        img.planes[1][y/2*img.stride[1]+x/2]=128+((-38*r-74*g+112*b+512)>>10);
        img.planes[2][y/2*img.stride[2]+x/2]=128+((112*r-94*g-18*b+512)>>10);
    }
    return true;
}
int main(int argc,char** argv){
    @autoreleasepool {
        if(argc!=3 && argc!=4)return 2;
        const bool encounter=argc==4 && !strcmp(argv[3],"--encounters");
        const bool walk=encounter || (argc==4 && !strcmp(argv[3],"--walk"));
        if(argc==4 && !walk && strcmp(argv[3],"--crossing"))return 2;
        const int first=walk?bw::inspection::last:argc==4?23:bw::inspection::first;
        NSString* folder=[NSString stringWithUTF8String:argv[1]];
        Bytes pixels(width*height*4);
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(pixels.data(),width,height,8,width*4,space,
            uint32_t(kCGBitmapByteOrder32Big)|uint32_t(kCGImageAlphaPremultipliedLast));
        CGColorSpaceRelease(space);
        if(!ctx)return 3;
        CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
        vpx_codec_ctx_t enc{},dec{};
        vpx_codec_enc_cfg_t cfg{};
        if(vpx_codec_enc_config_default(vpx_codec_vp8_cx(),&cfg,0))return 4;
        cfg.g_threads=4;cfg.g_w=width;cfg.g_h=height;cfg.g_lag_in_frames=0;
        cfg.rc_target_bitrate=8500;cfg.rc_end_usage=VPX_VBR;cfg.g_timebase={1,60};cfg.kf_max_dist=60;
        if(vpx_codec_enc_init(&enc,vpx_codec_vp8_cx(),&cfg,0)||
           vpx_codec_dec_init(&dec,vpx_codec_vp8_dx(),nullptr,0)||
           vpx_codec_control(&enc,VP8E_SET_CPUUSED,5))return 5;
        auto img=vpx_img_alloc(nullptr,VPX_IMG_FMT_I420,width,height,1);
        if(!img)return 6;
        int count=0,start=0,total=0;
        // End on the walker leaving the bumper before passing traffic
        // obscures the camera. The complete sequence stays on disk.
        auto cut=[walk,encounter](int scene){
            // Allow three frames for a stable viewport after entering PIE.
            if(encounter)return (bw::encounterRun::frames-3)*2;
            if(walk)return bw::walkthrough::frames*2;
            const int d=bw::inspection::duration[scene-bw::inspection::first];
            return scene==24?std::min(d,221):d;
        };
        for(int i=first;i<=bw::inspection::last;++i)total+=cut(i);
        Video video;
        video.begin(total);
        for(int scene=first;scene<=bw::inspection::last;scene++){
            int index=scene-bw::inspection::first;
            const int reference=walk?-1:bw::inspection::shots[index].ticks;
            const int length=cut(scene);
            int lastGood=-1;
            for(int t=0;t<length;){
                @autoreleasepool {
                    int next=std::min(t+2,length);
                    if(t<reference && next>reference)next=reference;
                    // A viewport readback occasionally contains only the black
                    // editor grid. Hold a neighbouring frame from this scene for
                    // one interval. Fail on missing files or a longer dropout.
                    int source=next;
                    for(int attempt=0;;++attempt){
                        NSString* name=encounter?[NSString stringWithFormat:@"Encounter-%03d.png",source/2+2]:walk?[NSString stringWithFormat:@"Walk-%03d.png",source/2-1]:source==reference ? [NSString stringWithFormat:@"Chase-%d.png",scene]:
                            [NSString stringWithFormat:@"Motion-%d-%03d.png",scene,source];
                        if(!readFrame([folder stringByAppendingPathComponent:name],ctx,*img)){NSLog(@"Missing %@",name);return 7;}
                        int lit=0;
                        for(int y=8;y<height;y+=16)for(int x=8;x<width;x+=16)
                            if(img->planes[0][y*img->stride[0]+x]>42)++lit;
                        if(lit>100){lastGood=source;break;}
                        if(attempt || (t && (lastGood<0 || next-lastGood>2)))return 12;
                        source=t?lastGood:next+2;
                        NSLog(@"Empty viewport %@, holding tick %d",name,source);
                    }
                    if(vpx_codec_encode(&enc,img,start+t,next-t,t?0:VPX_EFLAG_FORCE_KF,VPX_DL_GOOD_QUALITY))return 8;
                    vpx_codec_iter_t iter=nullptr;
                    while(auto packet=vpx_codec_get_cx_data(&enc,&iter)){
                        if(packet->kind!=VPX_CODEC_CX_FRAME_PKT)continue;
                        const auto& f=packet->data.frame;
                        if(vpx_codec_decode(&dec,static_cast<const uint8_t*>(f.buf),f.sz,nullptr,0))return 9;
                        vpx_codec_iter_t it=nullptr;
                        auto frame=vpx_codec_get_frame(&dec,&it);
                        if(!frame||frame->d_w!=width||frame->d_h!=height)return 10;
                        video.packet(*packet);
                    }
                    t=next;++count;
                }
            }
            start+=length;
            printf("Scene %d verified, %d frames so far\n",scene,video.frames);fflush(stdout);
        }
        vpx_img_free(img);vpx_codec_destroy(&enc);vpx_codec_destroy(&dec);CGContextRelease(ctx);
        if(video.frames!=count||!video.finish(argv[2]))return 11;
        printf("WebM %d x %d, %d frames, %.3f s\n",width,height,count,start/60.);
    }
}

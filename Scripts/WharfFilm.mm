// Pack the actual Unreal viewport frames and the synchronous motor mix.
// No interpolation, colour filters, retiming or replacement footage.
#import <AVFoundation/AVFoundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#include <cstdio>
#include <cstdlib>

namespace {
constexpr int sampleRate=48000, fps=30, perFrame=sampleRate/fps;
bool bitmap=false;
NSURL* frameName(NSURL* dir,int frame){
    return [dir URLByAppendingPathComponent:[NSString stringWithFormat:@"Play-%04d.%@",frame,bitmap?@"bmp":@"png"]];
}
CGImageRef image(NSURL* file){
    auto source=CGImageSourceCreateWithURL((__bridge CFURLRef)file,nullptr);
    if(!source)return nullptr;
    auto frame=CGImageSourceCreateImageAtIndex(source,0,nullptr);
    CFRelease(source);
    return frame;
}
bool emitImage(NSURL* file,AVAssetWriterInputPixelBufferAdaptor* pool,int frameNumber){
    auto frame=image(file);
    if(!frame)return false;
    CVPixelBufferRef buffer=nullptr;
    if(CVPixelBufferPoolCreatePixelBuffer(nullptr,pool.pixelBufferPool,&buffer)!=kCVReturnSuccess){
        CGImageRelease(frame);return false;
    }
    auto w=CVPixelBufferGetWidth(buffer),h=CVPixelBufferGetHeight(buffer);
    bool ok=false;
    if(w==CGImageGetWidth(frame) && h==CGImageGetHeight(frame) &&
       CVPixelBufferLockBaseAddress(buffer,0)==kCVReturnSuccess){
        auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(CVPixelBufferGetBaseAddress(buffer),w,h,8,
            CVPixelBufferGetBytesPerRow(buffer),cs,kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);
        if(ctx){
            CGContextSetBlendMode(ctx,kCGBlendModeCopy);
            CGContextDrawImage(ctx,CGRectMake(0,0,w,h),frame);
            CGContextRelease(ctx);
        }
        CGColorSpaceRelease(cs);
        CVPixelBufferUnlockBaseAddress(buffer,0);
        if(ctx)ok=[pool appendPixelBuffer:buffer withPresentationTime:CMTimeMake(frameNumber,fps)];
    }
    CVPixelBufferRelease(buffer);
    CGImageRelease(frame);
    return ok;
}
bool emitAudio(AVAssetWriterInput* input,CMAudioFormatDescriptionRef format,NSData* pcm,int index){
    constexpr size_t bytes=sizeof(int16_t)*perFrame;
    CMBlockBufferRef block=nullptr;
    if(CMBlockBufferCreateWithMemoryBlock(nullptr,nullptr,bytes,kCFAllocatorDefault,nullptr,0,bytes,0,&block))return false;
    auto ptr=static_cast<const uint8_t*>(pcm.bytes)+index*bytes;
    auto err=CMBlockBufferReplaceDataBytes(ptr,block,0,bytes);
    CMSampleBufferRef buffer=nullptr;
    if(!err)err=CMAudioSampleBufferCreateReadyWithPacketDescriptions(nullptr,block,format,perFrame,
        CMTimeMake(index*perFrame,sampleRate),nullptr,&buffer);
    bool ok=!err && [input appendSampleBuffer:buffer];
    if(buffer)CFRelease(buffer);
    CFRelease(block);
    return ok;
}
}
int main(int argc,char** argv){
    @autoreleasepool {
        // The first second holds the car at rest while Unreal streams
        // textures. Optionally cut that second from both tracks together.
        const bool trim=argc==4 && [@(argv[3]) isEqualToString:@"--skip-startup"];
        if(argc!=3 && !trim){
            std::fprintf(stderr,"Usage: wharf-film <capture dir> <new MP4> [--skip-startup]\n");
            return 1;
        }
        auto dir=[NSURL fileURLWithPath:@(argv[1]) isDirectory:YES];
        auto out=[NSURL fileURLWithPath:@(argv[2])];
        if([[NSFileManager defaultManager] fileExistsAtPath:out.path]){
            std::fprintf(stderr,"Refusing to overwrite an existing film\n");return 2;
        }
        auto pcm=[NSData dataWithContentsOfURL:[dir URLByAppendingPathComponent:@"Wharf.s16le"]];
        const int first=trim?fps:0;
        const size_t skip=size_t(first)*2*perFrame;
        if(pcm.length<=skip){
            std::fprintf(stderr,"The audio track is missing or too short for this cut\n");
            return 3;
        }
        if(trim)pcm=[pcm subdataWithRange:NSMakeRange(skip,pcm.length-skip)];
        const int frames=int(pcm.length/(2*perFrame));
        bitmap=[[NSFileManager defaultManager] fileExistsAtPath:[dir URLByAppendingPathComponent:@"Play-0000.bmp"].path];
        auto source=image(frameName(dir,first));
        if(!source || frames<1 || pcm.length!=size_t(frames)*2*perFrame){
            std::fprintf(stderr,"Expected contiguous game frames and 48 kHz mono s16le\n");return 3;
        }
        auto width=CGImageGetWidth(source),height=CGImageGetHeight(source);
        CGImageRelease(source);
        NSError* error=nil;
        auto mux=[[AVAssetWriter alloc] initWithURL:out fileType:AVFileTypeMPEG4 error:&error];
        if(!mux){NSLog(@"%@",error);return 4;}
        mux.shouldOptimizeForNetworkUse=YES;
        // Preserve small lettering and fine paving patterns in full-panel captures.
        const int videoRate=width*height>=2600000 ? 30000000 : 15500000;
        auto video=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:@{
            AVVideoCodecKey:AVVideoCodecTypeH264,AVVideoWidthKey:@(width),AVVideoHeightKey:@(height),
            AVVideoCompressionPropertiesKey:@{AVVideoAverageBitRateKey:@(videoRate),AVVideoExpectedSourceFrameRateKey:@(fps),
                AVVideoMaxKeyFrameIntervalKey:@(fps),AVVideoProfileLevelKey:AVVideoProfileLevelH264HighAutoLevel}
        }];
        auto adaptor=[AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:video
           sourcePixelBufferAttributes:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
              (id)kCVPixelBufferWidthKey:@(width),(id)kCVPixelBufferHeightKey:@(height),
              (id)kCVPixelBufferCGImageCompatibilityKey:@YES,(id)kCVPixelBufferCGBitmapContextCompatibilityKey:@YES}];
        auto audio=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeAudio outputSettings:@{
            AVFormatIDKey:@(kAudioFormatMPEG4AAC),AVSampleRateKey:@(sampleRate),AVNumberOfChannelsKey:@1,AVEncoderBitRateKey:@112000
        }];
        AudioStreamBasicDescription asbd{sampleRate,kAudioFormatLinearPCM,kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked,2,1,2,1,16,0};
        CMAudioFormatDescriptionRef format=nullptr;
        if(CMAudioFormatDescriptionCreate(nullptr,&asbd,0,nullptr,0,nullptr,nullptr,&format))return 5;
        if(![mux canAddInput:video] || ![mux canAddInput:audio])return 6;
        [mux addInput:video];[mux addInput:audio];
        if(![mux startWriting]){NSLog(@"%@",mux.error);return 7;}
        [mux startSessionAtSourceTime:kCMTimeZero];
        int v=0,a=0,stalled=0;
        while(v<frames || a<frames){
            @autoreleasepool {
                bool ok=true,progress=false;
                if(v<frames && video.readyForMoreMediaData){
                    ok=emitImage(frameName(dir,v+first),adaptor,v);
                    if(++v==frames)[video markAsFinished];
                    progress=true;
                }
                if(a<frames && audio.readyForMoreMediaData && (a<v+6 || !progress)){
                    ok=ok && emitAudio(audio,format,pcm,a);
                    if(++a==frames)[audio markAsFinished];
                    progress=true;
                }
                if(!ok || mux.status==AVAssetWriterStatusFailed || stalled>15000){
                    NSLog(@"Frame %d audio %d failed %@",v,a,mux.error);[mux cancelWriting];return 8;
                }
                if(!progress){++stalled;[NSThread sleepForTimeInterval:.002];}
                else stalled=0;
            }
        }
        CFRelease(format);
        [mux endSessionAtSourceTime:CMTimeMake(frames,fps)];
        auto done=dispatch_semaphore_create(0);
        [mux finishWritingWithCompletionHandler:^{dispatch_semaphore_signal(done);}];
        dispatch_semaphore_wait(done,DISPATCH_TIME_FOREVER);
        if(mux.status!=AVAssetWriterStatusCompleted){NSLog(@"%@",mux.error);return 9;}
        std::printf("%d game frames, %zux%zu, %.2fs H.264 + AAC\n",frames,width,height,frames/double(fps));
    }
    return 0;
}

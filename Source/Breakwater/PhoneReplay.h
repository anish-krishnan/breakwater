#pragma once
#include "CoreMinimal.h"

#if PLATFORM_IOS
#include "HAL/PlatformMemory.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "FXRenderingUtils.h"
#include <atomic>

// Created only for -HarborBenchmark. UE has prepared the actual primary view
// rectangles by this point. Ignore offscreen captures and padded allocations.
class FBWReplayViews final : public FWorldSceneViewExtension {
    std::atomic<uint32> Smallest{0};
public:
    FBWReplayViews(const FAutoRegister& Registration,UWorld* World)
        : FWorldSceneViewExtension(Registration,World) {}

    void PreRenderView_RenderThread(FRDGBuilder&,FSceneView& View) override {
        if(!View.bIsViewInfo || !View.bIsGameView || View.bIsSceneCapture ||
           View.bIsReflectionCapture || View.bIsPlanarReflection || View.CustomRenderPass)return;
        const auto Size=UE::FXRenderingUtils::GetRawViewRectUnsafe(View).Size();
        if(Size.X<=0 || Size.Y<=0 || Size.X>65535 || Size.Y>65535)return;
        // Keep both minima in a single snapshot across the render/game boundary.
        auto Old=Smallest.load(std::memory_order_relaxed);
        for(;;){
            const uint32 X=Old?FMath::Min(Old>>16,uint32(Size.X)):uint32(Size.X);
            const uint32 Y=Old?FMath::Min(Old&65535u,uint32(Size.Y)):uint32(Size.Y);
            const uint32 Next=(X<<16)|Y;
            if(Old==Next || Smallest.compare_exchange_weak(Old,Next,std::memory_order_relaxed))return;
        }
    }
    FIntPoint TakeMinimum(){
        const auto Size=Smallest.exchange(0,std::memory_order_relaxed);
        return FIntPoint(Size>>16,Size&65535u);
    }
};
#endif

static FString BWReplayStats(const TSharedPtr<class FBWReplayViews,ESPMode::ThreadSafe>& Views,
                             int32 Width,int32 Height,int32 Duration){
    FIntPoint Scene(0,0);
    int32 Memory=0;
#if PLATFORM_IOS
    if(Views){
        Scene=Views->TakeMinimum();
        Memory=int32(FPlatformMemory::GetStats().UsedPhysical/(1024*1024));
    }
#endif
    return FString::Printf(TEXT(",%d,%d,%d,%d,%d,%d"),Width,Height,Scene.X,Scene.Y,Memory,Duration);
}

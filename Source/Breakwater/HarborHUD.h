#pragma once
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"

// HUD coordinates are output pixels, independent of the scene's dynamic
// resolution. Rasterize glyphs at this size and leave the quad scale at 1.
namespace HarborHUD {
struct Label final : FCanvasTextStringViewItem {
    // Canvas checks the UFont cache type even when Slate supplies the size.
    Label(const FString& Value,float Size,FLinearColor Tint)
        : FCanvasTextStringViewItem(FVector2D::ZeroVector,FStringView(Value),
              FSlateFontInfo(UEngine::GetMediumFont(),FMath::Max(1,FMath::RoundToInt(Size)),TEXT("Bold")),Tint) {}
    FVector2D Measure()const{return Font?GetTextSize(1.f):FVector2D::ZeroVector;}
    void Paint(UCanvas* Surface,float X,float Y,bool Centered=true){
        Position={FMath::RoundToDouble(X),FMath::RoundToDouble(Y)};
        bCentreX=bCentreY=Centered;
        Surface->DrawItem(*this);
    }
};

// A single contour also describes circles and capsules. Fade the outer
// pixel for coverage on the HUD pass, which doesn't receive scene AA.
inline void Round(UCanvas* Surface,float X,float Y,float W,float H,float Radius,
                  FLinearColor Color,float Stroke=0.f){
    const float R=FMath::Min3(Radius,W*.5f,H*.5f);
    const int N=FMath::Clamp(FMath::CeilToInt(FMath::Sqrt(R)*1.35f),4,24);
    FCanvasTriangleItem Shape(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
    Shape.BlendMode=SE_BLEND_Translucent;
    auto& Tris=Shape.TriangleList;
    Tris.Reset((N+1)*4*(Stroke>0?6:3));
    auto Triangle=[&](FVector2D A,FVector2D B,FVector2D C,float AlphaA,float AlphaB,float AlphaC){
        auto& T=Tris.AddDefaulted_GetRef();
        T.V0_Pos=A;T.V1_Pos=B;T.V2_Pos=C;
        T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
        T.V0_Color=T.V1_Color=T.V2_Color=Color;
        T.V0_Color.A*=AlphaA;T.V1_Color.A*=AlphaB;T.V2_Color.A*=AlphaC;
    };
    FVector2D Last,LastNormal;
    for(int I=0;I<=4*(N+1);++I){
        const int Corner=(I/(N+1))%4;
        float Sin,Cos;
        FMath::SinCos(&Sin,&Cos,(Corner+float(I%(N+1))/N)*HALF_PI);
        const FVector2D Normal(Cos,Sin);
        const FVector2D P=FVector2D(X+(Corner==0 || Corner==3?1:-1)*(W*.5f-R),
                                    Y+(Corner<2?1:-1)*(H*.5f-R))+Normal*R;
        if(I){
            auto Band=[&](float Lo,float Hi,float A,float B){
                const FVector2D L=Last+LastNormal*Lo,M=P+Normal*Lo;
                const FVector2D U=Last+LastNormal*Hi,V=P+Normal*Hi;
                Triangle(L,U,V,A,B,B);
                Triangle(L,V,M,A,B,A);
            };
            if(Stroke>0){
                const float Inner=FMath::Max(0.f,.5f*Stroke-.5f);
                Band(-Inner-1,-Inner,0,1);
                Band(-Inner,Inner,1,1);
                Band(Inner,Inner+1,1,0);
            }else{
                Triangle({X,Y},Last-LastNormal*.5,P-Normal*.5,1,1,1);
                Band(-.5f,.5f,1,0);
            }
        }
        Last=P;LastNormal=Normal;
    }
    Surface->DrawItem(Shape);
}
}

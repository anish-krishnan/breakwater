// One shared material for the road, road paint and repairs. No captures,
// extra mesh passes or per-sector updates. The components retain the MID.
#include "WetStreet.h"
#include "UObject/UObjectGlobals.h"

struct FBWWetStreet {
    static bool IsRunoff(const UMaterialInterface* Mat){
        if(!Mat)return false;
        const FName Name=Mat->GetFName();
        return Name==TEXT("M_WharfRunoffSetts") || Name==TEXT("M_WharfRunoffLive") || Name==TEXT("M_Runoff") || Name==TEXT("M_RunoffLive");
    }
    static UMaterialInstanceDynamic* Bind(AActor* Owner,UMaterialInterface* Live){
        // The generated district actor is the outer. A second district,
        // including a PIE copy, has its own namespace and camera uniforms.
        const FName Key=Live->GetFName();
        if(auto* Existing=FindObjectFast<UMaterialInstanceDynamic>(Owner,Key))return Existing;
        return UMaterialInstanceDynamic::Create(Live,Owner,Key);
    }
    static void Update(UMaterialInstanceDynamic* Mat,const bw::Drive& D,const bw::LightProbes& Probes,
                       const FVector& EyeCm,const FVector& Forward,const bw::PhoneQuality& Quality,
                       const bw::OnFoot& Foot,const bw::PlayerGait& Motion,bool Brake){
        const bw::V Eye(EyeCm.X*.01,EyeCm.Y*.01,EyeCm.Z*.01);
        const auto Cast=bw::wet::select(D,Eye,{Forward.X,Forward.Y,Forward.Z},Quality,Foot,Motion,Brake);
        const auto& A=Cast.cars[0];
        const auto& B=Cast.cars[1];
        const auto& Walker=Cast.walker;
        Mat->SetVectorParameterValue(TEXT("WetView"),FLinearColor(Eye.z,A.weight,B.weight,Walker.weight));
        auto Light=[&](bw::physics::XY Center,double Z,bw::RGB Color,double Alpha){
            const auto Irr=Probes.sample({Eye.x+Center.x,Eye.y+Center.y,Z});
            const auto Base=FLinearColor::FromSRGBColor(FColor(uint8(Color>>16),uint8(Color>>8),uint8(Color)));
            return FLinearColor(Base.R*Irr.x,Base.G*Irr.y,Base.B*Irr.z,Alpha);
        };
        static const FName Body[]={TEXT("WetHullA"),TEXT("WetHullB")};
        static const FName Paint[]={TEXT("WetTintA"),TEXT("WetTintB")};
        for(int I=0;I<2;++I){
            const auto& Car=Cast.cars[I];
            if(!Car.weight)continue;
            Mat->SetVectorParameterValue(Body[I],FLinearColor(Car.center.x,Car.center.y,Car.axis.x,Car.axis.y));
            Mat->SetVectorParameterValue(Paint[I],Light(Car.center,Car.ground+.85,Car.paint,Car.roof));
        }
        if(A.weight)Mat->SetVectorParameterValue(TEXT("WetAxles"),FLinearColor(A.ground,A.brake,B.ground,B.brake));
        if(!Walker.weight)return;
        Mat->SetVectorParameterValue(TEXT("WetFigure"),FLinearColor(Walker.center.x,Walker.center.y,Walker.ground,Walker.hip));
        Mat->SetVectorParameterValue(TEXT("WetSoles"),FLinearColor(Walker.lateral[0],Walker.lateral[1],Walker.height[0],Walker.height[1]));
        // Broad shirt colours by scan. The driver's shirt uses the crimson dye.
        constexpr bw::RGB Cloth[]={0x608565,0xc39763,0x468ca7,0x9c3e31,0x65729b,0x466991};
        const auto Tint=Walker.driver?0xaa2941u:Cloth[bw::walkerLook(bw::Drive::personStyle(Walker.index))];
        Mat->SetVectorParameterValue(TEXT("WetCloth"),Light(Walker.center,Walker.ground+1.23,Tint,1.));
    }
};

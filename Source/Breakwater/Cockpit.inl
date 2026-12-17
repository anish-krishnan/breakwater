// Included after the deformation and upload helpers in Harbor.cpp.
struct FBWCockpit {
    UProceduralMeshComponent* Wheel=nullptr;
    FLinearColor Tints[bw::Drive::vehicleCount]{};
    bool Open=false;
    double LastPose=-100.,Turn=0.;
    FBWCockpit(FBWBody& Body,UMaterialInterface* Trim,UMaterialInterface* Glass,
               UMaterialInstanceDynamic* Paint,const bw::RGB* Paints){
        for(int I=1;I<bw::Drive::vehicleCount;++I){
            const auto C=Paints[I-1];
            Tints[I]=FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C)));
        }
        if(!Glass)return;
        Body.Coat=Paint;
        Body.Glazing=UMaterialInstanceDynamic::Create(Glass,Body.Shell->GetOwner());
        if(!Body.Glazing)return;
        const double Undamaged[4]={};
        Body.Revision=-1;
        Body.Update(Undamaged,{});
        Open=Body.Glazed;
        if(!Open){
            // Preserve the opaque stock mesh if a different vehicle template
            // has been installed or the mesh lacks CPU-accessible buffers.
            Body.Glazing=nullptr;
            Body.Revision=-1;
            Body.Update(Undamaged,{});
            UE_LOG(LogTemp,Warning,TEXT("Breakwater coupe glazing unavailable, using original shell"));
            return;
        }
        auto Add=[&](const bw::Mesh& Geometry){
            auto* Part=Upload(Body.Shell->GetOwner(),Geometry,Trim);
            Part->AttachToComponent(Body.Shell->GetAttachParent(),FAttachmentTransformRules::KeepRelativeTransform);
            Part->SetCastShadow(false);
            return Part;
        };
        Add(bw::touring::cabin());
        Wheel=Add(bw::touring::steering());
        Wheel->SetRelativeLocation(WorldPoint(bw::touring::axle()));
        UE_LOG(LogTemp,Display,TEXT("Breakwater coupe glazing %d triangles, cockpit installed"),Body.GlassTriangles);
    }

    void Update(const bw::Drive& D,int Slot,FBWBody& Body,FBWPerson* Driver){
        const auto Origin=Slot?D.trafficPose(Slot-1):D.car;
        bw::touring::Neighbours Traffic;
        for(int I=0;I<=D.activeTraffic();I++){
            if(I!=Slot)Traffic.add(D.vehicleId(I),I?D.trafficPose(I-1):D.car,Origin,D.tallCar(I));
        }
        static const FName AxisNames[]={TEXT("AdjacentA"),TEXT("AdjacentB")};
        static const FName ColourNames[]={TEXT("FinishA"),TEXT("FinishB")};
        for(int I=0;I<2;I++){
            const auto& Hit=Traffic.contact[I];
            const auto& P=Hit.relative;
            FLinearColor Tint=Tints[Hit.id];
            Tint.A=Hit.id?(Hit.tall?1.64f:1.45f):0.f;
            if(D.race.active && Hit.id){
                const auto& Spec=bw::Drive::Race::lineup[Hit.id-1];
                Tint=FLinearColor::FromSRGBColor(FColor(uint8(Spec.tint>>16),uint8(Spec.tint>>8),uint8(Spec.tint)));
                Tint.A=Spec.roof;
            }
            const FLinearColor Frame(P.x,P.y,std::cos(P.yaw),std::sin(P.yaw));
            for(auto* Finish:{Body.Coat,Body.Glazing})if(Finish){
                Finish->SetVectorParameterValue(AxisNames[I],Frame);
                Finish->SetVectorParameterValue(ColourNames[I],Tint);
            }
        }
        if(!Open)return;
        const double S=bw::runoff::station(Origin.x,Origin.y);
        const double Yaw=bw::route(S).yaw;
        Body.Glazing->SetVectorParameterValue(TEXT("PortStation"),FLinearColor(S/bw::runoff::spacing,
            bw::lateral(Origin.x,Origin.y),std::cos(Yaw),std::sin(Yaw)));
        const bool Occupied=!Slot && (D.demo || D.hasDriver(0));
        if(!Occupied){LastPose=-100.;return;}
        // Refresh the scan at 24 Hz, immediately after re-entry and on sharp
        // steering inputs. The wheel and hands always share a sampled angle.
        const double Angle=bw::limit(1.86*D.steerAngle,-.84,.84);
        if(D.time<LastPose || D.time-LastPose>=1./24. || std::abs(Angle-Turn)>.052){
            Turn=Angle;LastPose=D.time;
            const auto Column=bw::touring::column(Turn);
            Wheel->SetRelativeRotation(FRotationMatrix::MakeFromXY(WorldPoint(Column.x),WorldPoint(Column.y)).ToQuat());
            if(Driver){
                auto G=bw::touring::seated(Turn,D.time);
                G.root=Origin;
                G.ground=D.elevation;
                Driver->Pose(G,D.time,1,false);
            }
        }
        if(Driver){
            Driver->Seat(Body.Shell->GetAttachParent()->GetComponentTransform());
            Driver->Show(true);
        }
    }
};

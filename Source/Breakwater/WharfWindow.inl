// Included after camera placement. The two materials share a single shortlist
// and the same atlas. No scene capture and no extra character draw passes.
if(WharfDisplay || WharfClear){
    bw::window::Nearby Reflections{{Eye.X*.01,Eye.Y*.01,Eye.Z*.01}};
    Reflections.moving(Drive,Foot,DriverMotion);
    for(int i=0;i<Places.Num();i++){
        const auto& P=Places[i];
        const auto& Fit=WindowGuests[i];
        Reflections.offer({P.X,P.Y,Fit.X},P.Z,int(Fit.Y),0,Fit.Z);
    }
    static const FName Position[]={TEXT("WindowA"),TEXT("WindowB"),TEXT("WindowC")};
    static const FName Facing[]={TEXT("FacingA"),TEXT("FacingB"),TEXT("FacingC")};
    static_assert(UE_ARRAY_COUNT(Position)==bw::window::slots);
    for(int i=0;i<bw::window::slots;i++){
        const auto Fig=Reflections.selected(i,Quality.fast?1:bw::window::slots);
        for(auto* Pane:{WharfDisplay,WharfClear})if(Pane){
            Pane->SetVectorParameterValue(Facing[i],FLinearColor(std::cos(Fig.pose.yaw),std::sin(Fig.pose.yaw),1./Fig.scale,Fig.weight));
            if(Fig.weight>0.)Pane->SetVectorParameterValue(Position[i],FLinearColor(Fig.pose.x,Fig.pose.y,Fig.floor,Fig.tile));
        }
    }
}

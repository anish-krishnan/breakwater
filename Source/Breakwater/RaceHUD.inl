    // This information stays on the game display when the phone is a controller.
    if(D.race.active){
        using Circuit=bw::Drive::Race;
        const auto& Race=D.race;
        const int Place=Race.position();
        const float Mid=W*.5f,Top=H*Menu::y;
        const int Ticks=FMath::RoundToInt((Race.finished()?Race.stamp[0]:D.time)*100.);
        const FString Time=FString::Printf(TEXT("%d:%02d.%02d"),Ticks/6000,(Ticks/100)%60,Ticks%100);
        const TCHAR* Places[]={TEXT("1ST"),TEXT("2ND"),TEXT("3RD"),TEXT("4TH")};
        if(Race.finished()){
            Panel(Mid,H*.40f,320*S,138*S,22*S);
            Center(D.wharf?TEXT("WHARF CIRCUIT"):TEXT("HARBOR CIRCUIT"),Mid,H*.40f-44*S,1.17,Accent);
            Center(Place==1?TEXT("YOU WIN"):Places[Place-1],Mid,H*.40f-4*S,3.16,White);
            Center(FString::Printf(TEXT("%d LAPS     /     %s"),Circuit::laps,*Time),Mid,H*.40f+41*S,1.32,White);
        }else{
            Panel(Mid,Top,334*S,46*S,18*S);
            Center(FString::Printf(TEXT("%d / %d"),Place,Circuit::rivals+1),Mid-116*S,Top,1.6,Accent);
            Center(FString::Printf(TEXT("LAP  %d / %d"),Race.lap(),Circuit::laps),Mid-13*S,Top,1.16,White);
            Center(Time,Mid+102*S,Top,1.32,White);
            for(float X:{-74.f,48.f})DrawRect(FLinearColor(1,1,1,.26),Mid+X*S,Top-10*S,S,20*S);

            // Same rounded rectangle and finish station as the physical road.
            const float MX=W*Menu::reset,MY=Top+79*S,K=(D.wharf?.435f:.54f)*S;
            Panel(MX,MY,154*S,86*S,17*S);
            HarborHUD::Round(Canvas,MX,MY,(D.wharf?292:224)*K,(D.wharf?105:100)*K,(D.wharf?10:22)*K,FLinearColor(.38,.46,.54),4*S);
            const float LineX=MX+(D.wharf?bw::wharfPath::startX:bw::route(Circuit::line).x-60)*K;
            DrawRect(White,LineX-S,MY+(D.wharf?-52.5:50.)*K-7*S,2*S,14*S);
            for(int I=Circuit::rivals;I>=0;--I){
                if(Race.stamp[I])continue;
                const auto P=I?D.trafficPose(I-1):D.car;
                const float X=MX+(P.x-(D.wharf?0:60))*K,Y=MY+(P.y+(D.wharf?-52.5:50.))*K,R=(I?3.65f:5.f)*S;
                HarborHUD::Round(Canvas,X,Y,2*R+3*S,2*R+3*S,R+1.5f*S,Ink);
                FLinearColor Dot=Accent;
                if(I){
                    const auto C=Circuit::lineup[I-1].tint;
                    Dot=FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C)));
                }
                HarborHUD::Round(Canvas,X,Y,2*R,2*R,R,Dot);
            }
            if(Race.lights || D.time<.85){
                const float Y=H*.315f;
                Panel(Mid,Y,202*S,86*S,18*S);
                Center(D.wharf?TEXT("WHARF CIRCUIT"):TEXT("HARBOR CIRCUIT"),Mid,Y-23*S,1.04,White);
                Center(Race.lights?FString::FromInt(Race.countdown()):FString(TEXT("GO!")),
                       Mid,Y+12*S,2.75,Race.lights?Accent:FLinearColor(.24,1.,.52));
            }else{
                const double Bend=D.wharf?bw::wharfApproach(bw::wharfStation(D.car.x,D.car.y)):Circuit::approach(bw::circuit::station(D.car.x,D.car.y));
                const double Left=Race.lapLength()*Circuit::laps-Race.distance[0];
                FString Cue;
                if(Race.backwards>3.)Cue=TEXT("WRONG WAY");
                else if(Left<40.)Cue=TEXT("FINISH");
                else if(D.speed>14. && Bend<(D.speed*D.speed-144.)/17.+D.speed*.32)Cue=TEXT("BRAKE");
                else if(Bend>0. && Bend<=60.)Cue=FString::Printf(TEXT("LEFT   %d m"),int(FMath::CeilToInt(Bend)));
                else if(Race.lap()==Circuit::laps && Left>Race.lapLength()-35.)Cue=TEXT("FINAL LAP");
                if(!Cue.IsEmpty()){
                    Panel(Mid,Top+49*S,144*S,34*S,14*S);
                    Center(Cue,Mid,Top+49*S,1.16,Accent);
                }
            }
        }
    }

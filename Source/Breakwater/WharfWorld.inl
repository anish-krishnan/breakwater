// Included by AHarborCar::BeginPlay. Keep the eight independent material
// layers in bake order until after lighting is applied, then split spatially.
bw::wharf::Scene SF;
SF.build();
bw::life::wharfPatrons();
Shade(SF.solid,TEXT("WharfSolid"));Shade(SF.hardware,TEXT("WharfHardware"));
Shade(SF.street,TEXT("WharfStreet"));Shade(SF.paving,TEXT("WharfPaving"));Shade(SF.panes,TEXT("WharfPanes"));
auto Sections=[&](bw::Mesh& Layer,UMaterialInterface* Surface,double Glow=0,bool Shadows=true){
    // Two blocks, plus a ring of skyline cells. Group by centroid only
    // after baking to keep the irradiance and ordered vertices aligned.
    bw::Mesh Cells[8*5];
    for(size_t i=0;i<Layer.data.size();i+=3){
        auto C=(Layer.data[i].pos+Layer.data[i+1].pos+Layer.data[i+2].pos)*(1./3.);
        int X=FMath::Clamp(FMath::FloorToInt(C.x/54.f)+4,0,7);
        int Y=FMath::Clamp(FMath::FloorToInt((C.y+30.f)/54.f)+1,0,4);
        auto& Tile=Cells[X+8*Y].data;
        Tile.insert(Tile.end(),Layer.data.begin()+i,Layer.data.begin()+i+3);
    }
    // Release each source buffer before registering the tile copies.
    // Procedural mesh components now own their indexed render geometry.
    Layer=bw::Mesh{};
    for(auto& Tile:Cells)if(!Tile.data.empty()){
        Upload(Port,Tile,Surface,Glow,true)->SetCastShadow(Shadows);
        Tile=bw::Mesh{};
    }
};
bw::Mesh Render,Brickwork,Trim,Woodwork,Fabricwork,Lacquer;
for(size_t I=0;I<SF.solid.data.size();I+=3){
    auto* Target=&Trim;
    switch(SF.solid.data[I].rgb){
    case 0x94533e:case 0xb57f64:case 0xb7785b:case 0x936458:case 0xad8874:
        Target=&Brickwork;break;
    case 0x906447:case 0x725a44:case 0x785037:case 0x94684b:
        Target=&Woodwork;break;
    case 0xcbbaac:case 0xbebbb3:case 0xafb7b6:case 0xd8c7a8:case 0xe1dcd1:
    case 0x8a6c5b:case 0xb09676:case 0xe4c6a1:case 0xd2b68b:case 0xbfb7a8:
        Target=&Render;break;
    }
    if((SF.solid.data[I].rgb>>24)==1)Target=&Lacquer;
    if((SF.solid.data[I].rgb>>24)==0xe0)Target=&Fabricwork;
    Target->data.insert(Target->data.end(),SF.solid.data.begin()+I,SF.solid.data.begin()+I+3);
}
SF.solid=bw::Mesh{};
auto* Painted=Scanned(TEXT("WharfMarinePaint"),Mat);
Sections(Render,Scanned(TEXT("WharfFacade"),Masonry));Sections(Brickwork,Brick);Sections(Woodwork,Wood);Sections(Trim,Painted);
Sections(Fabricwork,Scanned(TEXT("Linen"),Mat));
Sections(Lacquer,Scanned(TEXT("WharfLacquer"),Painted));
SF.fittings.data.assign(SF.hardware.data.begin()+SF.fittingsBegin,SF.hardware.data.end());
SF.hardware.data.resize(SF.fittingsBegin);
Sections(SF.hardware,Painted);
Sections(SF.fittings,Scanned(TEXT("WharfMetalwork"),Painted));
if(auto* Vapour=Scanned(TEXT("WharfSteam"),nullptr))Sections(SF.steam,Vapour,0,false);
Sections(SF.warning,Scanned(TEXT("WharfWarning"),Mat),0,false);
Sections(SF.stems,Bark);
Sections(SF.prints,Scanned(TEXT("WharfPrints"),Mat),0,false);
Sections(SF.printLayer,Scanned(TEXT("WharfType"),Mat),0,false);
Sections(SF.leaves,Scanned(TEXT("WharfCanopy"),Foliage));
Sections(SF.fronds,Scanned(TEXT("WharfFronds"),Foliage));
Sections(SF.paving,Scanned(TEXT("WharfFootway"),ConcreteFinish));
bw::Mesh Cobble,Tarmac;
for(size_t I=0;I<SF.street.data.size();I+=3){
    const auto& A=SF.street.data[I];
    const double Curb=bw::wharfPath::south((A.pos.x+SF.street.data[I+1].pos.x+SF.street.data[I+2].pos.x)/3.);
    const bool Jefferson=A.pos.y>=-2.55 && A.pos.y<=Curb+.02 && SF.street.data[I+2].pos.y>=-2.55 && SF.street.data[I+2].pos.y<=Curb+.02;
    auto& Surface=Jefferson?Cobble:Tarmac;
    Surface.data.insert(Surface.data.end(),SF.street.data.begin()+I,SF.street.data.begin()+I+3);
}
SF.street=bw::Mesh{};
if(auto* Block=Scanned(TEXT("WharfRunoffSetts"),nullptr))WetSetts=FBWWetStreet::Bind(Port,Block);
Sections(Cobble,WetSetts?WetSetts:Asphalt);
Sections(Tarmac,Asphalt);
bw::Mesh Sash,DisplayGlass,VehicleGlass;
for(size_t I=0;I<SF.panes.data.size();I+=3){
    const auto Ink=SF.panes.data[I].rgb;
    auto& Layer=Ink==bw::wharf::fleet::glazing?VehicleGlass:((Ink&0x80000000U)?Sash:DisplayGlass);
    Layer.data.insert(Layer.data.end(),SF.panes.data.begin()+I,SF.panes.data.begin()+I+3);
}
SF.panes=bw::Mesh{};
Sections(VehicleGlass,AutoGlass,0,false);
Sections(Sash,Scanned(TEXT("WharfSash"),Glass),0,false);
auto* ClearPane=Scanned(TEXT("WharfApartmentGlass"),Glass);
if(Glass!=Mat)WharfDisplay=FBWWetStreet::Bind(Port,Glass);
if(ClearPane!=Mat)WharfClear=FBWWetStreet::Bind(Port,ClearPane);
Sections(DisplayGlass,WharfDisplay?WharfDisplay:Glass,0,false);
Sections(SF.glass,WharfClear?WharfClear:ClearPane,0,false);
Sections(SF.lamps,Mat,2.5,false);
Upload(Port,SF.water,Tide?Tide:Mat)->SetCastShadow(false);
{
    bw::Mesh Land,Homes;
    bw::wharf::hills(Land);
    bw::wharf::bayLandmarks(Land);
    bw::wharf::hillsideHomes(Homes);
    Upload(Port,Land,Mat,0,true)->SetCastShadow(false);
    Upload(Port,Homes,Mat,0,true)->SetCastShadow(false);
    UE_LOG(LogTemp,Display,TEXT("Breakwater Wharf horizon %d triangles"),int((Land.data.size()+Homes.data.size())/3));
    namespace Star=bw::wharf::star;
    bw::Mesh Base,Rim;
    Star::supports(Base);
    Star::rim(Rim);
    Upload(Port,Base,Mat,0,true);
    Rotor=Upload(Port,Rim,Mat);
    static_assert(Star::count==UE_ARRAY_COUNT(Pods));
    for(int i=0;i<Star::count;++i){
        bw::Mesh Cabin;
        Star::cabin(Cabin,i);
        Pods[i]=Upload(Port,Cabin,Mat);
    }
}
for(int Axis=0;Axis<2;++Axis)for(int Lamp=0;Lamp<3;++Lamp){
    auto* Part=Upload(Port,SF.signalGlow[Axis][Lamp],Mat,3.7,true);
    Part->SetCastShadow(false);
    Part->SetVisibility(false);
    Signals[Axis][Lamp]=Part;
}
auto MakePCC=[&](double X,double Y,double Yaw,double Pitch,bool Boston){
    bw::Mesh Tram,Lighting,Windows,Type,SafetyGlass;
    bw::wharfPCC(Tram,Lighting,Windows,Boston,&Type,&SafetyGlass);
    auto* Car=Upload(Port,Tram,Scanned(TEXT("WharfLacquer"),Mat),0,true);
    Link(Upload(Port,Lighting,Mat,2.15,true),Car);
    Link(Upload(Port,Windows,Glass,0,true),Car);
    auto* Cab=Upload(Port,SafetyGlass,Scanned(TEXT("WharfApartmentGlass"),Glass),0,true);
    Cab->SetCastShadow(false);
    Link(Cab,Car);
    auto* Labels=Upload(Port,Type,Scanned(TEXT("WharfType"),Mat),0,true);
    Labels->SetCastShadow(false);
    Link(Labels,Car);
    Car->SetWorldLocationAndRotation(FVector(100.*X,100.*Y,100.*(bw::wharfGrade(X,Y)+.019)),FRotator(Pitch,Yaw,0.));
    return Car;
};
Streetcar=MakePCC(-149.6,85.,90.,.49,false);
InboundPCC=MakePCC(bw::wharfPath::platform,bw::wharfPath::track,180.,-.047,true);
RaceMarks=Upload(Port,bw::wharfRaceMarkings(),Mat,0,true);
UE_LOG(LogTemp,Display,TEXT("Breakwater Wharf illumination %d/5 layers, %d source footprints, road=%s glass=%s water=%s"),
    LightLayers,int(UE_ARRAY_COUNT(bw::sfmap::buildings)),*GetNameSafe(Asphalt),*GetNameSafe(Glass),*GetNameSafe(Tide));

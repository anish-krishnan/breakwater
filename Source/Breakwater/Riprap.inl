// One static upload for the whole quay. The UV islands follow each
// rotated stone and cannot use the world projection of the flat apron.
if(auto* Aggregate=Scanned(TEXT("Ballast"),nullptr)){
    const auto Bank=bw::riprap::shore();
    TArray<FVector> Positions,RockNormals;
    TArray<FVector2D> Texels;
    TArray<FProcMeshTangent> Basis;
    TArray<FColor> Modulation;
    TArray<int32> RockFaces;
    const int32 PointCount=int32(Bank.points.size());
    Positions.Reserve(PointCount);
    RockNormals.Reserve(PointCount);
    Texels.Reserve(PointCount);
    Basis.Reserve(PointCount);
    Modulation.Reserve(PointCount);
    for(const auto& P:Bank.points){
        Positions.Add(WorldPoint(P.pos));
        RockNormals.Emplace(P.normal.x,P.normal.y,P.normal.z);
        Texels.Emplace(P.u,P.v);
        Basis.Emplace(FVector(P.tangent.x,P.tangent.y,P.tangent.z),false);
        Modulation.Emplace(uint8(247*P.light),uint8(252*P.light),uint8(255*P.light),255);
    }
    RockFaces.Reserve(int32(Bank.indices.size()));
    for(size_t i=0;i<Bank.indices.size();i+=3)
        RockFaces.Append({Bank.indices[i],Bank.indices[i+2],Bank.indices[i+1]});
    auto* Revetment=NewObject<UProceduralMeshComponent>(Port);
    Revetment->SetupAttachment(Port->GetRootComponent());
    Revetment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Revetment->SetMobility(EComponentMobility::Movable);
    Revetment->RegisterComponent();
    Revetment->CreateMeshSection(0,Positions,RockFaces,RockNormals,Texels,Modulation,Basis,false);
    Revetment->SetMaterial(0,Aggregate);
}

// The same scanned rock, hull, order and transforms on servers and clients.
// Centres stay outside the authored yard and trail buffers. No optional art.
void BuildOutcrops(AActor* Land,TArray<FBox>& WatchShelves)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/rock_07/rock_07/StaticMeshes/rock_07"));
    if(!Mesh){ UE_LOG(LogTemp,Error,TEXT("Missing rock_07 for ridge collision")); return; }
#if WITH_EDITOR
    if(Mesh->IsCompiling()) FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
#endif
    auto* Rocks=NewObject<UInstancedStaticMeshComponent>(Land,TEXT("RidgeStone"));
    Rocks->SetupAttachment(Land->GetRootComponent());
    Rocks->SetNetAddressable();
    Rocks->SetMobility(EComponentMobility::Static);
    Rocks->SetStaticMesh(Mesh);
    Rocks->SetCanEverAffectNavigation(false);
    Rocks->SetCollisionProfileName(TEXT("BlockAll"));
    Rocks->SetCullDistances(38000,51000);
    const auto Bounds=Mesh->GetBounds();
    const double Top=Bounds.BoxExtent.Z;
    const double Width=Bounds.BoxExtent.Size2D()+Bounds.Origin.Size2D();
    TArray<FTransform> Poses;
    FRandomStream Ice(32887);
    for(int I=0;I<12400;++I){
        const double X=Ice.FRandRange(-1700,1700),Y=Ice.FRandRange(-1700,1700);
        if(Coast::Height(X,Y)<3 || Coast::Cover(X,Y).rock<.56) continue;
        const double DX=Coast::Height(X+3,Y)-Coast::Height(X-3,Y);
        const double DY=Coast::Height(X,Y+3)-Coast::Height(X,Y-3);
        const double Angle=FMath::Atan2(DY,DX);
        const double Size=Ice.FRandRange(3.8,8.);
        for(int J=-1;J<=1;++J){
            const double U=X-J*Size*.56*FMath::Sin(Angle),V=Y+J*Size*.56*FMath::Cos(Angle);
            const double Rise=J==0?Size:Size*Ice.FRandRange(.43,.78);
            const double Scale=Rise*50./FMath::Max(1.,Top);
            const double Radius=Width*Scale/100.;
            if(!Coast::OffRoad(U,V,Radius)) continue;
            const FVector P(U,V,0);
            bool Reserved=false;
            for(const FVector& Site:Outposts)
                if(FVector::Dist2D(P,Site)<Radius+38.) Reserved=true;
            if(Reserved) continue;
            const double Z=100.*(SettlementGround(U,V)-Rise*.51)-(Bounds.Origin.Z-Top)*Scale;
            Poses.Emplace(FRotator(0,FMath::RadiansToDegrees(Angle)+Ice.FRandRange(-17,17),0),
                          FVector(U*100,V*100,Z),FVector(Scale));
        }
    }
    // High Watch sits below four broken shelves. Leave the central runoff
    // channel exposed and keep the full hull away from the tower foundations.
    const int FirstShelf=Poses.Num();
    FRandomStream Frost(7145);
    for(const FVector& Seam:{FVector(-1206,211,6),FVector(-1180,219,9),
                             FVector(-1144,210,7),FVector(-1114,217,5)}){
        for(int J=-4;J<=4;++J){
            const double X=Seam.X+J*3.55;
            const double Y=Seam.Y+J*1.38+Frost.FRandRange(-2,2);
            const double Rise=Seam.Z*(1.-.16*FMath::Abs(J))*Frost.FRandRange(.74,1.21);
            const double Scale=Rise*50./FMath::Max(1.,Top);
            const double Radius=Width*Scale/100.;
            // Within this stretch the ridge road's gradient stays below .5.
            if(Coast::Trail(X,Y)<1.2*Radius+25. ||
               FVector::Dist2D(FVector(X,Y,0),Outposts[0])<Radius+35.) continue;
            const double Z=100.*(SettlementGround(X,Y)-Rise*.48)-(Bounds.Origin.Z-Top)*Scale;
            Poses.Emplace(FRotator(0,Frost.FRandRange(-84,-54),0),
                          FVector(X*100,Y*100,Z),FVector(Scale));
            if(Land->GetNetMode()!=NM_DedicatedServer)
                WatchShelves.Add(Bounds.GetBox().TransformBy(Poses.Last()).ExpandBy(45.));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Watch ledges %d"),Poses.Num()-FirstShelf);
    Rocks->AddInstances(Poses,false,false,false);
    Rocks->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("Ridge collision instances %d"),Poses.Num());
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("BellCheckRoad"))){
        int Hits=0,Probes=0;
        auto Probe=[&](int N){
            ++Probes;
            const FVector C=Poses[N].TransformPosition(Bounds.Origin),D(0,0,1800);
            FHitResult Hit;
            if(Rocks->LineTraceComponent(Hit,C+D,C-D,FCollisionQueryParams::DefaultQueryParam)) ++Hits;
        };
        for(int N=0;N<FirstShelf;N+=50) Probe(N);
        for(int N=FirstShelf;N<Poses.Num();++N) Probe(N);
        if(!Hits || Hits!=Probes) { UE_LOG(LogTemp,Error,TEXT("Ridge hull verification failed %d of %d"),Hits,Probes); }
        else { UE_LOG(LogTemp,Display,TEXT("Ridge hull verification passed %d"),Hits); }
    }
#endif
}

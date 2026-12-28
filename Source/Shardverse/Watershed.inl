// This pass only dresses the Reach. The first 80 m and the keepers' plots
// belong to their authored gardens. Coordinates are in metres until upload.
{
    FRandomStream Wild(17237);
    auto Pick=[&](float A,float B){return Wild.FRandRange(A,B);};
    auto Vacant=[&](double X,double Y,double Margin){
        return X*X+Y*Y>6400. && Coast::Trail(X,Y)>Margin && !InVillage(X,Y);
    };
    auto PlaceWild=[&](FSet* Set,double X,double Y,double H,double Size,double Sink,double Angle){
        // Keep the two standards and the camera path clear without changing the random stream.
        if(FVector::DistSquared2D(FVector(X*100,Y*100,0),Needle::Centre())<1800.*1800.) return;
        if(!Set) return;
        const auto Bounds=Set->GetStaticMesh()->GetBounds();
        const double Scale=Size*50./FMath::Max(1.,double(Bounds.BoxExtent.Z));
        const double Base=100.*(H-Sink)-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale;
        Batches.FindChecked(Set).Emplace(FRotator(0,Angle,0),FVector(X*100,Y*100,Base),FVector(Scale));
    };
    // A sparse field of isolated trees survives between closely spaced stands.
    // Reserve an open shoulder on each trail even when optional meshes change.
    int Stands=0,Saplings=0;
    for(int I=0;I<41800;++I){
        const double X=Pick(-1800,1800),Y=Pick(-1800,1800);
        if(!Vacant(X,Y,12.)) continue;
        const double H=SettlementGround(X,Y);
        if(H<1) continue;
        const auto Soil=Coast::Cover(X,Y);
        if(Soil.rock>.53) continue;
        if(Pick(0,1)>.20+Soil.wood*.92) continue;
        const bool Stand=Soil.wood>.39;
        const bool Upland=H>138.+Pick(-21,21);
        const double Tall=Pick(10.,17.)*(Upland?1.12:1.);
        const int Count=Stand?3:1;
        for(int J=0;J<Count;++J){
            const double U=X+(J?Pick(4,10)*(J==1?1:-1):0);
            const double V=Y+(J?Pick(-8,8):0);
            if(!Vacant(U,V,9.5)) continue;
            const double Z=SettlementGround(U,V);
            if(Z<1.) continue;
            const bool Pale=Pick(0,1)<.37;
            auto* Species=Upland?Pine:Pale?(J?BirchAlt:Birch):(J?BroadleafAlt:Broadleaf);
            if(!Species) Species=Pale?Elm:OakTree;
            PlaceWild(Species,U,V,Z,J?Tall*Pick(.44,.84):Tall,J?.34:.52,Pick(0,360));
            if(J) ++Saplings;
        }
        if(Stand) ++Stands;
    }
    #include "Windbreaks.inl"
    #include "Heather.inl"
    UE_LOG(LogTemp,Display,TEXT("Watershed stands %d young trees %d"),Stands,Saplings);
}

{
    // Leave a clean break in the existing road scatter at the orchard path.
    for(auto* Set:{Birch,BirchAlt,Broadleaf,BroadleafAlt,Pine,Elm,OakTree,Moss,Stone,Bush,Fern,Iris,Poppy,Grass}){
        if(!Set) continue;
        Batches.FindChecked(Set).RemoveAll([](const FTransform& T){
            const FVector P=T.GetLocation()*.01;
            return Coast::Orchard::Reserve(P.X,P.Y) ||
                (P.X<-45 && P.X>=-63 && FMath::Abs(P.Y-Coast::Orchard::Row)<2.6);
        });
    }
    FRandomStream Bloom(1415);
    for(int I=0;I<15;++I){
        const FVector Root=OrchardArt::Root(I);
        const FVector Light=OrchardArt::Bulb(I);
        const FVector Across=FVector(Light.X-Root.X,Light.Y-Root.Y,0);
        auto* Tree=I==14?Elm:OakTree;
        if(!Tree) continue;
        const auto Box=Tree->GetStaticMesh()->GetBounds();
        const double Height=I==14?354.:Bloom.FRandRange(876,1160);
        const double Scale=Height/(2*Box.BoxExtent.Z);
        Batches.FindChecked(Tree).Emplace(FRotator(0,Bloom.FRandRange(0,360),0),
            Root-FVector(0,0,Scale*(Box.Origin.Z-Box.BoxExtent.Z)+Height*.041),FVector(Scale));
        // A fishing lantern hangs from a short braced arm on the inward face.
        const FVector Arm=Light+FVector(0,0,59);
        Beam(Arm-Across,Arm+Across*.17,9,Oak);
        Beam(Arm-Across-FVector(0,0,51),Arm-Across*.22,6,Wood);
        Beam(Arm,Light+FVector(0,0,23),3,Brass);
        for(double Sign:{-1.,1.}){
            Put(1,Light+FVector(0,0,Sign*19),{31,31,6},Brass);
            Beam(Light+FVector(0,Sign*14,-19),Light+FVector(0,Sign*14,19),3,Oak);
        }
        Put(3,Light+FVector(0,0,28),{48,48,16},Sea);
        if(I<14) Put(2,Light,{32,32,40},Glass);
        else Put(2,Light,{29,29,37},Sea);
        for(int J=0;J<31;++J){
            const double Angle=Bloom.FRandRange(0,2*PI),Radius=Bloom.FRandRange(.52,2.25);
            const FVector P=OrchardArt::Foot(Root.X*.01+Radius*FMath::Cos(Angle),Root.Y*.01+Radius*FMath::Sin(Angle));
            if(I==14 && P.X>Root.X && FMath::Abs(P.Y-Root.Y)<91) continue;
            auto* Herb=J%5==0?Fern:J%3==0?Iris:Poppy;
            if(!Herb) continue;
            const double Size=Bloom.FRandRange(.19,.39)*(Herb==Fern?1.65:1.);
            Batches.FindChecked(Herb).Emplace(FRotator(0,Bloom.FRandRange(0,360),0),P-FVector(0,0,4),FVector(Size));
        }
    }
}
    // Bee forage. Leave the approach from the first pair of trees bare.
    // The smaller flowers sit below the landing boards on the uphill side.
    {
        FRandomStream Seed(14015);
        int Planted=0;
        for(int Row=0;Row<4;++Row){
            const double Edge=-69.-Row*10.8;
            for(int J=0;J<22;++J){
                const double Y=1107.+J*1.13;
                const double X=Edge+2.45*FMath::Sin(J*.37+Row);
                if((J+Row)%5==0 || (Row==2 && J>13) || (Row==3 && J<9)) continue;
                for(int K=0;K<11;++K){
                    const double A=X+Seed.FRandRange(-1.05,1.05), B=Y+Seed.FRandRange(-1.4,1.4);
                    if(FMath::Abs(A+75.9)<1.25 || FMath::Abs(B-1116.5)<.85 ||
                       Coast::Trail(A,B)<6. || FVector::Dist2D(FVector(A,B,0),Outposts[1])<26.) continue;
                    const auto P=OrchardArt::Foot(A,B);
                    if(FVector::Dist2D(P,Apiary::Base(0))<375. && A>-78.3) continue;
                    auto* Set=K<6?Marram:(Row+J/4)%3?Iris:Poppy;
                    if(!Set) continue;
                    const double Height=Seed.FRandRange(.24,.64)*(K<6?.62:1.);
                    const auto Bounds=Set->GetStaticMesh()->GetBounds();
                    const double Scale=Height*50./FMath::Max(1.,double(Bounds.BoxExtent.Z));
                    const double Sink=Height*17.+(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale;
                    Batches.FindChecked(Set).Emplace(FRotator(0,Seed.FRandRange(0,360),0),
                        P-FVector(0,0,Sink),FVector(Scale));
                    ++Planted;
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Bee forage %d plants"),Planted);
    }

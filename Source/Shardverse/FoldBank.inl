    {
        FRandomStream Beds(75361);
        int Count=0;
        for(auto T:Fold::Trees){
            FSet* Tree=Count%4==0?Elm:Count%4==3?OakTree:Pine;
            if(!Tree){UE_LOG(LogTemp,Error,TEXT("Missing Fold tree"));continue;}
            const auto Box=Tree->GetStaticMesh()->GetBounds();
            const double Scale=T.Height*50./Box.BoxExtent.Z;
            Batches.FindChecked(Tree).Emplace(FRotator(0,Beds.FRandRange(0,360),0),
                Fold::Ground(T.X,T.Y)-FVector(0,0,Scale*(Box.Origin.Z-Box.BoxExtent.Z)+T.Height*4.),FVector(Scale));
            ++Count;
            for(int I=0;I<38;I++){
                double A=Beds.FRandRange(0,2*PI), D=Beds.FRandRange(.55,3.6);
                const auto P=Fold::Ground(T.X+D*FMath::Cos(A),T.Y+.63*D*FMath::Sin(A));
                if(Coast::RoadCoverage(P.X*.01,P.Y*.01)>.015) continue;
                // Keep the windbreak undergrowth below the camera on the steep seaward bank.
                const double Size=Beds.FRandRange(.46,.94);
                Plant(I%7==0?Bush:I%3==0?Fern:Grass,P-FVector(0,0,6),
                    Size*(I%7==0?.30:I%3?4.:1.));
            }
        }
        // Leave gaps at both ends of the path for walking between rows.
        for(double Side:{-1.,1.})for(int I=0;I<54;I++){
            const double X=-10.7+Side*Beds.FRandRange(1.26,4.1);
            const double Y=Beds.FRandRange(1.65,3.62);
            Plant(I%6==0?Poppy:I%3==0?Fern:Grass,Ground(2,X,Y,-.045),
                Beds.FRandRange(.33,.61)*(I%3?5.:1.));
        }
        UE_LOG(LogTemp,Display,TEXT("Fold windbreak trees %d"),Count);
    }

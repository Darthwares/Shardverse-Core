{
    const double H=Ferry::Rail();
    auto Frame=[&](double X,double Y,double Z){
        auto P=Ferry::Point(X,Y);
        P.Z=H+Z;
        return P*100.;
    };
    for(double X:{-2.9,2.9}){
        Beam(Frame(X,-1.81,-.14),Frame(X,1.81,-.14),19,Oak);
        for(double Y:{-1.4,1.4}){
            const auto Base=Ferry::Point(X,Y)*100.-FVector(0,0,25);
            const auto Cap=Frame(X,Y,.08);
            Put(1,(Base+Cap)*.5,{24,24,Cap.Z-Base.Z},Oak);
            Put(1,Base+FVector(0,0,36),{38,38,54},Slate);
            for(double Z:{-.33,-.42,-.51}) Put(1,Frame(X,Y,Z),{28,28,6},Brass);
            Beam(Frame(X,Y,-.95),Frame(.66*X,Y,-.13),13,Wood);
        }
        // Fishing lanterns suspended from the two thwarts.
        const auto Light=Frame(X,0,-.63);
        Beam(Light,Frame(X,0,-.17),4,Oak);
        Put(1,Light,{28,28,31},Glass);
        for(double Z:{-18.,18.}) Put(1,Light+FVector(0,0,Z),{36,36,7},Brass);
        Put(3,Light+FVector(0,0,30),{46,46,19},Sea);
    }
    for(double Y:{-1.4,1.4}) Beam(Frame(-3.35,Y,-.045),Frame(3.35,Y,-.045),12,Oak);
    FRandomStream Bank(84721);
    int Count=0;
    for(auto T:Ferry::Copse){
        const auto Root=Ferry::Point(T.Along,T.Across);
        FSet* Tree=Count%4==0?Elm:Count%4==1?Pine:OakTree;
        if(!Tree){UE_LOG(LogTemp,Error,TEXT("Missing ferry tree"));continue;}
        const auto Box=Tree->GetStaticMesh()->GetBounds();
        const double Scale=T.Height*50./Box.BoxExtent.Z;
        Batches.FindChecked(Tree).Emplace(FRotator(0,Bank.FRandRange(0,360),0),
            Root*100.-FVector(0,0,Scale*(Box.Origin.Z-Box.BoxExtent.Z)+T.Height*4.),FVector(Scale));
        ++Count;
        for(int I=0;I<47;++I){
            double A=Bank.FRandRange(0,2*PI), D=Bank.FRandRange(.55,3.35);
            const auto P=Ferry::Point(T.Along+D*FMath::Cos(A),T.Across+.73*D*FMath::Sin(A));
            if(Coast::RoadCoverage(P.X,P.Y)>.015 || Ferry::Inside(P)) continue;
            auto* Herb=I<3?Bush:I%4==0?Fern:I%4==1?(Count%2?Iris:Poppy):Grass;
            if(!Herb) continue;
            const double S=Bank.FRandRange(.24,.47)*(Herb==Grass?9.:Herb==Bush?1.97:Herb==Fern?1.4:1.);
            Batches.FindChecked(Herb).Emplace(FRotator(0,Bank.FRandRange(0,360),0),
                P*100.-FVector(0,0,Herb==Bush?10.:4.),FVector(S));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("North bank trees %d"),Count);
}

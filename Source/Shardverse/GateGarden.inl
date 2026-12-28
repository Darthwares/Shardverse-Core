// The fishing families hang a glass float for each crossing. Keep all
// permanent parts in the shared scenery batches. The last light belongs to
// the replicated memorial group and needs no additional saved state.
{
    for(int Row=0;Row<3;++Row){
        const double X=Gate::Rows[Row];
        for(double Side:{-1.,1.}){
            const double Y=Side*Gate::Span;
            Put(1,{X,Y,220},{23,23,573},Oak);
            for(double H:{29.,64.,421.,472.,501.})
                Put(1,{X,Y,H},{31,31,9},Brass);
            Put(3,{X,Y,531},{57,57,56},Sea);
            Put(2,{X,Y,562},{12,12,16},Brass);
            Beam({X,Y,385},{X,Y-Side*75,451},11,Wood);
            Beam({X,Y+Side*20,452},{X,Y-Side*84,452},14,Oak);
        }
        for(int K=-12;K<12;++K){
            const double A=K*25.5,B=A+25.5;
            Beam({X,A,Gate::Cord(A)},{X,B,Gate::Cord(B)},4,Oak);
        }
        for(int K=-2;K<=2;++K){
            const double Y=K*102., Z=Gate::Center(K);
            Beam({X,Y,Gate::Cord(Y)},{X,Y,Z+22},3,Wood);
            if(!Gate::Lost(Row,K)) Put(2,{X,Y,Z},{39,39,Gate::LanternHeight},Glass);
            for(double S:{-1.,1.}){
                Put(1,{X,Y,Z+21*S},{26,26,7},Brass);
                Put(1,{X,Y,Z+16*S},{33,33,4},Oak);
                Beam({X+S*15,Y,Z+17},{X+S*15,Y,Z-17},3,Oak);
            }
            Put(3,{X,Y,Z+27},{46,46,17},Sea);
            Put(2,{X,Y,Z-29},{10,10,13},Brass);
        }
    }
    // Retaining courses screen the vertical faces of the two raised paths.
    auto Border=[&](FVector Start,FVector Step,int Count){
        for(int J=0;J<Count;++J){
            const FVector P=Start+J*Step;
            for(int Layer=0;Layer<3;++Layer)
                Put(0,P+FVector(0,0,-12.-Layer*33.-(J%3)*1.25),
                    {Step.X?98.:33.,Step.Y?98.:33.,32.},Stones[(J+Layer*2)%5]);
        }
    };
    Border({-1590,-269,0},{-100,0,0},19);
    Border({-1590,269,0},{-100,0,0},13);
    Border({-2878,310,0},{0,100,0},30);
    Border({-3422,310,0},{0,100,0},30);

    // Independent seed. No change to the plots or roadside stories farther out.
    FRandomStream Seed(1519);
    auto Range=[&](float A,float B){return Seed.FRandRange(A,B);};
    auto PlantAt=[&](FSet* Set,double X,double Y,double H,double Scale){
        if(Set) Batches.FindChecked(Set).Emplace(FRotator(0,Range(0,360),0),FVector(X,Y,H),FVector(Scale));
    };
    // Sample the actual upper surface at the seam once during construction.
    // Buildings, raised paths and tree collision are registered afterwards.
    int Misses=0;
    auto Soil=[&](double X,double Y){
        FHitResult Hit;
        if(Land->GetWorld()->LineTraceSingleByChannel(Hit,{X,Y,1200},{X,Y,-500},ECC_Visibility))
            return Hit.ImpactPoint.Z;
        ++Misses;
        return 100.*SettlementGround(X*.01,Y*.01);
    };
    for(double Side:{-1.,1.}){
        for(int J=0;J<3;++J){
            const double X=Gate::Rows[J], Y=Side*(615.+J%2*176.);
            const double H=Soil(X,Y);
            PlantAt(J==1?Elm:OakTree,X,Y,H-20,1.66+.12*J);
            PlantAt(Roots,X,Y,H-2,1.44);
        }
        for(int J=0;J<150;++J){
            const double X=Range(-2740,-1550),Y=Side*Range(322,785);
            const double H=Soil(X,Y);
            PlantAt(Grass,X,Y,H-3,Range(2,4));
            if(J%6==0) PlantAt(Fern,X,Y,H-4,Range(.55,1.3));
            if(J%4==0) PlantAt(J%8?Poppy:Iris,X,Y,H-3,Range(.45,.8));
            if(J%10==0) PlantAt(Bush,X,Y+Side*104,Soil(X,Y+Side*104)-8,Range(.82,1.17));
        }
        for(int Branch=0;Branch<2;++Branch){
            for(int J=0;J<140;++J){
                const double T=J*.5+Range(-.18,.18);
                const double Y=Branch?5.+T:Coast::Ridge(-36.-T);
                const double X=Branch?FMath::Lerp(-31.5,Coast::Strand(Y),FMath::Clamp((Y-39.)/17.,0.,1.)):-36.-T;
                const double Width=Range(3.6,6.7);
                const double A=X+(Branch?Side*Width:0.), B=Y+(Branch?0.:Side*Width);
                if(A>-28 && B<6) continue;
                const double H=Soil(A*100,B*100);
                PlantAt(Grass,A*100,B*100,H-3,Range(2.,5.));
                if(J%3==0) PlantAt(Fern,A*100,B*100,H-4,Range(.49,.95));
                if(J%4==0) PlantAt(J%8?Iris:Poppy,A*100,B*100,H-4,Range(.27,.56));
                if(J%9==0) PlantAt(Bush,A*100,B*100,H-7,Range(.7,1.3));
                if(J%21==4){
                    const double U=A+(Branch?Side*4:0),V=B+(Branch?0:Side*4);
                    PlantAt(J%2?Elm:Pine,U*100,V*100,Soil(U*100,V*100)-44,Range(1.35,2.));
                }
            }
        }
    }
    // Blue and brass bands mark the outside of the sharp north turn.
    for(const FVector2D Mark:{FVector2D(-35,32),FVector2D(-35,41),FVector2D(-25,49),FVector2D(-13,56)}){
        const double X=Mark.X*100,Y=Mark.Y*100,H=Soil(X,Y);
        Put(1,{X,Y,H+46},{27,27,124},Wood);
        Put(1,{X,Y,H+85},{31,31,23},Sea);
        for(double D:{72.,99.}) Put(1,{X,Y,H+D},{33,33,5},Brass);
        Put(1,{X,Y,H+124},{19,19,32},Glass);
        Put(3,{X,Y,H+148},{43,43,22},Sea);
        PlantAt(Fern,X-41,Y,H-5,.91);
    }
    UE_LOG(LogTemp,Display,TEXT("Ropewalk soil misses %d"),Misses);
}

// Brinefold's workshops share an open-air passage. The vats behind the
// workshops shelter beneath a line of unfinished lengths of linen.
{
    // Pale stone nosing on the exposed edge of every tread.
    for(const auto& T:Fronts.Instances){
        const auto Size=T.GetScale3D();
        if(!FMath::IsNearlyEqual(Size.X,Thresholds::Run)) continue;
        const auto Edge=T.GetLocation()+T.GetRotation().RotateVector(FVector(12,0,50*Size.Z-2));
        Put(0,Edge,{8.,100*Size.Y+2,5.},Limestone,T.Rotator());
    }
    for(const auto& P:Fronts.Lamps){
        Put(1,P-FVector(0,0,14),{20,20,6},Brass);
        Put(1,P,{14,14,23},Glass);
        Put(3,P+FVector(0,0,17),{25,25,13},Sea);
    }
    auto Lintel=[&](double X,double Y,double Z){
        return (Thresholds::Gate(X,Y)+FVector(0,0,Fronts.PassageFloor+Z))*100.;
    };
    for(double X:{-2.6,2.8}){
        for(double Side:{-1.,1.}){
            Beam(Lintel(X,2.14*Side,0),Lintel(X,2.14*Side,4.18),23,Oak);
            Beam(Lintel(X,2.14*Side,2.91),Lintel(X,1.24*Side,3.94),16,Oak);
            for(double Z:{.2,2.8,3.74})
                Put(1,Lintel(X,2.14*Side,Z),{36,36,10},Brass);
        }
        Beam(Lintel(X,-2.51,3.98),Lintel(X,2.51,3.98),24,Oak);
        Beam(Lintel(X,0,3.86),Lintel(X,0,3.53),5,Brass);
        Put(3,Lintel(X,0,3.5),{62,62,28},Sea);
        Put(2,Lintel(X,0,3.23),{33,33,42},Glass);
        Put(1,Lintel(X,0,3.01),{32,32,7},Brass);
    }
    const FRotator Along(0,Thresholds::GateYaw+90,0);
    for(double Side:{-1.,1.}){
        auto* Rolls=Scatter(TEXT("/Game/Bellwater/Vows/DyeLinen/StaticMeshes/DyeLinen"));
        auto* Pigment=Finish(Side<0?TEXT("LinenBlue"):TEXT("LinenRed"));
        if(!Rolls || !Pigment){
            UE_LOG(LogTemp,Error,TEXT("Missing dyers' linen"));
            continue;
        }
        Rolls->SetMaterial(0,Pigment);
        Rolls->SetCullDistances(8800,13000);
        Rolls->SetWorldPositionOffsetDisableDistance(6700);
        const auto Dye=Side<0?FLinearColor(.043,.115,.19):FLinearColor(.39,.072,.033);
        const auto Vat=Thresholds::Vat(Side);
        Put(1,Vat+FVector(0,0,25),{152,152,140},Wood);
        for(double Z:{17.,80.,97.}) Put(1,Vat+FVector(0,0,Z),{158,158,7},Slate);
        Put(1,Vat+FVector(0,0,101),{139,139,3},Dye);
        Beam(Vat+FVector(0,0,101),Vat+FVector(54,Side*41,173),6,Wood);
        const FRotator Label(0,Thresholds::GateYaw,0);
        auto Board=[&](double X,double Y,double Z){
            return Vat+Label.RotateVector(FVector(X,-Y*Side,Z));
        };
        Put(0,Board(0,72,51),{94,13,48},Oak,Label);
        Put(0,Board(0,79,51),{87,3,39},Dye,Label);
        for(double Edge:{-1.,1.}){
            Put(2,Board(Edge*40,81,51),{4,4,4},Brass);
            Beam(Board(Edge*33,78,73),Board(Edge*33,65,92),4,Wood);
        }
        const auto A=Thresholds::Rack(Side,-1.);
        const auto B=Thresholds::Rack(Side,1.);
        const double Height=Thresholds::RailZ(Side);
        for(const auto& P:{A,B}){
            const FVector Top(P.X,P.Y,Height);
            Beam(P-FVector(0,0,24),Top,14,Wood);
            Put(2,Top,{21,21,24},Brass);
        }
        const auto RailA=FVector(A.X,A.Y,Height-13);
        const auto RailB=FVector(B.X,B.Y,Height-13);
        Beam(RailA,RailB,6,Wood);
        for(int I=0;I<4;++I){
            const auto Hook=FMath::Lerp(RailA,RailB,.17+I*.22)+FVector(0,0,4);
            Batches.FindChecked(Rolls).Emplace(Along,Hook,FVector(1,1,.87+.05*((I+1)%3)));
        }
        for(int I=0;I<18;++I){
            const auto Pos=Thresholds::Gate(-10.2-.32*FMath::Cos(I*3.8),Side*(1.7+.31*I));
            Plant(I%3?Iris:Fern,FVector(Pos.X,Pos.Y,SettlementGround(Pos.X,Pos.Y)-.03)*100.,.48);
        }
    }
}

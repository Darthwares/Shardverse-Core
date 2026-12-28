{
    const TCHAR* ClothPath=TEXT("/Game/Bellwater/Vows/VowCloth/StaticMeshes/VowCloth");
    FSet* Cloth[]={Scatter(ClothPath),Scatter(ClothPath)};
    const TCHAR* Dyes[]={TEXT("VowIndigo"),TEXT("VowMadder")};
    for(int I=0;I<2;++I) if(Cloth[I]){
        auto* Dye=Finish(Dyes[I]);
        if(!Dye) UE_LOG(LogTemp,Error,TEXT("Missing wedding material M_%s"),Dyes[I]);
        Cloth[I]->SetMaterial(0,Dye);
        Cloth[I]->SetCullDistances(11500,16000);
        Cloth[I]->SetWorldPositionOffsetDisableDistance(6700);
    }
    int Row=0;
    for(double Y:Brinefold::Rows){
        const Brinefold::FCord Cord(Y);
        for(double Side:{-1.,1.}){
            auto Foot=Cord.Foot(Side);
            auto Knot=Cord.Tie(Side);
            auto Lamp=Cord.Lamp(Side);
            const auto Arm=Lamp+FVector(0,0,87);
            const double H=Knot.Z-Foot.Z;
            Put(1,Foot+FVector(0,0,H*.5),{30,30,H+60},Oak);
            Put(1,Foot+FVector(0,0,19),{52,52,74},Slate);
            for(double Z:{59.,82.,H-82.,H-38.,H+18.})
                Put(1,Foot+FVector(0,0,Z),{37,37,9},Brass);
            Put(3,Knot+FVector(0,0,52),{49,49,52},Sea);
            Put(2,Knot+FVector(0,0,78),{16,16,20},Brass);
            Beam(Arm-Side*Cord.Across*12,Knot-FVector(0,0,37),12,Oak);
            Beam(Arm,Knot-FVector(0,0,107),9,Wood);
            Beam(Arm,Lamp,4,Brass);
            Put(2,Lamp,{38,38,52},Sea);
            Put(3,Lamp+FVector(0,0,27),{54,54,24},Brass);
            Put(1,Lamp-FVector(0,0,25),{33,33,9},Brass);
        }
        for(int J=-8;J<8;++J)
            Beam(Cord.Tie(J/8.),Cord.Tie((J+1)/8.),5,Wood);
        for(int I=-3;I<=3;++I){
            const double T=I*.23;
            const auto At=Cord.Tie(T)-FVector(0,0,13);
            const auto Rot=Cord.Across.Rotation();
            const double Size=I==0?1.19:1.;
            auto* Set=Cloth[(I+3+Row)%2];
            if(Set) Batches.FindChecked(Set).Emplace(Rot,At,FVector(Size));
            Beam(At-Cord.Across*48*Size,At+Cord.Across*48*Size,5,Brass);
            for(double Sign:{-1.,1.}){
                auto Pin=At+Sign*Cord.Across*32*Size;
                Beam(Pin,Cord.Tie(T+Sign*32*Size/565),3,Brass);
            }
        }
        ++Row;
    }
    if(Cloth[0] && Cloth[1])
        UE_LOG(LogTemp,Display,TEXT("Brinefold wedding cloths %d indigo %d madder"),
            Batches.FindChecked(Cloth[0]).Num(),Batches.FindChecked(Cloth[1]).Num());
    #include "NeedleFlags.inl"
}

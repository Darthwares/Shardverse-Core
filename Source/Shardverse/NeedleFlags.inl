    // Reuse both dyes from Vey's wedding line. Add the outlying pair only
    // after the net yard has recorded its own fourteen panels.
    for(double S:{-1.,1.}){
        const auto A=Needle::Foot(S),B=Needle::Cap(S),D=Needle::Across*S;
        const auto Wick=Needle::Wick(S);
        Put(1,A+FVector(0,0,14),{52,52,99},Slate);
        for(double Lift:{47.,68.}) Put(1,A+FVector(0,0,Lift),{58,58,8},Brass);
        Beam(B-91*D,B+136*D,15,Wood);
        Beam(B+84*D,B-FVector(0,0,83),10,Oak);
        Beam(B-36*D,B-FVector(0,0,47),9,Oak);
        for(double H:{-50.,-36.,23.,41.}) Put(1,B+FVector(0,0,H),{38,38,7},Brass);
        Put(3,B+FVector(0,0,71),{52,52,56},Sea);
        Put(2,B+FVector(0,0,103),{21,21,24},Brass);
        Beam(B-63*D,Wick,3,Brass);
        Put(2,Wick,{35,35,47},Sea);
        Put(3,Wick+FVector(0,0,24),{53,53,23},Brass);
        Put(1,Wick-FVector(0,0,23),{34,34,9},Brass);
        auto* Dye=Cloth[S>0?0:1];
        if(Dye) Batches.FindChecked(Dye).Emplace(D.Rotation(),B+80*D-FVector(0,0,12),FVector(1.07,1.07,1.45));
        for(double Offset:{-91.,136.}) Put(2,B+Offset*D,{21,21,21},Brass);
        for(int J=0;J<7;++J){
            const auto P=A+FVector(0,0,88+12*J);
            Put(1,P,{34,34,4},S>0?Sea:Clay);
            Put(2,P-Needle::Upwind*17,{5,5,5},Brass);
        }
    }

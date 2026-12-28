    {
        const auto Table=Fold::Desk();
        auto D=[&](double X,double Y,double Z){return Table+FVector(X,Y,Z);};
        for(int I=-2;I<=2;I++) Put(0,D(0,17*I,-4),{174,16.7,8},Oak);
        for(int S:{-1,1}){
            Put(0,D(S*68,0,-84),{12,79,150},Wood);
            Put(0,D(S*68,0,-18),{15,81,6},Brass);
            Put(0,D(S*68,0,-48),{15,81,4},Brass);
            Put(0,D(S*27,-37,-24),{50,5,27},Wood);
            Put(2,D(S*27,-41,-24),{6,6,6},Brass);
            Put(0,D(S*44,-6,3),{6,54,6},Brass);
            for(int J:{-1,1})Put(0,D(S*45,-6+J*23,7),{9,6,2},Brass);
        }
        Put(0,D(0,-6,2),{99,54,4},Clay);
        Put(0,D(0,-6,5),{93,48,3},Limestone);
        Put(0,D(1,-38,3),{4,13,1},Clay);
        Put(0,D(1,-43,-9),{4,1,24},Clay);
        Put(1,D(1,-44,-21),{8,8,2},Brass,{0,0,90});
        // Sealed rolls and an inkwell.
        for(int I=0;I<3;I++){
            const double X=I==2?64:58+12*I,Z=I==2?15:5;
            Put(1,D(X,8,Z),{11,11,43},Limestone,{0,0,90});
            Put(1,D(X,8,Z),{12,12,4},Clay,{0,0,90});
        }
        Put(2,D(-62,-19,6),{16,16,15},Ink);
        Put(1,D(-62,-19,13),{9,9,3},Brass);
        Beam(D(-62,-19,14),D(-78,-13,44),1,Oak);
        for(int K=0;K<15;K++){
            const auto Shaft=D(-67-K*.62,-17+K*.23,23+K*1.16);
            double L=FMath::Sin((K+1)*PI/16.)*5;
            Beam(Shaft,Shaft+FVector(L,0,7),1.3,Foam);
            Beam(Shaft,Shaft+FVector(-L,0,2),1.3,Foam);
        }
        // A little shelter with a carved gable and overlapping slate tiles.
        for(int S:{-1,1}){
            Put(0,D(S*75,32,0),{10,11,310},Oak);
            Beam(D(S*75,32,78),D(S*28,32,130),8,Wood);
            Put(0,D(S*75,32,25),{12,13,6},Brass);
            Put(0,D(S*75,32,115),{13,14,6},Brass);
            for(int I=0;I<7;I++){
                const double X=S*(10+I*16),Z=182-I*7;
                Put(0,D(X,0,Z-5),{21,141,6},Wood,{-S*23.6,0,0});
                for(int J=-3;J<=3;J++)
                    Put(0,D(X,21*J,Z),{21,20.7,5},Slate,{-S*19.,0,0});
            }
            for(double Y:{-72.,72.})
                Beam(D(0,Y,187),D(S*118,Y,135),9,Oak);
        }
        Put(0,D(0,0,188),{15,160,11},Brass);
        Put(0,D(0,32,131),{176,12,12},Oak);
        Put(0,D(0,-77,181),{23,5,23},Brass,{45,0,0});
        Put(0,D(0,-80,181),{14,4,14},Sea,{45,0,0});
        for(double Z:{0.,30.})Put(1,D(-60,11,Z+3),{27,27,6},Brass);
        Put(1,D(-60,11,18),{18,18,26},Sea);
        Put(3,D(-60,11,43),{29,29,17},Slate);
        for(double X:{-72.,-48.})Put(1,D(X,11,18),{2,2,27},Oak);
    }

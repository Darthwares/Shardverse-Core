// Deterministic scenery. Collision is built separately so the server skips all decorative instances.
void DressCoast(AActor* Land)
{
    if(Land->GetNetMode()==NM_DedicatedServer) return;
    FRandomStream R(78402);
    auto Rand=[&](float A,float B){return R.FRandRange(A,B);};
    const FLinearColor Oak(.123,.047,.024),Wood(.33,.145,.052), Slate(.13,.18,.23), Brass(.8,.396,.071),
        Sea(.023,.185,.187), Limestone(.63,.52,.38),Glass(1,.65,.16);
    TMap<uint64,UInstancedStaticMeshComponent*> Groups;
    const TCHAR* Types[]={TEXT("Cube"),TEXT("Cylinder"),TEXT("Sphere"),TEXT("Cone")};
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
    auto Put=[&](int Kind,FVector P,FVector Size,FLinearColor C,FRotator Rot=FRotator::ZeroRotator){
        uint64 Key=(uint64(Kind)<<32)|C.ToFColorSRGB().ToPackedARGB();
        auto*& Group=Groups.FindOrAdd(Key);
        if(!Group){
            Group=NewObject<UInstancedStaticMeshComponent>(Land);
            Group->SetupAttachment(Land->GetRootComponent());
            Group->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Engine/BasicShapes/"))+Types[Kind])));
            Group->SetMobility(EComponentMobility::Movable);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCanEverAffectNavigation(false);
            auto* Surface=UMaterialInstanceDynamic::Create(Mat,Group);
            Surface->SetVectorParameterValue(TEXT("Color"),C);
            Group->SetMaterial(0,C==Oak || C==Wood ? Finish(TEXT("Timber")) : Surface);
        }
        Group->AddInstance(FTransform(Rot,P,Size/100.));
    };
    auto Beam=[&](FVector A,FVector B,float Width,FLinearColor C){
        Put(0,(A+B)/2,{(B-A).Size(),Width,Width},C,(B-A).Rotation());
    };
    auto Scatter=[&](const TCHAR* Path){
        auto* Set=NewObject<UInstancedStaticMeshComponent>(Land);
        Set->SetupAttachment(Land->GetRootComponent());
        Set->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Path));
        Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Set->SetCanEverAffectNavigation(false);
        return Set;
    };
    auto* Trees=Scatter(TEXT("/Game/Bellwater/Grove/Grove/StaticMeshes/Grove"));
    auto* Stone=Scatter(TEXT("/Game/Bellwater/rock_07/rock_07/StaticMeshes/rock_07"));
    auto* Brush=Scatter(TEXT("/Game/Bellwater/Brush/Brush/StaticMeshes/Brush"));
    auto* Grass=Scatter(TEXT("/Game/Bellwater/Bank/grass_medium_01/grass_medium_01/StaticMeshes/grass_medium_01_small_a_LOD0"));
    Grass->SetCullDistances(2200,3500);
    Brush->SetCullDistances(3000,4900);
    auto Plant=[&](UInstancedStaticMeshComponent* Set,FVector P,double Scale){
        Set->AddInstance(FTransform(FRotator(0,Rand(0,360),0),P,FVector(Scale)));
    };
    const FLinearColor Stones[]={{.44,.37,.29},{.53,.45,.34},{.39,.33,.28},{.48,.42,.37},Limestone};
    for(int Side:{-1,1}){
        double S=Side;
        // A cluster of narrow windows on every facade, timber bands and copper roof courses.
        for(int J=0;J<3;J++){
            FVector P(1500.*J-500,S*(1080.+J*180),0);
            for(int K=0;K<20;K++){
                double A=18.*K;
                FVector V=FRotator(0,A,0).Vector();
                Put(0,P+V*370+FVector(0,0,214),{23,16,428},Oak,{0,A,0});
                Put(0,P+V*410+FVector(0,0,406),{124,21,28},Wood,{0,A,0});
                if(K%2==0 && FMath::Abs(V.X)>.1){
                    for(double Z:{115.,298.}){
                        Put(0,P+V*372+FVector(0,0,Z),{14,91,117},Oak,{0,A,0});
                        Put(0,P+V*381+FVector(0,0,Z),{6,72,98},Glass,{0,A,0});
                        Put(0,P+V*386+FVector(0,0,Z),{5,6,99},Oak,{0,A,0});
                        Put(0,P+V*386+FVector(0,0,Z),{5,75,6},Oak,{0,A,0});
                        Put(0,P+V*384+FVector(0,0,Z-63),{43,117,12},Wood,{0,A,0});
                    }
                }
            }
            for(double H:{21.,214.,399.})Put(1,P+FVector(0,0,H),{771,771,21},Oak);
            Put(1,P+FVector(0,0,414),{971,971,11},Brass);
            Put(1,P+FVector(0,0,712),{36,36,115},Brass);
            Put(2,P+FVector(0,0,779),{57,57,57},Brass);
            Put(0,P+FVector(155,0,643),{84,87,248},Slate);
            Put(0,P+FVector(155,0,756),{108,108,26},Limestone);
        }
        for(int I=0;I<72;I++){
            double X=I*102.-1500;
            Put(0,{X,S*315,3},{100,30,Rand(12,21)},Stones[R.RandRange(0,4)],{0,Rand(-3,3),0});
            if(I%15==(Side>0?6:3)){
                FVector B(X,S*386,0);
                Put(1,B+FVector(0,0,105),{17,17,210},Oak);
                for(double H:{14.,116.,197.})Put(1,B+FVector(0,0,H),{28,28,12},Brass);
                Put(1,B+FVector(0,0,234),{40,40,56},Glass);
                for(int K=0;K<4;K++) Put(0,B+FRotator(0,K*90.,0).Vector()*20+FVector(0,0,234),{5,5,58},Oak);
                Put(3,B+FVector(0,0,277),{77,77,37},Sea);
                Put(2,B+FVector(0,0,299),{13,13,16},Brass);
            }
        }
        for(int I=0;I<2100;I++)
            Plant(Grass,{Rand(-1500,5940),S*Rand(286,880),0},Rand(1.7,4.2));
        for(int I=0;I<310;I++){
            double X=Rand(-1480,5870);
            Plant(Brush,{X,S*Rand(407,812),-2},Rand(.85,2.2));
            Plant(Stone,{X,S*Rand(340,635),-9},Rand(.5,2.9));
        }
        for(int I=0;I<5;I++)
            Plant(Trees,{-740.+1520*I,S*635,-7},Rand(.57,.93));
        for(int I=0;I<12;I++)
            Plant(Trees,{I*620.-1550,S*(2190.+280*FMath::Sin(I*2.)),0},Rand(.58,1.04));
        for(int I=0;I<55;I++)
            Plant(Stone,{Rand(-1600,5800),S*Rand(2030,2900),-70},Rand(16,49));
        for(int I=0;I<50;I++)
            Plant(Stone,{Rand(-5500,19000),S*Rand(6600,14300),-460},Rand(96,330));
        for(int I=0;I<12;I++){
            double X=6150+I*231.;
            Put(1,{X,S*183,46},{20,20,137},Oak);
            Put(1,{X,S*183,99},{24,24,12},Brass);
            Beam({X,S*183,90},{X+115,S*183,67},5,Wood);
            Beam({X+115,S*183,67},{X+231,S*183,90},5,Wood);
        }
        // Buttresses, hanging pennants and voussoirs framing the bell.
        for(int I=0;I<13;I++)Put(0,{4000,S*440,42.+I*82},{186,186,79},Stones[I%5]);
        for(double Z:{65.,691.,1025.})Put(0,{4000,S*440,Z},{225,225,35},Slate);
        Put(0,{3890,S*440,486},{10,132,345},Sea);
        Put(0,{3882,S*440,482},{6,65,65},Brass,{0,0,45});
        for(int I=0;I<13;I++){
            double A=(I+.5)*PI/26;
            Put(0,{4000,S*439*FMath::Cos(A),682+439*FMath::Sin(A)},{196,152,52},Stones[I%5],{0,0,-S*A*180/PI});
        }
    }
    for(auto* Set:{Trees,Stone,Brush,Grass})Set->RegisterComponent();
    for(auto& Pair:Groups)Pair.Value->RegisterComponent();
}

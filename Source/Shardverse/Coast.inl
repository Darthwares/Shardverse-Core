// Deterministic scenery. Collision is built separately so the server skips all decorative instances.
void DressCoast(AActor* Land)
{
    if(Land->GetNetMode()==NM_DedicatedServer) return;
    FRandomStream R(78402);
    auto Rand=[&](float A,float B){return R.FRandRange(A,B);};
    const FLinearColor Pine(.016,.103,.078),Leaf(.093,.256,.106),Sage(.32,.42,.115),
        Oak(.123,.047,.024),Wood(.33,.145,.052), Slate(.13,.18,.23), Brass(.8,.396,.071),
        Sea(.023,.185,.187), Limestone(.63,.52,.38),Glass(1,.65,.16), Violet(.5,.22,.74);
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
            Group->SetMaterial(0,Surface);
        }
        Group->AddInstance(FTransform(Rot,P,Size/100.));
    };
    auto Beam=[&](FVector A,FVector B,float Width,FLinearColor C){
        Put(0,(A+B)/2,{(B-A).Size(),Width,Width},C,(B-A).Rotation());
    };
    // Staggered paving and broken kerbs.
    const FLinearColor Stones[]={{.44,.37,.29},{.53,.45,.34},{.39,.33,.28},{.48,.42,.37},Limestone};
    for(int I=0;I<134;I++) for(int J=-4;J<=4;J++){
        const float Y=J*62.f+16*FMath::Sin(I*.16f);
        Put(0,{-1480.+I*56+((J&1)?28:0),Y,1},{Rand(51,55),Rand(56,61),Rand(4,7)},Stones[R.RandRange(0,4)],{0,Rand(-3,3),0});
    }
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
            for(int K=0;K<8;K++){
                const double D=971-106.*K;
                Put(1,P+FVector(0,0,414.+K*34),{D,D,11},K==0?Brass:Sea);
            }
            Put(1,P+FVector(0,0,712),{36,36,115},Brass);
            Put(2,P+FVector(0,0,779),{57,57,57},Brass);
            Put(0,P+FVector(155,0,643),{84,87,248},Slate);
            Put(0,P+FVector(155,0,756),{108,108,26},Limestone);
        }
        for(int I=0;I<72;I++){
            double X=I*102.-1500;
            Put(0,{X,S*315,3},{100,30,Rand(12,21)},Stones[R.RandRange(0,4)],{0,Rand(-3,3),0});
            if(I%9==0){
                FVector B(X,S*386,0);
                Put(1,B+FVector(0,0,105),{17,17,210},Oak);
                for(double H:{14.,116.,197.})Put(1,B+FVector(0,0,H),{28,28,12},Brass);
                Put(1,B+FVector(0,0,234),{40,40,56},Glass);
                for(int K=0;K<4;K++) Put(0,B+FRotator(0,K*90.,0).Vector()*20+FVector(0,0,234),{5,5,58},Oak);
                Put(3,B+FVector(0,0,277),{77,77,37},Sea);
                Put(2,B+FVector(0,0,299),{13,13,16},Brass);
            }
        }
        // Mossy banks, flowers and grasses.
        for(int I=0;I<270;I++){
            FVector P(Rand(-1450,5860),S*Rand(349,785),0);
            Put(2,P,{Rand(46,170),Rand(40,127),Rand(12,48)},I%2?Leaf:Sage);
            for(int K=0;K<8;K++){
                double H=Rand(21,72);
                FVector Stem=P+FVector(Rand(-52,52),Rand(-35,35),H*.42);
                Put(0,Stem,{3,6,H},K%2?Leaf:Sage,{Rand(-32,32),Rand(0,180),Rand(-17,17)});
                if(K<2)Put(2,Stem+FVector(0,0,H*.45),{12,12,16},I%3?Violet:Glass);
            }
        }
        // Silhouettes of wind-bent trees and layered coastal cliffs.
        for(int I=0;I<20;I++){
            FVector Base(I*380.-1500,S*(I%4==2?635.:Rand(1530,2860)),0);
            double H=Rand(590,1130);
            FVector Top=Base+FVector(58,-S*142,H*.67);
            Beam(Base,Top,54,Oak);
            for(int J=0;J<7;J++){
                FVector Tip=Top+FVector(Rand(-243,243),-S*Rand(80,420),Rand(20,330));
                Beam(Top-FVector(0,0,116),Tip,24,Oak);
                Put(2,Tip,{Rand(225,419),Rand(188,350),Rand(124,232)},J%3?Pine:Leaf);
                Put(2,Tip+FVector(17,0,63),{235,210,140},J%2?Leaf:Sage);
            }
        }
        for(int I=0;I<76;I++){
            const double H=Rand(550,4300);
            Put(0,{Rand(-5500,19000),S*Rand(5300,14300),H*.34-460},{Rand(960,2650),Rand(830,2850),H},I%3?Slate:Sea,{Rand(-25,28),Rand(0,180),Rand(-19,21)});
        }
        for(int I=0;I<55;I++){
            Put(2,{Rand(-1600,5800),S*Rand(2030,2900),-70},{Rand(250,700),Rand(430,920),Rand(250,650)},Slate);
        }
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
    for(int K=0;K<9;K++){
        const double D=305+2.3*K*K;
        Put(1,{4000,0,946.-K*37},{D,D,40},K==2||K==7?Wood:Brass);
    }
    for(auto& Pair:Groups)Pair.Value->RegisterComponent();
}

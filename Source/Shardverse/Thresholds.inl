// A landing and a terrain-fitted run of steps. Dimensions in local metres.
// The same static instances render the stone and provide network movement bases.
namespace Thresholds {
constexpr double Landing=1.44, Run=.30, Rise=.20;
const FVector2D GateOffset(-16,1);
constexpr double GateYaw=15.;
FVector Gate(double X,double Y=0.){
    return Outposts[1]+FVector(GateOffset.X,GateOffset.Y,0)+FRotator(0,GateYaw,0).RotateVector(FVector(X,Y,0));
}
struct FStones {
    UInstancedStaticMeshComponent *Blocks,*Rails;
    TArray<FTransform> Joinery;
    TArray<FVector> Lamps;
    double PassageFloor=0.;
    TOptional<FTransform> NetStall;
    TArray<FTransform> Instances;
    int Flights=0;
    explicit FStones(AActor* Land){
        auto Group=[&](FName Name,const TCHAR* Material){
            auto* Part=NewObject<UInstancedStaticMeshComponent>(Land,Name);
            Part->SetNetAddressable();
            Part->SetupAttachment(Land->GetRootComponent());
            Part->SetMobility(EComponentMobility::Static);
            Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
            Part->SetCollisionProfileName(TEXT("BlockAll"));
            Part->SetCullDistances(32000,48000);
            if(Land->GetNetMode()!=NM_DedicatedServer) Part->SetMaterial(0,Finish(Material));
            return Part;
        };
        Blocks=Group(TEXT("BrinefoldSteps"),TEXT("Block"));
        Rails=Group(TEXT("BrinefoldRail"),TEXT("Timber"));
    }
    void FinishBuild(){
        Blocks->AddInstances(Instances,false,false,false);
        Blocks->RegisterComponent();
        Rails->AddInstances(Joinery,false,false,false);
        Rails->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("Brinefold steps %d flights %d blocks"),Flights,Instances.Num());
    }
    void Flight(FVector Centre,FRotator Facing,double Floor,double End,double Lane,double Width){
        ++Flights;
        for(int I=1;I<=24;++I){
            const double Top=Floor-Rise*I;
            const double X=End+Run*(I-.5);
            double Low=Floor;
            for(double Edge:{-.5,0.,.5})for(double Tip:{-.5,.5}){
                const FVector P=Centre+Facing.RotateVector(FVector(X+Tip*Run,Lane+Width*Edge,0));
                Low=FMath::Min(Low,SettlementGround(P.X,P.Y));
            }
            if(Top<Low-.03){
                // Stop the rails before the last step so both shoulders stay open.
                const int Last=I-2;
                if(Last<4) return;
                for(double Sign:{-1.,1.}){
                    auto Post=[&](int J){
                        const auto Foot=Centre+Facing.RotateVector(FVector(End+Run*(J-.5),Lane+Sign*(Width*.5-.025),Floor-Rise*J));
                        Joinery.Emplace(Facing,(Foot+FVector(0,0,.42))*100.,FVector(.13,.13,1.04));
                        return Foot+FVector(0,0,.86);
                    };
                    const auto A=Post(0),B=Post(Last);
                    if(Last>=8) Post(Last/2);
                    for(double Z:{0.,-.41})
                        Joinery.Emplace((B-A).Rotation(),(A+B)*50.+FVector(0,0,Z*100),FVector((B-A).Size()+.15,.09,.09));
                    if(Width>3 || Sign<0) Lamps.Add((A+FVector(0,0,.23))*100.);
                }
                return;
            }
            const double Bottom=Low-.25;
            const auto Mid=Centre+Facing.RotateVector(FVector(X,Lane,(Top+Bottom)*.5));
            Instances.Emplace(Facing,Mid*100.,FVector(Run,Width,Top-Bottom));
        }
        UE_LOG(LogTemp,Error,TEXT("Brinefold stair did not reach ground"));
    }
    void Build(const FCoastalPlot& Plot,FVector Centre,double Floor,double Bottom){
        const bool Passage=Plot.Entrance==EEntry::Passage;
        const bool Mill=Plot.Entrance==EEntry::Mill;
        const FRotator Facing(0,Plot.Yaw+(Mill?90:0),0);
        const double Edge=(Mill?Plot.Depth:Plot.Width)*.5;
        const double Lane=Passage?0.:Mill?.65:Plot.Depth*.17;
        const double Width=Passage?3.4:Mill?2.15:1.95;
        const double Depth=Passage?2*Edge+Landing:Landing;
        const double Span=Passage?4.4:Mill?5.5:Plot.Depth-.12;
        const FVector Mid=Centre+Facing.RotateVector(FVector(Edge+Landing-Depth*.5,0,0));
        double Base=Bottom;
        for(double Sign:{-1.,0.,1.}){
            const auto P=Centre+Facing.RotateVector(FVector(Edge+Landing,Sign*Span*.5,0));
            Base=FMath::Min(Base,SettlementGround(P.X,P.Y)-.30);
        }
        Instances.Emplace(Facing,(Mid+FVector(0,0,(Floor+Base)*.5))*100.,FVector(Depth,Span,Floor-Base));
        Flight(Centre,Facing,Floor,Edge+Landing,Lane,Width);
        if(Passage) PassageFloor=Floor;
        if(Passage) Flight(Centre,FRotator(0,Plot.Yaw+180,0),Floor,Edge,0,Width);
    }
};
}

namespace Thresholds {
FVector YardGround(double X,double Y){
    auto Point=Gate(X,Y);
    Point.Z=SettlementGround(Point.X,Point.Y);
    return Point*100.;
}
FVector Vat(double Side){return YardGround(-7.,3.65*Side);}
FVector Rack(double Side,double End){return YardGround(-9.4,Side*4.35+2.45*End);}
double RailZ(double Side){
    return FMath::Max(Rack(Side,-1.).Z,Rack(Side,1.).Z)+268.;
}
void YardCollision(AActor* Land){
    for(double Side:{-1.,1.}){
        Shape(Land,TEXT("Cylinder"),Vat(Side)+FVector(0,0,29),{154,154,146},Clay,true)->SetVisibility(false);
        for(double End:{-1.,1.}){
            const auto P=Rack(Side,End);
            const double Height=RailZ(Side)-P.Z+24;
            Shape(Land,TEXT("Cylinder"),P+FVector(0,0,Height*.5-24),{15,15,Height},Clay,true)->SetVisibility(false);
        }
    }
}
}

// Wax resists the dye. As Vey recalls the name, the strokes show up in
// the blue spill on the side of the vat facing the passage.
namespace Thresholds {
void WaxName(AActor* Fire){
    auto* Script=NewObject<UInstancedStaticMeshComponent>(Fire,TEXT("LysaWax"));
    Script->SetupAttachment(Fire->GetRootComponent());
    Script->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
    Script->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Script->SetCanEverAffectNavigation(false);
    Script->SetCastShadow(false);
    Script->SetCullDistances(3000,5000);
    Script->SetMaterial(0,Finish(TEXT("Lantern")));
    const auto Face=Vat(-1.)+FRotator(0,GateYaw,0).RotateVector(FVector(0,81.5,51));
    auto Ink=[&](double X,double Z){
        return Face+FRotator(0,GateYaw,0).RotateVector(FVector(X,0,Z));
    };
    auto Stroke=[&](FVector A,FVector B){
        Script->AddInstance(FTransform((B-A).Rotation(),(A+B)*.5,FVector((B-A).Size()+1.35,1.6,2.3)/100.));
    };
    Stroke(Ink(-36,13),Ink(-34,-11)); Stroke(Ink(-34,-11),Ink(-23,-10));
    Stroke(Ink(-19,11),Ink(-11,1)); Stroke(Ink(-11,1),Ink(-5,13)); Stroke(Ink(-11,1),Ink(-10,-12));
    Stroke(Ink(14,10),Ink(6,12)); Stroke(Ink(6,12),Ink(2,5)); Stroke(Ink(2,5),Ink(14,-2));
    Stroke(Ink(14,-2),Ink(12,-9)); Stroke(Ink(12,-9),Ink(1,-11));
    Stroke(Ink(21,-11),Ink(27,13)); Stroke(Ink(27,13),Ink(36,-10)); Stroke(Ink(24,-3),Ink(33,-2));
    Script->RegisterComponent();
}
}

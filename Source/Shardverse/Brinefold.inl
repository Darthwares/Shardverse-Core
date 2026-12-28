// Two cords of seven wedding cloths mark the bend into the net yard.
// All locations are in centimetres. Only the posts block movement.
namespace Brinefold {
constexpr double Rows[]={1141.,1152.};
struct FCord {
    FVector Centre,Across;
    explicit FCord(double Y){
        Centre=FVector(Coast::Strand(Y),Y,0)*100.;
        Across=FVector(1.,.96*FMath::Cos(.006*Y),0).GetSafeNormal();
        double High=Foot(0).Z;
        for(double Side:{-1.,1.}) High=FMath::Max(High,Foot(Side).Z);
        Centre.Z=High+587;
    }
    FVector Foot(double Side) const {
        auto P=Centre+Across*(Side*565);
        P.Z=100*SettlementGround(P.X*.01,P.Y*.01);
        return P;
    }
    FVector Tie(double Side) const {
        return Centre+Across*(Side*565)-FVector(0,0,78*(1.-Side*Side));
    }
    FVector Lamp(double Side) const {
        return Tie(Side)-Side*Across*66-FVector(0,0,124);
    }
};
void Posts(AActor* Land){
    for(double Y:Rows){
        const FCord Cord(Y);
        for(double Side:{-1.,1.}){
            const auto Base=Cord.Foot(Side)-FVector(0,0,30);
            const auto Cap=Cord.Tie(Side)+FVector(0,0,30);
            Shape(Land,TEXT("Cylinder"),(Base+Cap)*.5,{30,30,Cap.Z-Base.Z},Clay,true)->SetVisibility(false);
        }
    }
}
}

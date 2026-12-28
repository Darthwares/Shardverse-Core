// The ferrymen planted a tree for each passenger, paired across the climb.
// A child's sapling stands alone. Its lamp belongs to the memorial group.
namespace OrchardArt {
using namespace Coast::Orchard;
FVector Foot(double X,double Y){
    return FVector(X,Y,SettlementGround(X,Y))*100.;
}
FVector Root(int I){
    if(I==14) return Foot(End,Row);
    const double Offset=TreeY(I/2)-Row;
    return Foot(TreeX(I/2),Row+(I%2?Offset:-Offset));
}
FVector Bulb(int I){
    if(I==14) return Root(I)+FVector(71,0,144);
    return Root(I)+FVector(0,I%2?-105:105,198);
}
void Trunks(AActor* Land){
    for(int I=0;I<15;++I){
        const double Width=I==14?16:43;
        const double Height=I==14?225:430;
        Shape(Land,TEXT("Cylinder"),Root(I)+FVector(0,0,Height*.5-32),
            {Width,Width,Height},Clay,true)->SetVisibility(false);
    }
}
}

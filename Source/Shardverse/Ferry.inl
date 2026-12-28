// The ferrymen set the last boat upside down above the north road.
// Local X follows the road north. Positive Y points uphill. All distances
// here are metres until a placement is passed to an Unreal component.
namespace Ferry {
const FRotator Bearing(0,124,0);
FVector Point(double Along,double Across){
    const auto P=FVector(Coast::Strand(1181)-7.6,1181,0)+Bearing.RotateVector({Along,Across,0});
    return FVector(P.X,P.Y,SettlementGround(P.X,P.Y));
}
double Rail(){
    double Top=-1.e6;
    for(double X:{-5.5,-2.9,0.,2.9,5.5})
        for(double Y:{-1.8,1.8})
            Top=FMath::Max(Top,Point(X,Y).Z+.83*FMath::Pow(X/5.5,4.));
    return Top+2.72;
}
bool Inside(FVector P){
    auto Q=Bearing.UnrotateVector(P-Point(0,0));
    double HalfWidth=1.88*(1.-FMath::Pow(FMath::Abs(Q.X)/5.5,2.4));
    return FMath::Abs(Q.Y)<HalfWidth && P.Z<Rail();
}
struct FTree {double Along,Across,Height;};
constexpr FTree Copse[]={{-6.6,3.7,9.8},{-3.,6.,13.5},{2.7,4.6,11.9},{7.5,2.1,8.2},
    {9.3,5.2,13.6},{16.,2.4,10.4},{19.,5.,14.},{20.,.1,8.6},
    {5.7,-12.6,9.1},{10.8,-11.9,12.},{14.3,-14.2,8.7},{21.,-11.,11.6}};
void Build(AActor* Land){
    const double Top=Rail();
    for(double X:{-2.9,2.9}) for(double Y:{-1.4,1.4}){
        auto P=Point(X,Y);
        const double H=Top-P.Z+.33;
        Shape(Land,TEXT("Cylinder"),(P+FVector(0,0,H*.5-.25))*100.,{24,24,H*100.},Clay,true)->SetVisibility(false);
    }
    for(auto T:Copse)
        Shape(Land,TEXT("Cylinder"),Point(T.Along,T.Across)*100.+FVector(0,0,151),
            {T.Height*4,T.Height*4,370},Clay,true)->SetVisibility(false);
    auto* Hull=NewObject<UStaticMeshComponent>(Land,TEXT("LastFerry"));
    Hull->SetNetAddressable();
    Hull->SetupAttachment(Land->GetRootComponent());
    Hull->SetMobility(EComponentMobility::Static);
    Hull->SetCollisionProfileName(TEXT("BlockAll"));
    Hull->SetCanEverAffectNavigation(false);
    auto P=Point(0,0);
    P.Z=Top;
    Hull->SetRelativeLocationAndRotation(P*100.,Bearing);
    auto* Boat=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Ferry/Keel/StaticMeshes/Keel"));
#if WITH_EDITOR
    if(Boat && Boat->IsCompiling())
        FStaticMeshCompilingManager::Get().FinishCompilation({Boat});
#endif
    Hull->SetStaticMesh(Boat);
    Hull->SetCullDistance(30000);
    Hull->RegisterComponent();
    if(!Hull->GetStaticMesh() || Hull->GetMaterial(0)!=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Bellwater/Ferry/M_Keel"))){
        UE_LOG(LogTemp,Error,TEXT("Ferry hull or painted material missing"));
    }else UE_LOG(LogTemp,Display,TEXT("Brinefold ferry fitted at %.2f"),Top);
}
}

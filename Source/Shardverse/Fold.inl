// Measured from the centre of the writing surface, centimetres.
namespace Fold {
FVector Desk(){
    const auto P=Outposts[2]+FVector(-10.7,1.65,0);
    return FVector(P.X,P.Y,SettlementGround(P.X,P.Y)+1.15)*100.;
}
bool Near(const ATidekeeper* P){
    if(!P->Health || P->bWisp || P->Settings || (P->FocusUnit && P->FocusUnit->bWisp)) return false;
    const auto Eyes=P->GetPawnViewLocation(), Page=Desk()+FVector(0,0,14);
    return FVector::DistSquared(Eyes,Page)<275.*275. &&
        !P->GetWorld()->LineTraceTestByChannel(Eyes,Page,ECC_Visibility,
             FCollisionQueryParams(SCENE_QUERY_STAT(FoldPage),false,P));
}
// Beyond the shrine, where the two existing rows of graves meet the ravine.
struct FWindbreak {double X,Y,Height;};
constexpr FWindbreak Trees[]={
    {-15.8,10,12},{-19.6,14,18},{-23,11,14},{-26,5,17},{-30,-1,21},
    {-29,-9,18},{-22,-11,14},{-11.4,17,15},{-6,15,12},{-3,11,9},
    {2,15,12},{5,10,15},{11,14,13},{17,12,14},{23,9,12}
};
FVector Ground(double X,double Y){
    auto P=Outposts[2]+FVector(X,Y,0);
    P.Z=SettlementGround(P.X,P.Y);
    return P*100.;
}
void Build(AActor* Land){
    for(auto T:Trees)
        Shape(Land,TEXT("Cylinder"),Ground(T.X,T.Y)+FVector(0,0,154),
            {T.Height*4,T.Height*4,390},Clay,true)->SetVisibility(false);
    for(double Row:{4.,6.}) for(int K=-14;K<=-8;++K)
        Shape(Land,TEXT("Cube"),Ground(K,Row)+FVector(0,0,47),{62,38,138},Clay,true)->SetVisibility(false);
    const auto Top=Desk();
    auto* Cabinet=Shape(Land,TEXT("Cube"),Top-FVector(0,0,89),{156,72,164},Clay,true);
    Cabinet->ComponentTags.Add(TEXT("FoldCabinet"));
    if(Land->GetNetMode()==NM_DedicatedServer) return;
    Cabinet->SetMaterial(0,Finish(TEXT("Timber")));
    auto* Book=NewObject<UStaticMeshComponent>(Land);
    Book->SetupAttachment(Land->GetRootComponent());
    Book->SetMobility(EComponentMobility::Static);
    Book->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Register/Folio/StaticMeshes/Folio")));
    Book->SetRelativeLocationAndRotation(Top+FVector(0,-6,5),FRotator(0,180,0));
    Book->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Book->SetCanEverAffectNavigation(false);
    Book->SetCullDistance(7600);
    Book->RegisterComponent();
    if(Book->GetStaticMesh() && Book->GetMaterial(0) && Book->IsRegistered())
        UE_LOG(LogTemp,Display,TEXT("Fold folio ready"));
}

bool Handle(ATidekeeper* P,bool Toggle,bool Close,bool Moving,bool Forward,bool Backward){
    if(P->Reading){
        if(Moving || !Near(P)){
            P->Reading=false;
            return false;
        }
        if(Toggle || Close) P->Reading=false;
        else if(Forward || Backward) P->ReversePage=Forward;
        return true;
    }
    if(!Toggle || Close || Moving || !Near(P)) return false;
    P->AutoRun=false;
    P->StopJumping();
    P->Reading=true;
    P->ReversePage=false;
    return true;
}
void Illuminate(AActor* Fire){
    auto* Lens=Shape(Fire,TEXT("Cylinder"),Desk()+FVector(-60,11,18),{19,19,26},Gold);
    Lens->ComponentTags.Add(TEXT("RegisterLamp"));
    Lens->SetMaterial(0,Finish(TEXT("Lantern")));
    Lens->SetCastShadow(false);
    Lens->SetCullDistance(7600);
    auto* Light=NewObject<UPointLightComponent>(Fire);
    Light->SetupAttachment(Fire->GetRootComponent());
    Light->SetRelativeLocation(Desk()+FVector(-49,9,30));
    Light->ComponentTags.Add(TEXT("RegisterLight"));
    Light->SetLightColor({1,.56,.19});
    Light->SetIntensity(165);
    Light->SetAttenuationRadius(195);
    Light->SetCastShadows(false);
    Light->MaxDrawDistance=3000;
    Light->RegisterComponent();
}
#if !UE_BUILD_SHIPPING
bool CheckLamp(ATideState* S,bool Lit){
    if(S->SignalFires.Num()!=3) return false;
    auto* Fire=S->SignalFires[1].Get();
    if(!IsValid(Fire) || Fire->IsHidden()==Lit) return false;
    auto Lenses=Fire->GetComponentsByTag(UStaticMeshComponent::StaticClass(),TEXT("RegisterLamp"));
    auto Lights=Fire->GetComponentsByTag(UPointLightComponent::StaticClass(),TEXT("RegisterLight"));
    if(Lights.Num()!=1 || !Lights[0]->IsRegistered()) return false;
    auto* Lamp=CastChecked<UPointLightComponent>(Lights[0]);
    return Lamp->Intensity>0 && Lamp->AttenuationRadius>75 && Lenses.Num()==1 && Lenses[0]->IsRegistered();
}
bool CheckAccess(UWorld* World){
    auto Centre=[](double Y){
        auto Point=Desk()+FVector(0,Y,0);
        Point.Z=SettlementGround(Point.X*.01,Point.Y*.01)*100.+108;
        return Point;
    };
    FHitResult Hit;
    auto Sweep=[&](double From,double To){
        return World->SweepSingleByChannel(Hit,Centre(From),Centre(To),FQuat::Identity,
            ECC_Pawn,FCollisionShape::MakeCapsule(44,90));
    };
    return !Sweep(-350,-155) && Sweep(-155,0) && !Hit.bStartPenetrating &&
        Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(TEXT("FoldCabinet"));
}
#endif
}

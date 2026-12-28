// A sightline between the two mourning standards points at the sea arch.
// Upwind is a unit direction. Everything else here is in centimetres.
namespace Needle {
const FVector Upwind=FRotator(0,145,0).Vector();
const FVector Across=FVector::CrossProduct(FVector::UpVector,Upwind);
FVector Centre(){return Fold::Ground(-44,19);}
FVector Foot(double Side){
    const auto P=Centre()+Upwind*140+Across*335*Side;
    return FVector(P.X,P.Y,SettlementGround(P.X*.01,P.Y*.01)*100);
}
FVector Cap(double Side){
    auto P=Foot(Side);
    P.Z=Centre().Z+396;
    return P;
}
FVector Wick(double Side){return Cap(Side)-Across*Side*63.-FVector(0,0,62);}
void Posts(AActor* Land){
    for(double S:{-1.,1.}){
        const auto A=Foot(S),B=Cap(S);
        auto* Post=Shape(Land,TEXT("Cylinder"),(A+B)*.5,{31,31,B.Z-A.Z+80},Clay,true);
        if(Land->GetNetMode()==NM_DedicatedServer) Post->SetVisibility(false);
        else Post->SetMaterial(0,Finish(TEXT("Timber")));
    }
}
void Answer(AActor* Fire){
    for(double S:{-1.,1.}){
        auto* Core=Shape(Fire,TEXT("Sphere"),Wick(S),{39,39,52},Gold);
        Core->SetMaterial(0,Finish(TEXT("Lantern")));
        Core->SetCastShadow(false);
        Core->SetCullDistance(16000);
        Core->ComponentTags.Add(TEXT("NeedleBeacon"));
    }
}
#if !UE_BUILD_SHIPPING
bool Check(ATideState* State,bool Lit){
    if(State->SignalFires.Num()!=3) return false;
    auto* Fire=State->SignalFires[2].Get();
    if(!IsValid(Fire) || Fire->IsHidden()==Lit) return false;
    auto* Glass=Fire->FindComponentByClass<UInstancedStaticMeshComponent>();
    if(!Glass || !Glass->IsRegistered() || Glass->GetInstanceCount()!=15 ||
       !Glass->GetStaticMesh() || Glass->GetMaterial(0)!=Finish(TEXT("Lantern"))) return false;
    const auto Lamps=Fire->GetComponentsByTag(UStaticMeshComponent::StaticClass(),TEXT("NeedleBeacon"));
    if(Lamps.Num()!=2) return false;
    for(auto* Part:Lamps){
        auto* Lamp=CastChecked<UStaticMeshComponent>(Part);
        if(!Lamp->IsRegistered() || !Lamp->GetStaticMesh() || Lamp->GetMaterial(0)!=Finish(TEXT("Lantern"))) return false;
    }
    return true;
}
#endif
}

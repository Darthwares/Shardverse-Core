// The ocean plane is decorative. Authority remembers a short trail on solid
// ground so a swimmer is never sent back across the entire region.
namespace Undertow {
    constexpr double Surface=-215., Rescue=-280., Margin=65.;
    bool Wading(const ATidekeeper* Pawn){
        return Pawn->GetActorLocation().Z-Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()<Surface;
    }
}

void ATidekeeper::ClientShore_Implementation(bool Nearby)
{
    AutoRun=false;
    ShoreUntil=GetWorld()->GetTimeSeconds()+3.;
    bReachedBank=Nearby;
    UE_LOG(LogTemp,Display,TEXT("Undertow received %s"),Nearby?TEXT("bank"):TEXT("home"));
}

void ATidekeeper::CheckShore()
{
    const FVector Here=GetActorLocation();
    auto* Move=GetCharacterMovement();
    const double Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(Here.Z>=Undertow::Rescue){
        if(Here.Z-Half<Undertow::Surface+Undertow::Margin || !Move->IsMovingOnGround() ||
           !Move->CurrentFloor.IsWalkableFloor() ||
           (!DryTrail.IsEmpty() && FVector::DistSquared(DryTrail.Last(),Here)<180.*180.)) return;
        auto* Ground=Move->CurrentFloor.HitResult.GetComponent();
        if(!Ground || Ground->Mobility!=EComponentMobility::Static) return;
        if(DryTrail.Num()==5) DryTrail.RemoveAt(0,1,EAllowShrinking::No);
        DryTrail.Add(Here);
        return;
    }
    Move->StopMovementImmediately();
    bool Nearby=false;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(BellwaterShore),false,this);
    const auto Capsule=GetCapsuleComponent()->GetCollisionShape();
    while(!DryTrail.IsEmpty()){
        const FVector Spot=DryTrail.Pop(EAllowShrinking::No);
        // The bridge may have fallen, or a friend may occupy the last spot.
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,Spot,Spot-FVector(0,0,Half+15.),ECC_Pawn,Query) ||
           !Move->IsWalkable(Hit) || !Hit.GetComponent() || Hit.GetComponent()->Mobility!=EComponentMobility::Static ||
           Hit.ImpactPoint.Z<Undertow::Surface+Undertow::Margin) continue;
        if(GetWorld()->OverlapBlockingTestByChannel(Spot,FQuat::Identity,ECC_Pawn,Capsule,Query)) continue;
        if(TeleportTo(Spot,GetActorRotation(),false,true)){
            Nearby=true;
            break;
        }
    }
    if(!Nearby) SetActorLocation(Home,false,nullptr,ETeleportType::TeleportPhysics);
    ForceNetUpdate();
    ClientShore(Nearby);
    UE_LOG(LogTemp,Display,TEXT("Bellwater recovered player below shore at %s to %s (%s)"),
        *Here.ToString(),*GetActorLocation().ToString(),Nearby?TEXT("bank"):TEXT("home"));
}

// A normal client climbs the stairs and returns. The host independently
// checks its own movement bases and visits in order. Only in isolated tests.
#if !UE_BUILD_SHIPPING
static void CourtWalk(ATidekeeper* Pawn,bool Host){
    const auto Facing=FRotator(0,Thresholds::GateYaw,0);
    const auto Here=Facing.UnrotateVector(Pawn->GetActorLocation()*.01-Thresholds::Gate(0));
    auto& Phase=Pawn->SurveyStep;
    if(Phase>=4 || Here.Size2D()>24.) return;
    const auto* Movement=Pawn->GetCharacterMovement();
    const bool OnStone=Movement->CurrentFloor.HitResult.GetComponent() &&
        Movement->CurrentFloor.HitResult.GetComponent()->GetFName()==TEXT("BrinefoldSteps");
    const bool Outbound=Phase<2;
    const bool Reached=Phase==0 ? Here.X<2. : Phase==1 ? Here.X< -5.1 :
                       Phase==2 ? Here.X>0. : Here.X>10.7;
    if(Reached && FMath::Abs(Here.Y)<1.2 && Movement->IsMovingOnGround() && OnStone==(Phase%2==0)){
        ++Phase;
        UE_LOG(LogTemp,Display,TEXT("Dyers court %s phase %d at %s"),Host?TEXT("host"):TEXT("visitor"),Phase,*Here.ToString());
        if(Phase==4) return;
    }
    if(!Host){
        const double Lane=FParse::Param(FCommandLine::Get(),TEXT("BellPartner"))?-.58:.58;
        Pawn->AddMovementInput(Facing.RotateVector(FVector(Outbound?-.68:.68,FMath::Clamp(Lane-Here.Y,-.35,.35),0)));
    }
}
#endif

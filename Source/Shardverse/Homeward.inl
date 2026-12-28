// Disposable client regression. Seed the host at High Watch with all three
// fires lit and stagger the two clients so the common spawn is clear.
#if !UE_BUILD_SHIPPING
static void HomewardReview(ATidekeeper* P,APlayerController* PC)
{
    if(!P || !PC || !P->IsLocallyControlled() || P->GetNetMode()!=NM_Client || P->SurveyStep<0)
        return;

    const auto* State=P->GetWorld()->GetGameState<ATideState>();
    const double Now=P->GetWorld()->GetTimeSeconds();
    const FVector Here=P->GetActorLocation();
    int32& Step=P->SurveyStep;
    if(P->NextLog==0){
        if(!State || State->Names!=2 || State->Signals!=3 ||
           State->Stations[2].IsNearlyZero() || FVector::Dist(Here,State->Stations[2])>450.){
            if(Now>30.){
                UE_LOG(LogTemp,Error,TEXT("Homeward stalled waiting for completed High Watch start at %s"),*Here.ToString());
                Step=-1;
            }
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("Homeward departing High Watch at %s"),*Here.ToString());
        P->NextLog=Now+12.;
    }
    if(!State || State->Signals!=3 || State->Names!=2){
        UE_LOG(LogTemp,Error,TEXT("Homeward stalled after losing completed history at step %d"),Step);
        Step=-1;
        return;
    }

    // Follow the two outer lanes checked by BellCheckRoad. Offsets are in
    // world Y, matching the clearance sweep even on steeply curving sections.
    static const TArray<FVector> Route=[](){
        const double Lane=FParse::Param(FCommandLine::Get(),TEXT("BellPartner")) ? 100. : -100.;
        TArray<FVector> Path;
        for(int X=-1156;X<=-36;X+=4)
            Path.Emplace(100.*X,100.*Coast::Ridge(X)+Lane,0.);
        // Cross the solid west apron before stepping onto the market lane.
        for(double X:{-3150.,-2400.,-1600.,-900.,-400.,0.})
            Path.Emplace(X,Lane,0.);
        return Path;
    }();

    // Keep applying movement on the same frame when reaching a waypoint.
    // Otherwise the movement component brakes at every four-metre interval.
    while(Step<Route.Num()-1 && FVector::Dist2D(Here,Route[Step])<=85.){
        if(Step%40==0 || Route[Step].X==-3150.)
            UE_LOG(LogTemp,Display,TEXT("Homeward waypoint %d at %s"),Step,*Here.ToString());
        ++Step;
        P->NextLog=Now+12.;
    }
    const FVector Delta=Route[Step]-Here;
    if(Now>=P->NextLog){
        UE_LOG(LogTemp,Error,TEXT("Homeward stalled at step %d from %s toward %s"),
               Step,*Here.ToString(),*Route[Step].ToString());
        Step=-1;
        return;
    }
    if(Step==Route.Num()-1 && Delta.Size2D()<=60.){
        // Require the capsule to settle on the paving before claiming success.
        if(P->GetCharacterMovement()->IsMovingOnGround() && P->GetVelocity().Size2D()<5. &&
           FMath::Abs(Here.Z-94.)<25.){
            UE_LOG(LogTemp,Display,TEXT("Homeward complete at %s signals %d"),*Here.ToString(),State->Signals);
            Step=-1;
        }
        return;
    }
    const FVector Heading=Delta.GetSafeNormal2D();
    PC->SetControlRotation(FRotator(-10.,Heading.Rotation().Yaw,0.));
    P->AddMovementInput(Heading,1.f);
}
#endif

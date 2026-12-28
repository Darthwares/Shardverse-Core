// Standalone review world only. Set down once at the fork and use real
// character movement uphill. Exercise both memorial states at the same spot.
if(FParse::Param(FCommandLine::Get(),TEXT("BellOrchardSurvey")) &&
   FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld"))){
    const double Y=Coast::Orchard::Row*100.;
    if(!SurveyStep){
        S->Shards=3; S->Verdict=1; S->Names=1; S->OnTide();
        S->ClockOrigin=2880.-Now;
        S->UpdateSky();
        SetActorLocation(OrchardArt::Foot(-51,Coast::Orchard::Row)+FVector(0,0,145),
                         false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(3,180,0));
        NextTest=Now+14;
        NextLog=Now+48;
        SurveyStep=1;
        return;
    }
    if(SurveyStep==6){PC->ConsoleCommand(TEXT("quit")); return;}
    const FVector P=GetActorLocation();
    if(Now>NextLog || FMath::Abs(P.Y-Y)>130 || P.X<-12800){
        UE_LOG(LogTemp,Error,TEXT("Orchard climb failed at %s"),*P.ToString());
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    const double Stops[]={-5100,-7560,-10000,-12530,-12530};
    if(SurveyStep<5 && P.X>Stops[SurveyStep-1]+5){
        AddMovementInput(FVector(-1.,FMath::Clamp((Y-P.Y)/210.,-.35,.35),0).GetSafeNormal());
        return;
    }
    if(!GetCharacterMovement()->IsMovingOnGround() || GetVelocity().Size2D()>5.) return;
    if(SurveyStep==5 && S->Names==1){
        S->Names=2;
        S->OnTide();
        NextTest=Now+1.8;
        return;
    }
    if(S->Memorial->IsHidden()!=(S->Names!=2)){
        UE_LOG(LogTemp,Error,TEXT("Orchard memorial state mismatch"));
    }
    UE_LOG(LogTemp,Display,TEXT("Orchard stop %d at %s names %d grounded 1"),SurveyStep,*P.ToString(),S->Names);
    FScreenshotRequest::RequestScreenshot(true);
    ++SurveyStep;
    NextTest=Now+1.65;
    return;
}

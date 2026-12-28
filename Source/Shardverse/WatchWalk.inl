// Standalone, transient world. Follow the wheel tracks to Sen, light the
// last beacon through the regular interaction and turn back towards the Fold.
if(FParse::Param(FCommandLine::Get(),TEXT("BellWatchWalk")) && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld"))){
    struct FStop { const TCHAR* Name; double Y,Yaw,Pitch,Hour; };
    constexpr FStop Stops[]={
        {TEXT("Pass"),334,-90,-6,9}, {TEXT("Houses"),291,-88,-4,9},
        {TEXT("Sen"),270.65,-96,0,19.5}, {TEXT("Answer"),270.65,-96,0,19.5},
        {TEXT("Curtain"),264,-118,0,9}, {TEXT("Return"),264,80,-6,9},
        {TEXT("North"),298,90,-6,11}};
    if(!SurveyStep){
        S->Shards=3; S->Verdict=1; S->Names=2; S->Signals=2; S->OnTide();
        SetActorLocation(OrchardArt::Foot(-1160,Stops[0].Y)+FVector(0,0,145),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-6,-90,0));
        NextTest=Now+13; NextLog=Now+75; SurveyStep=1;
        return;
    }
    const int I=(SurveyStep-1)/2;
    if(I>=int(UE_ARRAY_COUNT(Stops))){PC->ConsoleCommand(TEXT("quit")); return;}
    const auto Stop=Stops[I];
    const FVector P=GetActorLocation();
    if(Now>NextLog || FMath::Abs(P.X+116000)>120){
        UE_LOG(LogTemp,Error,TEXT("Watch walk stalled %d at %s"),I,*P.ToString());
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if(SurveyStep%2){
        const double Dir=I==6?1.:-1.;
        if((Stop.Y*100.-P.Y)*Dir>8.){
            AddMovementInput(FVector(0,Dir,0));
            return;
        }
        if(!GetCharacterMovement()->IsMovingOnGround() || GetVelocity().Size2D()>5.) return;
        if(I==3) Invoke(6,nullptr);
        PC->SetControlRotation(FRotator(Stop.Pitch,Stop.Yaw,0));
        NextTest=Now+2.;
        S->ClockOrigin=2880.+(Stop.Hour-8.)*120.-NextTest;
        S->UpdateSky();
        ++SurveyStep;
        return;
    }
    if(S->Signals!=(I<3?2:3) || !Needle::Check(S,I>=3))
        UE_LOG(LogTemp,Error,TEXT("Watch signal mismatch %d at stop %d"),S->Signals,I);
    const auto Sky=Coast::Climate(S->ClockOrigin+S->GetServerWorldTimeSeconds());
    UE_LOG(LogTemp,Display,TEXT("Watch survey %d %s at %s hour %.2f storm %.2f grounded %d"),
           I,Stop.Name,*P.ToString(),Sky.Hour,Sky.Storm,int(GetCharacterMovement()->IsMovingOnGround()));
    FScreenshotRequest::RequestScreenshot(true);
    ++SurveyStep; NextTest=Now+1.2;
    return;
}

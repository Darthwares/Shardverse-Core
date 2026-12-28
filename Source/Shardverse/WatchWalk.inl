// Standalone, transient world. Follow the wheel tracks to Sen, light the
// last beacon through the regular interaction and turn back towards the Fold.
if(FParse::Param(FCommandLine::Get(),TEXT("BellWatchWalk")) && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld"))){
    struct FStop { const TCHAR* Name; double Y,Yaw,Pitch,Hour,X=-1160.; };
    constexpr FStop Stops[]={
        {TEXT("Pass"),334,-90,-6,9}, {TEXT("Houses"),291,-88,-4,9},
        {TEXT("Sen"),270.3,-96,0,19.5}, {TEXT("Answer"),270.3,-96,0,19.5},
        {TEXT("Curtain"),264,-118,0,9}, {TEXT("Return"),264,80,-6,9},
        {TEXT("Ansel"),261.3,-149,-7,8.+34.55/120.,-1166.45},
        {TEXT("Walkway"),262,9,-9,9,-1166.45},
        {TEXT("Corner"),262,90,-6,9}, {TEXT("North"),298,90,-6,11},
        // Step off the road and watch one second of the same wind front.
        {TEXT("Mill"),298,-79,6,9,-1165.5},
        {TEXT("Bearing"),298,-79,6,9.+1./120.,-1165.5}};
    if(!SurveyStep){
        S->Shards=3; S->Verdict=1; S->Names=2; S->Signals=2; S->OnTide();
        SetActorLocation(OrchardArt::Foot(-1160,Stops[0].Y)+FVector(0,0,145),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-6,-90,0));
        NextTest=Now+13; NextLog=Now+98; SurveyStep=1;
        return;
    }
    const int I=(SurveyStep-1)/2;
    if(I>=int(UE_ARRAY_COUNT(Stops))){PC->ConsoleCommand(TEXT("quit")); return;}
    const auto Stop=Stops[I];
    const FVector P=GetActorLocation();
    if(Now>NextLog || P.X<-116800 || P.X>-115880){
        UE_LOG(LogTemp,Error,TEXT("Watch walk stalled %d at %s"),I,*P.ToString());
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if(SurveyStep%2){
        const FVector Delta(Stop.X*100.-P.X,Stop.Y*100.-P.Y,0);
        if(Delta.Size2D()>57.){
            AddMovementInput(Delta.GetSafeNormal());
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
    if(I==6){
        // Compare the three conversations at the same stop. Only this
        // transient standalone world may substitute history for a frame.
        auto Listen=[&](int Verdict,int Signals,const TCHAR* Phrase){
            S->Verdict=Verdict;
            S->Signals=Signals;
            ResidentLine.Reset();
            Greet();
            if(!ResidentLine.StartsWith(TEXT("Ansel")) || !ResidentLine.Contains(Phrase)){
                UE_LOG(LogTemp,Error,TEXT("Watch missed Ansel at the west panes %d %d"),Verdict,Signals);
            }else {
                UE_LOG(LogTemp,Display,TEXT("Watch greeting %d %d %s"),Verdict,Signals,*ResidentLine);
            }
        };
        Listen(1,2,TEXT("Five, five, four"));
        Listen(2,3,TEXT("breathed on the glass"));
        Listen(1,3,TEXT("All fifteen warm"));
    }
    if(S->Signals!=(I<3?2:3) || !Needle::Check(S,I>=3))
        UE_LOG(LogTemp,Error,TEXT("Watch signal mismatch %d at stop %d"),S->Signals,I);
    if(!S->SignalSails || !S->SignalSails->GetStaticMesh()){
        UE_LOG(LogTemp,Error,TEXT("Missing signal mill"));
    }else UE_LOG(LogTemp,Display,TEXT("Mill phase %d %.2f"),I,S->SignalSails->GetRelativeRotation().Roll);
    const auto Sky=Coast::Climate(S->ClockOrigin+S->GetServerWorldTimeSeconds());
    UE_LOG(LogTemp,Display,TEXT("Watch survey %d %s at %s hour %.2f storm %.2f grounded %d"),
           I,Stop.Name,*P.ToString(),Sky.Hour,Sky.Storm,int(GetCharacterMovement()->IsMovingOnGround()));
    FScreenshotRequest::RequestScreenshot(true);
    ++SurveyStep; NextTest=Now+1.2;
    return;
}

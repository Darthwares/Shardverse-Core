// One placement on the street per building. From there every rise, threshold,
// passage exit and descent has to work with normal character movement.
if(FParse::Param(FCommandLine::Get(),TEXT("BellStairWalk")) &&
   FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld"))){
    struct FWalk { double X,Y,Yaw,Distance,Offset,Landing; };
    static constexpr FWalk Walks[]={
        {0,-19,35,10.65,1.02,3.75},
        {24,-10,135,7.65,.85,3.25},
        {16,3,230,8.8,.65,3.75},
        {0,21,-80,6.4,1.02,3.25},
        {-16,1,15,10.,0.,3.75}
    };
    const int Flight=SurveyStep/5, Phase=SurveyStep%5;
    if(Flight>=int(UE_ARRAY_COUNT(Walks))){
        UE_LOG(LogTemp,Display,TEXT("Brinefold walks complete"));
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    const auto& W=Walks[Flight];
    const bool Gate=Flight==4;
    const FRotator Facing(0,W.Yaw,0);
    const auto Base=Outposts[1]+FVector(W.X,W.Y,0)+Facing.RotateVector(FVector(0,W.Offset,0));
    const auto Forward=Facing.Vector();
    if(Phase==0){
        S->Shards=3; S->Verdict=1; S->Names=2; S->Signals=1; S->OnTide();
        S->ClockOrigin=2880.-Now;
        S->UpdateSky();
        auto Origin=Base+Forward*W.Distance;
        Origin.Z=SettlementGround(Origin.X,Origin.Y)+1.35;
        SetActorLocation(Origin*100.,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-4,W.Yaw+180.,0));
        NextLog=Now+40.;
        NextTest=Now+(Flight==0?14.:2.);
        ++SurveyStep;
        return;
    }
    const auto P=GetActorLocation();
    const auto Local=Facing.UnrotateVector(.01*P-Base);
    const double Goal=Phase==1?W.Landing:Phase==2?(Gate?-6.:W.Distance):
                      Phase==3?(Gate?0.:W.Landing):W.Distance;
    const double Direction=Phase==1 || (Phase==2 && Gate) || (Phase==3 && !Gate)?-1.:1.;
    if(Now>NextLog || FMath::Abs(Local.Y)>.65 || (GetCharacterMovement()->IsFalling() && GetVelocity().Z< -260.)){
        UE_LOG(LogTemp,Error,TEXT("Stair walk stalled %d phase %d at %s local %s"),Flight,Phase,*P.ToString(),*Local.ToString());
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if((Goal-Local.X)*Direction>.09){
        AddMovementInput(Forward*Direction,FMath::Clamp(FMath::Abs(Goal-Local.X)*.65,.23,1.));
        return;
    }
    if(!GetCharacterMovement()->IsMovingOnGround() || GetVelocity().Size2D()>5.) return;
    const auto* Floor=GetCharacterMovement()->CurrentFloor.HitResult.GetComponent();
    const bool OnStone=Floor && Floor->GetFName()==TEXT("BrinefoldSteps");
    if(OnStone!=(Phase%2==1) || FMath::Abs(Goal-Local.X)>.5){
        UE_LOG(LogTemp,Error,TEXT("Stair walk footing %d phase %d at %s on %s"),Flight,Phase,*Local.ToString(),*GetNameSafe(Floor));
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("Stair walk %d phase %d at %s stone %d"),Flight,Phase,*P.ToString(),OnStone);
    if(Gate) FScreenshotRequest::RequestScreenshot(true);
    NextTest=Now+(Gate?1.2:.26);
    ++SurveyStep;
    return;
}

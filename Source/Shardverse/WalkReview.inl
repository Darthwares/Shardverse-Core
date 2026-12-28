// Developer-only network regression. Run against a private disposable host
// seeded with the dry verdict, memorial complete and no Brinefold signal.
// BellWalk owns the pawn's survey counters for the duration of this run.
#if !UE_BUILD_SHIPPING
static void WalkReview(ATidekeeper* P, APlayerController* PC)
{
    if (!P || !PC || P->GetNetMode()!=NM_Client || !P->IsLocallyControlled() || P->SurveyStep<0)
        return;
    const auto* State=P->GetWorld()->GetGameState<ATideState>();
    const double Now=P->GetWorld()->GetTimeSeconds();
    const FVector Here=P->GetActorLocation();
    if (!State || State->Names!=2 || State->Verdict!=1)
        return;

    // Points are in centimetres. Clear the western house, then round the
    // headland beyond the steep side of its bank before joining the north road.
    static const TArray<FVector> Outbound=[](){
        TArray<FVector> Points;
        Points.Add(FVector(-2000,0,0));
        Points.Add(FVector(-3150,0,0));
        Points.Add(FVector(-3150,2000,0));
        Points.Add(FVector(-3150,3900,0));
        Points.Add(FVector(-1900,4750,0));
        for (int Y=56; Y<1160; Y+=8)
            Points.Add(FVector(100.*Coast::Strand(Y),100.*Y,0));
        const double X=Coast::Strand(1160)+2.5;
        Points.Add(FVector(X*100.,116000.,Coast::Height(X,1160)*100.+95.));
        return Points;
    }();
    const int32 End=Outbound.Num()-1;
    int32& Step=P->SurveyStep;
    if (Step==0 && P->NextLog==0)
    {
        if (State->Signals!=0 || Here.Size2D()>500.)
        {
            UE_LOG(LogTemp,Error,TEXT("Bellwater walk requires a fresh market start and Signals=0"));
            Step=-1;
            return;
        }
        P->NextLog=Now+10.;
        UE_LOG(LogTemp,Display,TEXT("Bellwater walk departing market at %s"),*Here.ToString());
    }

    if (State->Signals!=0 && (State->Signals!=1 || Step<End || (Step==End && P->NextTest<=1)))
    {
        UE_LOG(LogTemp,Error,TEXT("Bellwater walk invalidated by external signal at step %d"),Step);
        Step=-1;
        return;
    }
    if (Step==End && State->Signals==1)
    {
        UE_LOG(LogTemp,Display,TEXT("Bellwater walk observed Brinefold signal at %s"),*Here.ToString());
        ++Step;
        P->NextLog=Now+10.;
    }

    // Visit the same waypoints in reverse. Only the replicated signal permits
    // starting the return trip. Never move the capsule by writing its transform.
    const int32 Index=Step<=End ? Step : 2*End-Step;
    const FVector Target=Index<0 ? FVector::ZeroVector : Outbound[Index];
    const FVector Delta=Target-Here;
    if (Now>=P->NextLog)
    {
        UE_LOG(LogTemp,Warning,TEXT("Bellwater walk stalled step %d at %s toward %s signals %d"),
               Step,*Here.ToString(),*Target.ToString(),int32(State->Signals));
        P->NextLog=Now+10.;
    }
    if (Step==End && Delta.Size()<=290.)
    {
        if (Now>=P->NextTest)
        {
            P->Invoke(6,nullptr);
            P->NextTest=Now+1.;
        }
        return;
    }
    if (Step!=End && Delta.Size2D()<=100.)
    {
        if (Index<0)
        {
            if (State->Signals==1)
                UE_LOG(LogTemp,Display,TEXT("Bellwater walk complete at %s"),*Here.ToString());
            Step=-1;
            return;
        }
        if (Step%20==0)
            UE_LOG(LogTemp,Display,TEXT("Bellwater walk step %d at %s"),Step,*Here.ToString());
        ++Step;
        P->NextLog=Now+10.;
        return;
    }
    const FVector Heading=Delta.GetSafeNormal2D();
    PC->SetControlRotation(FRotator(-10.,Heading.Rotation().Yaw,0.));
    P->AddMovementInput(Heading,1.f);
}
#endif

// Both visitors start at the completed Brinefold gauge. The first lights
// the register. The second takes the final interaction at High Watch.
#if !UE_BUILD_SHIPPING
static void WesternReview(ATidekeeper* P,APlayerController* PC)
{
    const auto* S=P->GetWorld()->GetGameState<ATideState>();
    int& Step=P->SurveyStep;
    if(!S || S->Names!=2 || Step<0) return;
    static const bool Partner=FParse::Param(FCommandLine::Get(),TEXT("BellPartner"));
    const double Now=P->GetWorld()->GetTimeSeconds();
    const FVector Here=P->GetActorLocation();
    if(!Step && P->NextLog==0){
        if(S->Signals!=1 || FVector::Dist(S->Stations[0],Here)>400.) return;
        UE_LOG(LogTemp,Display,TEXT("West departing Brinefold %s"),*Here.ToString());
        P->NextLog=Now+15;
    }
    static const TArray<FVector> Route=[](){
        TArray<FVector> Path;
        for(int Y=1152;Y>=1104;Y-=8) Path.Emplace(100*Coast::Strand(Y),100.*Y,0.);
        for(int X=-60;X>-1157;X-=8) Path.Emplace(X*100.,100*Coast::Fork(X),0.);
        Path.Emplace(-115750.,100*Coast::Fork(-1160),0.);
        for(double Y=Coast::Fork(-1160)-8;Y>Coast::Ridge(-1160)+4;Y-=8) Path.Emplace(-116000.,100*Y,0.);
        Path.Emplace(-115750.,100*Coast::Ridge(-1160),0.);
        return Path;
    }();
    const FVector Target=Route[Step];
    const bool Last=Step==Route.Num()-1;
    const int Station=Last?2:Target.X==-115750.?1:0;
    const bool Acting=Station && (Partner==Last);
    FVector Delta=Target-Here;
    if(Station && !Acting) Delta.X-=185;
    if(Now>P->NextLog){
        UE_LOG(LogTemp,Error,TEXT("West stalled %d at %s toward %s"),Step,*Here.ToString(),*Target.ToString());
        Step=-1;
        return;
    }
    if(Delta.Size2D()<100.){
        if(Station && S->Signals<=Station){
            if(Acting && Now>P->NextTest){
                P->Invoke(6,nullptr);
                P->NextTest=Now+1;
            }
            return;
        }
        if(Station || Step%25==0)
            UE_LOG(LogTemp,Display,TEXT("West waypoint %d signals %d at %s"),Step,S->Signals,*Here.ToString());
        if(Last){
            UE_LOG(LogTemp,Display,TEXT("West reached High Watch signals %d"),S->Signals);
            Step=-1;
        }else ++Step;
        P->NextLog=Now+(Step==Route.Num()-1?120.:20.);
        return;
    }
    const FVector Heading=Delta.GetSafeNormal2D();
    PC->SetControlRotation(FRotator(-10.,Heading.Rotation().Yaw,0.));
    P->AddMovementInput(Heading,1.f);
}
#endif

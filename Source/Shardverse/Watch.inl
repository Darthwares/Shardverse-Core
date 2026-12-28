// Shared world time drives cosmetic residents. No per-resident RPCs, server
// animation graphs, blocking capsules or interaction authority.
void ATideState::StartWatch(AActor* Streets)
{
    Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"));
    Walk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd"));
    if(Walk && Idle){
        const double Length=Walk->GetPlayLength();
        const auto Motion=Walk->ExtractRootMotionFromRange(0.,Length,FAnimExtractContext(0.,true));
        Stride=Motion.GetTranslation().Size2D();
        UE_LOG(LogTemp,Display,TEXT("Watch stride %.1f cm over %.3f seconds"),Stride,Length);
        if(Stride<40.) Stride=Length*145.;
        const FLinearColor Coats[]={Clay,Teal,Ink,Coral,Gold};
        for(int I=0;I<int(UE_ARRAY_COUNT(Coast::Rounds));++I){
            auto* Body=NewObject<USkeletalMeshComponent>(Streets);
            Body->SetupAttachment(Streets->GetRootComponent());
            Body->SetMobility(EComponentMobility::Movable);
            Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Body->SetCanEverAffectNavigation(false);
            Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
            Body->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,I%2?
                TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"):TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")));
            Body->SetVisibility(false);
            Body->RegisterComponent();
            for(int J=0;J<Body->GetNumMaterials();J++)
                if(auto* Dye=Body->CreateDynamicMaterialInstance(J))
                    Dye->SetVectorParameterValue(TEXT("Paint Tint"),J?Gold:Coats[I]);
            Residents.Add(Body);
            auto* Lamp=Ornament(Streets,TEXT("Echo"),FVector::ZeroVector);
            Lamp->SetRelativeScale3D(FVector(.23));
            Lamp->SetMaterial(0,Finish(TEXT("Lantern")));
            Lamp->SetCastShadow(false);
            Lamp->SetVisibility(false,true);
            Lamp->AttachToComponent(Body,FAttachmentTransformRules::KeepRelativeTransform,TEXT("hand_r"));
            auto* Glow=NewObject<UPointLightComponent>(Streets);
            Glow->SetupAttachment(Lamp);
            Glow->SetMobility(EComponentMobility::Movable);
            Glow->SetLightColor({1,.47,.12});
            Glow->SetIntensity(340);
            Glow->SetAttenuationRadius(190);
            Glow->SetCastShadows(false);
            Glow->SetVisibility(false);
            Glow->RegisterComponent();
            HandLights.Add(Lamp);
        }
    }
    Toll=LoadObject<USoundWave>(nullptr,TEXT("/Game/Bellwater/Sounds/SW_QuayBell"));
    auto* Water=LoadObject<USoundWave>(nullptr,TEXT("/Game/Bellwater/Sounds/SW_Shingle"));
    if(Water && GetWorld()->AllowAudioPlayback()){
        Wash=UGameplayStatics::CreateSound2D(this,Water,1.f,1.f,0.f,nullptr,false,false);
        if(Wash){
            Wash->FadeIn(.5f,.015f);
            UE_LOG(LogTemp,Display,TEXT("Bellwater shoreline started"));
        }
    }
    FTimerHandle Routine;
    FTimerManagerTimerParameters Parameters;
    Parameters.bLoop=true;
    Parameters.bMaxOncePerFrame=true;
    GetWorldTimerManager().SetTimer(Routine,this,&ATideState::UpdateWatch,1.f/60,Parameters);
}

void ATideState::UpdateWatch()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || !PC->PlayerCameraManager) return;
    const FVector Camera=PC->PlayerCameraManager->GetCameraLocation();
    const double Time=ClockOrigin+GetServerWorldTimeSeconds();
    // Integrate the prevailing four weather fronts analytically. Re-entering
    // the valley or joining late needs no simulation or rotor replication.
    if(SignalSails && FVector::DistSquared(Camera,SignalSails->GetComponentLocation())<82500.*82500.){
        constexpr double Omega=2.*UE_DOUBLE_PI/720.;
        const double Angle=37.+18.*Time-8./Omega*FMath::Cos(Omega*Time-1.5);
        SignalSails->SetRelativeRotation(FRotator(0,90,FMath::Fmod(Angle,360.)));
    }
    for(int I=0;I<Residents.Num();++I){
        auto* Body=Residents[I].Get();
        auto* Lamp=HandLights[I].Get();
        const auto& Route=Coast::Rounds[I];
        const FVector Origin=Route.site<0?FVector::ZeroVector:Outposts[Route.site];
        if(FVector::DistSquared2D(Camera,100.*Origin)>11000.*11000.){
            if(Body->IsVisible()){
                Body->SetVisibility(false);
                Lamp->SetVisibility(false,true);
                Body->SetComponentTickEnabled(false);
            }
            continue;
        }
        const auto V=Coast::Watch(Route,Time,Signals,NetOpenedAt);
        FVector Feet=Origin+FVector(V.x,V.y,0);
        Feet.Z=Route.site<0?.02:SettlementGround(Feet.X,Feet.Y);
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Route.by-Route.ay,Route.bx-Route.ax));
        Body->SetWorldLocationAndRotation(Feet*100.,FRotator(0,Yaw-90.+V.turn,0));
        const bool First=!Body->IsVisible();
        if(First){
            Body->SetComponentTickEnabled(true);
            Body->SetVisibility(true);
        }
        if(Lamp->IsVisible()!=V.lit) Lamp->SetVisibility(V.lit,true);
        auto* Clip=V.walking?Walk.Get():Idle.Get();
        if(First || !Body->GetSingleNodeInstance() || Body->GetSingleNodeInstance()->GetCurrentAsset()!=Clip){
            Body->PlayAnimation(Clip,true);
            if(auto* Instance=Body->GetAnimInstance())
                Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
            Body->SetPlayRate(V.walking?100.*V.speed*Clip->GetPlayLength()/Stride:1.);
            Body->SetPosition(V.walking?FMath::Fmod(100.*V.metres/Stride,1.)*Clip->GetPlayLength():
                FMath::Fmod(Time+Route.offset,Clip->GetPlayLength()),false);
        }
    }
    if(Wash && GetWorld()->GetTimeSeconds()>=NextMix){
        NextMix=GetWorld()->GetTimeSeconds()+.24;
        const auto SkyPhase=Coast::Climate(Time);
        const double Shore=1.-Coast::Ease(400.,9900.,FVector::Dist2D(Camera,FVector(7450,0,0)));
        const double Flooded=Verdict==2?1.-Coast::Ease(2200.,5200.,FVector::Dist2D(Camera,FVector(1800,0,0))):0.;
        const float Volume=.30f*FMath::Max(Shore,Flooded)*(1.+.4*SkyPhase.Storm);
        if(Volume<.001f && Wash->IsPlaying()) Wash->Stop();
        if(Volume>=.001f){
            if(!Wash->IsPlaying()) Wash->Play(FMath::Fmod(Time,18.));
            Wash->AdjustVolume(.25f,Volume);
        }
    }
}

void ATideState::SoundBell_Implementation(int32 Site)
{
    if(GetNetMode()==NM_DedicatedServer || !Toll || Site<0 || Site>3) return;
    const FVector Source=Site==3?FVector(4000,0,611):Stations[Site]+FVector(150,0,295);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || !PC->PlayerCameraManager) return;
    const float Gain=1.-Coast::Ease(450.,Site==3?17000.:8500.,
        FVector::Dist(Source,PC->PlayerCameraManager->GetCameraLocation()));
    if(Gain<=0.) return;
    UGameplayStatics::PlaySoundAtLocation(this,Toll,Source,.64f*Gain,Site==3?.69f:.90f+.09f*Site);
    UE_LOG(LogTemp,Display,TEXT("Bellwater toll site %d gain %.2f"),Site,Gain);
}

namespace {
struct Voice { const TCHAR *Name,*Before,*Dry,*Flood,*Lit; };
constexpr Voice Neighbours[]={
    {TEXT("Pell"), TEXT("My father measured this road in rope. I measure it in knots."),
     TEXT("Eighteen knots to the last house. Seventeen on the way back."),
     TEXT("Take the rope above the blue knot. Below it, the tide pulls."),
     TEXT("Three lamps. At last I can see where he tied the other end.")},
    {TEXT("Dara"), TEXT("I bake fifteen loaves. Someone always takes the last one."),
     TEXT("The last loaf came back this morning. Still warm."),
     TEXT("Bread on the high shelf. Take one for the ferryman."),
     TEXT("I saw a little hand in the flour by the west window.")},
    {TEXT("Nessa"), TEXT("I sew a brass ring into every net. They sing when the tide turns."),
     TEXT("The nets came up full of leaves from the old orchard."),
     TEXT("There are fish in the apple trees again."),
     TEXT("Hear the rings? The next light is above the register.")},
    {TEXT("Siv"), TEXT("See the thin places in this page? Someone rubbed out a whole family."),
     TEXT("Hold the page up to the sun. You can read the missing names."),
     TEXT("Salt lifts the ink. Help me remember which line was hers."),
     TEXT("A light at the window. Now I can see the writing on the back.")},
    {TEXT("Ansel"), TEXT("From here the old road looks like a crack in the bell."),
     TEXT("The sea drew back. A cart is still waiting at the crossing."),
     TEXT("The valley is full. Even up here I smell the kelp."),
     TEXT("Look down. Every window in the valley just answered us.")}
};
static_assert(UE_ARRAY_COUNT(Neighbours)==UE_ARRAY_COUNT(Coast::Rounds));
}

int32 ATideState::FindResident(const ATidekeeper* Visitor) const
{
    int32 Best=INDEX_NONE;
    double Range=320.*320.;
    const FVector Eye=Visitor->GetPawnViewLocation();
    for(int32 I=0;I<Residents.Num();++I){
        auto* Body=Residents[I].Get();
        if(!IsValid(Body) || !Body->IsVisible()) continue;
        const FVector Chest=Body->GetComponentLocation()+FVector(0,0,120);
        const double D=FVector::DistSquared(Eye,Chest);
        if(D<Range && !GetWorld()->LineTraceTestByChannel(Eye,Chest,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(BellGreeting),false,Visitor))){
            Range=D;
            Best=I;
        }
    }
    return Best;
}

void ATidekeeper::Greet()
{
    auto* S=GetWorld()->GetGameState<ATideState>();
    if(!S || !Health || Settings || FocusUnit || !IsLocallyControlled()) return;
    const int32 I=S->FindResident(this);
    if(I==INDEX_NONE) return;
    const auto& N=Neighbours[I];
    const auto* Words=S->Signals>=Coast::Rounds[I].signal?N.Lit:
        S->Verdict==1?N.Dry:S->Verdict==2?N.Flood:N.Before;
    if(I==2 && S->Signals>0){
        Words=S->MendingStep==0?TEXT("My line is caught under the painted boat. Free it at the post facing town.") :
              S->MendingStep==1?TEXT("Feel it pull? Turn the crank by my stall. Both hands, now.") :
              TEXT("Lysa cut those fish from scraps. Now I can hear the children again.");
    }
    if(Coast::Rounds[I].site==0 &&
       S->Residents[I]->GetComponentLocation().Y<100.*(Outposts[0].Y+Coast::WatchCourt::Vigil+.4)){
        Words=S->Signals<3?TEXT("Five, five, four. I count fifteen panes, but only fourteen catch the morning sun.") :
              S->Verdict==1?TEXT("All fifteen warm. I can feel it from the path. The crossing can stay under.") :
              TEXT("Look at the last pane. Someone on the other side just breathed on the glass.");
    }
    SpokenStep=S->MendingStep;
    SpokenSignal=S->Signals;
    ResidentLine=FString::Printf(TEXT("%s   /   %s"),N.Name,Words);
    SaidUntil=GetWorld()->GetTimeSeconds()+5.5;
}

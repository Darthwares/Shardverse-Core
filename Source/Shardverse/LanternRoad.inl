// The route follows the fishing nets north, the marriage register west,
// then the old shore south. Station coordinates are shared by all peers.
FVector StationPoint(UWorld* World,int Index)
{
    const double X=(Index==0?Coast::Strand(1160):-1160.)+2.5;
    const double Y=Index==0?1160.:Index==1?Coast::Fork(-1160):Coast::Ridge(-1160);
    FVector Ground(100*X,100*Y,100*SettlementGround(X,Y));
    FHitResult Hit;
    const FVector Offset(0,0,300);
    if(World->LineTraceSingleByChannel(Hit,Ground+Offset,Ground-Offset,ECC_Visibility))
        Ground.Z=Hit.ImpactPoint.Z;
    return Ground+FVector(0,0,95);
}

void BuildStation(AActor* Land,AActor* Fire,FVector Location,int Index)
{
    const FVector Foot=Location-FVector(0,0,95);
    FVector Post=Foot+FVector(150,0,0);
    Post.Z=100.*SettlementGround(.01*Post.X,.01*Post.Y);
    auto* Watcher=NewObject<USkeletalMeshComponent>(Land);
    Watcher->SetupAttachment(Land->GetRootComponent());
    Watcher->SetRelativeLocationAndRotation(Foot,FRotator(0,90,0));
    Watcher->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Watcher->SetCanEverAffectNavigation(false);
    Watcher->SetCullDistance(14500);
    Watcher->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    Watcher->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,Index==1?
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"):TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")));
    Watcher->RegisterComponent();
    Watcher->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")),true);
    for(int J=0;J<Watcher->GetNumMaterials();++J)
        if(auto* Dye=Watcher->CreateDynamicMaterialInstance(J))
            Dye->SetVectorParameterValue(TEXT("Paint Tint"),J?Gold:Index==0?Teal:Index==1?Clay:Ink);
    // The market keeps a smaller light for each answering tower.
    for(double Side:{-1.,1.}){
        auto* Answer=Ornament(Fire,TEXT("Echo"),{3895.,Side*438.,515.+Index*112.});
        Answer->SetRelativeScale3D(FVector(.48));
        Answer->SetMaterial(0,Finish(TEXT("Lantern")));
        Answer->SetCullDistance(16000);
    }
    // A tide gauge. The three bronze collars are the old high water marks.
    auto Disk=[&](float Z,float Width,float Height,const TCHAR* Surface){
        auto* Course=Shape(Land,TEXT("Cylinder"),Post+FVector(0,0,Z),{Width,Width,Height},Gold);
        if(Surface) Course->SetMaterial(0,Finish(Surface));
        Course->SetCullDistance(25500);
    };
    Disk(10,118,74,TEXT("Block"));
    Disk(54,99,19,TEXT("Pier"));
    Disk(181,52,242,TEXT("Timber"));
    for(int H:{75,119,217,285}) Disk(H,61,8,nullptr);
    Disk(306,91,24,TEXT("Block"));
    Disk(325,103,13,nullptr);
    for(int I=0;I<4;++I){
        const double Angle=I*PI*.5;
        const FVector Edge(40*FMath::Cos(Angle),40*FMath::Sin(Angle),0);
        Shape(Land,TEXT("Cylinder"),Post+Edge+FVector(0,0,388),{6,6,115},Gold)->SetCullDistance(16500);
    }
    Disk(448,103,13,nullptr);
    Shape(Land,TEXT("Cone"),Post+FVector(0,0,482),{130,130,60},Teal)->SetCullDistance(25500);
    auto* Wick=Ornament(Fire,TEXT("Echo"),Post+FVector(0,0,388));
    Wick->SetRelativeScale3D(FVector(.51));
    Wick->SetMaterial(0,Finish(TEXT("Lantern")));
    auto* Glow=NewObject<UPointLightComponent>(Fire);
    Glow->SetupAttachment(Fire->GetRootComponent());
    Glow->SetMobility(EComponentMobility::Movable);
    Glow->SetRelativeLocation(Post+FVector(-32,0,385));
    Glow->SetLightColor({1,.39,.13});
    Glow->SetIntensity(7200);
    Glow->SetAttenuationRadius(930);
    Glow->SetCastShadows(false);
    Glow->RegisterComponent();
}

struct FRoadStory { FString Goal,Clue,Guide,Place; };

FRoadStory SignalStory(const ATideState* State,FVector Here,double Yaw)
{
    constexpr const TCHAR* Names[]={TEXT("Brinefold"),TEXT("Widow's Fold"),TEXT("High Watch")};
    constexpr const TCHAR* Locals[]={TEXT("Vey"),TEXT("Tomas"),TEXT("Sen")};
    constexpr const TCHAR* Stories[]={
        TEXT("Vey   /   My wife gave me two rings. One to wear, one to sew into a net if I forgot her."),
        TEXT("Tomas   /   The register says 'lost at sea'. I wrote it. She was standing right beside me."),
        TEXT("Sen   /   Look at the salt on the tower. The sea was up here when we made that bargain.")};
    constexpr const TCHAR* Replies[]={
        TEXT("Vey   /   There. Lysa. Take her ring to the clerk at Widow's Fold."),
        TEXT("Tomas   /   I struck out her death. Ask Sen how high the water rose that night."),
        TEXT("Sen   /   A light for every name. Leave one burning for those still walking home.")};
    constexpr const TCHAR* Hints[]={
        TEXT("The Fifteenth Name   /   A wedding ring rattles inside the bell. It bears the mark of Brinefold."),
        TEXT("Lysa's ring   /   Follow the road west from the salt-road fork to the keeper of the register."),
        TEXT("The empty register   /   Follow the ridge south. A watchkeeper still measures the tide up there.")};
    FRoadStory R;
    const int Stage=FMath::Clamp(int(State->Signals),0,3);
    if(Stage==3){
        R.Goal=TEXT("The Lantern Road   3 / 3");
        R.Clue=State->Verdict==1?TEXT("The crossing lies under water. From the hill, three lights mark a longer way home."):
            TEXT("Lysa's door stands open. On the flooded threshold, two sets of wet footprints lead inside.");
    }else{
        const FVector Delta=State->Stations[Stage]-Here;
        R.Goal=FString::Printf(TEXT("%s    %d / 3"),Names[Stage],Stage);
        R.Clue=Hints[Stage];
        // Aim down the road instead of directing the player through a house.
        const double X=Here.X*.01, Y=Here.Y*.01;
        FVector Aim=Delta;
        const TCHAR* Label=Locals[Stage];
        auto Bend=[&](double A,double B,const TCHAR* Name){
            Aim=FVector(100.*A-Here.X,100.*B-Here.Y,0.);
            Label=Name;
        };
        if(Stage==0 && Y<39 && X>-45 && X<115){
            if(X>-29 && Y<13) Bend(-31.5,0,TEXT("West gate"));
            else Bend(-31.5,40,TEXT("North turn"));
        }else if(Stage==0 && Y<54 && X>-45) Bend(Coast::Strand(56),56,TEXT("Salt road"));
        else if(Stage==0 && Y>=54 && Y<1145) Bend(Coast::Strand(Y+14),Y+14,TEXT("Salt road"));
        else if(Stage==1 && X>-111 && Y>1105) Bend(-54,1103,TEXT("West fork"));
        else if(Stage==1 && X>-1145) Bend(X-14,Coast::Fork(X-14),TEXT("Register road"));
        else if(Stage==2 && Y>Coast::Ridge(-1160)+15) Bend(-1160,Y-14,TEXT("High road"));
        const double Angle=FRotator::NormalizeAxis(Aim.Rotation().Yaw-Yaw);
        const TCHAR* Turn=FMath::Abs(Angle)>155?TEXT("Behind"):FMath::Abs(Angle)<22?TEXT("Ahead"):Angle>0?TEXT("Right"):TEXT("Left");
        R.Guide=FString::Printf(TEXT("%s   %s   %.0f m"),Turn,Label,Delta.Size()/100.);
        if(Delta.Size()<=320){
            R.Guide=FString::Printf(TEXT("E    Light the beacon with %s"),Locals[Stage]);
            R.Clue=Stories[Stage];
        }
    }
    for(int I=0;I<3;++I){
        const double D=FVector::Dist(Here,State->Stations[I]);
        if(D<=4800) R.Place=Names[I];
        if(D<=1250) R.Clue=I<Stage?Replies[I]:I==Stage?Stories[I]:
            TEXT("Cold glass. An inscription on the post reads, 'The shore must answer first.'");
    }
    return R;
}

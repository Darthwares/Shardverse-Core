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
    // Use the same replicated state as Vey's gauge, including on a late join.
    if(Index==1) Fold::Illuminate(Fire);
    if(Index==2){
        Needle::Answer(Fire);
        // Keep the fifteen lenses in one batch on the replicated signal's
        // local presentation actor. They need no additional point lights.
        auto* Glass=NewObject<UInstancedStaticMeshComponent>(Fire,TEXT("NameLights"));
        Glass->SetupAttachment(Fire->GetRootComponent());
        Glass->SetMobility(EComponentMobility::Static);
        Glass->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere")));
        Glass->SetMaterial(0,Finish(TEXT("Lantern")));
        Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Glass->SetCanEverAffectNavigation(false);
        Glass->SetCastShadow(false);
        Glass->SetCullDistances(13000,16000);
        for(int Span=0;Span<3;++Span) for(int K=-2;K<=2;++K)
            Glass->AddInstance(FTransform(FRotator::ZeroRotator,WatchRail(Span)+FVector(K*68,48,0),FVector(.28,.17,.45)));
        Glass->RegisterComponent();
    }
    if(Index==0) Thresholds::WaxName(Fire);
    if(Index==0) for(double Y:Brinefold::Rows){
        const Brinefold::FCord Cord(Y);
        for(double Side:{-1.,1.}){
            auto* Wick=Shape(Fire,TEXT("Sphere"),Cord.Lamp(Side),{41,41,54},Gold);
            Wick->SetMaterial(0,Finish(TEXT("Lantern")));
            Wick->SetCastShadow(false);
            Wick->SetCullDistance(16000);
            Wick->ComponentTags.Add(TEXT("VowLamp"));
        }
    }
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
        TEXT("Sen   /   See the fifteen dark panes? We promised the sea a name for every light.")};
    constexpr const TCHAR* Replies[]={
        TEXT("Vey   /   There. Lysa. Take her ring to the clerk at Widow's Fold."),
        TEXT("Tomas   /   I struck out her death. Ask Sen how high the water rose that night."),
        TEXT("Sen   /   A light for every name. Leave one burning for those still walking home.")};
    constexpr const TCHAR* Hints[]={
        TEXT("The Fifteenth Name   /   A wedding ring rattles inside the bell. It bears the mark of Brinefold."),
        TEXT("Lysa's ring   /   Follow the road west from the salt-road fork to the keeper of the register."),
        TEXT("The corrected register   /   Follow the ridge south. A watchkeeper still measures the tide up there.")};
    FRoadStory R;
    const int Stage=FMath::Clamp(int(State->Signals),0,3);
    if(Stage==3){
        R.Goal=TEXT("The Lantern Road   3 / 3");
        R.Clue=State->Verdict==1?TEXT("The crossing lies under water. From the hill, three lights mark a longer way home."):
            TEXT("Lysa's door stands open. On the flooded threshold, two sets of wet footprints lead inside.");
    }else{
        const FVector Delta=State->Stations[Stage]-Here;
        R.Goal=FString::Printf(TEXT("%s   %.0f m   %d / 3"),Names[Stage],Delta.Size2D()/100.,Stage);
        R.Clue=Hints[Stage];
        static const Coast::Directions Directions;
        const auto Next=Directions.toward(Here.X*.01,Here.Y*.01,Stage);
        constexpr const TCHAR* RoadNames[]={TEXT("West gate"),TEXT("North turn"),TEXT("Salt road"),
            TEXT("Register road"),TEXT("High road"),TEXT("Ridge road"),TEXT("Net yard")};
        const bool Near=Delta.Size2D()<1550.;
        const FVector Aim=Near?Delta:FVector(100*Next.x-Here.X,100*Next.y-Here.Y,0);
        const TCHAR* Label=Near?Locals[Stage]:RoadNames[int(Next.road)];
        if(!Near && Next.road==Coast::Road::Ridge)
            R.Clue=TEXT("The wind is carrying voices down the ridge. Follow the old ascent west.");
        if(!Near && Next.road==Coast::Road::Gate)
            R.Clue=TEXT("Leave the market by the stone lane west of the well.");
        const double Angle=FRotator::NormalizeAxis(Aim.Rotation().Yaw-Yaw);
        const TCHAR* Turn=FMath::Abs(Angle)>155?TEXT("Behind"):FMath::Abs(Angle)<22?TEXT("Ahead"):Angle>0?TEXT("Right"):TEXT("Left");
        R.Guide=FString::Printf(TEXT("%s   %s   %.0f m"),Turn,Label,Aim.Size2D()/100.);
        if(Delta.Size()<=320){
            R.Guide=FString::Printf(TEXT("E    Light the beacon with %s"),Locals[Stage]);
            R.Clue=Stories[Stage];
        }
    }
    if(Here.Y>113300 && Here.Y<114750 && FMath::Abs(Here.X-100*Coast::Strand(.01*Here.Y))<740)
        R.Clue=Stage?TEXT("Four lamps for Lysa. From the bend, they look like windows in a house.") :
            TEXT("Fourteen wedding cloths. The same two rings are stitched into every one.");
    // A player can read the register in reverse by travelling back. These
    // are physical observations, independent of the order of guild progress.
    constexpr const TCHAR* Places[]={
        TEXT("Salt wagons"),TEXT("Toll shelter"),TEXT("Twin cups"),TEXT("First gauge"),
        TEXT("The spill"),TEXT("Dry customs"),TEXT("Last offering"),TEXT("High wreck"),
        TEXT("Old hospice"),TEXT("Second gauge"),TEXT("Empty shrine"),TEXT("Sky tide")};
    constexpr const TCHAR* Evidence[]={
        TEXT("The cart carries salt inland. Two sets of boot prints lead away from it."),
        TEXT("The toll board charges one copper for a passenger. A name travels free."),
        TEXT("Two cups marked V and L. The flame in the second has gone out."),
        TEXT("The lowest brass band is worn smooth by hands. The salt reaches above it."),
        TEXT("A barrel cracked in the fall. Inside, folded marriage papers are turning to pulp."),
        TEXT("A rule cut into the post reads, 'Count the living before you count the dead.'"),
        TEXT("The unlit cup holds a roll of paper. Fourteen signatures. One thumbprint."),
        TEXT("The wheel has a strand of kelp wound tight around its axle."),
        TEXT("Someone has carved the shore into the wall, high above the sleeping ledge."),
        TEXT("The salt line here is higher. A child's height marks stop just beneath it."),
        TEXT("The watch abandoned the shrine. Someone still fills the cups."),
        TEXT("The highest tide mark faces the valley. Whatever rose here came from inland.")};
    static_assert(UE_ARRAY_COUNT(Places)==UE_ARRAY_COUNT(Western::Stops));
    static_assert(UE_ARRAY_COUNT(Evidence)==UE_ARRAY_COUNT(Western::Stops));
    for(int I=0;I<int(UE_ARRAY_COUNT(Western::Stops));++I){
        const auto& Stop=Western::Stops[I];
        const auto Side=FVector::CrossProduct(FVector::UpVector,Western::Direction(Stop.Course));
        const auto Site=Western::RoadPoint(Stop.Course)+Side*(Stop.Side*10.5);
        if(FVector::DistSquared2D(Here,Site*100.)<2400.*2400.){
            R.Place=Places[I];
            R.Clue=Evidence[I];
            break;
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


// Shared by the network observer and by the matched dusk shots.
bool CheckVowLamps(ATideState* State,bool Lit)
{
    if(State->SignalFires.Num()!=3) return false;
    auto* Fire=State->SignalFires[0].Get();
    if(!IsValid(Fire) || Fire->IsHidden()==Lit) return false;
    const auto Lamps=Fire->GetComponentsByTag(UStaticMeshComponent::StaticClass(),TEXT("VowLamp"));
    auto* Amber=Finish(TEXT("Lantern"));
    if(!Amber || Lamps.Num()!=4) return false;
    for(auto* Component:Lamps){
        auto* Lamp=CastChecked<UStaticMeshComponent>(Component);
        if(!Lamp->IsRegistered() || !Lamp->GetStaticMesh() || Lamp->GetMaterial(0)!=Amber) return false;
    }
    return true;
}

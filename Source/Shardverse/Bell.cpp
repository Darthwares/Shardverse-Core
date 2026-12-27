#include "Bell.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "ShardTheme.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Modules/ModuleManager.h"
#include "Net/UnrealNetwork.h"

namespace
{
const FLinearColor Gold(.97, .52, .09), Teal(.03, .42, .42), Ink(.02, .045, .105), Foam(.92, .82, .6),
    Clay(.5, .22, .1), Coral(.97, .12, .06);
UStaticMeshComponent *Shape(AActor *Owner, const TCHAR *Kind, FVector Pos, FVector Size, FLinearColor Tint,
                            bool Solid = false)
{
    auto *Part = NewObject<UStaticMeshComponent>(Owner);
    Part->SetupAttachment(Owner->GetRootComponent());
    if(Solid) Part->SetMobility(EComponentMobility::Static);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *(FString(TEXT("/Engine/BasicShapes/")) + Kind)));
    Part->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial")));
    Part->SetRelativeLocation(Pos);
    Part->SetRelativeScale3D(Size / 100.);
    Part->SetCollisionEnabled(Solid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->RegisterComponent();
    if (auto *M = Part->CreateDynamicMaterialInstance(0))
        M->SetVectorParameterValue(TEXT("Color"), Tint);
    return Part;
}
UStaticMeshComponent* Ornament(AActor* Owner,const TCHAR* Name,FVector Location)
{
    const FString Path=FString::Printf(TEXT("/Game/Bellwater/%s/%s/StaticMeshes/%s"),Name,Name,Name);
    auto* Part=NewObject<UStaticMeshComponent>(Owner);
    Part->SetupAttachment(Owner->GetRootComponent());
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
    Part->SetRelativeLocation(Location);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->RegisterComponent();
    return Part;
}
UMaterialInterface* Finish(const TCHAR* Name)
{
    return LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/Bellwater/Surfaces/M_"))+Name));
}
#include "Coast.inl"
void Village(UWorld *W)
{
    auto *Land = W->SpawnActor<AActor>();
    auto *Base = NewObject<USceneComponent>(Land);
    Land->SetRootComponent(Base);
    Base->SetMobility(EComponentMobility::Static);
    Base->RegisterComponent();
    DressCoast(Land);
    auto Box = [&](FVector P, FVector S, FLinearColor C, bool Hit = true) { auto* Part=Shape(Land, TEXT("Cube"), P, S, C, Hit);
        if(W->GetNetMode()!=NM_DedicatedServer && S.Y<10000)
            Part->SetMaterial(0,Finish(S.X==8000?TEXT("Meadow"):S.X==7100?TEXT("Lane"):S.Z==1100?TEXT("Pier"):C==Foam?TEXT("Block"):TEXT("Timber"))); };
    auto Round = [&](FVector P, FVector S, FLinearColor C, bool Hit = false) {
        auto* Part=Shape(Land, TEXT("Cylinder"), P, S, C, Hit);
        if(S.X==740 && W->GetNetMode()!=NM_DedicatedServer) Part->SetMaterial(0,Finish(TEXT("Wall")));
    };
    for(double S:{-1.,1.}){
        for(int K=0;K<8;K++){
            const double H=300+240*FMath::Sin(K*1.34);
            Shape(Land,TEXT("Sphere"),{-900.+K*925,S*(2050+180*FMath::Sin(K*1.8)),-135},{1860,1470,490+H},{.19,.31,.115},true);
        }
        for(int K=0;K<5;K++){
            const double X=-740.+1520*K;
            Shape(Land,TEXT("Cylinder"),{X,S*635,166},{56,56,380},Clay,true)->SetVisibility(false);
        }
    }
    Box({2000, 0, -100}, {8000, 6000, 200}, {.29, .38, .14});
    Box({0, 0, -240}, {55000, 55000, 50}, {.025, .27, .39}, false);
    Box({2000, 0, 1}, {7100, 620, 2}, {.62, .48, .31}, false);
    for (int I : {-1, 1})
    {
        Box({4000, I * 440., 550}, {170, 170, 1100}, Foam);
        for (int J = 0; J < 3; ++J)
        {
            FVector P(1500. * J - 500, I * (1080. + J * 180), 0);
            Round(P + FVector(0, 0, 210), {740, 740, 420}, Foam, true);
            if(W->GetNetMode()!=NM_DedicatedServer)
                Shape(Land, TEXT("Cone"), P + FVector(0, 0, 585), {965, 965, 350}, Teal)->SetMaterial(0,Finish(TEXT("Roof")));
            Box(P + FVector(0, -I * 362, 110), {140, 28, 220}, Ink, false);
            for (int K = 0; K < 3; ++K)
            {
                Box(P + FVector(0, -I * 381, 35 + K * 45), {170, 12, 22}, Clay, false);
                Round(P + FVector(0, 0, 142 + K * 28), {745, 745, 5}, Teal);
            }
            Box(P + FVector(0, -I * 363, 317), {95, 24, 145}, Ink, false);
            Box(P + FVector(0, -I * 404, 244), {160, 120, 12}, Clay, false);
            for (int K : {-1, 1})
                Round(P + FVector(K * 185, -I * 316, 170), {65, 65, 100}, Gold);
        }
        for (int J = 0; J < 12; ++J)
        {
            FVector P(J * 620. - 1550, I * (2190. + 280 * FMath::Sin(J * 2.)), 0);
            Round(P + FVector(0, 0, 320), {65, 65, 640}, Clay, true);

        }
    }
    Box({4000, 0, 1100}, {200, 1100, 150}, Foam);
    if(W->GetNetMode()!=NM_DedicatedServer)
        Ornament(Land,TEXT("Toll"),{4000,0,611});
    auto *Sun = W->SpawnActor<ADirectionalLight>(FVector(0, 0, 2500), FRotator(-24, -123, 0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetLightColor({1, .78, .55});
    Sun->GetLightComponent()->SetIntensity(5.8f);
    auto *Fog = W->SpawnActor<AExponentialHeightFog>();
    Fog->GetComponent()->SetMobility(EComponentMobility::Movable);
    Fog->GetComponent()->SetFogDensity(.024f);
    Fog->GetComponent()->SetFogInscatteringColor({.44, .61, .72});
    if(W->GetNetMode()!=NM_DedicatedServer){
        if(auto* SkyClass=LoadClass<AActor>(nullptr,TEXT("/Engine/EngineSky/BP_Sky_Sphere.BP_Sky_Sphere_C")))
            W->SpawnActor<AActor>(SkyClass,FVector::ZeroVector,FRotator::ZeroRotator);
    }
    auto *Sky = W->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(1.4f);
    Sky->GetLightComponent()->RecaptureSky();
}
} // namespace
AQuayCrate::AQuayCrate()
{
    bReplicates=true;
    SetReplicateMovement(true);
    auto* Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wood"));
    SetRootComponent(Body);
    Body->SetMobility(EComponentMobility::Movable);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    Body->SetStaticMesh(Cube.Object);
    Body->SetCollisionProfileName(TEXT("PhysicsActor"));
    Body->SetSimulatePhysics(true);
}
void AQuayCrate::BeginPlay()
{
    Super::BeginPlay();
    auto* Body=CastChecked<UStaticMeshComponent>(RootComponent);
    Body->SetMassOverrideInKg(NAME_None,32,true);
    if(GetNetMode()==NM_DedicatedServer)return;
    Body->SetMaterial(0,Finish(TEXT("Timber")));
    for(double S:{-1.,1.}){
        for(double Edge:{-44.,44.}){
            Shape(this,TEXT("Cube"),{S*50,Edge,0},{8,9,105},Ink);
            Shape(this,TEXT("Cube"),{Edge,S*50,0},{9,8,105},Ink);
            Shape(this,TEXT("Cube"),{0,S*50,Edge},{105,9,9},Ink);
            Shape(this,TEXT("Cube"),{S*50,0,Edge},{9,105,9},Ink);
        }
        Shape(this,TEXT("Cube"),{S*50,0,0},{9,113,9},Clay)->SetRelativeRotation(FRotator(0,0,45));
        Shape(this,TEXT("Cube"),{0,S*50,0},{113,9,9},Clay)->SetRelativeRotation(FRotator(45,0,0));
    }
}
ABellMode::ABellMode()
{
    GameStateClass = ATideState::StaticClass();
    DefaultPawnClass = ATidekeeper::StaticClass();
    HUDClass = ABellHUD::StaticClass();
}
void ABellMode::InitGame(const FString &Map, const FString &Options, FString &Error)
{
    Super::InitGame(Map, Options, Error);
    for (int I = 0; I < 8; ++I)
        GetWorld()->SpawnActor<APlayerStart>(FVector(-180 * (I / 4), (I % 4) * 132 - 231 + 66 * (I / 4), 110), FRotator::ZeroRotator);
}
void ABellMode::BeginPlay()
{
    Super::BeginPlay();
    // Chaos runs the crates on the authority and movement replicates to visitors.
    for (int I=0;I<8;I++){
        GetWorld()->SpawnActor<AQuayCrate>(FVector(560+I*495,I%3?278:-264,90),FRotator(0,17*I,0));
    }
    for (int I = 0; I < 5; ++I)
    {
        FTransform T(FVector(1450 + I * 750, (I % 2 ? 1 : -1) * 176, 105));
        auto *Mob = GetWorld()->SpawnActorDeferred<ATidekeeper>(ATidekeeper::StaticClass(), T);
        if (Mob)
        {
            Mob->bWisp = true;
            Mob->Health = 75;
            Mob->FinishSpawning(T);
        }
    }
}
void ATideState::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
    {
        FString Saved;
        if (FFileHelper::LoadFileToString(Saved,*SavePath()))
        {
            int Count=-1, Choice=-1;
            TArray<FString> Parts;
            if (Saved.ParseIntoArrayWS(Parts)==3 && Parts[0]==TEXT("Bellwater1") && LexTryParseString(Count,*Parts[1]) && LexTryParseString(Choice,*Parts[2]) &&
                Count>=0 && Count<=3 && Choice>=0 && Choice<=2 && (!Choice || Count==3))
            {
                Shards=Count; Verdict=Choice;
                UE_LOG(LogTemp,Display,TEXT("Bellwater restored %d %d"),Shards,Verdict);
            }
            else { bSaveFailure=true; UE_LOG(LogTemp,Error,TEXT("Invalid Bellwater save. Preserving file.")); }
        }
    }
    Village(GetWorld());
    auto Group = [this]() {
        auto *A = GetWorld()->SpawnActor<AActor>();
        auto *B = NewObject<USceneComponent>(A);
        A->SetRootComponent(B);
        B->SetMobility(EComponentMobility::Static);
        B->RegisterComponent();
        return A;
    };
    Causeway = Group();
    Flood = Group();
    for (int I = 0; I < 14; ++I)
    {
        Shape(Causeway, TEXT("Cube"), {6100. + I * 200, 0, -35}, {201, 380, 70}, Foam, true);
        Shape(Causeway, TEXT("Cylinder"), {6100. + I * 200, 0, 1}, {36. + I * 3, 36. + I * 3, 3}, Gold);
    }
    Shape(Flood, TEXT("Cube"), {1800, 0, 19}, {7800, 5950, 30}, Teal);
    auto *Ruins = Group();
    Shape(Ruins, TEXT("Cylinder"), {9500, 0, -120}, {1750, 1750, 240}, Ink, true);
    for (int I : {-1, 1})
    {
        Shape(Ruins, TEXT("Cube"), {9500, I * 305., 270}, {115, 115, 540}, Foam, true);
        Shape(Ruins, TEXT("Cylinder"), {9500, I * 305., 565}, {165, 165, 70}, Gold);
    }
    Shape(Ruins, TEXT("Cube"), {9500, 0, 645}, {125, 780, 100}, Foam, true);
    OnTide();
}
FString ATideState::SavePath() const
{
    return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"),
        FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) ? TEXT("BellwaterTest.sav") : TEXT("Bellwater.sav"));
}
void ATideState::Persist()
{
    if(!HasAuthority() || bSaveFailure) return;
    const FString Path=SavePath(), Temp=Path+TEXT(".next");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    if (!FFileHelper::SaveStringToFile(FString::Printf(TEXT("Bellwater1 %d %d"),Shards,Verdict),*Temp)
        || !IFileManager::Get().Move(*Path,*Temp,true))
    {
        bSaveFailure=true;
        UE_LOG(LogTemp,Error,TEXT("Could not save Bellwater."));
    }
    else UE_LOG(LogTemp,Display,TEXT("Bellwater saved %d %d"),Shards,Verdict);
}
void ATideState::OnTide()
{
    if (!Causeway || !Flood)
        return;
    Causeway->SetActorHiddenInGame(Verdict == 1);
    Causeway->SetActorEnableCollision(Verdict != 1);
    Flood->SetActorHiddenInGame(Verdict != 2);
}
void ATideState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATideState, Verdict);
    DOREPLIFETIME(ATideState, Shards);
    DOREPLIFETIME(ATideState, bSaveFailure);
}
ATidekeeper::ATidekeeper()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    bUseControllerRotationYaw = true;
    // Other players still collide with us, but cannot push the camera into our back.
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    GetMesh()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Orbit"));
    Boom->SetupAttachment(RootComponent);
    Boom->bUsePawnControlRotation = true;
    Boom->TargetArmLength = 490;
    Boom->SocketOffset.Z = 76;
    Boom->SetRelativeRotation(FRotator(-8,0,0));
    auto *Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
    Eye->PostProcessSettings.bOverride_AutoExposureBias=true;
    Eye->PostProcessSettings.AutoExposureBias=-.45f;
    Eye->FieldOfView=78;
    Eye->SetupAttachment(Boom, USpringArmComponent::SocketName);
    GetCharacterMovement()->MaxWalkSpeed = 540;
}
void ATidekeeper::BeginPlay()
{
    Super::BeginPlay();
    Home = GetActorLocation();
    if(!bWisp && Controller && IsLocallyControlled()) Controller->SetControlRotation(FRotator(-12,0,0));
    if (bWisp)
    {
        GetCharacterMovement()->DisableMovement();
        if(GetNetMode()!=NM_DedicatedServer)
            Ornament(this,TEXT("Echo"),FVector::ZeroVector);
        return;
    }
    if(GetNetMode()==NM_DedicatedServer) return;
    auto* Rig=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"));
    auto* Locomotion=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
    if(!Rig || !Locomotion){
        UE_LOG(LogTemp,Error,TEXT("Install Unreal's High Characters template resources with Bellwater.command"));
        return;
    }
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-88),FRotator(0,-90,0));
    GetMesh()->SetSkeletalMesh(Rig);
    GetMesh()->SetAnimInstanceClass(Locomotion);
    for(int I=0;I<GetMesh()->GetNumMaterials();++I)
        if(auto* Dye=GetMesh()->CreateDynamicMaterialInstance(I))
            Dye->SetVectorParameterValue(TEXT("Paint Tint"),I?FLinearColor(.032,.137,.182):FLinearColor(.057,.066,.102));
    Equip();
}
void ATidekeeper::Equip()
{
    if (Shown == School || bWisp || !GetMesh()->GetSkeletalMeshAsset())
        return;
    Shown = School;
    for (auto Piece : Gear)
        Piece->DestroyComponent();
    Gear.Empty();
    for (int I : {-1, 1})
    {
        if (School == Tide::Blades)
        {
            auto* Blade=Ornament(this,TEXT("Wake"),FVector::ZeroVector);
            Blade->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,
                I>0?TEXT("hand_r"):TEXT("hand_l"));
            Blade->SetRelativeLocation(FVector(-I*8.,0,0));
            Blade->SetAbsolute(false,true,false);
            Gear.Add(Blade);
        }
        else if (School == Tide::Grove)
        {
            Gear.Add(Shape(this, TEXT("Cylinder"), {0, 45. + I * 10, 85}, {7, 7, 39}, Teal));
        }
        else
        {
            Gear.Add(Shape(this, TEXT("Sphere"), {18, 45. * I, 4}, {24, 24, 24},
                           School == Tide::Veil ? Foam : FLinearColor(.5, .08, .92)));
        }
    }
    if (School == Tide::Grove)
        Gear.Add(Shape(this, TEXT("Cylinder"), {0, 45, 0}, {7, 7, 150}, Gold));
}
void ATidekeeper::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATidekeeper, Health);
    DOREPLIFETIME(ATidekeeper, School);
    DOREPLIFETIME(ATidekeeper, Charge);
    DOREPLIFETIME(ATidekeeper, Marked);
    DOREPLIFETIME(ATidekeeper, Energy);
    DOREPLIFETIME(ATidekeeper, bWisp);
    DOREPLIFETIME(ATidekeeper, Timers);
    DOREPLIFETIME(ATidekeeper, LockUntil);
    DOREPLIFETIME(ATidekeeper, Seals);
}
void ATidekeeper::Controls()
{
    auto *PC = Cast<APlayerController>(GetController());
    if (!PC)
        return;
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("BellCapture")) && !bCaptured && GetWorld()->GetTimeSeconds()>9)
    {
        bCaptured=true;
        FScreenshotRequest::RequestScreenshot(true);
        for(TActorIterator<AQuayCrate> Crate(GetWorld());Crate;++Crate)
            UE_LOG(LogTemp,Display,TEXT("Bellwater crate height %.2f"),Crate->GetActorLocation().Z);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("BellExercise")) && GetNetMode()==NM_Client)
    {
        auto* Shared=GetWorld()->GetGameState<ATideState>();
        if(!Shared) return;
        const float T=GetWorld()->GetTimeSeconds();
        if(T<NextTest) return;
        if(Shared->Verdict){
            UE_LOG(LogTemp,Display,TEXT("Bellwater client observed verdict %d"),Shared->Verdict);
            NextTest=T+60; return;
        }
        if(School!=Tide::Rift){ Invoke(13,nullptr); NextTest=T+.4f; return; }
        if(Shared->Shards>=3){
            if(GetActorLocation().X<3750) AddMovementInput(FVector::ForwardVector,1);
            else {Invoke(5,nullptr);NextTest=T+.3f;}
            return;
        }
        ATidekeeper* Target=nullptr;
        for(TActorIterator<ATidekeeper> It(GetWorld());It;++It)
            if(It->bWisp && It->Health && (!Target || GetDistanceTo(*It)<GetDistanceTo(Target)))Target=*It;
        if(Target && GetDistanceTo(Target)<2300){
            FocusUnit=Target;
            Invoke(Charge==3 ? 1 : 0,Target);
            NextTest=T+1.12f;
        } else AddMovementInput(FVector::ForwardVector,1);
        return;
    }
#endif
    if(!bCameraReady){PC->SetControlRotation(FRotator(-8,0,0)); bCameraReady=true;}
    float X, Y;
    PC->GetInputMouseDelta(X, Y);
    if(PC->IsInputKeyDown(EKeys::RightMouseButton)){
        AddControllerYawInput(X);
        AddControllerPitchInput(-Y);
    }
    auto Down = [PC](FKey K) { return int(PC->IsInputKeyDown(K)); };
    auto Tap = [PC](FKey K) { return PC->WasInputKeyJustPressed(K); };
    AddMovementInput(GetActorForwardVector(), Down(EKeys::W) - Down(EKeys::S));
    AddMovementInput(GetActorRightVector(), Down(EKeys::D) - Down(EKeys::A));
    if (Tap(EKeys::SpaceBar))
        Jump();
    if (!Down(EKeys::SpaceBar))
        StopJumping();
    Boom->TargetArmLength = FMath::Clamp(
        Boom->TargetArmLength + 50.f * (Tap(EKeys::MouseScrollDown) - Tap(EKeys::MouseScrollUp)), 200.f, 850.f);
    if (!IsValid(FocusUnit.Get()) || FocusUnit->Health <= 0)
        FocusUnit = nullptr;
    if (Tap(EKeys::Tab) || Tap(EKeys::F))
    {
        bool Enemy = Tap(EKeys::Tab);
        TArray<ATidekeeper *> Candidates;
        for (TActorIterator<ATidekeeper> It(GetWorld()); It; ++It)
            if (*It != this && It->bWisp == Enemy && It->Health > 0 && GetDistanceTo(*It) < 3000)
                Candidates.Add(*It);
        Candidates.Sort([this](const ATidekeeper &A, const ATidekeeper &B) {
            return GetSquaredDistanceTo(&A) < GetSquaredDistanceTo(&B);
        });
        if (Candidates.Num())
            FocusUnit = Candidates[(Candidates.IndexOfByKey(FocusUnit.Get()) + 1) % Candidates.Num()];
    }
    const FKey Paths[] = {EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight};
    for (int I = 0; I < 4; ++I)
        if (Tap(Paths[I]))
            Invoke(10 + I, nullptr);
    const FKey Keys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
    for (int I = 0; I < 4; ++I)
        if (Tap(Keys[I]))
            Invoke(I, Tide::Friendly(School, I) &&
                              (School == Tide::Blades || School == Tide::Rift || !FocusUnit || FocusUnit->bWisp)
                          ? this
                          : FocusUnit.Get());
    if (Tap(EKeys::R))
        Invoke(4, nullptr);
    if (Tap(EKeys::T))
        Invoke(5, nullptr);
}
void ATidekeeper::Invoke_Implementation(int32 Slot, ATidekeeper *Unit)
{
    if (Health <= 0 || bWisp)
        return;
    auto *GS = GetWorld()->GetGameState<ATideState>();
    if (!GS)
        return;
    if (Slot >= 10 && Slot < 14)
    {
        if (FVector::Dist(GetActorLocation(), FVector(0, 0, 100)) < 700 && GetWorld()->GetTimeSeconds() >= LockUntil)
        {
            School = Slot - 10;
            Charge = 0;
            Recovery.Charge = 0;
            Recovery.Last = -1;
            Marked = nullptr;
            Linked = nullptr;
        }
        return;
    }
    if (Slot == 4 || Slot == 5)
    {
        if (Tide::Decide(Slot, GS->Shards, FVector::Dist(GetActorLocation(), {4000, 0, 100}), GS->Verdict))
        {
            GS->OnTide(); GS->Persist();
            GS->ForceNetUpdate();
        }
        return;
    }
    if (!IsValid(Unit))
        return;
    float Now = GetWorld()->GetTimeSeconds();
    FCollisionQueryParams Q;
    Q.AddIgnoredActor(this);
    Q.AddIgnoredActor(Unit);
    bool Clear = !GetWorld()->LineTraceTestByChannel(GetActorLocation(), Unit->GetActorLocation(), ECC_Visibility, Q);
    if (Slot == 2 && (School == Tide::Blades || School == Tide::Rift) && Unit != this)
        return;
    if (!Recovery.Cast(School, Slot, Now, Energy, Unit->Health, GetDistanceTo(Unit), !Unit->bWisp, Clear,
                       Marked.Get() == Unit))
        return;
    Timers[Slot] = Recovery.Ready[Slot];
    LockUntil = Recovery.Global;
    Charge = Recovery.Charge;
    if (School == Tide::Rift && Unit->bWisp)
        Marked = Unit;
    if (School == Tide::Veil && Slot == 3)
        Linked = Unit;
    if (Recovery.Root > 0)
        Unit->RootUntil = FMath::Max(Unit->RootUntil, Now + Recovery.Root);
    if (Recovery.LinkHeal)
    {
        auto *Recipient =
            School == Tide::Veil && IsValid(Linked.Get()) && Linked->Health > 0 && GetDistanceTo(Linked.Get()) < 2000
                ? Linked.Get()
                : this;
        Recipient->Health = FMath::Min(100, Recipient->Health + Recovery.LinkHeal);
    }
    Flash(Slot, Unit);
    if (!Unit->Health)
    {
        Unit->Wake = Now + 24;
        ++Seals;
        if(GS->Shards<3){ ++GS->Shards; GS->Persist(); }
    }
}
void ATidekeeper::Flash_Implementation(int32 Slot, ATidekeeper *Unit)
{
    if(!Unit || GetNetMode()==NM_DedicatedServer) return;
    if(School==Tide::Blades){
        SlashStart=GetWorld()->GetTimeSeconds();
        SlashHand=Slot%2;
        if(Slot<2) return;
    }
    const FVector Start=GetActorLocation()+FVector(0,0,45);
    const FVector End=Unit->GetActorLocation();
    auto* Ray=GetWorld()->SpawnActor<AActor>();
    auto* Anchor=NewObject<USceneComponent>(Ray);
    Ray->SetRootComponent(Anchor);
    Anchor->RegisterComponent();
    Ray->SetActorLocation((Start+End)*.5);
    auto* Trail=Shape(Ray,TEXT("Sphere"),FVector::ZeroVector,{(End-Start).Size(),5,5},Teal);
    Trail->SetCastShadow(false);
    Trail->SetRelativeRotation((End-Start).Rotation());
    Trail->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Slot==1 && !Tide::Friendly(School,Slot)
        ? TEXT("/Game/Bellwater/Echo/Echo/Materials/M_EchoHeart")
        : TEXT("/Game/Bellwater/Wake/Wake/Materials/M_WakeCrystal")));
    Ray->SetLifeSpan(.21f);
}
void ATidekeeper::Simulate(float Delta)
{
    float Now = GetWorld()->GetTimeSeconds();
    if (!Health)
    {
        GetCharacterMovement()->StopMovementImmediately();
        if (Now >= Wake)
        {
            SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics);
            Health = bWisp ? 75 : 100;
            Energy = 100;
        }
        return;
    }
    if (!bWisp)
    {
        if (GetActorLocation().Z < -280)
        {
            GetCharacterMovement()->StopMovementImmediately();
            SetActorLocation(Home);
        }
        if (Now >= Regen)
        {
            Energy = FMath::Min(100, Energy + 5);
            Regen = Now + 1;
        }
        return;
    }
    ATidekeeper *Prey = nullptr;
    float Nearest = 1050;
    for (TActorIterator<ATidekeeper> It(GetWorld()); It; ++It)
    {
        float D = GetDistanceTo(*It);
        if (!It->bWisp && It->Health > 0 && D < Nearest)
        {
            Nearest = D;
            Prey = *It;
        }
    }
    if (Now < RootUntil)
        return;
    if (Prey && Nearest < 155)
    {
        if (Now >= Bite)
        {
            Bite = Now + 1.7f;
            Prey->Health = FMath::Max(0, Prey->Health - 10);
            if (!Prey->Health)
                Prey->Wake = Now + 5;
        }
    }
    else
    {
        FVector Goal = Prey ? Prey->GetActorLocation() : Home;
        Goal.Z = Home.Z;
        SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Goal, Delta, 215), true);
    }
}
void ATidekeeper::Tick(float Delta)
{
    Super::Tick(Delta);
    Equip();
    if(School==Tide::Blades && Gear.Num()==2){
        const float Phase=FMath::Clamp((GetWorld()->GetTimeSeconds()-SlashStart)/.38f,0.f,1.f);
        for(int Hand=0;Hand<2;Hand++){
            const float Swing=Hand==SlashHand ? FMath::Sin(Phase*PI) : 0;
            const FVector Aim=GetActorForwardVector()*(.74+Swing) +
                GetActorRightVector()*((Hand?1.:-1.)*(.76-Swing)) + FVector::UpVector*(-.56+Swing);
            Gear[Hand]->SetWorldRotation(FRotationMatrix::MakeFromZ(Aim).Rotator());
        }
    }
    if (HasAuthority() && Marked && !Marked->Health)
    {
        Marked = nullptr;
        Charge = 0;
        Recovery.Charge = 0;
    }
    if (HasAuthority())
        Simulate(Delta);
    if (!bWisp && !Health && GetCharacterMovement()->MovementMode != MOVE_None)
        GetCharacterMovement()->DisableMovement();
    if (!bWisp && Health && GetCharacterMovement()->MovementMode == MOVE_None)
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    SetActorHiddenInGame(!Health);
    SetActorEnableCollision(Health > 0);
    if (!bWisp && IsLocallyControlled() && Health)
        Controls();
}
void ABellHUD::DrawHUD()
{
    Super::DrawHUD();
    auto *P = Cast<ATidekeeper>(GetOwningPawn());
    auto *GS = GetWorld()->GetGameState<ATideState>();
    if (!P || !Canvas || !GS)
        return;
    float W = Canvas->SizeX, H = Canvas->SizeY;
    if(!Face){
        FShardTheme Theme;
        Face=GEngine->GetSmallFont();
        if(Theme.Family){
            Face=NewObject<UFont>(this);
            Face->FontCacheType=EFontCacheType::Runtime;
            Face->GetMutableInternalCompositeFont()=*Theme.Family;
            Face->LegacyFontSize=12;
        }
    }
    const FLinearColor Back=FLinearColor::FromSRGBColor(FColor(10,16,36,207));
    const FLinearColor TextGold=FLinearColor::FromSRGBColor(FColor(246,216,152));
    const FLinearColor TextIvory=FLinearColor::FromSRGBColor(FColor(255,241,204));
    auto LabelText=[&](const FString& Text,FLinearColor Color,float X,float Y){
        DrawText(Text,Color,X,Y,Face);
    };
    if(GS->bSaveFailure) LabelText(TEXT("World progress could not be saved"),Coral,20,H-50);
    auto Frame = [&](ATidekeeper *U, float X, float Y, const FString &Label) {
        DrawRect(Back, X, Y, 198, 54);
        LabelText(FString::Printf(TEXT("%s    %d"), *Label, U->Health), TextIvory, X + 8, Y + 5);
        DrawRect(U->bWisp ? Coral : Teal, X + 8, Y + 26, 182.f * U->Health / (U->bWisp ? 75 : 100), 9);
        if (!U->bWisp)
            DrawRect({.15, .45, 1}, X + 8, Y + 40, 1.82f * U->Energy, 4);
    };
    Frame(P, 20, 20, FString(UTF8_TO_TCHAR(Tide::Titles[P->School])));
    if (IsValid(P->FocusUnit.Get()))
    {
        auto *U = P->FocusUnit.Get();
        Frame(U, 226, 20, U->bWisp ? TEXT("Salt echo") : TEXT("Companion"));
        FVector2D Pos;
        if (PlayerOwner->ProjectWorldLocationToScreen(U->GetActorLocation() + FVector(0, 0, 106), Pos, true))
            DrawText(TEXT("v"), TextGold, Pos.X - 6, Pos.Y, nullptr, 1.7);
    }
    for(TActorIterator<ATidekeeper> It(GetWorld());It;++It){
        if(!It->bWisp || !It->Health || P->GetDistanceTo(*It)>2150) continue;
        FVector2D Pt;
        if(PlayerOwner->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,76),Pt,true)){
            const bool Selected=P->FocusUnit.Get()==*It;
            DrawRect(Selected?TextGold:Back,Pt.X-33,Pt.Y-2,66,9);
            DrawRect(Back,Pt.X-31,Pt.Y,62,5);
            DrawRect(Coral,Pt.X-31,Pt.Y,62*It->Health/75.f,5);
        }
    }
    int Row = 0;
    for (TActorIterator<ATidekeeper> It(GetWorld()); It; ++It)
        if (*It != P && !It->bWisp)
            Frame(*It, 20, 82 + 58 * Row++, FString(UTF8_TO_TCHAR(Tide::Titles[It->School])));
    float Now = GS->GetServerWorldTimeSeconds();
    for (int I = 0; I < 4; ++I)
    {
        const auto &S = Tide::Book[P->School][I];
        float X = W / 2 - 188 + 94 * I, Y = H - 88;
        float Left = FMath::Max(P->Timers[I], P->LockUntil) - Now;
        DrawRect(Back, X, Y, 90, 58);
        DrawRect(Left > 0 ? Clay : TextGold, X, Y, 90, 3);
        LabelText(FString::Printf(TEXT("%d   %s"), I + 1, UTF8_TO_TCHAR(S.Name)), TextIvory, X + 8, Y + 10);
        LabelText(Left > 0 ? FString::Printf(TEXT("%.1fs"), Left) : FString::Printf(TEXT("%d mana"), S.Cost), TextGold,
                 X + 8, Y + 33);
    }
    const TCHAR *States[] = {TEXT("Stone"), TEXT("Rain"), TEXT("Storm")};
    const TCHAR *Meter[] = {TEXT("Edge"), TEXT("Weather"), TEXT("Thread"), TEXT("Pins")};
    FString Status = P->School == Tide::Grove ? FString(States[P->Charge % 3])
                                              : FString::Printf(TEXT("%s   %d"), Meter[P->School], P->Charge);
    DrawRect(Back,W/2-60,H-115,120,24);
    LabelText(Status, TextGold, W / 2 - 40, H - 105);
    if (!P->FocusUnit && FVector::Dist(P->GetActorLocation(), FVector(0, 0, 100)) < 700)
    {
        DrawRect(Back,20,H-107,182,83);
        LabelText(TEXT("Tab   Target       F   Ally"),TextIvory,32,H-99);
        LabelText(TEXT("5   Blades       6   Grove"),TextGold,32,H-74);
        LabelText(TEXT("7   Mist           8   Void"),TextGold,32,H-50);
    }
    float X = P->GetActorLocation().X;
    FString Place = X > 8400 ? TEXT("THE FIRST QUAY") : TEXT("BELLWATER");
    FString Clue = TEXT("Every house has two doors. The lower ones have been nailed shut.");
    if (X > 900)
        Clue = TEXT("Three green lines on the plaster. The top one comes up to your chin.");
    if (X > 2500)
        Clue = TEXT("The brass bears a warning in a child's hand.  'When you ring, we lose the road.'");
    if (X > 5200)
        Clue = TEXT("Each stone is stamped with the seal of a different household.");
    if (X > 8400)
        Clue = TEXT("The empty arch fits the bell exactly. The oldest names here are yours.");
    FString Goal = FString::Printf(TEXT("Quiet the salt echoes    %d / 3"), FMath::Min(GS->Shards, 3));
    if (GS->Shards >= 3)
        Goal = TEXT("Gather beneath the brass bell");
    if (GS->Shards >= 3 && FVector::Dist(P->GetActorLocation(), {4000, 0, 100}) < 500)
        Goal = TEXT("Guild choice   R  Ring  /  T  Silence");
    if (GS->Verdict == 1)
        Goal = TEXT("The village is dry. The road is gone.");
    if (GS->Verdict == 2)
        Goal = TEXT("Water rises. Follow the road east.");
    if(P->FocusUnit && P->FocusUnit->bWisp){
        const float Range=P->GetDistanceTo(P->FocusUnit.Get());
        Clue=FString::Printf(TEXT("Salt echo    %.1f m    /    Primary range    %d m"),Range/100.f,Tide::Book[P->School][0].Range/100);
    }
    DrawRect(Back, W - 288, 20, 268, 54);
    LabelText(Place, TextGold, W - 277, 27);
    LabelText(Goal, TextIvory, W - 277, 48);
    if (!P->Health)
        Clue = TEXT("The tide carries you home...");
    float TW, TH;
    GetTextSize(Clue, TW, TH,Face);
    DrawRect(Back, (W - TW) / 2 - 12, H - 151, TW + 24, TH + 12);
    LabelText(Clue, TextIvory, (W - TW) / 2, H - 145);
}

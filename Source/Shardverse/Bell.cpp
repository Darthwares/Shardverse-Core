#include "Bell.h"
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
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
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
#include "Coast.inl"
void Village(UWorld *W)
{
    auto *Land = W->SpawnActor<AActor>();
    auto *Base = NewObject<USceneComponent>(Land);
    Land->SetRootComponent(Base);
    Base->SetMobility(EComponentMobility::Static);
    Base->RegisterComponent();
    DressCoast(Land);
    auto Box = [&](FVector P, FVector S, FLinearColor C, bool Hit = true) { Shape(Land, TEXT("Cube"), P, S, C, Hit); };
    auto Round = [&](FVector P, FVector S, FLinearColor C, bool Hit = false) {
        Shape(Land, TEXT("Cylinder"), P, S, C, Hit);
    };
    for(double S:{-1.,1.}){
        for(int K=0;K<8;K++){
            const double H=300+240*FMath::Sin(K*1.34);
            Shape(Land,TEXT("Sphere"),{-900.+K*925,S*(2050+180*FMath::Sin(K*1.8)),-135},{1860,1470,490+H},{.19,.31,.115},true);
        }
        for(int K=0;K<5;K++){
            const double X=-740.+1520*K;
            Shape(Land,TEXT("Cylinder"),{X,S*635,166},{56,56,380},Clay,true);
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
            Shape(Land, TEXT("Cone"), P + FVector(0, 0, 560), {930, 930, 300}, Teal);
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
            Shape(Land, TEXT("Sphere"), P + FVector(0, 0, 690), {630, 530, 340}, {.045, .2, .11});
        }
    }
    Box({4000, 0, 1100}, {200, 1100, 150}, Foam);
    Round({4000, 0, 840}, {320, 320, 390}, Gold);
    Round({4000, 0, 660}, {420, 420, 70}, Gold);
    Round({4000, 0, 580}, {90, 90, 110}, Clay);
    auto *Sun = W->SpawnActor<ADirectionalLight>(FVector(0, 0, 2500), FRotator(-29, 122, 0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetLightColor({1, .78, .55});
    Sun->GetLightComponent()->SetIntensity(5.f);
    auto *Fog = W->SpawnActor<AExponentialHeightFog>();
    Fog->GetComponent()->SetMobility(EComponentMobility::Movable);
    Fog->GetComponent()->SetFogDensity(.075f);
    Fog->GetComponent()->SetFogInscatteringColor({.33, .55, .82});
    if(W->GetNetMode()!=NM_DedicatedServer){
        if(auto* SkyClass=LoadClass<AActor>(nullptr,TEXT("/Engine/EngineSky/BP_Sky_Sphere.BP_Sky_Sphere_C")))
            W->SpawnActor<AActor>(SkyClass,FVector::ZeroVector,FRotator::ZeroRotator);
    }
    auto *Sky = W->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(1.6f);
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
    if(auto* Surface=Body->CreateDynamicMaterialInstance(0))
        Surface->SetVectorParameterValue(TEXT("Color"),Clay);
    for(double S:{-1.,1.}){
        for(double Edge:{-44.,44.}){
            Shape(this,TEXT("Cube"),{S*50,Edge,0},{8,9,105},Ink);
            Shape(this,TEXT("Cube"),{Edge,S*50,0},{9,8,105},Ink);
            Shape(this,TEXT("Cube"),{0,S*50,Edge},{105,9,9},Ink);
            Shape(this,TEXT("Cube"),{S*50,0,Edge},{9,105,9},Ink);
        }
        Shape(this,TEXT("Cube"),{S*50,0,0},{9,113,9},Gold)->SetRelativeRotation(FRotator(0,0,45));
        Shape(this,TEXT("Cube"),{0,S*50,0},{113,9,9},Gold)->SetRelativeRotation(FRotator(45,0,0));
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
        GetWorld()->SpawnActor<APlayerStart>(FVector(-180 * (I / 3), (I % 3 - 1) * 165, 110), FRotator::ZeroRotator);
}
void ABellMode::BeginPlay()
{
    Super::BeginPlay();
    // Chaos runs the crates on the authority and movement replicates to visitors.
    for (int I=0;I<8;I++){
        GetWorld()->SpawnActor<AQuayCrate>(FVector(730+1200*(I/2),I%2?260:-260,90),FRotator(0,17*I,0));
    }
    for (int I = 0; I < 5; ++I)
    {
        FTransform T(FVector(1450 + I * 750, (I % 2 ? 1 : -1) * 240, 105));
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
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Orbit"));
    Boom->SetupAttachment(RootComponent);
    Boom->bUsePawnControlRotation = true;
    Boom->TargetArmLength = 440;
    Boom->SocketOffset.Z = 109;
    Boom->SetRelativeRotation(FRotator(-11,0,0));
    auto *Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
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
        for(int K=0;K<8;++K){
            double A=K*PI/4;
            Shape(this,TEXT("Cone"),{0,45*FMath::Cos(A),45*FMath::Sin(A)},{21,21,52},Gold)->SetRelativeRotation(FRotator(0,0,90-K*45));
        }
        Shape(this, TEXT("Sphere"), {0, 0, 0}, {80, 80, 80}, Coral);
        Shape(this, TEXT("Sphere"), {0, 0, 0}, {92, 92, 25}, Ink);
        return;
    }
    Shape(this, TEXT("Sphere"), {0,0,7}, {35,51,69}, Ink);
    Shape(this,TEXT("Cylinder"),{0,0,-15},{42,45,10},Clay);
    Shape(this,TEXT("Cylinder"),{0,0,-13},{43,46,3},Gold);
    Shape(this,TEXT("Sphere"),{-17,0,12},{17,40,47},Teal);
    Shape(this,TEXT("Cube"),{-26,0,9},{4,16,16},Gold)->SetRelativeRotation(FRotator(0,0,45));
    for(int N=0;N<5;N++)
        Shape(this,TEXT("Cube"),{-20.-N*2,0,1.-N*9},{5,40.+N*2,12},N==4?Gold:Ink)->SetRelativeRotation(FRotator(10,0,0));
    Shape(this, TEXT("Sphere"), {0, 0, 57}, {38, 35, 44}, Clay);
    Shape(this, TEXT("Sphere"), {-4, 0, 71}, {40, 39, 25}, Ink);
    Shape(this, TEXT("Cylinder"), {0, 0, 35}, {52, 52, 14}, Gold);
    for (int I : {-1, 1})
    {
        auto* Leg=NewObject<USceneComponent>(this);
        Leg->SetupAttachment(RootComponent);Leg->SetRelativeLocation({0,I*11.,-22});Leg->RegisterComponent();Legs.Add(Leg);
        auto Boot=[&](FVector Pos,FVector Dim,FLinearColor Color){
            auto* B=Shape(this,TEXT("Cylinder"),Pos,Dim,Color);
            B->AttachToComponent(Leg,FAttachmentTransformRules::KeepRelativeTransform);
        };
        Boot({0,0,-16},{19,19,34},Ink);
        Boot({0,0,-43},{17,17,27},Clay);
        Boot({0,0,-34},{19,19,4},Gold);
        Boot({5,0,-60},{29,18,12},Ink);
        Shape(this,TEXT("Sphere"),{0, I*29.,20},{36,37,19},Gold);
        Shape(this,TEXT("Cylinder"),{0,I*30.,-11},{19,19,19},Teal);
        Shape(this,TEXT("Cylinder"),{0,I*30.,-17},{20,20,4},Gold);
        Shape(this, TEXT("Sphere"), {0, I * 29., 25}, {33, 34, 28}, Teal);
        Shape(this, TEXT("Cylinder"), {0, I * 30., -3}, {16, 16, 47}, Clay);
    }
    Equip();
}
void ATidekeeper::Equip()
{
    if (Shown == School || bWisp)
        return;
    Shown = School;
    for (auto Piece : Gear)
        Piece->DestroyComponent();
    Gear.Empty();
    for (int I : {-1, 1})
    {
        if (School == Tide::Blades)
        {
            Gear.Add(Shape(this, TEXT("Cube"), {44, 39. * I, -21}, {105, 6, 12}, I > 0 ? Teal : Gold));
            Gear.Add(Shape(this, TEXT("Cube"), {12, 39. * I, -21}, {6, 9, 34}, Foam));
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
    if (FParse::Param(FCommandLine::Get(),TEXT("BellCapture")) && !bCaptured && GetWorld()->GetTimeSeconds()>3)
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
    if(!bCameraReady){PC->SetControlRotation(FRotator(-11,0,0)); bCameraReady=true;}
    float X, Y;
    PC->GetInputMouseDelta(X, Y);
    AddControllerYawInput(X);
    AddControllerPitchInput(-Y);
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
    if (Unit)
        DrawDebugLine(GetWorld(), GetActorLocation() + FVector(0, 0, 45), Unit->GetActorLocation(),
                      Tide::Friendly(School, Slot) ? FColor::Green
                      : Slot == 1                  ? FColor::Orange
                                                   : FColor::Cyan,
                      false, .25f, 0, 5);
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
    if(Legs.Num()==2){
        float Speed=GetVelocity().Size2D();
        Stride+=Delta*Speed*.031f;
        float Swing=FMath::Sin(Stride)*FMath::Min(1.f,Speed/300.f)*32;
        for(int I=0;I<2;I++)Legs[I]->SetRelativeRotation(FRotator(I?Swing:-Swing,0,0));
    }
    Equip();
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
    const FLinearColor Back=FLinearColor::FromSRGBColor(FColor(10,16,36));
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
        DrawRect(Back,W/2-247,81,494,60);
        LabelText(TEXT("WASD   Move     Space   Jump     Tab   Enemy     F   Ally     1-4   Cast"), TextIvory, W/2-218,115);
        LabelText(TEXT("5 WarriorMage     6 ElementalDruid     7 Mistweaver     8 VoidSlinger"), TextIvory, W / 2 - 218, 90);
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

#include "Bell.h"
#include "Region.h"
#include "Components/PointLightComponent.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"
#include "Engine/Texture2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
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
    const FName Key=Solid ? FName(*FString::Printf(TEXT("Collision_%s_%d_%d_%d"),Kind,
        int32(FMath::RoundToInt(Pos.X)),int32(FMath::RoundToInt(Pos.Y)),int32(FMath::RoundToInt(Pos.Z)))) : NAME_None;
    auto *Part = NewObject<UStaticMeshComponent>(Owner,Key);
    if(Solid) Part->SetNetAddressable();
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
    FActorSpawnParameters Params;
    Params.Name=TEXT("BellwaterTerrain");
    auto *Land = W->SpawnActor<AActor>(Params);
    Land->SetNetAddressable();
    auto *Base = NewObject<USceneComponent>(Land);
    Land->SetRootComponent(Base);
    Base->SetMobility(EComponentMobility::Static);
    Base->RegisterComponent();
    DressCoast(Land);
    Market(Land);
    auto Box = [&](FVector P, FVector S, FLinearColor C, bool Hit = true) { auto* Part=Shape(Land, TEXT("Cube"), P, S, C, Hit);
        if(W->GetNetMode()!=NM_DedicatedServer && S.Y<10000)
            Part->SetMaterial(0,Finish(S.X==8000?TEXT("Meadow"):S.X==7100?TEXT("Lane"):S.Z==1100?TEXT("Pier"):C==Foam?TEXT("Block"):TEXT("Timber"))); };
    for(const TCHAR* Name:{TEXT("Headland"),TEXT("Reach")}){
        const FString Path=FString::Printf(TEXT("/Game/Bellwater/%s/StaticMeshes/%s"),Name,Name);
        auto* Terrain=NewObject<UStaticMeshComponent>(Land,FName(Name));
        Terrain->SetNetAddressable();
        Terrain->SetupAttachment(Base);
        Terrain->SetMobility(EComponentMobility::Static);
        Terrain->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
        Terrain->SetCollisionProfileName(TEXT("BlockAll"));
        Terrain->RegisterComponent();
    }
    for(double S:{-1.,1.})
        for(int K=0;K<5;K++)
            Shape(Land,TEXT("Cylinder"),{-740.+1520*K,S*635,166},{56,56,380},Clay,true)->SetVisibility(false);
    if(W->GetNetMode()!=NM_DedicatedServer)
    {
        auto* Ocean=Shape(Land,TEXT("Plane"),{0,0,-215},{490000,490000,1},{.015,.115,.153});
        const TCHAR* Waves=TEXT("/Game/FC_Coastal_Landscape/Ocean/Materials/MI_Ocean");
        if(FPackageName::DoesPackageExist(Waves))
            Ocean->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Waves));
        Ocean->SetCastShadow(false);
        Shape(Land,TEXT("Plane"),{0,0,-250},{490000,490000,1},{.014,.14,.175})->SetCastShadow(false);
    }
    // A fixed landing spans the slope to the first disappearing stone.
    Box({2000, 0, 1}, {7100, 620, 2}, {.62, .48, .31}, true);
    Box({5760,0,-67},{485,410,134},Foam);
    for (int I : {-1, 1})
    {
        Box({4000, I * 440., 550}, {170, 170, 1100}, Foam);
        for (int J = 0; J < 12; ++J)
        {
            FVector P(J * 620. - 1550, I * (2190. + 280 * FMath::Sin(J * 2.)), 0);
            Shape(Land,TEXT("Cylinder"),P+FVector(0,0,300),{54,54,600},Clay,true)->SetVisibility(false);

        }
    }
    Box({4000, 0, 1100}, {200, 1100, 150}, Foam);
    if(W->GetNetMode()!=NM_DedicatedServer)
        Ornament(Land,TEXT("Toll"),{4000,0,611});
}
} // namespace

void ATideState::UpdateSky()
{
    if(!Sun || !Sky || !Fog) return;
    const auto C=Coast::Climate(ClockOrigin+GetServerWorldTimeSeconds());
    const float Day=Coast::Ease(-.12,.28,C.Light);
    const float Warm=1-Coast::Ease(.07,.65,FMath::Abs(C.Light));
    const float Cloud=C.Storm;
    const FLinearColor Fire(1,.46,.18),Clear(1,.91,.77),Blue(.34,.51,.95);
    const FLinearColor Tint=FMath::Lerp(Blue,FMath::Lerp(Clear,Fire,Warm),Day);
    const FRotator Angle(-FMath::Max(4.,FMath::Abs(C.Light)*52),-123+(C.Hour-8)*12,0);
    Sun->SetActorRotation(Angle);
    Sun->GetLightComponent()->SetLightColor(Tint);
    Sun->GetLightComponent()->SetIntensity((.42f+Day*5.9f)*(1-.76f*Cloud));
    Sky->GetLightComponent()->SetIntensity(.42f+Day*.93f);
    Sky->GetLightComponent()->SetLightColor(FMath::Lerp(Blue,FLinearColor::White,Day));
    const FLinearColor Haze=FMath::Lerp(FLinearColor(.019,.036,.091),FLinearColor(.45,.66,.78),Day)*(.95-.42*Cloud);
    Fog->GetComponent()->SetFogDensity(.011+.034*Cloud+.063*C.Mist);
    Fog->GetComponent()->SetFogInscatteringColor(Haze);
    if(Dome){
        Dome->SetVectorParameterValue(TEXT("Horizon color"),Haze);
        Dome->SetVectorParameterValue(TEXT("Zenith Color"),FMath::Lerp(FLinearColor(.003,.008,.028),FLinearColor(.027,.17,.43),Day));
        Dome->SetVectorParameterValue(TEXT("Cloud color"),Haze*1.4f);
        Dome->SetScalarParameterValue(TEXT("Cloud opacity"),.34f+Cloud*1.5f);
        Dome->SetScalarParameterValue(TEXT("Cloud speed"),.38f+Cloud*2.1f);
        Dome->SetScalarParameterValue(TEXT("Stars brightness"),(1-Day)*(1-Cloud)*2.3f);
        Dome->SetScalarParameterValue(TEXT("Sun brightness"),Day*(1-Cloud)*4);
        Dome->SetVectorParameterValue(TEXT("Light direction"),FLinearColor(-Angle.Vector()));
    }
    for(auto Lamp:Lanterns) Lamp->SetIntensity(35+5600*(1-Day+Cloud*.26f));
}

// Camera-local rain never spawns replicated actors or consumes server ticks.
void ATideState::ShowRain()
{
    const float Seconds=GetServerWorldTimeSeconds();
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!Rain || !PC || !PC->PlayerCameraManager) return;
    const auto Storm=Coast::Climate(ClockOrigin+Seconds).Storm;
    Rain->SetVisibility(Storm>.28);
    if(Storm<=.28) return;
    const FVector Origin=PC->PlayerCameraManager->GetCameraLocation();
    TArray<FTransform> Drops;
    Drops.Reserve(350);
    FRandomStream Seed(5901);
    for(int I=0;I<350;I++){
        float Z=FMath::Fmod(Seconds*1120+Seed.FRand()*1300,1300.f);
        FVector Offset(Seed.FRandRange(-900,900)+.18*Z,Seed.FRandRange(-900,900),840-Z);
        const double Radius=.0048*Storm;
        Drops.Emplace(FRotator(10,0,0),Origin+Offset,FVector(Radius,Radius,.21*Storm));
    }
    if(!Rain->GetInstanceCount()) Rain->AddInstances(Drops,false,true);
    else Rain->BatchUpdateInstancesTransforms(0,Drops,true,true,true);
}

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
        GetWorld()->SpawnActor<AQuayCrate>(FVector(920+I*512,I%4<2?296:-282,90),FRotator(0,17*I,0));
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
            TArray<FString> Parts;
            int N=Saved.ParseIntoArrayWS(Parts);
            const bool Legacy=N==3 && Parts[0]==TEXT("Bellwater1");
            auto Digit=[&](int I){return Parts[I].Len()==1 && Parts[I].IsNumeric()?FCString::Atoi(*Parts[I]):-1;};
            if((Legacy || (N==4 && Parts[0]==TEXT("Bellwater2"))) &&
               Tide::ValidHistory(Digit(1),Digit(2),Legacy?0:Digit(3))){
                Shards=Digit(1); Verdict=Digit(2); Names=Legacy?0:Digit(3);
                UE_LOG(LogTemp,Display,TEXT("Bellwater restored %d %d %d"),Shards,Verdict,Names);
            }
            else { bSaveFailure=true; UE_LOG(LogTemp,Error,TEXT("Invalid Bellwater save. Preserving file.")); }
        }
    }
    if(HasAuthority()){
        // A shard day lasts 48 minutes. Keep phase across restarts and replicate only the epoch.
        ClockOrigin=double(FDateTime::UtcNow().ToUnixTimestamp()%2880)-GetServerWorldTimeSeconds();
#if !UE_BUILD_SHIPPING
        float Hour;
        if(FParse::Value(FCommandLine::Get(),TEXT("BellHour="),Hour))
            ClockOrigin=FMath::Fmod(Hour+16.f,24.f)*120.;
#endif
    }
    Village(GetWorld());
    if(GetNetMode()!=NM_DedicatedServer){
        auto* W=GetWorld();
        Sun=W->SpawnActor<ADirectionalLight>();
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Fog=W->SpawnActor<AExponentialHeightFog>();
        Fog->GetComponent()->SetMobility(EComponentMobility::Movable);
        Fog->GetComponent()->SetVolumetricFog(true);
        if(auto* Type=LoadClass<AActor>(nullptr,TEXT("/Engine/EngineSky/BP_Sky_Sphere.BP_Sky_Sphere_C")))
            if(auto* Sphere=W->SpawnActor<AActor>(Type,FVector::ZeroVector,FRotator::ZeroRotator))
                if(auto* Mesh=Sphere->FindComponentByClass<UStaticMeshComponent>())
                    Dome=Mesh->CreateDynamicMaterialInstance(0);
        Sky=W->SpawnActor<ASkyLight>();
        Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        // GameState is hidden by default. Local light and rain components need a visible owner.
        auto* Atmosphere=W->SpawnActor<AActor>();
        for(int Side:{-1,1})for(int I=Side>0?3:12;I<72;I+=19){
            auto* Lamp=NewObject<UPointLightComponent>(Atmosphere);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetWorldLocation({I*102.-1500,Side*353.,214});
            Lamp->SetLightColor({1,.42,.12});
            Lamp->SetAttenuationRadius(590);
            Lamp->SetCastShadows(false);
            Lamp->RegisterComponent();
            Lanterns.Add(Lamp);
        }
        Rain=NewObject<UInstancedStaticMeshComponent>(Atmosphere);
        Rain->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
        Rain->SetCastShadow(false);
        Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Rain->SetCanEverAffectNavigation(false);
        Rain->RegisterComponent();
        FTimerHandle Drizzle;
        W->GetTimerManager().SetTimer(Drizzle,this,&ATideState::ShowRain,1.f/30,true);
        UpdateSky();
        Sky->GetLightComponent()->RecaptureSky();
        FTimerHandle Handle;
        W->GetTimerManager().SetTimer(Handle,this,&ATideState::UpdateSky,.5f,true);
    }
    auto Group = [this](FName Name) {
        FActorSpawnParameters Params;
        Params.Name=Name;
        auto *A = GetWorld()->SpawnActor<AActor>(Params);
        A->SetNetAddressable();
        auto *B = NewObject<USceneComponent>(A);
        A->SetRootComponent(B);
        B->SetMobility(EComponentMobility::Static);
        B->RegisterComponent();
        return A;
    };
    Causeway = Group(TEXT("BellwaterCauseway"));
    Flood = Group(TEXT("BellwaterFlood"));
    for (int I = 0; I < 14; ++I)
    {
        auto* Paver=Shape(Causeway, TEXT("Cube"), {6100. + I * 200, 0, -35}, {201, 380, 70}, Foam, true);
        if(GetNetMode()!=NM_DedicatedServer) Paver->SetMaterial(0,Finish(TEXT("Block")));
        Shape(Causeway, TEXT("Cylinder"), {6100. + I * 200, 0, 1}, {36. + I * 3, 36. + I * 3, 3}, Gold);
    }
    if(GetNetMode()!=NM_DedicatedServer){
        auto* Surface=Shape(Flood,TEXT("Plane"),{1800,0,34},{7800,5950,1},Teal);
        Surface->SetMaterial(0,Finish(TEXT("Inundation")));
        Surface->SetCastShadow(false);
    }
    auto *Ruins = Group(TEXT("BellwaterRuins"));
    auto* Wharf=Shape(Ruins, TEXT("Cylinder"), {9500, 0, -120}, {1750, 1750, 240}, Ink, true);
    if(GetNetMode()!=NM_DedicatedServer) Wharf->SetMaterial(0,Finish(TEXT("Wall")));
    for (int I : {-1, 1})
    {
        auto* Post=Shape(Ruins, TEXT("Cube"), {9500, I * 305., 270}, {115, 115, 540}, Foam, true);
        if(GetNetMode()!=NM_DedicatedServer) Post->SetMaterial(0,Finish(TEXT("Pier")));
        Shape(Ruins, TEXT("Cylinder"), {9500, I * 305., 565}, {165, 165, 70}, Gold);
    }
    auto* Header=Shape(Ruins,TEXT("Cube"),{9500,0,645},{125,780,100},Foam,true);
    if(GetNetMode()!=NM_DedicatedServer) Header->SetMaterial(0,Finish(TEXT("Timber")));
    Memorial=Group(TEXT("BellwaterMemorial"));
    if(GetNetMode()!=NM_DedicatedServer){
        // The owner of the well and the last ferryman occupy opposite shores.
        for(int I=0;I<2;I++){
            auto* Keeper=NewObject<USkeletalMeshComponent>(Ruins);
            Keeper->SetupAttachment(Ruins->GetRootComponent());
            Keeper->SetRelativeLocationAndRotation(I?FVector(9260,-224,0):FVector(1770,-360,0),FRotator(0,I?45:0,0));
            Keeper->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Keeper->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,I?
                TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"):TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")));
            Keeper->RegisterComponent();
            Keeper->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")),true);
            for(int J=0;J<Keeper->GetNumMaterials();J++)
                if(auto* M=Keeper->CreateDynamicMaterialInstance(J))
                    M->SetVectorParameterValue(TEXT("Paint Tint"),J?Gold:I?Ink:Clay);
        }
        for(int I=0;I<15;I++){
            const double Phase=2*PI*I/15.;
            auto* Light=Ornament(Memorial,TEXT("Echo"),{4000+264*FMath::Cos(Phase),264*FMath::Sin(Phase),392+38*FMath::Sin(Phase*3)});
            Light->SetRelativeScale3D(FVector(.39));
        }
    }
    OnTide();
}
FVector ATideState::Witness() const
{
    if(Names) return {4000,0,96};
    return Verdict==1?FVector(1770,-360,96):FVector(9260,-224,96);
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
    if (!FFileHelper::SaveStringToFile(FString::Printf(TEXT("Bellwater2 %d %d %d"),Shards,Verdict,Names),*Temp)
        || !IFileManager::Get().Move(*Path,*Temp,true))
    {
        bSaveFailure=true;
        UE_LOG(LogTemp,Error,TEXT("Could not save Bellwater."));
    }
    else UE_LOG(LogTemp,Display,TEXT("Bellwater saved %d %d %d"),Shards,Verdict,Names);
}
void ATideState::OnTide()
{
    if (!Causeway || !Flood)
        return;
    Causeway->SetActorHiddenInGame(Verdict == 1);
    Causeway->SetActorEnableCollision(Verdict != 1);
    Flood->SetActorHiddenInGame(Verdict != 2);
    if(Memorial) Memorial->SetActorHiddenInGame(Names!=2);
}
void ATideState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATideState, ClockOrigin);
    DOREPLIFETIME(ATideState, Verdict);
    DOREPLIFETIME(ATideState, Shards);
    DOREPLIFETIME(ATideState, Names);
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
    Impact=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/Variant_Combat/VFX/NS_Damage"));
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
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("BellSurvey"))){
        auto* State=GetWorld()->GetGameState<ATideState>();
        const double Now=GetWorld()->GetTimeSeconds();
        if(!State || Now<NextTest) return;
        if(SurveyStep>=10){ PC->ConsoleCommand(TEXT("quit")); return; }
        if(SurveyStep%2==0){
            const int N=SurveyStep/2;
            const double Hours[]={8,23,11,9,8};
            const double X[]={0,0,0,-1160,89},Y[]={0,0,0,Coast::Ridge(-1160),0};
            State->ClockOrigin=FMath::Fmod(Hours[N]+16.,24.)*120.-Now;
            State->UpdateSky();
            const double Z=N==3?Coast::Height(X[N],Y[N])*100:0;
            SetActorLocation({100*X[N],100*Y[N],Z+160},false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation(FRotator(-9,N==3?-24:0,0));
            NextTest=Now+(N==0?24.f:7.f);
        }else{
            UE_LOG(LogTemp,Display,TEXT("Survey %d at %s"),SurveyStep/2,*GetActorLocation().ToString());
            FScreenshotRequest::RequestScreenshot(true);
            NextTest=Now+1.5;
        }
        ++SurveyStep;
        return;
    }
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
            if(Shared->Names<2 && FParse::Param(FCommandLine::Get(),TEXT("BellJourney"))){
                const FVector Aim=Shared->Witness()-GetActorLocation();
                if(T>=NextLog){
                    NextLog=T+3;
                    UE_LOG(LogTemp,Display,TEXT("Journey step %d at %s"),Shared->Names,*GetActorLocation().ToString());
                }
                if(Aim.Size()<=290){Invoke(6,nullptr);NextTest=T+.35f;}
                else AddMovementInput(FVector(Aim.X,FMath::Abs(Aim.X)>380?-GetActorLocation().Y:Aim.Y,0).GetSafeNormal(),1);
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("Bellwater client observed verdict %d names %d"),Shared->Verdict,Shared->Names);
            NextTest=T+60; return;
        }
        if(School!=Tide::Rift){ Invoke(13,nullptr); NextTest=T+.4f; return; }
        if(Shared->Shards>=3){
            if(GetActorLocation().X<3750) AddMovementInput(FVector::ForwardVector,1);
            else {Invoke(FParse::Param(FCommandLine::Get(),TEXT("BellRing"))?4:5,nullptr);NextTest=T+.3f;}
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
    if (Tap(EKeys::E)) Invoke(6,nullptr);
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
    if(Slot==6){
        if(Tide::ReadName(GS->Verdict,GS->Names,FVector::Dist(GetActorLocation(),GS->Witness()))){
            ++GS->Names;
            GS->OnTide();
            GS->Persist();
            GS->ForceNetUpdate();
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
    if(!Tide::Friendly(School,Slot) && Impact)
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),Impact,Unit->GetActorLocation());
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
    static const TCHAR* Symbols[]={
        TEXT("rune_sword"),TEXT("ice_spear"),TEXT("anvil_impact"),TEXT("double_shot"),
        TEXT("apple_seeds"),TEXT("lightning_branches"),TEXT("heavy_rain"),TEXT("vine_whip"),
        TEXT("sewing_needle"),TEXT("magic_swirl"),TEXT("heart_bottle"),TEXT("hood"),
        TEXT("target_shot"),TEXT("implosion"),TEXT("marrow_drain"),TEXT("sunrise"),
        TEXT("crossed_swords"),TEXT("lightning_tree"),TEXT("lotus_flower"),TEXT("vortex"),TEXT("crystal_growth"),TEXT("compass")
    };
    if(Runes.IsEmpty()){
        for(auto* Id:Symbols)
            Runes.Add(LoadObject<UTexture2D>(nullptr,*(FString(TEXT("/Game/Bellwater/Runes/"))+Id)));
    }
    const FLinearColor Back(.004,.009,.022,.9), Rim(.53,.32,.12), TextGold(.96,.69,.33), TextIvory(.99,.91,.75);
    const FLinearColor Hue[]={{1,.52,.1},{.26,.76,1},{.31,.99,.69},{.82,.45,1}};
    auto LabelText=[&](const FString& Text,FLinearColor Color,float X,float Y){
        DrawText(Text,Color,X,Y,Face);
    };
    auto Center=[&](const FString& Text,FLinearColor Color,float X,float Y){
        float Width,Height;
        GetTextSize(Text,Width,Height,Face);
        LabelText(Text,Color,X-Width*.5f,Y);
    };
    auto Glyph=[&](int I,float X,float Y,float Size,FLinearColor Tint){
        if(Runes.IsValidIndex(I) && Runes[I])
            DrawTexture(Runes[I],X,Y,Size,Size,0,0,1,1,Tint);
    };
    auto Jewel=[&](float X,float Y,float R,FLinearColor Tint){
        DrawLine(X-R,Y,X,Y-R,Tint,1.5);
        DrawLine(X,Y-R,X+R,Y,Tint,1.5);
        DrawLine(X+R,Y,X,Y+R,Tint,1.5);
        DrawLine(X,Y+R,X-R,Y,Tint,1.5);
    };
    auto Panel=[&](float X,float Y,float L,float D){
        DrawRect(Back,X,Y,L,D);
        DrawRect(Rim,X,Y,L,1);
        DrawRect(Rim,X,Y+D-1,L,1);
        for(float Edge:{X,X+L-1}){
            DrawRect(Rim,Edge,Y,1,D);
            for(float V:{Y,Y+D-1})Jewel(Edge,V,2,TextGold);
        }
    };
    if(GS->bSaveFailure) Center(TEXT("World progress could not be saved"),Coral,W/2,91);
    auto Frame = [&](ATidekeeper *U, float X, float Y, const FString &Label) {
        Panel(X,Y,241,57);
        const auto Tint=U->bWisp?Coral:TextGold;
        Jewel(X+29,Y+28,25,Rim);
        Glyph(U->bWisp?20:16+U->School,X+15,Y+14,28,Tint);
        LabelText(Label,TextIvory,X+61,Y+6);
        Center(FString::FromInt(U->Health),Tint,X+218,Y+6);
        DrawRect({.055,.06,.09},X+61,Y+27,166,10);
        DrawRect(U->bWisp?Coral:Teal,X+61,Y+27,166.f*U->Health/(U->bWisp?75:100),10);
        DrawRect({1,1,1,.24},X+61,Y+27,166.f*U->Health/(U->bWisp?75:100),2);
        if(!U->bWisp) DrawRect({.126,.347,.91},X+61,Y+41,1.66f*U->Energy,5);
    };
    Frame(P,24,23,FString(UTF8_TO_TCHAR(Tide::Titles[P->School])));
    if (IsValid(P->FocusUnit.Get()))
    {
        auto *U = P->FocusUnit.Get();
        Frame(U, W/2-120, 23, U->bWisp ? TEXT("Salt echo") : TEXT("Companion"));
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
            Frame(*It, 24, 90 + 65 * Row++, FString(UTF8_TO_TCHAR(Tide::Titles[It->School])));
    float Now = GS->GetServerWorldTimeSeconds();
    for (int I = 0; I < 4; ++I)
    {
        const auto &S = Tide::Book[P->School][I];
        const float X=W/2-156+I*78,Y=H-109;
        const float Left=FMath::Max(P->Timers[I],P->LockUntil)-Now;
        const bool Ready=Left<=0 && P->Energy>=S.Cost;
        const FLinearColor Tint=Ready?Hue[I]:FLinearColor(.28,.27,.3);
        Panel(X+3,Y,72,87);
        DrawRect(Tint*.16f+FLinearColor(0,0,0,.84),X+7,Y+4,64,53);
        Glyph(P->School*4+I,X+18,Y+8,43,Tint);
        DrawRect(Rim,X+5,Y+56,68,1);
        if(Left>0){
            DrawRect(Back,X+12,Y+20,54,19);
            Center(FString::Printf(TEXT("%.1fs"),Left),TextIvory,X+39,Y+21);
        }
        DrawRect(Back,X+5,Y+3,15,17);
        LabelText(FString::FromInt(I+1),TextGold,X+8,Y+2);
        if(S.Cost) LabelText(FString::FromInt(S.Cost),P->Energy<S.Cost?Coral:TextIvory,X+54,Y+38);
        Center(FString(UTF8_TO_TCHAR(S.Name)),TextIvory,X+39,Y+62);
    }
    const TCHAR *States[] = {TEXT("Stone"), TEXT("Rain"), TEXT("Storm")};
    const TCHAR *Meter[] = {TEXT("Edge"), TEXT("Weather"), TEXT("Thread"), TEXT("Pins")};
    FString Status = P->School == Tide::Grove ? FString(States[P->Charge % 3])
                                              : FString::Printf(TEXT("%s   %d"), Meter[P->School], P->Charge);
    Panel(W/2-58,H-140,116,25);
    Center(Status,TextGold,W/2,H-136);
    if (!P->FocusUnit && FVector::Dist(P->GetActorLocation(), FVector(0, 0, 100)) < 700)
    {
        Panel(24,H-109,180,87);
        LabelText(TEXT("Tab   Target       F   Ally"),TextIvory,32,H-99);
        LabelText(TEXT("5   Blades       6   Grove"),TextGold,32,H-74);
        LabelText(TEXT("7   Mist           8   Void"),TextGold,32,H-50);
    }
    const FVector Here=P->GetActorLocation();
    float X = Here.X;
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
    if(GS->Verdict){
        bool Dry=GS->Verdict==1;
        float Distance=FVector::Dist(Here,GS->Witness());
        if(GS->Names==0){
            Goal=Dry?TEXT("Find Ista at the well"):TEXT("Find Oran on the First Quay");
            Clue=Dry?TEXT("The road sank. A woman is lowering an empty cradle into the well."):
                TEXT("Fourteen stones. A ferryman waits for one last passenger.");
            if(Distance<=320){
                Goal=Dry?TEXT("E   Listen to Ista"):TEXT("E   Listen to Oran");
                Clue=Dry?TEXT("Ista   /   I hear my daughter singing in the bucket. They took her name for the bell."):
                    TEXT("Oran   /   My last fare paid with a name. I never told her what the crossing cost.");
            }
        }else if(GS->Names==1){
            Goal=Distance<=320?TEXT("E   Speak the fifteenth name"):TEXT("Carry the name to the bell");
            Clue=Dry?TEXT("Ista   /   Nera. Say it where they cast the bronze. Let the town remember her."):
                TEXT("Oran   /   Nera. Speak it under the bell. The tide takes a little less each time.");
        }else{
            Goal=TEXT("The Fifteenth Name");
            Clue=Dry?TEXT("The well falls silent. All fifteen voices answer from the bell."):
                TEXT("A fifteenth light burns above the water. The ferryman can go home.");
        }
        if(GS->Names<2 && Distance>320)
            Goal+=FString::Printf(TEXT("   %.0f m"),Distance/100);
    }
    if(X< -1800 || FMath::Abs(Here.Y)>2800){
        const FVector2D Landmarks[]={{-1160,Coast::Ridge(-1160)},{Coast::Strand(1160),1160},{-1160,Coast::Fork(-1160)}};
        const TCHAR* Signs[]={TEXT("High Watch"),TEXT("Brinefold"),TEXT("Widow's Fold")};
        const TCHAR* Carvings[]={
            TEXT("High Watch   /   Each winter the tide mark climbs another step. The stairs end here."),
            TEXT("Brinefold   /   A net of wedding bands hangs drying beside the empty slips."),
            TEXT("Widow's Fold   /   Fourteen beds, all made. A fifteenth blanket is folded by the door.")};
        const FVector2D Feet(Here.X/100,Here.Y/100);
        int Nearest=0;
        for(int I=1;I<3;I++)
            if((Feet-Landmarks[I]).SizeSquared()<(Feet-Landmarks[Nearest]).SizeSquared()) Nearest=I;
        const FVector2D Delta=Landmarks[Nearest]-Feet;
        if(!P->FocusUnit){
            float Bearing=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X))-P->GetActorRotation().Yaw;
            const TCHAR* Turn=FMath::Abs(FRotator::NormalizeAxis(Bearing))<20 ? TEXT("Ahead") :
                FRotator::NormalizeAxis(Bearing)>0 ? TEXT("Right") : TEXT("Left");
            Panel(W/2-113,26,226,30);
            const FString Guide=Delta.Size()<12 ? FString(Signs[Nearest]) :
                FString::Printf(TEXT("%s    %s    %.0f m"),Turn,Signs[Nearest],Delta.Size());
            Center(Guide,TextGold,W/2,33);
        }
        Place=X< -65000?TEXT("THE HIGH ROAD"):Here.Y>65000?TEXT("BRINEFOLD"):TEXT("WINDWARD");
        Clue=Delta.Size()<43?Carvings[Nearest]:X< -65000?TEXT("Even here, far above the tide, the lintels carry a line of salt."):
            TEXT("The old road forks. The high trail and the salt road meet again at the watchtower.");
    }
    if(P->FocusUnit && P->FocusUnit->bWisp){
        const float Range=P->GetDistanceTo(P->FocusUnit.Get());
        Clue=FString::Printf(TEXT("Salt echo    %.1f m    /    Primary range    %d m"),Range/100.f,Tide::Book[P->School][0].Range/100);
    }
    Panel(W-332,23,308,57);
    Glyph(21,W-321,35,33,TextGold);
    const auto SkyNow=Coast::Climate(GS->ClockOrigin+Now);
    const int Minute=int(SkyNow.Hour*60);
    const TCHAR* Weather=SkyNow.Storm>.45?TEXT("Squall"):SkyNow.Mist>.52?TEXT("Sea mist"):TEXT("Clear");
    LabelText(Place,TextGold,W-276,31);
    LabelText(FString::Printf(TEXT("%02d:%02d   %s"),Minute/60,Minute%60,Weather),TextIvory,W-148,31);
    LabelText(Goal,TextIvory,W-276,52);
    if(!P->Health) Clue=TEXT("The tide carries you home...");
    if(!P->Health || P->FocusUnit || X>700 || Here.Size2D()>2200 || GS->Verdict){
        float TW,TH;
        GetTextSize(Clue,TW,TH,Face);
        DrawRect(Back,(W-TW)/2-12,H-180,TW+24,TH+12);
        Center(Clue,TextIvory,W/2,H-174);
    }
}

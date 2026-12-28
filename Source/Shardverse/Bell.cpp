#include "Bell.h"
#include "HAL/PlatformFileManager.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif
#include "WatchSchedule.h"
#include "WestGate.h"
#if !UE_BUILD_SHIPPING
#include "AudioMixerBlueprintLibrary.h"
#endif
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Region.h"
#include "SoilTile.h"
#include "Habitat.h"
#include "RoadDirections.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#include "Misc/App.h"
#include "Components/DirectionalLightComponent.h"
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
#include "Animation/AnimMontage.h"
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
#include "Engine/TextureCube.h"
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
#include "PlayerAppearance.inl"
#include "WalkReview.inl"
#include "Homeward.inl"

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
#include "NetMending.inl"
#include "CourtWalk.inl"
#include "Understory.inl"
#include "LanternRoad.inl"
void Village(UWorld *W,ATideState* State)
{
    FActorSpawnParameters Params;
    Params.Name=TEXT("BellwaterTerrain");
    auto *Land = W->SpawnActor<AActor>(Params);
    Land->SetNetAddressable();
    auto *Base = NewObject<USceneComponent>(Land);
    Land->SetRootComponent(Base);
    Base->SetMobility(EComponentMobility::Static);
    Base->RegisterComponent();
    auto Box = [&](FVector P, FVector S, FLinearColor C, bool Hit = true) { auto* Part=Shape(Land, TEXT("Cube"), P, S, C, Hit);
        if(W->GetNetMode()!=NM_DedicatedServer && S.Y<10000)
            Part->SetMaterial(0,S.X==7100?State->WetLane.Get():Finish(S.X==8000?TEXT("Meadow"):S.Z==1100?TEXT("Pier"):C==Foam?TEXT("Block"):TEXT("Timber"))); };
    const bool Economy=FPlatformMisc::GetEnvironmentVariable(TEXT("SHARD_QUALITY"))==TEXT("economy");
    const TCHAR* GroundFinish=Economy?TEXT("ReachEconomy"):TEXT("Reach");
    if(W->GetNetMode()!=NM_DedicatedServer){
        State->Soil=UMaterialInstanceDynamic::Create(Finish(GroundFinish),Land);
        State->WetLane=UMaterialInstanceDynamic::Create(Finish(TEXT("Lane")),Land);
        UE_LOG(LogTemp,Display,TEXT("Bellwater terrain %s"),GroundFinish);
    }
    for(const TCHAR* Name:{TEXT("Headland"),TEXT("Reach")}){
        const FString Path=FString::Printf(TEXT("/Game/Bellwater/%s/StaticMeshes/%s"),Name,Name);
        auto* Terrain=NewObject<UStaticMeshComponent>(Land,FName(Name));
        Terrain->SetNetAddressable();
        Terrain->SetupAttachment(Base);
        Terrain->SetMobility(EComponentMobility::Static);
        auto* Surface=LoadObject<UStaticMesh>(nullptr,*Path);
#if WITH_EDITOR
        // Registration must see the final body setup even on a cold headless host.
        if(Surface && Surface->IsCompiling())
            FStaticMeshCompilingManager::Get().FinishCompilation({Surface});
#endif
        Terrain->SetStaticMesh(Surface);
        if(W->GetNetMode()!=NM_DedicatedServer)
            Terrain->SetMaterial(0,State->Soil.Get());
        Terrain->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Terrain->SetCollisionProfileName(TEXT("BlockAll"));
        Terrain->RegisterComponent();
    }
    DressCoast(Land,State);
    if(W->GetNetMode()!=NM_DedicatedServer) Understory::Start(Land,Economy);
    Market(Land);
    for(double S:{-1.,1.})
        for(int K=0;K<5;K++)
            Shape(Land,TEXT("Cylinder"),{-740.+1520*K,S*635,166},{56,56,380},Clay,true)->SetVisibility(false);
    if(W->GetNetMode()!=NM_DedicatedServer)
    {
        // One continuous wind field beyond the inlet. Let the shared fog hide
        // the outer edge. Offshore rocks never participate in movement or saves.
        auto* Ocean=Shape(Land,TEXT("Plane"),{0,0,-215},{4800000,4800000,1},{.015,.115,.153});
        auto* Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Bellwater/Sound/M_Sound"));
        if(Water) Ocean->SetMaterial(0,Water);
        Ocean->SetCastShadow(false);
        auto* Islands=NewObject<UStaticMeshComponent>(Land);
        Islands->SetupAttachment(Base);
        Islands->SetMobility(EComponentMobility::Static);
        Islands->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Bellwater/Sound/Skerries/StaticMeshes/Skerries")));
        Islands->SetCanEverAffectNavigation(false);
        Islands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Islands->SetCastShadow(false);
        Islands->SetAffectDistanceFieldLighting(false);
        Islands->RegisterComponent();
        auto* Rock=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Bellwater/Sound/M_Skerries"));
        if(Water && Ocean->IsRegistered() && Ocean->GetMaterial(0)==Water && Islands->IsRegistered() &&
           Islands->GetStaticMesh() && Rock && Islands->GetMaterial(0)==Rock){
            UE_LOG(LogTemp,Display,TEXT("Outer sound and skerries visible to client"));
        }else{
            UE_LOG(LogTemp,Error,TEXT("Missing outer sound material or mesh"));
        }
    }
    // A fixed landing spans the slope to the first disappearing stone.
    Box({2000, 0, 1}, {7100, 620, 2}, {.62, .48, .31}, true);
    // The old salt road leaves town across the cut where the two terrain
    // meshes meet. A continuous stone apron gives the road real collision.
    auto Apron=[&](FVector P,FVector S){
        auto* Slab=Shape(Land,TEXT("Cube"),P,S,Foam,true);
        if(W->GetNetMode()!=NM_DedicatedServer) Slab->SetMaterial(0,State->Soil.Get());
    };
    for(double X:Gate::Rows) for(double Side:{-1.,1.})
        Shape(Land,TEXT("Cylinder"),{X,Side*Gate::Span,220},{30,30,573},Clay,true)->SetVisibility(false);
    Apron({-2480,0,-51},{1870,515,106});
    Apron({-3150,1770,-54},{515,3050,110});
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

#include "Watch.inl"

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
    // Small angular changes invalidate the directional shadow cache.
    if(!Sun->GetActorRotation().Equals(Angle,.32)) Sun->SetActorRotation(Angle);
    Sun->GetLightComponent()->SetLightColor(FMath::Lerp(Tint,FLinearColor(.55,.68,.82),Cloud));
    Sun->GetLightComponent()->SetIntensity((.42f+Day*5.9f)*(1-.93f*Cloud));
    Sky->GetLightComponent()->SetIntensity((.64f+Day*3.1f)*(1-.47f*Cloud));
    Sky->GetLightComponent()->SetLightColor(FMath::Lerp(Blue,FMath::Lerp(FLinearColor::White,FLinearColor(.54,.71,.86),Cloud),Day));
    const FLinearColor Haze=FMath::Lerp(FLinearColor(.019,.036,.091),FLinearColor(.45,.66,.78),Day)*(.95-.67*Cloud);
    // Keep squalls visible above the coast as the road climbs past 250 m.
    Fog->GetComponent()->SetFogHeightFalloff(.032f-.022f*Cloud);
    Fog->GetComponent()->SetFogDensity(.014+.124*Cloud+.063*C.Mist);
    const float Wet=Coast::Ease(.07,.91,Cloud);
    if(Soil) Soil->SetScalarParameterValue(TEXT("RainWetness"),Wet);
    if(WetLane) WetLane->SetScalarParameterValue(TEXT("RainWetness"),Wet);
    if(Squall && Rain){
        const float Strength=Coast::Ease(.18,.94,Cloud);
        Squall->SetScalarParameterValue(TEXT("Downpour"),Strength*(.19f+.24f*Day));
        if(Rain->IsVisible()!=(Strength>0)) Rain->SetVisibility(Strength>0);
    }
    Fog->GetComponent()->SetFogInscatteringColor(Haze);
    if(Dome){
        Dome->SetVectorParameterValue(TEXT("Horizon color"),Haze);
        Dome->SetVectorParameterValue(TEXT("Zenith Color"),FMath::Lerp(FLinearColor(.003,.008,.028),FMath::Lerp(FLinearColor(.027,.17,.43),FLinearColor(.021,.044,.062),Cloud),Day));
        Dome->SetVectorParameterValue(TEXT("Cloud color"),Haze*(1.4f-.89f*Cloud));
        Dome->SetScalarParameterValue(TEXT("Cloud opacity"),.34f+Cloud*1.5f);
        Dome->SetScalarParameterValue(TEXT("Cloud speed"),.38f+Cloud*2.1f);
        Dome->SetScalarParameterValue(TEXT("Stars brightness"),(1-Day)*(1-Cloud)*2.3f);
        Dome->SetScalarParameterValue(TEXT("Sun brightness"),Day*(1-Cloud)*4);
        Dome->SetVectorParameterValue(TEXT("Light direction"),FLinearColor(-Angle.Vector()));
    }
    for(auto Lamp:Lanterns) Lamp->SetIntensity(35+5600*(1-Day+Cloud*.41f));
}

// Camera-local rain never spawns replicated actors or consumes server ticks.
void ATideState::ShowRain()
{
    if(!Rain || !Rain->IsVisible()) return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || !PC->PlayerCameraManager) return;
    const FVector Origin=PC->PlayerCameraManager->GetCameraLocation();
    // Recenter only at cell steps. Cancel each step in the vertex shader.
    const FVector Anchor=Origin.GridSnap(150.);
    if(!Rain->GetComponentLocation().Equals(Anchor,.5)){
        Squall->SetVectorParameterValue(TEXT("CellPhase"),FLinearColor(
            FMath::Fmod(Anchor.X/2400.,1.), FMath::Fmod(Anchor.Y/2400.,1.),
            FMath::Fmod(Anchor.Z/1440.,1.),1.));
        Rain->SetWorldLocation(Anchor,false,nullptr,ETeleportType::TeleportPhysics);
    }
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
    // Keep Chaos on the same collision cube on every peer. One authored mesh
    // replaces the 16 separate planks and braces on equipped clients.
    const int Variant=1+FMath::Abs(FMath::RoundToInt((GetActorLocation().X-920)/512))%3;
    const FString Crate=FString::Printf(TEXT("/Game/StylizedProvencal/Meshes/SM_Crate_0%d"),Variant);
    if(FPackageName::DoesPackageExist(Crate)){
        auto* Model=LoadObject<UStaticMesh>(nullptr,*Crate);
        if(Model && Model->GetBounds().BoxExtent.GetMin()>.1){
            const auto Bounds=Model->GetBounds();
            const FVector Scale=FVector(50)/Bounds.BoxExtent;
            auto* Shell=NewObject<UStaticMeshComponent>(this);
            Shell->SetupAttachment(Body);
            Shell->SetStaticMesh(Model);
            Shell->SetRelativeScale3D(Scale);
            Shell->SetRelativeLocation(-Bounds.Origin*Scale);
            Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Shell->SetCanEverAffectNavigation(false);
            Shell->RegisterComponent();
            Body->SetVisibility(false,false);
            Body->SetCastShadow(false);
            return;
        }
    }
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
#if !UE_BUILD_SHIPPING
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("BellRoadSurvey")) &&
       FParse::Param(FCommandLine::Get(),TEXT("BellWatchReview"))) return;
#endif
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
static bool TransientReview(const ATideState* State)
{
    return State->GetNetMode()==NM_Standalone &&
        (FParse::Param(FCommandLine::Get(),TEXT("BellBudget")) ||
         FParse::Param(FCommandLine::Get(),TEXT("BellRoadSurvey")));
}
void ATideState::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
    {
        FString Saved;
        if (!TransientReview(this) && IFileManager::Get().FileExists(*SavePath()))
        {
            if(!FFileHelper::LoadFileToString(Saved,*SavePath())) Saved.Reset();
            TArray<FString> Parts;
            int N=Saved.ParseIntoArrayWS(Parts);
            const bool Legacy=N==3 && Parts[0]==TEXT("Bellwater1");
            const bool Second=N==4 && Parts[0]==TEXT("Bellwater2");
            const bool Third=N==5 && Parts[0]==TEXT("Bellwater3");
            const bool Fourth=N==6 && Parts[0]==TEXT("Bellwater4");
            auto Digit=[&](int I){
                if(!Parts.IsValidIndex(I) || Parts[I].Len()!=1) return -1;
                const TCHAR C=Parts[I][0];
                return C>='0' && C<='9' ? int(C-'0') : -1;
            };
            if((Legacy || Second || Third || Fourth) &&
               Tide::ValidHistory(Digit(1),Digit(2),Legacy?0:Digit(3),(Third || Fourth)?Digit(4):0,Fourth?Digit(5):0)){
                Shards=Digit(1); Verdict=Digit(2); Names=Legacy?0:Digit(3);
                Signals=(Third || Fourth)?Digit(4):0;
                MendingStep=Fourth?Digit(5):0;
                UE_LOG(LogTemp,Display,TEXT("Bellwater restored %d %d %d signals %d"),Shards,Verdict,Names,Signals);
            }
            else { bInvalidHistory=bSaveFailure=true; UE_LOG(LogTemp,Error,TEXT("Invalid Bellwater save. Preserving file.")); }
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
    Village(GetWorld(),this);
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
       FParse::Param(FCommandLine::Get(),TEXT("BellCheckRoad"))){
        if(Fold::CheckAccess(GetWorld())) UE_LOG(LogTemp,Display,TEXT("Register approach and counter passed"));
        int Checks=0,Faults=0;
        auto Test=[&](double X,double Y){
            const FVector Floor(X*100,Y*100,SettlementGround(X,Y)*100);
            FHitResult Hit;
            ++Checks;
            if(!GetWorld()->LineTraceSingleByChannel(Hit,Floor+FVector(0,0,190),Floor-FVector(0,0,100),ECC_Visibility)
               || FMath::Abs(Hit.ImpactPoint.Z-Floor.Z)>7 || Hit.ImpactNormal.Z<.72
               || GetWorld()->OverlapBlockingTestByChannel(Floor+FVector(0,0,106),FQuat::Identity,ECC_Pawn,
                                                          FCollisionShape::MakeCapsule(44,90))){
                if(++Faults<=5) UE_LOG(LogTemp,Warning,TEXT("Road obstruction %.1f %.1f at %.1f expected %.1f"),
                                             X,Y,Hit.ImpactPoint.Z,Floor.Z);
            }
        };
        for(double Side:{-1.,0.,1.}){
            for(int X=-54;X>=-1160;--X) Test(X,Coast::Fork(X)+Side);
            for(int Y=1048;Y>=269;--Y) Test(-1160+Side,Y);
            for(int X=-1160;X<=-35;++X) Test(X,Coast::Ridge(X)+Side);
        }
        // Through the Ropewalk and around the junction in both outside lanes.
        for(double Lane:{-1.8,-1.,0.,1.,1.8}){
            for(int X=-35;X<=-10;++X) Test(X,Lane);
            for(int Y=0;Y<=40;++Y) Test(-31.5+Lane,Y);
        }
        const int MainChecks=Checks;
        const int MainFaults=Faults;
        for(double Lane:{-.75,0.,.75})
            for(int X=-48;X>=-127;--X) Test(X,Coast::Orchard::Row+Lane);
        UE_LOG(LogTemp,Display,TEXT("Orchard clearance faults %d of %d"),Faults-MainFaults,Checks-MainChecks);
        const int BeforeHives=Faults, CountBeforeHives=Checks;
        for(double Lane:{-.35,0.,.35})
            for(int J=0;J<=72;++J) Test(-75.9+Lane,1098.+J*.25);
        int Hives=0;
        for(int I=-1;I<=1;++I){
            const auto P=Apiary::Base(I)+FVector(0,0,104);
            FHitResult Wall;
            if(GetWorld()->LineTraceSingleByChannel(Wall,P+FVector(130,0,0),P,ECC_Pawn) &&
               Wall.GetComponent() && Wall.GetComponent()->GetFName()==FName(*FString::Printf(TEXT("Skep_%d"),I+1)) &&
               FMath::Abs(Wall.ImpactPoint.X-P.X-49.)<4.) ++Hives;
        }
        UE_LOG(LogTemp,Display,TEXT("Hive approach faults %d of %d and %d solid hives"),
               Faults-BeforeHives,Checks-CountBeforeHives,Hives);
        const int BeforeFerry=Faults, CountBeforeFerry=Checks;
        for(double Lane:{-1.5,0.,1.5})
            for(int Y=1164;Y<=1206;++Y) Test(Coast::Strand(Y)+Lane,Y);
        for(double Lane:{-.7,0.,.7})
            for(int I=-12;I<=12;++I){
                auto P=Ferry::Point(I*.5,Lane);
                Test(P.X,P.Y);
            }
        UE_LOG(LogTemp,Display,TEXT("Ferry clearance faults %d of %d"),Faults-BeforeFerry,Checks-CountBeforeFerry);
        int RoofHits=0;
        for(double X:{-3.1,-1.1,.3,1.6,3.2})
            for(double Y:{-.47,.47}){
                const FVector Start=Ferry::Point(X,Y)*100.+FVector(0,0,170);
                const FVector AboveRoof=Start+FVector(0,0,700);
                for(bool Up:{true,false}){
                    FHitResult BeamHit;
                    if(GetWorld()->LineTraceSingleByChannel(BeamHit,Up?Start:AboveRoof,Up?AboveRoof:Start,
                            Up?ECC_Camera:ECC_Visibility) && BeamHit.GetComponent() &&
                            BeamHit.GetComponent()->GetFName()==TEXT("LastFerry") &&
                            BeamHit.ImpactPoint.Z>Start.Z+100.) ++RoofHits;
                }
            }
        UE_LOG(LogTemp,Display,TEXT("Ferry roof hits %d of 20"),RoofHits);
        int Edges=0;
        const auto* Arm=GetDefault<USpringArmComponent>();
        for(double Sign:{-1.,1.}){
            for(const auto& Sample:{FVector2D(5.,.09),FVector2D(.4,1.54),FVector2D(5.,1.14),FVector2D(.4,2.38)}){
                const auto Feet=Ferry::Point(Sign*Sample.X,Sign*Sample.Y);
                const auto Start=Feet*100.+FVector(0,0,155);
                FHitResult Hit;
                const bool Blocks=GetWorld()->SweepSingleByChannel(Hit,Start,Start+FVector(0,0,650),
                    FQuat::Identity,Arm->ProbeChannel,FCollisionShape::MakeSphere(Arm->ProbeSize));
                const bool Under=Sample.Y<.2 || (Sample.X<1. && Sample.Y<1.7);
                if(Blocks==Under && (!Blocks || (Hit.GetComponent() &&
                        Hit.GetComponent()->GetFName()==TEXT("LastFerry"))) &&
                        Ferry::Inside(Feet)==Under && !Ferry::Inside(Feet+FVector(0,0,9))) ++Edges;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Ferry spring arm and shelter boundary %d of 8"),Edges);
        const int BeforeCourt=Faults,CountBeforeCourt=Checks;
        for(double Lane:{-.4,0.,.4}){
            namespace Court=Coast::WatchCourt;
            const FVector& Gate=Outposts[0];
            for(double X=Court::West;X<=Court::East;X+=.25) Test(Gate.X+X,Gate.Y+Court::Walk+Lane);
            for(double Y=Court::Vigil;Y<=Court::Walk;Y+=.25) Test(Gate.X+Court::West+Lane,Gate.Y+Y);
            for(double Y=Court::Walk;Y<=0.;Y+=.25) Test(Gate.X+Court::Approach(Y/Court::Walk)+Lane,Gate.Y+Y);
        }
        UE_LOG(LogTemp,Display,TEXT("Watch court faults %d of %d"),Faults-BeforeCourt,Checks-CountBeforeCourt);
        const int BeforeYard=Faults;
        const int CountBeforeYard=Checks;
        for(double Lane:{-1.5,0.,1.5})
            for(int Y=1120;Y<=1156;++Y) Test(Coast::Strand(Y)+Lane,Y);
        UE_LOG(LogTemp,Display,TEXT("Brinefold clearance faults %d of %d"),Faults-BeforeYard,Checks-CountBeforeYard);
        UE_LOG(LogTemp,Display,TEXT("Road clearance faults %d of %d"),MainFaults,MainChecks);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("BellWalk"))){
        for(int Y=0;Y<=1160;Y+=2){
            const double X=Y<40?-31.5:Y<56?-31.5+(Y-40)*(31.5+Coast::Strand(56))/16:Coast::Strand(Y);
            const FVector Desired(100*X,100*Y,100*Coast::Height(X,Y));
            FHitResult Hit;
            const bool Found=GetWorld()->LineTraceSingleByChannel(Hit,Desired+FVector(0,0,800),
                Desired-FVector(0,0,800),ECC_Visibility);
            if(!Found || FMath::Abs(Desired.Z-Hit.ImpactPoint.Z)>90 || Y%100==0)
                UE_LOG(LogTemp,Display,TEXT("Walk grade y=%d ideal=%.0f ground=%.0f found=%d"),Y,Desired.Z,Hit.ImpactPoint.Z,Found);
        }
    }
#endif
    if(GetNetMode()!=NM_DedicatedServer){
        auto* W=GetWorld();
        Sun=W->SpawnActor<ADirectionalLight>();
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        if(auto* Key=Cast<UDirectionalLightComponent>(Sun->GetLightComponent())){
            Key->SetLightSourceAngle(1.1f);
            Key->SetDynamicShadowDistanceMovableLight(9500.f);
        }
        Fog=W->SpawnActor<AExponentialHeightFog>();
        Fog->GetComponent()->SetMobility(EComponentMobility::Movable);
        Fog->GetComponent()->SetVolumetricFog(true);
        if(auto* Type=LoadClass<AActor>(nullptr,TEXT("/Engine/EngineSky/BP_Sky_Sphere.BP_Sky_Sphere_C")))
            if(auto* Sphere=W->SpawnActor<AActor>(Type,FVector::ZeroVector,FRotator::ZeroRotator))
                if(auto* Mesh=Sphere->FindComponentByClass<UStaticMeshComponent>())
                    Dome=Mesh->CreateDynamicMaterialInstance(0);
        Sky=W->SpawnActor<ASkyLight>();
        Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        // The first scene capture can precede the sky material on a cold launch.
        // Keep incident sky light stable, then tint it with the shared weather.
        if(auto* Daylight=LoadObject<UTextureCube>(nullptr,TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap"))){
            auto* Fill=Sky->GetLightComponent();
            Fill->SourceType=SLS_SpecifiedCubemap;
            Fill->SetCubemap(Daylight);
            Fill->SetLowerHemisphereColor(FLinearColor(.038,.032,.023));
            UE_LOG(LogTemp,Display,TEXT("Bellwater daylight cubemap active"));
        }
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
        Rain->SetMobility(EComponentMobility::Movable);
        Rain->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane")));
        Rain->SetCastShadow(false);
        Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Rain->SetCanEverAffectNavigation(false);
        Rain->SetVisibility(false);
        Rain->SetBoundsScale(2.f);
        Squall=UMaterialInstanceDynamic::Create(Finish(TEXT("Squall")),Rain);
        const auto Shelter=Ferry::Point(0,0)*100.;
        const auto Axis=Ferry::Bearing.Vector();
        Squall->SetVectorParameterValue(TEXT("FerryRail"),FLinearColor(Shelter.X,Shelter.Y,Ferry::Rail()*100.,1));
        Squall->SetVectorParameterValue(TEXT("FerryAxis"),FLinearColor(Axis.X,Axis.Y,0,1));
        Rain->SetMaterial(0,Squall);
        // One upload. The material advances each streak along this same vector.
        const FVector Fall=FVector(.2,-.1,-1.).GetSafeNormal();
        const FQuat Align=FQuat::FindBetweenNormals(FVector::ForwardVector,Fall);
        const bool Economy=FPlatformMisc::GetEnvironmentVariable(TEXT("SHARD_QUALITY"))==TEXT("economy");
        const int Count=Economy?1050:1800;
        FRandomStream Seed(5901);
        TArray<FTransform> Streaks;
        Streaks.Reserve(Count);
        for(int I=0;I<Count;++I){
            const double Yaw=Seed.FRandRange(0,PI);
            const FVector P=FVector::ZeroVector; // GPU scatters inside the cell.
            const double Length=Seed.FRandRange(.21,.47);
            Streaks.Emplace(FQuat(Fall,Yaw)*Align,P,FVector(Length,Seed.FRandRange(.014,.029),1.));
        }
        Rain->AddInstances(Streaks,false,false,false);
        Rain->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("Bellwater rain upload %d"),Count);
        FTimerHandle Drizzle;
        FTimerManagerTimerParameters RainTimer;
        RainTimer.bLoop=true;
        RainTimer.bMaxOncePerFrame=true;
        W->GetTimerManager().SetTimer(Drizzle,this,&ATideState::ShowRain,1.f/60,RainTimer);
        UpdateSky();
        if(!Sky->GetLightComponent()->Cubemap) Sky->GetLightComponent()->RecaptureSky();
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
    if(GetNetMode()!=NM_DedicatedServer) Apiary::Return(Memorial);
    for(int I=0;I<3;++I){
        Stations[I]=StationPoint(GetWorld(),I);
        if(GetNetMode()!=NM_DedicatedServer){
            auto* Fire=Group(*FString::Printf(TEXT("RoadFire%d"),I));
            SignalFires.Add(Fire);
            BuildStation(Ruins,Fire,Stations[I],I);
        }
    }
    if(GetNetMode()!=NM_DedicatedServer){
        for(const auto* Name:{TEXT("FerryLine"),TEXT("StallLine"),TEXT("NessasCatch")})
            MendingViews.Add(Group(Name));
        Mending::Rig(Ruins,MendingViews[0],MendingViews[1],MendingViews[2]);
    }else Mending::Rig(Ruins,nullptr,nullptr,nullptr);
    if(GetNetMode()!=NM_DedicatedServer){
        StartWatch(Ruins);
        auto* Sapling=Shape(Memorial,TEXT("Sphere"),OrchardArt::Bulb(14),{32,32,40},Gold);
        Sapling->SetMaterial(0,Finish(TEXT("Lantern")));
        Sapling->SetCastShadow(false);
        Sapling->SetCullDistance(18500);
        auto* LastFloat=Shape(Memorial,TEXT("Sphere"),{Gate::Rows[2],0,Gate::Center(0)},
            {39,39,Gate::LanternHeight},Gold);
        LastFloat->SetMaterial(0,Finish(TEXT("Lantern")));
        LastFloat->SetCastShadow(false);
        for(double X:Gate::Rows){
            auto* Light=NewObject<UPointLightComponent>(Ruins);
            Light->SetupAttachment(Ruins->GetRootComponent());
            Light->SetRelativeLocation({X,0,295});
            Light->SetLightColor({1,.48,.16});
            Light->SetAttenuationRadius(520);
            Light->SetCastShadows(false);
            Light->RegisterComponent();
            Lanterns.Add(Light);
        }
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
    if(FParse::Param(FCommandLine::Get(),TEXT("BellReview")) ||
       FParse::Param(FCommandLine::Get(),TEXT("BellSurvey")))
        return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"),TEXT("BellwaterReview.sav"));
    return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"),
        FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) ? TEXT("BellwaterTest.sav") : TEXT("Bellwater.sav"));
}
// The generic file manager deletes the previous file before moving its
// replacement. Publish a complete sibling file in one filesystem operation.
static bool PublishHistory(const FString& Path,const FString& Temp){
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
       IFileManager::Get().FileExists(*(Temp+TEXT(".hold")))) return false;
#endif
#if PLATFORM_WINDOWS
    auto& Files=IFileManager::Get();
    return ::MoveFileExW(*Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp),
                        *Files.ConvertToAbsolutePathForExternalAppForWrite(*Path),MOVEFILE_REPLACE_EXISTING)!=0;
#else
    return FPlatformFileManager::Get().GetPlatformFile().MoveFile(*Path,*Temp);
#endif
}
bool ATideState::Persist()
{
    if(!HasAuthority() || bInvalidHistory) return false;
    if(TransientReview(this)) return true;
    const FString Path=SavePath(), Temp=Path+TEXT(".next");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    const FString Record=MendingStep?
        FString::Printf(TEXT("Bellwater4 %d %d %d %d %d"),Shards,Verdict,Names,Signals,MendingStep):
        FString::Printf(TEXT("Bellwater3 %d %d %d %d"),Shards,Verdict,Names,Signals);
    if (!FFileHelper::SaveStringToFile(Record,*Temp)
        || !PublishHistory(Path,Temp))
    {
        bSaveFailure=true;
        UE_LOG(LogTemp,Error,TEXT("Could not save Bellwater."));
    }
    else {
        bSaveFailure=false;
        UE_LOG(LogTemp,Display,TEXT("Bellwater saved %d %d %d signals %d"),Shards,Verdict,Names,Signals);
    }
    return !bSaveFailure;
}
void ATideState::OnTide()
{
    if (!Causeway || !Flood)
        return;
    Causeway->SetActorHiddenInGame(Verdict == 1);
    Causeway->SetActorEnableCollision(Verdict != 1);
    Flood->SetActorHiddenInGame(Verdict != 2);
    if(Memorial) Memorial->SetActorHiddenInGame(Names!=2);
    for(int I=0;I<MendingViews.Num();++I)
        MendingViews[I]->SetActorHiddenInGame(Signals<1 || I!=MendingStep);
    for(int I=0;I<SignalFires.Num();++I)
        SignalFires[I]->SetActorHiddenInGame(I>=Signals);
}
void ATideState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATideState, ClockOrigin);
    DOREPLIFETIME(ATideState, NetOpenedAt);
    DOREPLIFETIME(ATideState, Verdict);
    DOREPLIFETIME(ATideState, Shards);
    DOREPLIFETIME(ATideState, Names);
    DOREPLIFETIME(ATideState, Signals);
    DOREPLIFETIME(ATideState, MendingStep);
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
    // The unarmed blend space reads strafe direction relative to pawn yaw.
    auto* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = false;
    Movement->MaxWalkSpeed = 540;
    Movement->MaxAcceleration = 3200;
    Movement->BrakingDecelerationWalking = 2400;
    Movement->AirControl = .28f;
    Movement->BrakingDecelerationFalling = 520;
    // Offscreen actors still finish their attacks without evaluating the foot IK graph.
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickMontagesWhenNotRendered;
}
void ATidekeeper::BeginPlay()
{
    Super::BeginPlay();
#if !UE_BUILD_SHIPPING
    if(!bWisp && GetNetMode()==NM_DedicatedServer && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
        FParse::Param(FCommandLine::Get(),TEXT("BellCourtWalk")))
        SetActorLocation(Thresholds::YardGround(10.,0.)+FVector(0,0,150),false,nullptr,ETeleportType::TeleportPhysics);
    if(!bWisp && GetNetMode()==NM_DedicatedServer && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
        FParse::Param(FCommandLine::Get(),TEXT("BellMend"))){
        const auto* State=GetWorld()->GetGameState<ATideState>();
        const auto Foot=State->MendingStep==0?Ferry::Point(-2.,0.)*100.:Mending::Reel(1)+FVector(-156,-78,-115);
        SetActorLocation(Foot+FVector(0,0,159),false,nullptr,ETeleportType::TeleportPhysics);
    }
    int32 Index=-1;
    if(!bWisp && GetNetMode()==NM_DedicatedServer && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
       FParse::Value(FCommandLine::Get(),TEXT("BellStation="),Index) && Index>=0 && Index<3){
        if(auto* S=GetWorld()->GetGameState<ATideState>(); S && (S->Signals==Index ||
            (Index==2 && S->Signals==3 && FParse::Param(FCommandLine::Get(),TEXT("BellHomeward"))) || (Index==0 && S->Signals==1 && FParse::Param(FCommandLine::Get(),TEXT("BellWest")))))
            SetActorLocation(S->Stations[Index]+FVector(-185,0,70),false,nullptr,ETeleportType::TeleportPhysics);
    }
#endif
    Home = GetActorLocation();
#if !UE_BUILD_SHIPPING
    if(!bWisp && GetNetMode()==NM_DedicatedServer && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
       FParse::Param(FCommandLine::Get(),TEXT("BellUndertow"))){
        const double X=38.,Y=-102.72;
        SetActorLocation({X*100.,Y*100.,SettlementGround(X,Y)*100.+175.},false,nullptr,ETeleportType::TeleportPhysics);
    }
#endif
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
    bAppearanceChecked=IsLocallyControlled() && IsPlayerControlled();
    const bool bHuman=bAppearanceChecked && TryBellwaterHuman(this);
    if(!bHuman){
        GetMesh()->SetSkeletalMesh(Rig);
        GetMesh()->SetAnimInstanceClass(Locomotion);
        // Preload both clips outside combat. The server alone resolves damage and movement.
        Melee[0]=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01"));
        Melee[1]=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02"));
        for(int I=0;I<2;++I){
            const FString Clip=FString::Printf(TEXT("/Game/BellwaterLocal/Combat/Slash%d"),I+1);
            if(FPackageName::DoesPackageExist(Clip)){
                auto* Motion=LoadObject<UAnimSequence>(nullptr,*Clip);
                auto* Skeleton=GetMesh()->GetSkeletalMeshAsset()->GetSkeleton();
                // UE 5.9 exposes IsCompatibleForRuntime only with editor data.
                // Both assets are loaded. Respect either declared compatibility list.
                auto* Source=Motion?Motion->GetSkeleton():nullptr;
                if(Skeleton && Source && (Skeleton==Source ||
                    Skeleton->GetCompatibleSkeletons().Contains(TSoftObjectPtr<USkeleton>(Source)) ||
                    Source->GetCompatibleSkeletons().Contains(TSoftObjectPtr<USkeleton>(Skeleton)))){
                    Melee[I]=Motion;
                    UE_LOG(LogTemp,Display,TEXT("Bellwater melee ready: %s"),*Clip);
                }else UE_LOG(LogTemp,Warning,TEXT("Incompatible stance: %s"),*Clip);
            }
        }
    }
    if(!bHuman) for(int I=0;I<GetMesh()->GetNumMaterials();++I)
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
    if(GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld"))){
        if(FParse::Param(FCommandLine::Get(),TEXT("BellUndertow"))){
            const FVector P=GetActorLocation();
            if(ShoreUntil<0.){
                AutoRun=true;
                AddMovementInput(FVector::ForwardVector,1);
                if(P.Z< -130 && !SurveyStep){
                    ++SurveyStep;
                    UE_LOG(LogTemp,Display,TEXT("Undertow wading %s"),*P.ToString());
                }
            }else if(SurveyStep==1 && bReachedBank && !AutoRun && P.X>3850 && P.X<5942 &&
                     P.Z> -75 && GetCharacterMovement()->IsMovingOnGround()){
                ++SurveyStep;
                UE_LOG(LogTemp,Display,TEXT("Undertow grounded on bank %s"),*P.ToString());
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("BellCourtWalk"))){
            CourtWalk(this,false);
            return;
        }
        int32 Desired;
        if(FParse::Value(FCommandLine::Get(),TEXT("BellMendTo="),Desired)){
            auto* S=GetWorld()->GetGameState<ATideState>();
            if(!S || S->Signals<1 || !Mending::Visible(S)) return;
            if((SurveyStep>=0 && SurveyStep!=S->MendingStep+1) || (SurveyStep<0 && !S->bSaveFailure)){
                SurveyStep=S->MendingStep+1;
                UE_LOG(LogTemp,Display,TEXT("Observed mending %d with seven fish registered"),S->MendingStep);
                if(S->MendingStep==1 && Desired==1) Invoke(8,nullptr); // too far from the stall
            }
            const auto Now=GetWorld()->GetTimeSeconds();
            if(S->bSaveFailure && S->MendingStep<2 && Mending::Visible(S) && SurveyStep>0){
                UE_LOG(LogTemp,Display,TEXT("Line preserved during save failure %d"),S->MendingStep);
                SurveyStep=-1;
            }
            if(Desired==S->MendingStep+1 && Now>=NextTest && Mending::Reach(this,S,S->MendingStep)){
                NextTest=Now+2.;
                Invoke(7+S->MendingStep,nullptr);
            }
            return;
        }
        int32 Expected;
        if(FParse::Value(FCommandLine::Get(),TEXT("BellObserve="),Expected)){
            auto* S=GetWorld()->GetGameState<ATideState>();
            if(!S || S->Names!=2 || SurveyStep<0) return;
            if(S->Signals==Expected-1 && FParse::Param(FCommandLine::Get(),TEXT("BellIgnite")) &&
               Expected>=1 && Expected<=3 && GetWorld()->GetTimeSeconds()>NextTest){
                UE_LOG(LogTemp,Display,TEXT("Keeper at %s to %s"),*GetActorLocation().ToString(),*S->Stations[Expected-1].ToString());
                NextTest=GetWorld()->GetTimeSeconds()+2.f;
                Invoke(6,nullptr);
                ++SurveyStep;
            }
            if(S->Signals==Expected && S->SignalFires.Num()==3){
                for(int I=0;I<3;++I)
                    if(S->SignalFires[I]->IsHidden()!=(I>=Expected)) return;
                if(!CheckVowLamps(S,Expected>0) || !Fold::CheckLamp(S,Expected>=2) || !Needle::Check(S,Expected>=3)) return;
                UE_LOG(LogTemp,Display,TEXT("Observed %d signal lights with four Brinefold lamps"),Expected);
                SurveyStep=-1;
            }
            return;
        }
    }
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("BellRoadSurvey"))){
        auto* S=GetWorld()->GetGameState<ATideState>();
        const double Now=GetWorld()->GetTimeSeconds();
        if(!S || Now<NextTest) return;
        #include "OrchardWalk.inl"
        #include "WatchWalk.inl"
        #include "StepWalk.inl"
        if(FParse::Param(FCommandLine::Get(),TEXT("BellWatchReview"))){
            if(SurveyStep>=16){ PC->ConsoleCommand(TEXT("quit")); return; }
            if(SurveyStep==14){
                S->ClockOrigin=2896.-Now;
                S->UpdateSky();
                SetActorLocation(FVector(-810,-90,150),false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator(-10,0,0));
                NextTest=Now+1.5;
                ++SurveyStep;
                return;
            }
            if(SurveyStep==15){
                Greet();
                if(!ResidentLine.StartsWith(TEXT("Pell"))) UE_LOG(LogTemp,Error,TEXT("Greeting failed"));
                UE_LOG(LogTemp,Display,TEXT("Greeting %s"),*ResidentLine);
                FScreenshotRequest::RequestScreenshot(true);
                NextTest=Now+2.;
                ++SurveyStep;
                return;
            }
            if(SurveyStep==0){
                S->Shards=3; S->OnTide();
                SetActorLocation(FVector(3950,0,135),false,nullptr,ETeleportType::TeleportPhysics);
                S->ClockOrigin=1450-Now;
                S->UpdateSky();
                NextTest=Now+10;
            }else if(SurveyStep==1){
                UAudioMixerBlueprintLibrary::StartRecordingOutput(this,12);
                NextTest=Now+2.;
            }else if(SurveyStep==2){
                Invoke(4,nullptr);
                UE_LOG(LogTemp,Display,TEXT("Watch decision %d at %s"),S->Verdict,*GetActorLocation().ToString());
                NextTest=Now+7.;
            }else if(SurveyStep==3){
                UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
                    TEXT("BellwaterWatch"),TEXT(""));
                NextTest=Now+2.;
            }else{
                const int I=(SurveyStep-4)/2;
                if(!S->Residents.IsValidIndex(I)){ UE_LOG(LogTemp,Error,TEXT("Watch actor missing")); PC->ConsoleCommand(TEXT("quit")); return; }
                if(SurveyStep%2==0){
                    const auto& R=Coast::Rounds[I];
                    const auto Offset=R.site<0?FVector::ZeroVector:Outposts[R.site];
                    FVector Aim=Offset+FVector((R.ax+R.bx)*.5,(R.ay+R.by)*.5,0);
                    const FVector Vantage[]={{5,1.8,0},{-5,1.8,0},{-4,-1,0},{4,2,0},{-2,5,0}};
                    FVector Feet=Aim+Vantage[I];
                    Feet.Z=(I<2?.02:SettlementGround(Feet.X,Feet.Y))+1.3;
                    S->ClockOrigin=2880.+(I%2==0?0.:1440.)+.21*R.offset+
                        .5*std::hypot(R.bx-R.ax,R.by-R.ay)/R.speed-Now-4.;
                    S->UpdateSky();
                    SetActorLocation(Feet*100.,false,nullptr,ETeleportType::TeleportPhysics);
                    PC->SetControlRotation(FRotator(-8,(Aim-Feet).Rotation().Yaw+(I==2?13.:-13.),0));
                    NextTest=Now+4.;
                }else{
                    UE_LOG(LogTemp,Display,TEXT("Watch scene %d actor %s feet %s lit %d"),I,*S->Residents[I]->GetComponentLocation().ToString(),
                        *S->Residents[I]->GetSocketLocation(TEXT("foot_l")).ToString(),S->HandLights[I]->IsVisible());
                    FScreenshotRequest::RequestScreenshot(true);
                    NextTest=Now+1.5;
                }
            }
            ++SurveyStep;
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("BellWeatherSurvey"))){
            struct FWeatherView {
                const TCHAR* Name;
                FVector Start;
                FRotator Look;
                int Signals;
            };
            static const FWeatherView Views[]={
                {TEXT("Ridge gauge"),FVector(-1160,686,SettlementGround(-1160,686)+1.6)*100.,FRotator(-9,-58.6,0),2},
                {TEXT("Ropewalk"),FVector(-2050,105,140),FRotator(3,180,0),0},
                {TEXT("Brinefold"),FVector(Coast::Strand(1145),1145,SettlementGround(Coast::Strand(1145),1145)+1.6)*100.,
                    FRotator(-6,110,0),0}
            };
            // Reuse the original ridge setup after the last storm to catch stale rain.
            const int Scene=SurveyStep/2;
            if(Scene>=7){ PC->ConsoleCommand(TEXT("quit")); return; }
            const auto& View=Views[Scene==6?0:Scene/2];
            const bool Squall=Scene%2==1;
            const double Hour=Squall?11.:8.;
            if(SurveyStep%2==0){
                S->Shards=3; S->Verdict=1; S->Names=2; S->Signals=View.Signals; S->OnTide();
                const double Settle=Scene==0?18.:5.;
                S->ClockOrigin=2880.+(Hour-8.)*120.-S->GetServerWorldTimeSeconds()-Settle;
                S->UpdateSky();
                GetCharacterMovement()->StopMovementImmediately();
                SetActorLocation(View.Start,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(View.Look);
                NextTest=Now+Settle;
            }else{
                const auto Climate=Coast::Climate(S->ClockOrigin+S->GetServerWorldTimeSeconds());
                const bool Grounded=GetCharacterMovement()->IsMovingOnGround();
                const bool RainVisible=IsValid(S->Rain.Get()) && S->Rain->IsVisible();
                const bool Passed=Grounded && IsValid(S->Rain.Get()) && RainVisible==Squall &&
                    (Squall?Climate.Storm>.99:Climate.Storm<.01) && FMath::Abs(Climate.Hour-Hour)<.05;
                UE_LOG(LogTemp,Display,TEXT("Weather survey %d %s at %s hour %.2f storm %.2f grounded %d rain %d passed %d"),
                    Scene,View.Name,*GetActorLocation().ToString(),Climate.Hour,Climate.Storm,Grounded,RainVisible,Passed);
                if(!Passed) UE_LOG(LogTemp,Error,TEXT("Weather survey failed scene %d expected hour %.0f rain %d"),
                    Scene,Hour,Squall);
                FScreenshotRequest::RequestScreenshot(true);
                NextTest=Now+1.5;
            }
            ++SurveyStep;
            return;
        }
        const bool bYard=FParse::Param(FCommandLine::Get(),TEXT("BellYardSurvey"));
        const bool bDoors=FParse::Param(FCommandLine::Get(),TEXT("BellDoorSurvey"));
        const bool bFerry=FParse::Param(FCommandLine::Get(),TEXT("BellFerrySurvey"));
        const bool bMend=FParse::Param(FCommandLine::Get(),TEXT("BellMendSurvey"));
        const bool bBook=FParse::Param(FCommandLine::Get(),TEXT("BellRegisterSurvey"));
        const bool bCoast=FParse::Param(FCommandLine::Get(),TEXT("BellCoastSurvey"));
        if(bCoast || bBook || bMend || bFerry || bDoors || bYard || FParse::Param(FCommandLine::Get(),TEXT("BellSlopeSurvey"))){
            struct FSlopeView {
                const TCHAR* Name;
                double X,Y,Pitch,Yaw,Hour;
                int Signals;
                int Names=2;
            };
            // Metres on the actual trails. Keep the pawn, collision, spring arm and HUD active.
            static const FSlopeView Slopes[]={
                {TEXT("North fork"),Coast::Strand(1097),1097,-6,165,8.5,1},
                {TEXT("Brinefold approach"),Coast::Strand(1138),1138,-5,128,14,0},
                {TEXT("Western ridge"),-735,Coast::Fork(-735),8,168,13.5,1},
                {TEXT("High Watch approach"),-1160,304,-4,-92,9,2},
                {TEXT("Low hill angle"),-695,Coast::Ridge(-695),7,171,8,3},
                {TEXT("Ridge squall"),-1160,693,0,-74,11,2},
                {TEXT("Quiet hives"),-74.5,1113,-2,180,8,0,1},
                {TEXT("Goldwings"),-74.5,1113,-2,180,8,0},
                {TEXT("Down to the nets"),-81.5,1113,-17,10,14,0}
            };
            static const FSlopeView Yard[]={
                {TEXT("Bend"),Coast::Strand(1128),1128,0,128,8,0},
                {TEXT("First cord"),Coast::Strand(1138),1138,4,128,14,0},
                {TEXT("Net yard"),Coast::Strand(1145),1145,2,128,11,0},
                {TEXT("Vey"),Coast::Strand(1156),1156,-6,105,14,0},
                {TEXT("Dark lamps"),Coast::Strand(1156),1156,3,-51,19.5,0},
                {TEXT("Lit lamps"),Coast::Strand(1156),1156,3,-51,19.5,1}
            };
            const double Village=Outposts[1].X;
            const auto VatView=Thresholds::Gate(-8.48,-1.83);
            const FSlopeView Doors[]={
                {TEXT("South steps"),Village+8.7,1147.,0,-145,9,0},
                {TEXT("East steps"),Village+17.5,1156.,0,-43,8,0},
                {TEXT("Mill"),Village+5.,1165.,1,-10,14,1},
                {TEXT("North house"),Village-1.,1172.,-6,83,14,1},
                {TEXT("West steps"),Village-5.,1163.,2,-166,14,1},
                {TEXT("Dyers court"),Village-21.8,1159.4,-6,-166,8,1},
                {TEXT("Blue vat"),VatView.X,VatView.Y,-10,-75,14,0},
                {TEXT("Wax name"),VatView.X,VatView.Y,-10,-75,14,1},
                {TEXT("Return"),Village-12.,1175.,-4,-54,8,1}
            };
            const auto Berth=Ferry::Point(0,0);
            const FSlopeView North[]={
                {TEXT("North lane"),Coast::Strand(1197),1197,-6,-44,8,0},
                {TEXT("Painted eyes"),Coast::Strand(1181)+1.,1181,3,180,14,0},
                {TEXT("Keel"),Berth.X,Berth.Y,-5,-56,11,0},
                {TEXT("Ribs"),Berth.X,Berth.Y,23,-56,11,1},
                {TEXT("Homeward"),Village-12.,1175.,-4,-54,8,1},
                {TEXT("Leaving town"),Village-5.,1168.,-3,129,14,1},
                {TEXT("Watch lights"),Coast::Strand(1181),1181,3,180,19.5,1}
            };
            const auto Release=Ferry::Point(-2.,0.);
            const FSlopeView Catch[]={
                {TEXT("Bound"),Release.X,Release.Y,-8,-48,14,1},
                {TEXT("Released"),Release.X,Release.Y,-8,-48,14,1},
                {TEXT("Empty net"),Village+2.3,1166.5,0,0,14,1},
                {TEXT("Crank"),Village+5.99,1168.97,-9,-13,14,1},
                {TEXT("Seven fish"),Village+2.3,1166.5,0,0,14,1},
                {TEXT("Winding gear"),Village+4.2,1168.3,-4,26,14.10,1},
                {TEXT("Catch at dusk"),Village+4.,1163.1,1,34,19.5,1}
            };
            const double Row=Outposts[2].Y;
            const FSlopeView Pages[]={
                {TEXT("Salt graves"),-1166,Row-2,-10,145,14,1},
                {TEXT("Clerk"),-1170.7,Row+.1,-12,90,14,1},
                {TEXT("Lost"),-1170.7,Row+.1,-12,90,14,1},
                {TEXT("Unlit"),-1170.7,Row+.1,-12,90,14,0},
                {TEXT("Correction"),-1170.7,Row+.1,-12,90,14,2},
                {TEXT("High road"),-1170.7,Row+.1,-12,90,14,2},
                {TEXT("Loft"),-1170.7,Row+.1,-12,90,11,2},
                {TEXT("Votive"),-1173,Row-.15,-6,50,19.5,2},
                {TEXT("Binding"),-1173,Row-.15,-49,90,14,2},
                {TEXT("Cold lens"),-1173,Row-.15,-49,90,14,0},
                {TEXT("Before the bell"),-1170.7,Row+.1,-12,90,14,0}
            };
            const FSlopeView CoastViews[]={
                {TEXT("Fold west"),-1204,Row+19,-8,145,14,2},
                {TEXT("Fold north"),-1170,Row+22,-8,92,14,2},
                {TEXT("Salt cliffs"),-1352,815,-6,169,8,2},
                {TEXT("High pass"),-1510,273,-5,198,14,2},
                {TEXT("Thread"),-1204,Row+19,-8,145,19.5,3},
                {TEXT("Storm front"),-1204,Row+19,-8,145,11,2},
                {TEXT("North reach"),-176,1650,-4,87,14,2},
                {TEXT("East channel"),1024,470,-5,-15,8,2},
                {TEXT("First Quay"),100,0,-14,1,14,2},
                {TEXT("Unanswered"),-1204,Row+19,-8,145,19.5,2}
            };
            const auto Views=bCoast?MakeConstArrayView(CoastViews):bBook?MakeConstArrayView(Pages):bMend?MakeConstArrayView(Catch):bFerry?MakeConstArrayView(North):bDoors?MakeConstArrayView(Doors):bYard?MakeConstArrayView(Yard):MakeConstArrayView(Slopes);
            const int Scene=SurveyStep/2;
            if(Scene>=Views.Num()){ PC->ConsoleCommand(TEXT("quit")); return; }
            const auto& View=Views[Scene];
            if(SurveyStep%2==0){
                S->Shards=3; S->Verdict=bBook && Scene>=6?2:1;
                S->Names=bBook && Scene==10?1:View.Names; S->Signals=View.Signals; S->OnTide();

                if(bMend && (Scene==1 || Scene==4))
                    Invoke(Scene==1?7:8,nullptr);
                const double Settle=Scene==0?18.:5.;
                S->ClockOrigin=2880.+(View.Hour-8.)*120.-Now-Settle;
                S->UpdateSky();
                const FVector Feet(View.X,View.Y,(bCoast && Scene==8?0.:SettlementGround(View.X,View.Y))+1.6);
                SetActorLocation(Feet*100.,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator(View.Pitch,View.Yaw,0));
                if(bBook && (Scene==8 || Scene==9)){
                    // Review the world mesh under the canopy, without the reader overlay.
                    Boom->TargetOffset=Fold::Desk()+FVector(0,-5,10)-(Feet*100.-FVector(0,0,72));
                    Boom->TargetArmLength=123;
                    Boom->SocketOffset=FVector::ZeroVector;
                }else if(bBook){
                    Boom->TargetOffset=FVector::ZeroVector;
                    Boom->TargetArmLength=490;
                    Boom->SocketOffset=FVector(0,0,76);
                }
                NextTest=Now+Settle;
            }else{
                const auto Climate=Coast::Climate(S->ClockOrigin+Now);
                if(Views.GetData()==Slopes && Scene>=6 &&
                    (!Tide::ValidHistory(S->Shards,S->Verdict,S->Names,S->Signals) ||
                    S->Memorial->IsHidden()!=(View.Names==1) ||
                    (View.Names==2 && !Apiary::Answered(S->Memorial)) || FVector::Dist2D(GetActorLocation(),Apiary::Base(0))>390.))
                    UE_LOG(LogTemp,Error,TEXT("Hive survey state or location mismatch"));
                if(bCoast && (!Needle::Check(S,View.Signals==3) ||
                   FVector::Dist2D(GetActorLocation(),FVector(View.X*100,View.Y*100,0))>90.))
                    UE_LOG(LogTemp,Error,TEXT("Coast survey missed viewpoint %d"),Scene);
                if(bBook){
                    const auto* Hud=Cast<ABellHUD>(PC->GetHUD());
                    if(Scene==2 || Scene==7 || Scene==10) Fold::Handle(this,true,false,false,false,false);
                    if(Scene==3 || Scene==5) Fold::Handle(this,false,false,false,true,false);
                    if(Scene==4) Fold::Handle(this,false,false,false,false,true);
                    const bool ShouldRead=(Scene>=2 && Scene<=6) || Scene==10;
                    if(Reading!=ShouldRead || (Reading && ReversePage!=(Scene==3 || Scene==5 || Scene==6)) ||
                       (Scene>0 && Scene<7 && !Fold::Near(this)) || !Hud || !Hud->RegisterArt ||
                       !Fold::CheckLamp(S,View.Signals>=2) || S->Verdict!=(Scene>=6?2:1))
                        UE_LOG(LogTemp,Error,TEXT("Register review failed at scene %d"),Scene);
                }
                if(bMend){
                    const int ExpectedStep=Scene==0?0:Scene<4?1:2;
                    if(Scene==5){
                        const auto ExpectedFeet=Outposts[1]+FVector(7.4,8.5,0);
                        if(!S->Residents.IsValidIndex(2) || !S->Residents[2]->IsVisible() ||
                           FVector::Dist2D(S->Residents[2]->GetComponentLocation(),ExpectedFeet*100.)>8.)
                            UE_LOG(LogTemp,Error,TEXT("Nessa did not reach the winding gear"));
                    }
                    if(S->MendingStep!=ExpectedStep || !Mending::Visible(S) ||
                       ((Scene==0 || Scene==3) && !Mending::Reach(this,S,ExpectedStep)))
                        UE_LOG(LogTemp,Error,TEXT("Mending failed at %d stage %d"),Scene,S->MendingStep);
                }
                if(bYard && !CheckVowLamps(S,View.Signals>0))
                    UE_LOG(LogTemp,Error,TEXT("Brinefold lamp state failed"));
                UE_LOG(LogTemp,Display,TEXT("%s survey %d %s at %s hour %.2f storm %.2f grounded %d"),
                    bCoast?TEXT("Coast"):bBook?TEXT("Register"):bMend?TEXT("Mending"):bFerry?TEXT("Ferry"):bDoors?TEXT("Door"):bYard?TEXT("Yard"):TEXT("Slope"),
                    Scene,View.Name,*GetActorLocation().ToString(),Climate.Hour,Climate.Storm,
                    GetCharacterMovement()->IsMovingOnGround());
                FScreenshotRequest::RequestScreenshot(true);
                NextTest=Now+1.5;
            }
            ++SurveyStep;
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("BellGateSurvey"))){
            if(SurveyStep>=10){ PC->ConsoleCommand(TEXT("quit")); return; }
            const int Scene=SurveyStep/2;
            if(SurveyStep%2==0){
                const FVector Views[]={{-1220,0,140},{-2050,105,140},{-2050,105,140},{-3150,970,145},{-3840,0,160}};
                S->Shards=3; S->Verdict=1; S->Names=Scene>=2?2:0; S->OnTide();
                S->ClockOrigin=(Scene==1 || Scene==2?1450.:60.)-Now;
                S->UpdateSky();
                SetActorLocation(Views[Scene],false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator(Scene==1 || Scene==2?3:-7,Scene==4?0:Scene==3?90:180,0));
                NextTest=Now+(Scene?4.:12.);
            }else{
                UE_LOG(LogTemp,Display,TEXT("West gate view %d at %s memorial hidden %d"),Scene,*GetActorLocation().ToString(),S->Memorial->IsHidden());
                FScreenshotRequest::RequestScreenshot(true);
                NextTest=Now+1.4;
            }
            ++SurveyStep;
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("BellWesternSurvey"))){
            using namespace Western;
            constexpr int StopsToVisit[]={1,2,4,9,11};
            if(SurveyStep>=10){ PC->ConsoleCommand(TEXT("quit")); return; }
            const auto Stop=Stops[StopsToVisit[SurveyStep/2]];
            const auto Along=Direction(Stop.Course);
            const auto Across=FVector::CrossProduct(FVector::UpVector,Along)*Stop.Side;
            if(SurveyStep%2==0){
                S->Shards=3; S->Verdict=1; S->Names=2; S->Signals=Stop.Course<0?1:2; S->OnTide();
                S->ClockOrigin=(SurveyStep==6?15.:5.)*120.-Now;
                S->UpdateSky();
                FVector Point=RoadPoint(Stop.Course)-Along*11.;
                Point.Z=SettlementGround(Point.X,Point.Y)+1.6;
                SetActorLocation(100.*Point,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator(-9,(Along+Across*.61).Rotation().Yaw,0));
                NextTest=Now+(SurveyStep?5.:18.);
            }else{
                UE_LOG(LogTemp,Display,TEXT("West survey %.0f at %s"),Stop.Course,*GetActorLocation().ToString());
                FScreenshotRequest::RequestScreenshot(true);
                NextTest=Now+1.5;
            }
            ++SurveyStep;
            return;
        }
        if(SurveyStep>=9){ PC->ConsoleCommand(TEXT("quit")); return; }
        const int I=SurveyStep/3;
        if(SurveyStep==0){
            S->Shards=3; S->Verdict=1; S->Names=2; S->OnTide();
            Invoke(6,nullptr);
            ensure(S->Signals==0);
        }
        if(SurveyStep%3==0){
            const double Hours[]={10,15,17.5};
            S->ClockOrigin=FMath::Fmod(Hours[I]+16.,24.)*120.-Now;
            S->UpdateSky();
            SetActorLocation(S->Stations[I]+FVector(-213,0,60),false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation(FRotator(-10,0,0));
            NextTest=Now+(I==0?18.:5.);
        }else if(SurveyStep%3==1){
            Invoke(6,nullptr);
            UE_LOG(LogTemp,Display,TEXT("Road survey lights %d at %s"),S->Signals,*GetActorLocation().ToString());
            const double Yaws[]={24,146,-58};
            PC->SetControlRotation(FRotator(-6,Yaws[I],0));
            NextTest=Now+3.;
        }else{
            FScreenshotRequest::RequestScreenshot(true);
            NextTest=Now+2.;
        }
        ++SurveyStep;
        return;
    }
    if(GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
       FParse::Param(FCommandLine::Get(),TEXT("BellHomeward"))){ HomewardReview(this,PC); return; }
    if(GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
       FParse::Param(FCommandLine::Get(),TEXT("BellWest"))){ WesternReview(this,PC); return; }
    if(GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("BellWalk"))){ WalkReview(this,PC); return; }
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("BellBudget"))){
        if(!bCameraReady){
            const bool Ridge=FParse::Param(FCommandLine::Get(),TEXT("BellRidge"));
            if(Ridge){
                const double Y=Coast::Ridge(-1160);
                SetActorLocation({-116000,100*Y,100*Coast::Height(-1160,Y)+150},false,nullptr,ETeleportType::TeleportPhysics);
            }
            PC->SetControlRotation(FRotator(-9,Ridge?-24:0,0));
            bCameraReady=true;
        }
        return;
    }
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("BellReview"))){
        // Exercise ability, animation and camera paths against local actors.
        const float T=GetWorld()->GetTimeSeconds();
        if(T<NextTest) return;
        if(SurveyStep==0){
            PC->SetControlRotation(FRotator(-9,0,0));
            NextTest=T+12;
        }else if(SurveyStep==1){
            FScreenshotRequest::RequestScreenshot(true);
            NextTest=T+1;
        }else if(SurveyStep==2){
            Settings=true;
            NextTest=T+1;
        }else if(SurveyStep==3){
            FScreenshotRequest::RequestScreenshot(true);
            NextTest=T+1;
        }else if(SurveyStep==4){
            Settings=false;
            float Best=1.e9f;
            for(TActorIterator<ATidekeeper> It(GetWorld());It;++It)
                if(It->bWisp && GetDistanceTo(*It)<Best){FocusUnit=*It; Best=GetDistanceTo(*It);}
            if(!FocusUnit){UE_LOG(LogTemp,Error,TEXT("Review has no target")); PC->ConsoleCommand(TEXT("quit"));return;}
            SetActorLocation(FocusUnit->GetActorLocation()-FVector(170,0,0),false,nullptr,ETeleportType::TeleportPhysics);
            NextTest=T+.35f;
        }else if(SurveyStep==5 || SurveyStep==7){
            Invoke(SurveyStep==5?0:1,FocusUnit);
            NextTest=T+.25f;
        }else if(SurveyStep==6 || SurveyStep==8){
            UE_LOG(LogTemp,Display,TEXT("Bellwater review: montage %d, target health %d"),
                MeleePose && GetMesh()->GetAnimInstance()->Montage_IsPlaying(MeleePose), FocusUnit?FocusUnit->Health:-1);
            FScreenshotRequest::RequestScreenshot(true);
            NextTest=T+1.1f;
        }else if(SurveyStep==9){
            Jump();
            AddMovementInput(GetActorRightVector(),1);
            NextTest=T+.2f;
        }else if(SurveyStep==10){
            UE_LOG(LogTemp,Display,TEXT("Bellwater review: jump %d"),GetCharacterMovement()->IsFalling());
            FScreenshotRequest::RequestScreenshot(true);
            NextTest=T+1;
        }else PC->ConsoleCommand(TEXT("quit"));
        ++SurveyStep;
        return;
    }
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
            if(Shared->Names==2 && !Apiary::Answered(Shared->Memorial)) return;
            UE_LOG(LogTemp,Display,TEXT("Bellwater client observed verdict %d names %d goldwings %d"),
                Shared->Verdict,Shared->Names,int(Apiary::Answered(Shared->Memorial)));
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
    if(!bCameraReady){
        PC->SetControlRotation(FRotator(-8,0,0));
        bCameraReady=true;
        if(FParse::Param(FCommandLine::Get(),TEXT("BellClient")) || FPlatformProperties::RequiresCookedData()){
            GConfig->GetInt(TEXT("Shardverse.View"),TEXT("Scale"),UIStep,GGameUserSettingsIni);
            GConfig->GetInt(TEXT("Shardverse.View"),TEXT("Sensitivity"),LookStep,GGameUserSettingsIni);
            GConfig->GetBool(TEXT("Shardverse.View"),TEXT("ShowTimings"),ShowTimings,GGameUserSettingsIni);
            GConfig->GetBool(TEXT("Shardverse.View"),TEXT("ClassicTurning"),ClassicTurning,GGameUserSettingsIni);
            UIStep=FMath::Clamp(UIStep,-2,3);
            LookStep=FMath::Clamp(LookStep,1,10);
        }
    }
    auto Down = [PC](FKey K) { return int(PC->IsInputKeyDown(K)); };
    auto Tap = [PC](FKey K) { return PC->WasInputKeyJustPressed(K); };
    if(Reading || Tap(EKeys::B)){
        const bool Moving=Down(EKeys::W) || Down(EKeys::S) || Down(EKeys::A) || Down(EKeys::D) ||
            Tap(EKeys::MiddleMouseButton) || (Down(EKeys::LeftMouseButton) && Down(EKeys::RightMouseButton)) ||
            Tap(EKeys::SpaceBar);
        if(Fold::Handle(this,Tap(EKeys::B),Tap(EKeys::Escape) || Tap(EKeys::F10),Moving,
                        Tap(EKeys::Right),Tap(EKeys::Left))) return;
    }
    if(Tap(EKeys::F10) || Tap(EKeys::Escape)){
        if(!Settings && FocusUnit && Tap(EKeys::Escape)) FocusUnit=nullptr;
        else Settings=!Settings;
        AutoRun=false;
    }
    if(Settings){
        Boom->bUsePawnControlRotation=true;
        StopJumping();
        const int Dir=Tap(EKeys::Right)-Tap(EKeys::Left);
        Setting=(Setting+4+Tap(EKeys::Down)-Tap(EKeys::Up))%4;
        if(Dir){
            if(Setting==0) UIStep=FMath::Clamp(UIStep+Dir,-2,3);
            if(Setting==1) LookStep=FMath::Clamp(LookStep+Dir,1,10);
            if(Setting==2) ClassicTurning=!ClassicTurning;
            if(Setting==3) ShowTimings=!ShowTimings;
            GConfig->SetInt(TEXT("Shardverse.View"),TEXT("Scale"),UIStep,GGameUserSettingsIni);
            GConfig->SetInt(TEXT("Shardverse.View"),TEXT("Sensitivity"),LookStep,GGameUserSettingsIni);
            GConfig->SetBool(TEXT("Shardverse.View"),TEXT("ShowTimings"),ShowTimings,GGameUserSettingsIni);
            GConfig->SetBool(TEXT("Shardverse.View"),TEXT("ClassicTurning"),ClassicTurning,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        return;
    }
    float X, Y;
    PC->GetInputMouseDelta(X, Y);
    const bool Right=Down(EKeys::RightMouseButton),Left=Down(EKeys::LeftMouseButton);
    const float Sensitivity=LookStep*.055f;
    auto Look=PC->GetControlRotation();
    if(Left && !Right){
        // Free look operates on the spring arm. Movement direction stays authoritative.
        auto Orbit=Boom->bUsePawnControlRotation ? Look : Boom->GetComponentRotation();
        Orbit.Pitch=FRotator::NormalizeAxis(Orbit.Pitch);
        Orbit.Yaw+=X*Sensitivity;
        Orbit.Pitch=FMath::Clamp(Orbit.Pitch-Y*Sensitivity,-72.f,52.f);
        Boom->bUsePawnControlRotation=false;
        Boom->SetWorldRotation(Orbit);
    }else{
        if(!Boom->bUsePawnControlRotation && Right) Look=Boom->GetComponentRotation();
        Boom->bUsePawnControlRotation=true;
        if(Right){
            Look.Yaw+=X*Sensitivity;
            Look.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch)-Y*Sensitivity,-72.f,52.f);
        }
    }
    const int Side=Down(EKeys::D)-Down(EKeys::A);
    const bool Turn=ClassicTurning && !Right;
    if(Turn) Look.Yaw+=Side*155.f*GetWorld()->GetDeltaSeconds();
    PC->SetControlRotation(Look);
    if(Tap(EKeys::MiddleMouseButton)) AutoRun=!AutoRun;
    if(Down(EKeys::W) || Down(EKeys::S)) AutoRun=false;
    const bool Forward=AutoRun || Down(EKeys::W) || (Left && Right);
    AddMovementInput(GetActorForwardVector(),Down(EKeys::S)?-1.f:float(Forward));
    AddMovementInput(GetActorRightVector(),Turn?0:Side);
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
    if (Tap(EKeys::G)) Greet();
    if (Tap(EKeys::E)){
        auto* State=GetWorld()->GetGameState<ATideState>();
        if(State && Mending::Reach(this,State,State->MendingStep)) Invoke(7+State->MendingStep,nullptr);
        else Invoke(6,nullptr);
    }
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
    if(Slot==7 || Slot==8){
        if(!Mending::Reach(this,GS,Slot-7)) return;
        ++GS->MendingStep;
        if(!GS->Persist()){--GS->MendingStep;return;}
        GS->OnTide();
        GS->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Brinefold mended %d"),GS->MendingStep);
        return;
    }
    if(Slot==6){
        if(GS->bInvalidHistory) return;
        if(GS->Names==2){
            const int I=GS->Signals;
            if(I<0 || I>=3 || !Tide::LightSignal(GS->Verdict,GS->Names,I,
                FVector::Dist(GetActorLocation(),GS->Stations[I]))) return;
            FCollisionQueryParams Sight;
            Sight.AddIgnoredActor(this);
            if(GetWorld()->LineTraceTestByChannel(GetActorLocation(),GS->Stations[I],ECC_Visibility,Sight)) return;
            ++GS->Signals;
            if(!GS->Persist()){ --GS->Signals; return; }
            if(I==0) GS->NetOpenedAt=GS->ClockOrigin+GS->GetServerWorldTimeSeconds();
            GS->SoundBell(I);
            GS->OnTide();
            GS->ForceNetUpdate();
            return;
        }
        if(Tide::ReadName(GS->Verdict,GS->Names,FVector::Dist(GetActorLocation(),GS->Witness()))){
            ++GS->Names;
            if(!GS->Persist()){ --GS->Names; return; }
            GS->OnTide();
            GS->ForceNetUpdate();
        }
        return;
    }
    if (Slot == 4 || Slot == 5)
    {
        if (Tide::Decide(Slot, GS->Shards, FVector::Dist(GetActorLocation(), {4000, 0, 100}), GS->Verdict))
        {
            if(!GS->Persist()){ GS->Verdict=0; return; }
            if(GS->Verdict==1) GS->SoundBell(3);
            GS->OnTide();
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
        if(GS->Shards<3){ ++GS->Shards; if(!GS->Persist()) --GS->Shards; }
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
        if(Slot==0 || Slot==1){
            // The template attacks occupy the full body. Preserve the directional
            // gait while running and the jump graph while airborne.
            auto* Anim=GetMesh()->GetAnimInstance();
            if(Anim && Melee[Slot] && GetCharacterMovement()->IsMovingOnGround() && GetVelocity().SizeSquared2D()<900.){
                Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
                const float Rate=FMath::Clamp(Melee[Slot]->GetPlayLength()/.68f,.85f,1.8f);
                MeleePose=Anim->PlaySlotAnimationAsDynamicMontage(Melee[Slot],TEXT("DefaultSlot"),.07f,.14f,Rate);
            }
            return;
        }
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
#include "Undertow.inl"
void ATidekeeper::Simulate(float Delta)
{
    float Now = GetWorld()->GetTimeSeconds();
    if (!Health)
    {
        GetCharacterMovement()->StopMovementImmediately();
        if (Now >= Wake)
        {
            HuntTarget.Reset();
            NextSight = -1.f;
            SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics);
            DryTrail.Reset();
            Health = bWisp ? 75 : 100;
            Energy = 100;
        }
        return;
    }
    if (!bWisp)
    {
        CheckShore();
        if (Now >= Regen)
        {
            Energy = FMath::Min(100, Energy + 5);
            Regen = Now + 1;
        }
        return;
    }
    if (Now < RootUntil)
        return;

    const FVector Here = GetActorLocation();
    auto Visible = [&](const ATidekeeper* Candidate)
    {
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(this);
        Query.AddIgnoredActor(Candidate);
        return !GetWorld()->LineTraceTestByChannel(Here, Candidate->GetActorLocation(), ECC_Visibility, Query);
    };
    ATidekeeper* Prey = HuntTarget.Get();
    if (Prey && (Prey->Health <= 0 || !Prey->IsPlayerControlled() || GetSquaredDistanceTo(Prey) > 1150. * 1150.))
    {
        HuntTarget.Reset();
        Prey = nullptr;
    }
    // Spread first scans across the interval. Movement and attack cooldowns still run every tick.
    constexpr float SightInterval = .2f;
    if (NextSight < 0)
        NextSight = Now + SightInterval * (GetUniqueID() % 11) / 11.f;
    if (Now >= NextSight)
    {
        NextSight = Now + SightInterval;
        if (Prey && !Visible(Prey))
            Prey = nullptr;

        // A small retention band keeps two nearby players from continually swapping aggro.
        double BestSq = 1050. * 1050.;
        if (Prey)
            BestSq = FMath::Min(BestSq, GetSquaredDistanceTo(Prey) * .81);
        for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        {
            auto* PC = It->Get();
            auto* Candidate = PC ? Cast<ATidekeeper>(PC->GetPawn()) : nullptr;
            if (!IsValid(Candidate) || Candidate == Prey || Candidate->bWisp || Candidate->Health <= 0)
                continue;
            const double DistSq = GetSquaredDistanceTo(Candidate);
            if (DistSq < BestSq && Visible(Candidate))
            {
                BestSq = DistSq;
                Prey = Candidate;
            }
        }
        HuntTarget = Prey;
    }
    if (Prey && GetSquaredDistanceTo(Prey) < 155. * 155.)
    {
        if (Now >= Bite)
        {
            // A crate or wall can enter the attack line between scheduled sight checks.
            if (!Visible(Prey))
            {
                HuntTarget.Reset();
                return;
            }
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
        if (!Here.Equals(Goal, .1))
            SetActorLocation(FMath::VInterpConstantTo(Here, Goal, Delta, 215), true);
    }
}
void ATidekeeper::Tick(float Delta)
{
    Super::Tick(Delta);
    // On a listen host or a late join, possession can follow BeginPlay.
    // Try once when the local player actually owns this pawn.
    if(!bAppearanceChecked && !bWisp && IsLocallyControlled() && IsPlayerControlled()){
        bAppearanceChecked=true;
        if(TryBellwaterHuman(this)){
            Shown=-1;
            SetBellwaterHumanHidden(this,!Health);
        }
    }
#if !UE_BUILD_SHIPPING
    if(!bWisp && GetNetMode()==NM_DedicatedServer && FParse::Param(FCommandLine::Get(),TEXT("BellTestWorld")) &&
        FParse::Param(FCommandLine::Get(),TEXT("BellCourtWalk"))) CourtWalk(this,true);
#endif
    Equip();
    if(MeleePose){
        auto* Anim=GetMesh()->GetAnimInstance();
        if(!Anim || !Anim->Montage_IsPlaying(MeleePose)) MeleePose=nullptr;
        else if(!Health || School!=Tide::Blades || !GetCharacterMovement()->IsMovingOnGround() ||
                GetVelocity().SizeSquared2D()>=900.){
            Anim->Montage_Stop(.09f,MeleePose);
            MeleePose=nullptr;
        }
    }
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
    if(IsHidden()!=!Health) SetBellwaterHumanHidden(this,!Health);
    SetActorHiddenInGame(!Health);
    SetActorEnableCollision(Health > 0);
    if(!bWisp && IsLocallyControlled()){
        if((GetNetMode()==NM_Client || GetNetMode()==NM_Standalone) && FParse::Param(FCommandLine::Get(),TEXT("BellClient"))){
            const bool Background=!FApp::HasFocus();
            if(bThrottled!=Background){
                auto* Cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
                if(Cap){
                    if(Background) ForegroundCap=Cap->GetFloat();
                    Cap->Set(Background?12.f:ForegroundCap,ECVF_SetByConsole);
                }
                bThrottled=Background;
                AutoRun=false;
            }
        }
        if(Health && !bThrottled) Controls();
        else AutoRun=false;
    }
}
void ABellHUD::DrawHUD()
{
    Super::DrawHUD();
    auto *P = Cast<ATidekeeper>(GetOwningPawn());
    auto *GS = GetWorld()->GetGameState<ATideState>();
    if (!P || !Canvas || !GS)
        return;
    const float Base=FMath::Clamp(Canvas->SizeY/900.f,1.f,1.65f);
    const float Scale=FMath::Min(Base*(1.f+.1f*P->UIStep),FMath::Min(Canvas->SizeX/960.f,Canvas->SizeY/565.f));
    if(Scale<=0) return;
    const float W=Canvas->SizeX/Scale,H=Canvas->SizeY/Scale;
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
        RegisterArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Bellwater/Register/T_Register"));
        for(auto* Id:Symbols)
            Runes.Add(LoadObject<UTexture2D>(nullptr,*(FString(TEXT("/Game/Bellwater/Runes/"))+Id)));
    }
    const FLinearColor Back(.004,.009,.022,.9), Rim(.53,.32,.12), TextGold(.96,.69,.33), TextIvory(.99,.91,.75);
    const FLinearColor Hue[]={{1,.52,.1},{.26,.76,1},{.31,.99,.69},{.82,.45,1}};
    auto Rect=[&](FLinearColor Color,float X,float Y,float L,float D){
        DrawRect(Color,X*Scale,Y*Scale,L*Scale,D*Scale);
    };
    auto Line=[&](float X,float Y,float X2,float Y2,FLinearColor Color,float Thickness){
        DrawLine(X*Scale,Y*Scale,X2*Scale,Y2*Scale,Color,Thickness*Scale);
    };
    auto LabelText=[&](const FString& Text,FLinearColor Color,float X,float Y){
        DrawText(Text,Color,X*Scale,Y*Scale,Face,Scale);
    };
    auto Center=[&](const FString& Text,FLinearColor Color,float X,float Y){
        float Width,Height;
        GetTextSize(Text,Width,Height,Face);
        LabelText(Text,Color,X-Width*.5f,Y);
    };
    if(RegisterArt && FVector::DistSquared(P->GetActorLocation(),Fold::Desk())<1500.*1500.)
        RegisterArt->SetForceMipLevelsToBeResident(3.f);
    #include "ReadRegister.inl"
    auto Glyph=[&](int I,float X,float Y,float Size,FLinearColor Tint){
        if(Runes.IsValidIndex(I) && Runes[I])
            DrawTexture(Runes[I],X*Scale,Y*Scale,Size*Scale,Size*Scale,0,0,1,1,Tint);
    };
    auto Jewel=[&](float X,float Y,float R,FLinearColor Tint){
        Line(X-R,Y,X,Y-R,Tint,1.5);
        Line(X,Y-R,X+R,Y,Tint,1.5);
        Line(X+R,Y,X,Y+R,Tint,1.5);
        Line(X,Y+R,X-R,Y,Tint,1.5);
    };
    auto Panel=[&](float X,float Y,float L,float D){
        Rect(Back,X,Y,L,D);
        Rect(Rim,X,Y,L,1);
        Rect(Rim,X,Y+D-1,L,1);
        for(float Edge:{X,X+L-1}){
            Rect(Rim,Edge,Y,1,D);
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
        Rect({.055,.06,.09},X+61,Y+27,166,10);
        Rect(U->bWisp?Coral:Teal,X+61,Y+27,166.f*U->Health/(U->bWisp?75:100),10);
        Rect({1,1,1,.24},X+61,Y+27,166.f*U->Health/(U->bWisp?75:100),2);
        if(!U->bWisp) Rect({.126,.347,.91},X+61,Y+41,1.66f*U->Energy,5);
    };
    Frame(P,W/2-406,H-160,FString(UTF8_TO_TCHAR(Tide::Titles[P->School])));
    if (IsValid(P->FocusUnit.Get()))
    {
        auto *U = P->FocusUnit.Get();
        Frame(U, W/2+165, H-160, U->bWisp ? TEXT("Salt echo") : TEXT("Companion"));
        FVector2D Pos;
        if (PlayerOwner->ProjectWorldLocationToScreen(U->GetActorLocation() + FVector(0, 0, 106), Pos, true))
            DrawText(TEXT("v"), TextGold, Pos.X - 6, Pos.Y, nullptr, 1.7);
    }
    for(TActorIterator<ATidekeeper> It(GetWorld());It;++It){
        if(!It->bWisp || !It->Health || P->GetDistanceTo(*It)>2150) continue;
        FVector2D Pt;
        if(PlayerOwner->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,76),Pt,true)){
            Pt/=Scale;
            const bool Selected=P->FocusUnit.Get()==*It;
            Rect(Selected?TextGold:Back,Pt.X-33,Pt.Y-2,66,9);
            Rect(Back,Pt.X-31,Pt.Y,62,5);
            Rect(Coral,Pt.X-31,Pt.Y,62*It->Health/75.f,5);
        }
    }
    int Row = 0;
    for (TActorIterator<ATidekeeper> It(GetWorld()); It; ++It)
        if (*It != P && !It->bWisp && 90+65*Row+57<H-215)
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
        Rect(Tint*.16f+FLinearColor(0,0,0,.84),X+7,Y+4,64,53);
        Glyph(P->School*4+I,X+18,Y+8,43,Tint);
        Rect(Rim,X+5,Y+56,68,1);
        const float Skill=FMath::Clamp((P->Timers[I]-Now)/FMath::Max(.01f,S.Cooldown),0.f,1.f);
        Rect(Hue[I],X+7,Y+54,64*Skill,3);
        Rect(TextGold,X+7,Y+83,64*FMath::Clamp(P->LockUntil-Now,0.f,1.f),2);
        if(Left>0){
            Rect(Back,X+12,Y+20,54,19);
            Center(FString::Printf(TEXT("%.1fs"),Left),TextIvory,X+39,Y+21);
        }
        Rect(Back,X+5,Y+3,15,17);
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
    Rect(Back,W-137,H-44,113,26);
    Rect(Back,18,H-44,P->AutoRun?245:171,26);
    LabelText(TEXT("F10   Settings"),TextIvory,W-125,H-39);
    LabelText(P->AutoRun?TEXT("Auto-run    •    Middle click to stop"):TEXT("Tab   Target     F   Ally"),TextIvory,24,H-39);
    if(P->ShowTimings){
        LabelText(FString::Printf(TEXT("%.0f FPS"),1.f/FMath::Max(0.001f,GetWorld()->GetDeltaSeconds())),TextGold,24,26);
    }
    if(P->Settings){
        const float X0=W*.5f-233,Y0=H*.5f-160;
        Rect({0,0,0,.48f},0,0,W,H);
        Panel(X0,Y0,466,320);
        Center(TEXT("B E L L W A T E R     /     Settings"),TextGold,W/2,Y0+17);
        const TCHAR* Names[]={TEXT("Interface scale"),TEXT("Mouse sensitivity"),TEXT("A / D movement"),TEXT("Show frame rate")};
        const FString Values[]={FString::Printf(TEXT("%d%%"),100+10*P->UIStep),
            FString::Printf(TEXT("%d / 10"),P->LookStep),
            P->ClassicTurning?TEXT("Turn • RMB strafe"):TEXT("Strafe"),P->ShowTimings?TEXT("On"):TEXT("Off")};
        for(int I=0;I<4;++I){
            const float Y=Y0+54+I*32;
            if(P->Setting==I) Rect({.09,.19,.23,.94},X0+14,Y-4,438,26);
            LabelText(Names[I],TextIvory,X0+26,Y);
            Center(Values[I],P->Setting==I?TextGold:TextIvory,X0+347,Y);
        }
        Center(TEXT("Up / Down   Select      Left / Right   Adjust      F10   Close"),TextGold,W/2,Y0+189);
        Center(TEXT("Left drag   Look around      Right drag   Steer      Both   Run"),TextIvory,W/2,Y0+225);
        Center(TEXT("5   Blades      6   Grove      7   Mist      8   Void      E   Interact"),TextIvory,W/2,Y0+251);
        Center(TEXT("The world keeps moving while settings are open."),TextGold,W/2,Y0+282);
        return;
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
    if(GS->Names<2 && (X< -1800 || FMath::Abs(Here.Y)>2800)){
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
    if(GS->Names==2){
        const auto Road=SignalStory(GS,Here,PlayerOwner->GetControlRotation().Yaw);
        Goal=Road.Goal;
        Clue=Road.Clue;
        if(!Road.Place.IsEmpty()) Place=Road.Place;
        else if(Here.Y>75000 && X>-106000) Place=X< -11000?TEXT("Register road"):TEXT("Salt road");
        else if(X< -108000) Place=TEXT("High road");
        else if(X< -5100 && Here.Y<35000 && FMath::Abs(Here.Y-100.*Coast::Ridge(X/100.))<3200) Place=TEXT("Windward");
        else if(Here.Y>5100) Place=TEXT("Salt road");
        if(!Road.Guide.IsEmpty() && P->Health>0){
            Panel(W/2-128,26,256,30);
            Center(Road.Guide,TextGold,W/2,33);
        }
    }
    const auto Court=FRotator(0,Thresholds::GateYaw,0).UnrotateVector(.01*Here-Thresholds::Gate(0));
    if(Court.X>=-12. && Court.X<=4.5 && FMath::Abs(Court.Y)<(Court.X<-3.?7.:2.2)){
        Place=TEXT("Dyers' Court");
        Clue=Court.X>-3.?TEXT("Two colours for a wedding. Nessa leaves the binding thread undyed.") :
            GS->Signals>0?TEXT("LYSA. Written in wax on the blue vat, in a child's unsteady hand.") :
            TEXT("The blue vat is still warm. Under the stain you can feel the ridges of a name.");
    }
    if(Ferry::Inside(Here*.01)){
        Place=TEXT("Last Ferry");
        Clue=GS->Signals>0?TEXT("Lysa painted the eyes. Vey turns his lamp towards them each evening.") :
            TEXT("The boat has been ashore for years. Someone still oils the wood around its eyes.");
    }
    if(Coast::Orchard::Visit(X*.01,Here.Y*.01)){
        Place=TEXT("Kin Orchard");
        Clue=X>-11800?TEXT("Seven pairs of trees, one for each wedding. A smaller tree stands alone."):
            GS->Names==2?TEXT("The last lantern burns. A child's height is cut into the bark beside the name Nera."):
            TEXT("The last lantern is cold. Someone scraped a child's name from the bark.");
    }
    if(FVector::Dist2D(Here,Apiary::Base(0))<640){
        Place=TEXT("The Hush");
        Clue=GS->Names==2?TEXT("Nera. Say it softly. The bees have heard it once already."):
            TEXT("Tell the bees who has died. Leave out a name and the hives fall silent.");
    }
    const bool OnRopewalk=Gate::Inside(X,Here.Y);
    if(OnRopewalk){
        Place=TEXT("ROPEWALK");
        Clue=GS->Names==2?TEXT("All fifteen floats are lit. On the last one, a small handprint in the soot."):
            GS->Names==1?TEXT("Nera's knot is still here. Take her name back to the bell."):
            TEXT("Fifteen knots, fourteen lights. Someone cut the glass from the last cord.");
    }
    if(FVector::Dist2D(Here,Needle::Centre())<1250){
        Place=TEXT("The Needle");
        Clue=GS->Signals==3?TEXT("Two lights for one boat. Vey always left the second wick for Lysa."):
            TEXT("Look between the standards. The net makers call that arch the eye of the Needle.");
    }
    if(FVector::Dist2D(Here,Fold::Desk())<680 && GS->Signals==1)
        Clue=TEXT("The fifteenth entry bears Tomas's seal. He keeps the beacon east of the graves.");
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
    if(!P->FocusUnit && Here.Size2D()<700 && !GS->Verdict)
    {
        Rect(Back,W/2-138,H-173,276,24);
        Center(TEXT("5   Blades     6   Grove     7   Mist     8   Void"),TextIvory,W/2,H-169);
    }
    const bool Available=P->Health && !P->FocusUnit && !P->Settings;
    const bool Speaking=Available && P->SpokenStep==GS->MendingStep &&
        P->SpokenSignal==GS->Signals && GetWorld()->GetTimeSeconds()<P->SaidUntil;
    const int32 Speaker=Available && !Speaking?GS->FindResident(P):INDEX_NONE;
    const bool AtNet=FVector::Dist2D(Here,Mending::Reel(1))<750;
    if(Available && GS->Signals>0 && AtNet)
        Clue=GS->MendingStep==0?TEXT("Nessa needs the blue line. Look under the painted boat north of here.") :
             GS->MendingStep==1?TEXT("The line runs to the brass crank beside the striped stall.") :
             TEXT("Seven pairs of rings. Seven fish for the children who came to the weddings.");
    if(Available && GS->MendingStep==1 && Ferry::Inside(Here*.01))
        Clue=TEXT("The line runs south to Nessa's stall. Wind it beside the fishing net.");
    if(Speaking) Clue=P->ResidentLine;

    else if(Speaker!=INDEX_NONE){
        const auto Prompt=FString::Printf(TEXT("G    Speak to %s"),Neighbours[Speaker].Name);
        if(OnRopewalk){
            Rect(Back,W/2-89,H-174,178,25);
            Center(Prompt,TextGold,W/2,H-170);
        }else Clue=Prompt;
    }
    if(Fold::Near(P)){
        Rect(Back,W/2-118,H-174,236,27);
        Center(TEXT("B    Read the marriage register"),TextGold,W/2,H-169);
    }
    if(!P->Settings && Mending::Reach(P,GS,GS->MendingStep)){
        const FString Action=GS->MendingStep==0?TEXT("E    Release Nessa's blue line"):TEXT("E    Wind the line and raise the catch");
        float Width,Height;
        GetTextSize(Action,Width,Height,Face);
        Rect(Back,(W-Width)/2-12,H-174,Width+24,Height+12);
        Center(Action,TextGold,W/2,H-168);
    }
    const bool Wading=P->Health && Undertow::Wading(P);
    const bool Returned=P->Health && GetWorld()->GetTimeSeconds()<P->ShoreUntil;
    if(Returned) Clue=P->bReachedBank?TEXT("The tide set you back on the bank."):TEXT("The current carried you back to the quay.");
    else if(Wading) Clue=TEXT("Undertow   /   Turn back towards dry ground.");
    if(Wading || Returned || OnRopewalk || Speaking || Speaker!=INDEX_NONE || !P->Health || P->FocusUnit || X>700 || Here.Size2D()>2200 || GS->Verdict){
        float TW,TH;
        GetTextSize(Clue,TW,TH,Face);
        Rect(Back,(W-TW)/2-12,H-208,TW+24,TH+12);
        Center(Clue,TextIvory,W/2,H-202);
    }
}

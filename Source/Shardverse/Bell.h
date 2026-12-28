#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "TideRules.h"
#include "Bell.generated.h"

UCLASS()
class ABellMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ABellMode();
    virtual void InitGame(const FString &, const FString &, FString &) override;
    virtual void BeginPlay() override;
};

UCLASS()
class ABellHUD : public AHUD
{
    GENERATED_BODY()
  public:
    UPROPERTY() TObjectPtr<class UFont> Face;
    UPROPERTY() TArray<TObjectPtr<class UTexture2D>> Runes;
    UPROPERTY() TObjectPtr<class UTexture2D> RegisterArt;
    virtual void DrawHUD() override;
};

UCLASS()
class ATidekeeper : public ACharacter
{
    GENERATED_BODY()
  public:
    ATidekeeper();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    UPROPERTY(Replicated) int32 Health = 100;
    UPROPERTY(Replicated) int32 Energy = 100;
    UPROPERTY(Replicated) int32 Seals = 0;
    UPROPERTY(Replicated) bool bWisp = false;
    UPROPERTY(Replicated) float Timers[4];
    UPROPERTY(Replicated) float LockUntil = 0;
    UPROPERTY() TObjectPtr<ATidekeeper> FocusUnit;
    void Greet();
    FString ResidentLine;
    int32 SpokenStep=-1,SpokenSignal=-1;
    double SaidUntil=-1;
    UFUNCTION(Server, Reliable) void Invoke(int32 Slot, ATidekeeper *Unit);
    UFUNCTION(NetMulticast, Unreliable) void Flash(int32 Slot, ATidekeeper *Unit);
    UPROPERTY() TObjectPtr<class USpringArmComponent> Boom;
    UPROPERTY(Replicated) int32 School = 0;
    UPROPERTY(Replicated) int32 Charge = 0;
    UPROPERTY(Replicated) TObjectPtr<ATidekeeper> Marked;
    UPROPERTY() TObjectPtr<ATidekeeper> Linked;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Gear;
    UPROPERTY() TObjectPtr<class UNiagaraSystem> Impact;
    UPROPERTY() TObjectPtr<class UAnimSequence> Melee[2];
    UPROPERTY() TObjectPtr<class UAnimMontage> MeleePose;
    int32 Shown = -1;
    float SlashStart = -1;
    int32 SlashHand = 0;
    void Equip();
    Tide::Clock Recovery;
    FVector Home;
    TArray<FVector,TInlineAllocator<5>> DryTrail;
    void CheckShore();
    UFUNCTION(Client, Reliable) void ClientShore(bool Nearby);
    double ShoreUntil=-1.;
    bool bReachedBank=false;
    float Wake = 0, RootUntil = 0, Bite = 0, Regen = 0;
    // Server-only perception. A disconnected player's pawn must not be retained.
    TWeakObjectPtr<ATidekeeper> HuntTarget;
    float NextSight = -1.f;
    void Simulate(float Delta);
    int UIStep=0,LookStep=5,Setting=0;
    bool Reading=false,ReversePage=false;
    bool Settings=false,ClassicTurning=false,AutoRun=false,ShowTimings=false;
    bool bThrottled=false;
    float ForegroundCap=45.f;
    bool bAppearanceChecked=false;
    bool bCameraReady=false;
    bool bCaptured=false;
    int SurveyStep=0;
    float NextTest=1,NextLog=0;
    void Controls();
};

UCLASS()
class ATideState : public AGameStateBase
{
    GENERATED_BODY()
  public:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing = OnTide) int32 Verdict = 0;
    UPROPERTY(Replicated) int32 Shards = 0;
    UPROPERTY(ReplicatedUsing = OnTide) int32 Names = 0;
    UPROPERTY(ReplicatedUsing = OnTide) int32 Signals = 0;
    UPROPERTY(ReplicatedUsing = OnTide) int32 MendingStep=0;
    UPROPERTY() TArray<TObjectPtr<AActor>> MendingViews;
    UPROPERTY() TArray<TObjectPtr<AActor>> SignalFires;
    FVector Stations[3]{};
    UPROPERTY() TObjectPtr<AActor> Memorial;
    FVector Witness() const;
    UPROPERTY() TObjectPtr<AActor> Causeway;
    UPROPERTY() TObjectPtr<AActor> Flood;
    bool bInvalidHistory=false;
    UPROPERTY(Replicated) bool bSaveFailure=false;
    UPROPERTY(Replicated) double ClockOrigin=0;
    UPROPERTY(Replicated) double NetOpenedAt=-1.;
    UPROPERTY() TObjectPtr<class ADirectionalLight> Sun;
    UPROPERTY() TObjectPtr<class ASkyLight> Sky;
    UPROPERTY() TObjectPtr<class AExponentialHeightFog> Fog;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Dome;
    UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> Lanterns;
    UPROPERTY() TArray<TObjectPtr<class USkeletalMeshComponent>> Residents;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> HandLights;
    UPROPERTY() TObjectPtr<class UAnimSequence> Walk;
    UPROPERTY() TObjectPtr<class UAnimSequence> Idle;
    UPROPERTY() TObjectPtr<class USoundWave> Toll;
    UPROPERTY() TObjectPtr<class UAudioComponent> Wash;
    double Stride=0,NextMix=0;
    int32 FindResident(const ATidekeeper* Visitor) const;
    void StartWatch(AActor* Streets);
    void UpdateWatch();
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> SignalSails;
    UFUNCTION(NetMulticast, Unreliable) void SoundBell(int32 Site);
    void UpdateSky();
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Rain;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Squall;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Soil;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> WetLane;
    void ShowRain();
    FString SavePath() const;
    bool Persist();
    UFUNCTION() void OnTide();
};

UCLASS()
class AQuayCrate : public AActor
{
    GENERATED_BODY()
public:
    AQuayCrate();
    virtual void BeginPlay() override;
};

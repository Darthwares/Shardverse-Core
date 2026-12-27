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
    UFUNCTION(Server, Reliable) void Invoke(int32 Slot, ATidekeeper *Unit);
    UFUNCTION(NetMulticast, Unreliable) void Flash(int32 Slot, ATidekeeper *Unit);
    UPROPERTY() TObjectPtr<class USpringArmComponent> Boom;
    UPROPERTY(Replicated) int32 School = 0;
    UPROPERTY(Replicated) int32 Charge = 0;
    UPROPERTY(Replicated) TObjectPtr<ATidekeeper> Marked;
    UPROPERTY() TObjectPtr<ATidekeeper> Linked;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Gear;
    int32 Shown = -1;
    void Equip();
    Tide::Clock Recovery;
    FVector Home;
    float Wake = 0, RootUntil = 0, Bite = 0, Regen = 0;
    void Simulate(float Delta);
    UPROPERTY() TArray<TObjectPtr<class USceneComponent>> Legs;
    float Stride=0;
    bool bCameraReady=false;
    bool bCaptured=false;
    float NextTest=1;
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
    UPROPERTY() TObjectPtr<AActor> Causeway;
    UPROPERTY() TObjectPtr<AActor> Flood;
    UPROPERTY(Replicated) bool bSaveFailure=false;
    FString SavePath() const;
    void Persist();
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

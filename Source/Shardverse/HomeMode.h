#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "HomeMode.generated.h"

UCLASS()
class AHomeState : public AGameStateBase
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated, BlueprintReadOnly, Category="Shardverse")
    FString WorldId;
    UPROPERTY(Replicated, BlueprintReadOnly, Category="Shardverse")
    FString WorldName;
    UPROPERTY(Replicated, BlueprintReadOnly, Category="Shardverse")
    FString SessionMode;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};

UCLASS()
class AHomeMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHomeMode();
    virtual void InitGameState() override;
};

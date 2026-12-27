#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HomeHUD.generated.h"

UCLASS()
class AHomeHUD : public AHUD
{
    GENERATED_BODY()
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    TSharedPtr<class SWidget> Preview;
};

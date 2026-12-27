#include "HomeHUD.h"
#include "HomeMode.h"
#include "ShardTheme.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void AHomeHUD::BeginPlay()
{
    Super::BeginPlay();
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    const FShardTheme Style;
    const auto* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");
    const float U = Style.Unit;
    using Role = FShardTheme::EText;
    TWeakObjectPtr<UWorld> Scene(GetWorld());
    const auto State = [Scene]() -> AHomeState* {
        return Scene.IsValid() ? Scene->GetGameState<AHomeState>() : nullptr;
    };
    Preview = SNew(SBorder)
        .Visibility(EVisibility::HitTestInvisible)
        .BorderImage(Brush).BorderBackgroundColor(Style.Night)
        .HAlign(HAlign_Center).VAlign(VAlign_Center)
        .Padding(3*U)
        [
            SNew(SBox).WidthOverride(620)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,3*U)
                [
                    SNew(STextBlock).Text(NSLOCTEXT("Shardverse","Brand","SHARDVERSE    /    HOME"))
                    .Font(Style.Font(Role::Caption)).ColorAndOpacity(Style.Gold)
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Font(Style.Font(Role::Title)).ColorAndOpacity(Style.Ivory)
                    .AutoWrapText(true).Text_Lambda([State]{
                        const auto* S = State();
                        return S && !S->WorldId.IsEmpty() ? FText::FromString(S->WorldName) :
                            NSLOCTEXT("Shardverse","Empty","Your first shard");
                    })
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,3*U,0,2*U)
                [
                    SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(Style.Panel).Padding(3*U)
                    [
                        SNew(STextBlock).Font(Style.Font(Role::Body)).ColorAndOpacity(Style.Mint)
                        .AutoWrapText(true).Text_Lambda([State]{
                            const auto* S = State();
                            if (!S || S->WorldId.IsEmpty()) return NSLOCTEXT("Shardverse","Setup","Create a home in the creator kit and stage a mode to preview it here.");
                            const FString& Mode = S->SessionMode;
                            const FString Label = Mode == TEXT("rpg") ? TEXT("Tab-target RPG") :
                                Mode == TEXT("arpg") ? TEXT("Action RPG") :
                                Mode == TEXT("strategy") ? TEXT("Strategy") :
                                Mode == TEXT("first-person") ? TEXT("First person") : TEXT("Racing");
                            return FText::FromString(FString::Printf(TEXT("%s    /    Private    /    PvP off"), *Label));
                        })
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Font(Style.Font(Role::Caption)).ColorAndOpacity(Style.Ivory)
                    .AutoWrapText(true).Text(NSLOCTEXT("Shardverse","Preview","Local preview only. Gameplay and travel are not available yet."))
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(Preview.ToSharedRef());
}
void AHomeHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Preview.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Preview.ToSharedRef());
    Preview.Reset();
    Super::EndPlay(Reason);
}

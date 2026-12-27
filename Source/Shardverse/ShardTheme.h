#pragma once
#include "CoreMinimal.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

struct FShardTheme
{
    enum class EText { Caption, Body, Title };
    const FLinearColor Night = FLinearColor::FromSRGBColor(FColor(10, 16, 36));
    const FLinearColor Panel = FLinearColor::FromSRGBColor(FColor(20, 33, 56));
    const FLinearColor Ivory = FLinearColor::FromSRGBColor(FColor(255, 241, 204));
    const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(246, 216, 152));
    const FLinearColor Mint = FLinearColor::FromSRGBColor(FColor(170, 255, 231));
    static constexpr float Unit = 8.f;
    TSharedPtr<const FCompositeFont> Family;

    FShardTheme()
    {
        const FString File = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Fonts/Expressway-Regular.ttf"));
        if (IFileManager::Get().FileExists(*File))
        {
            Family = MakeShared<FCompositeFont>(FName(TEXT("Regular")), File, EFontHinting::Default, EFontLoadingPolicy::Inline);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("Expressway unavailable. Using engine preview font."));
        }
    }
    FSlateFontInfo Font(EText Role) const
    {
        const int32 Size = Role == EText::Title ? 36 : Role == EText::Body ? 18 : 14;
        if (Family) return FSlateFontInfo(Family, Size, TEXT("Regular"));
        return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Size);
    }
};

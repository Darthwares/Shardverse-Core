#include "HomeMode.h"
#include "HomeHUD.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Net/UnrealNetwork.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Shardverse, "Shardverse");

void AHomeState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHomeState, WorldId);
    DOREPLIFETIME(AHomeState, WorldName);
    DOREPLIFETIME(AHomeState, SessionMode);
}

AHomeMode::AHomeMode()
{
    GameStateClass = AHomeState::StaticClass();
    HUDClass = AHomeHUD::StaticClass();
    DefaultPawnClass = nullptr;
    bStartPlayersAsSpectators = true;
}

void AHomeMode::InitGameState()
{
    Super::InitGameState();
    // Read the local host snapshot once. Never select a mode from client travel options.
    const FString Path = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Session.json"));
    const int64 Size = IFileManager::Get().FileSize(*Path);
    FString Text, Id, Label, Mode;
    TSharedPtr<FJsonObject> Data;
    FGuid Parsed;
    double Version = 0;
    const TArray<FString> Allowed{TEXT("first-person"), TEXT("strategy"), TEXT("arpg"), TEXT("rpg"), TEXT("racing")};
    if (Size < 1 || Size > 4096 || !FFileHelper::LoadFileToString(Text, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Data) || !Data.IsValid() ||
        !Data->TryGetNumberField(TEXT("version"), Version) || Version != 1 ||
        !Data->TryGetStringField(TEXT("id"), Id) ||
        !FGuid::ParseExact(Id, EGuidFormats::DigitsWithHyphens, Parsed) || !Parsed.IsValid() ||
        !Data->TryGetStringField(TEXT("name"), Label) || Label.IsEmpty() || Label.Len() > 48 ||
        !Data->TryGetStringField(TEXT("mode"), Mode) || !Allowed.Contains(Mode))
    {
        UE_LOG(LogTemp, Warning, TEXT("No valid host session. Shardverse is in preview only."));
        return;
    }
    AHomeState* State = CastChecked<AHomeState>(GameState);
    State->WorldId = Id;
    State->WorldName = Label;
    State->SessionMode = Mode;
}

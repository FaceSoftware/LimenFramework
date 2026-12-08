// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenLevelManagerSubsystem.h"

#include "GameMapsSettings.h"
#include "Developer/LimenLevelsDeveloperSettings.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"


bool ULimenLevelManagerSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	return ULimenLevelsDeveloperSettings::ShouldUseSubsystem();
}

void ULimenLevelManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

#if !WITH_EDITOR
	// In packaged builds, persist the configured initialization level as the game default map.
	UGameMapsSettings* Settings = GetMutableDefault<UGameMapsSettings>();
	if (const TSoftObjectPtr<UWorld> Level = ULimenLevelsDeveloperSettings::GetInitializationLevel(); !Level.IsNull())
	{
		Settings->SetGameDefaultMap(Level.GetLongPackageName());
		Settings->SaveConfig();
	}
#endif
}

void ULimenLevelManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

int32 ULimenLevelManagerSubsystem::GetIndexOfGameLevel(const UWorld* InLevel)
{
	check(InLevel != nullptr);
	return ULimenLevelsDeveloperSettings::GetGameLevelIndex(InLevel);
}

bool ULimenLevelManagerSubsystem::OpenInitializationLevel()
{
	const TSoftObjectPtr<UWorld> Level = ULimenLevelsDeveloperSettings::GetInitializationLevel();
	if (Level.IsNull()) return false;

	const UWorld* LevelPtr = Level.LoadSynchronous();
	OpenOfflineLevel_Internal(LevelPtr->GetMapName());
	return true;
}

void ULimenLevelManagerSubsystem::OpenMainMenu()
{
	const TSoftObjectPtr<UWorld> Level = ULimenLevelsDeveloperSettings::GetMainMenuLevel();
	if (Level.IsNull()) return;

	const FString LevelPath = Level.ToSoftObjectPath().GetLongPackageName();
	OpenOfflineLevel_Internal(LevelPath);
}

void ULimenLevelManagerSubsystem::OpenGameEndLevel()
{
	const TSoftObjectPtr<UWorld> Level = ULimenLevelsDeveloperSettings::GetGameEndLevel();
	if (Level.IsNull()) return;

	const FString LevelPath = Level.ToSoftObjectPath().GetLongPackageName();
	OpenOfflineLevel_Internal(LevelPath);
}

void ULimenLevelManagerSubsystem::OpenGameLevel(const ELevelOpenContext Context, const int32 Index, const FString Options)
{
	if (!IsGameLevelIndexValid(Index)) return;

	const TSoftObjectPtr<UWorld> Level = ULimenLevelsDeveloperSettings::GetGameLevel(Index);
	OpenLevel(Level, Context, Options);
}

void ULimenLevelManagerSubsystem::OpenLevel(const TSoftObjectPtr<UWorld> Level, const ELevelOpenContext Context, const FString Options)
{
	const FString LevelPath = Level.ToSoftObjectPath().GetLongPackageName();
	switch (Context)
	{
	case ELevelOpenContext::Local:
		OpenOfflineLevel_Internal(LevelPath, Options);
		break;
	case ELevelOpenContext::Connect:
		ConnectToServer_Internal(LevelPath, Options);
		break;
	case ELevelOpenContext::Server:
		OpenServerLevel_Internal(LevelPath, Options);
		break;
	}
}

void ULimenLevelManagerSubsystem::OpenLevelWithGameMode(const TSoftObjectPtr<UWorld> Level, const ELevelOpenContext Context, const TSubclassOf<AGameModeBase> GameMode, FString Options)
{
	if (GameMode)
	{
		Options += FString::Printf(TEXT("?game=%s"), *GameMode->GetPathName());
	}
	OpenLevel(Level, Context, Options);
}

void ULimenLevelManagerSubsystem::RedoLastLevelTravel()
{
	UGameInstance* GameInstance = GetGameInstance();
	check(GameInstance)
	
	// Replay the last travel URL; dedicated servers use ServerTravel, clients use ClientTravel.
	const FString LastTravelURL = GameInstance->GetWorldContext()->LastURL.ToString();
	if (IsRunningDedicatedServer())
	{
		verify(GetWorld()->ServerTravel(LastTravelURL, false, false))
	}
	else
	{
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		check(PC)
		
		PC->ClientTravel(LastTravelURL, TRAVEL_Absolute, false);
	}
	
}

bool ULimenLevelManagerSubsystem::IsGameLevelIndexValid(const int32 Index) const
{
	const ULimenLevelsDeveloperSettings* Settings = GetDefault<ULimenLevelsDeveloperSettings>();
	check(Settings != nullptr);
	return Settings->IsGameLevelIndexValid(Index);
}

int32 ULimenLevelManagerSubsystem::GetGameLevelIndex(const UWorld* InLevel) const
{
	return ULimenLevelsDeveloperSettings::GetGameLevelIndex(InLevel);
}

void ULimenLevelManagerSubsystem::OpenServerLevel_Internal(const FString& LevelName, const FString& Options)
{
	GetWorld()->ServerTravel(LevelName + "?listen"+ Options , false, false);
}

void ULimenLevelManagerSubsystem::ConnectToServer_Internal(const FString& IPAddress, const FString& Options)
{
	GetWorld()->GetFirstPlayerController()->ClientTravel(IPAddress + Options, TRAVEL_Absolute, false);
}

void ULimenLevelManagerSubsystem::OpenOfflineLevel_Internal(const FString& LevelName, const FString& Options)
{
	UGameplayStatics::OpenLevel(this, FName(LevelName), true, Options);
}

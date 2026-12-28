// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenLevelManagerSubsystem.h"

#include "GameMapsSettings.h"
#include "Developer/LimenLevelsDeveloperSettings.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

DEFINE_LOG_CATEGORY_STATIC(LogLimenLevels, Log, All);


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

	const FString LevelPath = Level.ToSoftObjectPath().GetLongPackageName();
	if (!FPackageName::DoesPackageExist(LevelPath))
	{
		UE_LOG(LogLimenLevels, Warning, TEXT("OpenInitializationLevel: map '%s' does not exist."), *Level.ToString());
		return false;
	}

	OpenOfflineLevel_Internal(LevelPath);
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
	FString TravelOptions = Options;
	TravelOptions.RemoveFromStart(TEXT("?"));
	switch (Context)
	{
	case ELevelOpenContext::Local:
		OpenOfflineLevel_Internal(LevelPath, TravelOptions);
		break;
	case ELevelOpenContext::Connect:
		UE_LOG(LogLimenLevels, Warning, TEXT("OpenLevel: the Connect context cannot open level '%s'. Use ConnectToServer with a server address instead."), *LevelPath);
		break;
	case ELevelOpenContext::Server:
		OpenServerLevel_Internal(LevelPath, TravelOptions);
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

void ULimenLevelManagerSubsystem::ConnectToServer(const FString& Address, const FString& Options)
{
	if (Address.IsEmpty())
	{
		UE_LOG(LogLimenLevels, Warning, TEXT("ConnectToServer: the server address is empty."));
		return;
	}

	const UWorld* World = GetWorld();
	if (!World || !World->GetFirstPlayerController())
	{
		UE_LOG(LogLimenLevels, Warning, TEXT("ConnectToServer: no player controller available to connect to '%s'."), *Address);
		return;
	}

	FString TravelOptions = Options;
	TravelOptions.RemoveFromStart(TEXT("?"));
	ConnectToServer_Internal(Address, TravelOptions);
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
	FString TravelURL = LevelName + TEXT("?listen");
	if (!Options.IsEmpty())
	{
		TravelURL += TEXT("?") + Options;
	}
	GetWorld()->ServerTravel(TravelURL, false, false);
}

void ULimenLevelManagerSubsystem::ConnectToServer_Internal(const FString& IPAddress, const FString& Options)
{
	FString TravelURL = IPAddress;
	if (!Options.IsEmpty())
	{
		TravelURL += TEXT("?") + Options;
	}
	GetWorld()->GetFirstPlayerController()->ClientTravel(TravelURL, TRAVEL_Absolute, false);
}

void ULimenLevelManagerSubsystem::OpenOfflineLevel_Internal(const FString& LevelName, const FString& Options)
{
	UGameplayStatics::OpenLevel(this, FName(LevelName), true, Options);
}

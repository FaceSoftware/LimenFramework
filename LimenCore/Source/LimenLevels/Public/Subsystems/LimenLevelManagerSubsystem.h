// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LimenLevelManagerSubsystem.generated.h"


class AGameModeBase;
enum ETravelType : int;

/**
 * @brief Dynamic delegate broadcast with the world that was loaded after a travel.
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FLevelLoadedDelegate, UWorld*, LoadedLevel);

/**
 * @brief Context describing how a level should be opened.
 */
UENUM(BlueprintType)
enum class ELevelOpenContext : uint8
{
	/** @brief Open the map locally for offline play. */
	Local,
	/** @brief Unsupported for level-based opening (logs a warning); use ULimenLevelManagerSubsystem::ConnectToServer. */
	Connect,
	/** @brief Change the level on an existing server (server travel). */
	Server,
};

/**
 * @brief Game instance subsystem that opens levels according to the
 * LimenLevels developer settings (initialization, main menu, game end and game levels).
 */
UCLASS()
class LIMENLEVELS_API ULimenLevelManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * @brief Gets the configured game level index of a world.
	 * @param InLevel World to look up.
	 * @return The index in the configured game levels, or INDEX_NONE if not found.
	 */
	static int32 GetIndexOfGameLevel(const UWorld* InLevel);

	/** @brief Only creates this subsystem when enabled in the developer settings. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	/** @brief Applies the initialization level as the game default map (non-editor builds). */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Cleans up subsystem state. */
	virtual void Deinitialize() override;

	/**
	 * @brief Opens the configured initialization level offline.
	 * @return True if the level was opened, false if no initialization level is configured
	 * or the configured map cannot be loaded.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	bool OpenInitializationLevel();
	/** @brief Opens the configured main menu level offline. */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	void OpenMainMenu();
	/** @brief Opens the configured game end level offline. */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	void OpenGameEndLevel();
	/**
	 * @brief Opens a configured game level by index.
	 * @param Context How to open the level (local or server travel; Connect is unsupported).
	 * @param Index Index into the configured game levels array.
	 * @param Options Additional URL options appended to the travel URL, with or without a leading '?'.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	void OpenGameLevel(ELevelOpenContext Context = ELevelOpenContext::Local, const int32 Index = 0, FString Options = TEXT(""));
	/**
	 * @brief Opens an arbitrary level in the given context.
	 * @param Level Level to open.
	 * @param Context How to open the level (local or server travel; Connect is unsupported).
	 * @param Options Additional URL options appended to the travel URL, with or without a leading '?'.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	void OpenLevel(TSoftObjectPtr<UWorld> Level, ELevelOpenContext Context = ELevelOpenContext::Local, FString Options = TEXT(""));
	/**
	 * @brief Opens an arbitrary level with a specific game mode override.
	 * @param Level Level to open.
	 * @param Context How to open the level (local or server travel; Connect is unsupported).
	 * @param GameMode Optional game mode class appended to the travel URL as ?game=.
	 * @param Options Additional URL options appended to the travel URL, with or without a leading '?'.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	void OpenLevelWithGameMode(TSoftObjectPtr<UWorld> Level, ELevelOpenContext Context = ELevelOpenContext::Local, TSubclassOf<AGameModeBase> GameMode = nullptr, FString Options = TEXT(""));
	/**
	 * @brief Client-travels the first player controller to a server.
	 * @param Address Server address; nothing happens if empty.
	 * @param Options Additional URL options appended to the travel URL, with or without a leading '?'.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	void ConnectToServer(const FString& Address, const FString& Options);
	/** @brief Re-travels to the last level URL used by this world context. */
	UFUNCTION(BlueprintCallable, Category="Limen|Levels")
	void RedoLastLevelTravel();

	/**
	 * @brief Checks whether an index is valid for the configured game levels.
	 * @param Index Index to validate.
	 * @return True if the index is within bounds.
	 */
	bool IsGameLevelIndexValid(const int32 Index) const;
	
	/**
	 * @brief Gets the configured game level index of a world.
	 * @param InLevel World to look up.
	 * @return The index in the configured game levels, or INDEX_NONE if not found.
	 */
	int32 GetGameLevelIndex(const UWorld* InLevel) const;

private:
	/** @brief Performs a server travel to the given level as a listen server. */
	void OpenServerLevel_Internal(const FString& LevelName, const FString& Options = TEXT(""));
	/** @brief Client-travels to the given server address. */
	void ConnectToServer_Internal(const FString& IPAddress, const FString& Options = TEXT(""));
	/** @brief Opens the level offline via UGameplayStatics::OpenLevel. */
	void OpenOfflineLevel_Internal(const FString& LevelName, const FString& Options = TEXT(""));
};

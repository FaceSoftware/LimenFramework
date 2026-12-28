// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenLevelsDeveloperSettings.generated.h"

/**
 * @brief Project settings defining the levels used by the Limen level flow.
 * Holds the initialization, main menu, game end and ordered game levels,
 * plus a toggle for whether the level manager subsystem should be created.
 */
UCLASS(Config="Limen", DefaultConfig)
class LIMENLEVELS_API ULimenLevelsDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** @brief Returns the configured initialization level. */
	static TSoftObjectPtr<UWorld> GetInitializationLevel();
	/** @brief Returns the configured main menu level. */
	static TSoftObjectPtr<UWorld> GetMainMenuLevel();
	/** @brief Returns the configured game end level. */
	static TSoftObjectPtr<UWorld> GetGameEndLevel();
	/**
	 * @brief Returns the game level at the given index.
	 * @param Index Index into the configured game levels array.
	 */
	static TSoftObjectPtr<UWorld> GetGameLevel(const int32 Index);
	/**
	 * @brief Finds the index of a game level by its soft object path.
	 * @param Level Path to look up in the configured game levels.
	 * @return The matching index, or INDEX_NONE if not configured as a game level.
	 */
	static int32 GetGameLevelIndex(const FSoftObjectPath& Level);
	/**
	 * @brief Finds the index of a game level by its world instance.
	 * @param Level World to look up in the configured game levels.
	 * @return The matching index, or INDEX_NONE if not configured as a game level.
	 */
	static int32 GetGameLevelIndex(const UWorld* Level);
	/**
	 * @brief Checks whether an index is valid for the configured game levels.
	 * @param Index Index to validate.
	 * @return True if the index is within the game levels array bounds.
	 */
	static bool IsGameLevelIndexValid(const int32 Index);
	/** @brief Returns whether the level manager subsystem should be created. */
	static bool ShouldUseSubsystem();

public:	
	/** @brief Sets the settings category and defaults. */
	ULimenLevelsDeveloperSettings();
	/** @brief Returns the settings container name ("Project"). */
	virtual FName GetContainerName() const override;
#if WITH_EDITOR
	/** @brief Returns the section display text for the settings UI. */
	virtual FText GetSectionText() const override;
#endif


protected:
	/** @brief Whether the level manager subsystem should be created at runtime. */
	UPROPERTY(EditAnywhere, Config, Category="Limen")
	bool bUseSubsystem;
	
	/** @brief Level loaded first during startup. */
	UPROPERTY(EditAnywhere, Config,Category="Limen")
	TSoftObjectPtr<UWorld> InitializationLevel;
	
	/** @brief Main menu level of the game. */
	UPROPERTY(EditAnywhere, Config,Category="Limen")
	TSoftObjectPtr<UWorld> MainMenuLevel;
	
	/** @brief Level shown when the game ends. */
	UPROPERTY(EditAnywhere, Config,Category="Limen")
	TSoftObjectPtr<UWorld> GameEndLevel;
	
	/** @brief Ordered list of playable game levels. */
	UPROPERTY(EditAnywhere, Config,Category="Limen")
	TArray<TSoftObjectPtr<UWorld>> GameLevels;
};

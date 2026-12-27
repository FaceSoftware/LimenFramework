// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LimenGameSaveSubsystem.generated.h"


enum class ESaveState : uint8;
class ULimenGenericModalWidget;
struct FActorsInitializedParams;
class ULimenSaveSubsystem;
class ULimenGameSaveData;
struct FActorSaveData;

DECLARE_MULTICAST_DELEGATE(FGameSaveDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGameSaveState, ESaveState, SaveState);

/**
 * @brief GameInstance subsystem that manages saving and loading.
 *
 * - Serializes ULimenSavesHandler instances into ULimenGameSaveData.
 * - Owns the active ULimenGameSaveData and provides async save/load.
 * - Exposes delegates for save/load state changes.
 *
 * Notes:
 * - ILimenSaveObjectInterface methods are final: subsystem is always save/load eligible.
 * - Handlers are created as temporary objects and destroyed after serialization.
 * - Uses developer settings to resolve save handlers and modal error handling.
 */

UCLASS()
class LIMENGAMESAVES_API ULimenGameSaveSubsystem : public UGameInstanceSubsystem, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:	
	/** Broadcast after saved game data has been loaded successfully. */
	FGameSaveDelegate OnGameDataLoaded;
	/** Broadcast whenever the save/load operation state changes. */
	UPROPERTY(BlueprintAssignable)
	FGameSaveState OnGameSaveStateChanged;
	
	/** Creates the subsystem with empty load state. */
	ULimenGameSaveSubsystem();
	/** Initializes save dependencies and load hooks, scheduling the PIE auto-load when enabled. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** Stops ongoing operation state and unregisters world delegates. */
	virtual void Deinitialize() override;
	
	/** Saves the current game using the caller to identify its world. */
	UFUNCTION(BlueprintCallable, Category="Limen|Game Saves", meta=(WorldContext="Caller"))
	void SaveCurrentGame(UObject* Caller);
	/** Loads the current game using the caller to identify its world. */
	UFUNCTION(BlueprintCallable, Category="Limen|Game Saves", meta=(WorldContext="Caller"))
	void LoadCurrentGame(UObject* Caller);

	/** Saves the current game in the specified world, or the subsystem world if null. */
	void SaveCurrentGame(UWorld* InWorld);
	/** Loads the current game in the specified world, or the subsystem world if null. */
	void LoadCurrentGame(UWorld* InWorld);

	/** Defers loading until actors in the next initialized map are ready. */
	UFUNCTION(BlueprintCallable, Category="Limen|Game Saves", meta=(WorldContext="Caller"))
	virtual void ScheduleGameLoadOnMapChange();

	/**
	 * @brief Checks if the subsystem has loaded data into the current world.
	 * @return True if the data was loaded, false if not.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Game Saves")
	bool HasLoadedGameData() const;
	/**
	 * @brief Checks if a save file exists.
	 * @return True if it exists, false if it does not.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Game Saves")
	bool DoesSavedDataExist() const;

	/** Deletes the game's configured save slot. */
	UFUNCTION(BlueprintCallable, Category="Limen|Game Saves")
	void DeleteGameSave();

	/** Indicates whether this subsystem participates in save serialization. */
	virtual bool ShouldSaveData() const override;
	/** Indicates whether this subsystem participates in save restoration. */
	virtual bool ShouldLoadData() const override;
	/** Save-interface callback invoked before subsystem data is serialized. */
	virtual void PreDataSaved() override;
	/** Save-interface callback invoked after subsystem data is serialized. */
	virtual void PostDataSaved() override;
	/** Save-interface callback invoked before subsystem data is restored. */
	virtual void PreDataLoaded() override;
	/** Save-interface callback invoked after subsystem data is restored. */
	virtual void PostDataLoaded() override;
	/** Returns this subsystem's stable identifier for save records. */
	virtual FName GetUniqueDeterministicId() const override;

	/** Returns the currently held game save payload, if any. */
	UFUNCTION(BlueprintCallable)
	const ULimenGameSaveData* GetCurrentGameSaveData() const;
	/** Returns whether loading has been scheduled for a map change. */
	UFUNCTION(BlueprintCallable)
	bool IsGameLoadScheduled() const;

protected:
	/** Handles completion of the underlying asynchronous save operation. */
	void DataSaved(const FString& SaveName, const int32 UserIndex, const bool bSuccess);
	
private:
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FLimenGameSaveTestAccess;
#endif
	/** Save slot name used for game progress. */
	static const FString SaveDataName;
	/** Save folder prefix used for game progress. */
	static const FString GameSaveDataFolder;
	
	/** World currently targeted by save/load operations. */
	TWeakObjectPtr<UWorld> World;
	/** Save payload being read or written. */
	TStrongObjectPtr<ULimenGameSaveData> CurrentGameSaveData;
	/** Previous payload retained for recovery if saving fails. */
	TStrongObjectPtr<ULimenGameSaveData> PreviousGameSaveData;
	/** Save subsystem used to perform persistence operations. */
	TWeakObjectPtr<ULimenSaveSubsystem> SaveSubsystem;

	/** Whether data has been applied to the current world. */
	bool bHasLoadedGameData;
	/** Whether loading is pending until the next map change. */
	bool bShouldLoadGameOnMapChange;
	/** Whether a save/load operation is currently in progress. */
	bool bSaveInProgress = false;
	/** Whether this subsystem has completed deinitialization. */
	bool bIsDeinitialized = false;

	/** Current operation state exposed to listeners. */
	ESaveState CurrentSaveState;

	/** Serializes the active payload through the save subsystem. */
	void SaveToCurrentSaveData();
	/** Loads the persisted payload into the active save data object. */
	void LoadToCurrentSaveData();

	/** Creates and initializes configured handlers for collecting data. */
	bool InitializeHandlersForSaving();
	/** Creates and initializes configured handlers for restoring data. */
	bool InitializeHandlersForLoading();

	/** Responds when world actors are initialized, including deferred auto-load. */
	void OnWorldActorsInitialized(const FActorsInitializedParams& InitializationParams);

	/** Handles dismissal of the load-failure modal. */
	UFUNCTION()
	void FailedToLoadDataModalDismissed(ULimenGenericModalWidget* ModalWidget, bool bAccepted);
	/** Handles dismissal of the save-failure modal. */
	UFUNCTION()
	void FailedToSaveDataModalDismissed(ULimenGenericModalWidget* ModalWidget, bool bAccepted);

	/** Displays the configured modal for a save failure. */
	void DisplaySaveErrorModal();
};

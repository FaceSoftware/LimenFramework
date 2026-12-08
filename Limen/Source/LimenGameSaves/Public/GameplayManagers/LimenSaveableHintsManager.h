// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayManagers/LimenHintsManager.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "LimenSaveableHintsManager.generated.h"

/** Hints manager that persists its active hint classes through the save interface. */
UCLASS()
class LIMENGAMESAVES_API ALimenSaveableHintsManager : public ALimenHintsManager, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	/** Initializes save integration when the actor begins play. */
	virtual void BeginPlay() override;

	/** Indicates whether the hints manager should participate in saving. */
	virtual bool ShouldSaveData() const override;
	/** Indicates whether saved hints should be restored to this manager. */
	virtual bool ShouldLoadData() const override;
	/** Save-interface callback invoked immediately before hint data is saved. */
	virtual void PreDataSaved() override;
	/** Save-interface callback invoked after hint data is saved. */
	virtual void PostDataSaved() override;
	/** Save-interface callback invoked immediately before hint data is loaded. */
	virtual void PreDataLoaded() override;
	/** Save-interface callback invoked after hint data is loaded. */
	virtual void PostDataLoaded() override;
	/** Returns this manager's stable identifier for save records. */
	virtual FName GetUniqueDeterministicId() const override;

private:
	/** Soft class paths for hints retained in the saved game. */
	UPROPERTY(SaveGame)
	TArray<FSoftClassPath> SavedHintClasses;

	/** Restores the saved hint classes to the hints manager. */
	void LoadSavedHints();
	/** Captures the current hints for persistence. */
	void SaveHints();
	/** Registers cleanup for hints that are no longer valid. */
	void SetupRemoveStaleHints();
};

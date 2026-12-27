// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayManager.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "LimenObjective.generated.h"

class ULimenObjectiveDataAsset;
class ALimenBaseCharacter;
class ALimenBasePlayerController;

/** @brief Lifecycle state of an objective. */
UENUM(BlueprintType)
enum class EObjectiveState : uint8
{
	/** @brief Objective has not yet started. */
	NotStarted,
	/** @brief Objective is currently active. */
	InProgress,
	/** @brief Objective has been completed. */
	Completed,
	/** @brief Objective cannot be completed. */
	Impossible,
};

USTRUCT(BlueprintType)
struct LIMENOBJECTIVES_API FObjectiveData
{
	GENERATED_BODY()

	/** @brief Stable identifier for this objective. */
	UPROPERTY(EditDefaultsOnly, SaveGame)
	FName UniqueName;
	
	/** @brief Display title of the objective. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, SaveGame)
	FText Title;

	/** @brief Display description of the objective. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, SaveGame)
	FText Description;

	/** @brief Current lifecycle state. */
	UPROPERTY(BlueprintReadWrite, SaveGame)
	EObjectiveState State = EObjectiveState::NotStarted;

	/** @brief Current objective progress value. */
	UPROPERTY(BlueprintReadWrite, SaveGame)
	float CurrentProgress = 0.f;

	/** @brief Progress value required for completion. */
	UPROPERTY(BlueprintReadWrite, SaveGame)
	float MaxProgress = 0.f;

	/** @brief Copies all objective data fields from another value. */
	void operator=(const FObjectiveData& Other);
};

/** @brief Delegate carrying an objective and its updated data. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FObjectiveDataDelegate, ALimenObjective*, Objective, const FObjectiveData&, NewData);

/** @brief Base actor representing a player-bound, saveable objective. */
UCLASS(Abstract, Blueprintable)
class LIMENOBJECTIVES_API ALimenObjective : public ALimenGameplayManager, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:	
	/** @brief Broadcast when the objective's data changes. */
	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category="Limen|Objectives")
	FObjectiveDataDelegate OnObjectiveUpdated;

	/** @brief Broadcast when the objective is added for a player. */
	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category="Limen|Objectives")
	FObjectiveDataDelegate OnObjectiveAdded;

	/** @brief Broadcast when the objective is completed. */
	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category="Limen|Objectives")
	FObjectiveDataDelegate OnObjectiveCompleted;

	/** @brief Broadcast after objective data has been loaded. */
	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category="Limen|Objectives")
	FObjectiveDataDelegate OnObjectiveLoaded;

	/** @brief Broadcast when objective progress is reset. */
	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category="Limen|Objectives")
	FObjectiveDataDelegate OnObjectiveReset;

	/** @brief Creates the objective actor. */
	ALimenObjective();
	
	/** @brief Binds this objective to a player controller and pawn. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Limen|Objectives")
	void BindToPlayer(APlayerController* PlayerController, APawn* Pawn);
	/** @brief Binds this objective to the current player. */
	void BindToCurrentPlayer();

	/** @brief Returns the current objective data. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objectives")
	const FObjectiveData& GetObjectiveData() const;

	/** @brief Returns the player controller bound to this objective. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objectives")
	APlayerController* GetBoundPlayerController() const;
	
	/** @brief Returns the pawn bound to this objective. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objectives")
	APawn* GetBoundPawn() const;

	/** @brief Loads objective data and associates it with the specified player. */
	void LoadObjectiveForPlayer(APlayerController* PlayerController, APawn* Pawn, const FObjectiveData& NewData);
	
	/** @brief Returns whether this objective has been completed. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objectives")
	bool IsCompleted() const;

	/** @brief Returns the current objective data. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objectives")
	const FObjectiveData& GetData() const;

	/** @brief Resets objective progress and state. */
	void ResetObjective();

#pragma region ILimenSaveObjectInterface

	/** @brief Indicates whether this objective should be included when saving. */
	virtual bool ShouldSaveData() const override;
	/** @brief Indicates whether saved data can be loaded into this objective. */
	virtual bool ShouldLoadData() const override;
	/** @brief Pre-save hook for objective data. */
	virtual void PreDataSaved() override;
	/** @brief Post-save hook for objective data. */
	virtual void PostDataSaved() override;
	/** @brief Pre-load hook for objective data. */
	virtual void PreDataLoaded() override;
	/** @brief Post-load hook for objective data. */
	virtual void PostDataLoaded() override;
	/** @brief Returns the stable identifier used to match saved objective data. */
	virtual FName GetUniqueDeterministicId() const override;

#pragma endregion
	
protected:
	/** @brief Stable identifier configured for this objective class. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	FName UniqueName;
	
	/** @brief Default display title for this objective. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	FText Title;

	/** @brief Default display description for this objective. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	FText Description;
	
	/** @brief Marks the objective as completed. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objectives")
	void CompleteObjective();

	/** @brief Sets non-negative progress values and notifies of the change. Ignored once completed; never completes the objective. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objectives")
	void SetObjectiveProgress(float NewCurrentProgress, float NewMaxProgress);

	/** @brief Blueprint hook invoked when objective data changes. */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Objectives")
	void ObjectiveDataChanged(const FObjectiveData& NewData);
	/** @brief Native default implementation of the data-changed hook. */
	virtual void ObjectiveDataChanged_Implementation(const FObjectiveData& NewData) {}
	
	/** @brief Blueprint hook invoked when the objective starts for a player, after OnObjectiveAdded is broadcast. */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Objectives")
	void ObjectiveStarted(APlayerController* PlayerController, APawn* Pawn);
	/** @brief Native default implementation of the objective-started hook. */
	virtual void ObjectiveStarted_Implementation(APlayerController* PlayerController, APawn* Pawn) {}

	/** @brief Blueprint hook invoked when the objective completes for a player. */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Objectives")
	void ObjectiveCompleted(APlayerController* PlayerController, APawn* Pawn);
	/** @brief Native default implementation of the objective-completed hook. */
	virtual void ObjectiveCompleted_Implementation(APlayerController* PlayerController, APawn* Pawn) {}

	/** @brief Starts the objective actor's gameplay behavior. */
	virtual void Start() override;
	
private:	
	/** @brief Player controller currently associated with this objective. */
	UPROPERTY()
	TObjectPtr<APlayerController> BoundPlayerController;

	/** @brief Pawn currently associated with this objective. */
	UPROPERTY()
	TObjectPtr<APawn> BoundPawn;

	/** @brief Objective state persisted by the save system. */
	UPROPERTY(SaveGame)
	FObjectiveData ObjectiveData;
};

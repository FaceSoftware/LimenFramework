// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Components/LimenObjectiveComponent.h"
#include "Managers/LimenObjective.h"
#include "LimenObjectiveTestTypes.generated.h"

/** @brief Objective test double that counts lifecycle callbacks. */
UCLASS(Transient)
class ALimenTestObjective : public ALimenObjective
{
	GENERATED_BODY()

public:
	/** @brief Sets stable authored identity and display text for assertions. */
	ALimenTestObjective()
	{
		UniqueName = TEXT("TestObjective");
		Title = FText::FromString(TEXT("Test title"));
		Description = FText::FromString(TEXT("Test description"));
	}

	/** @brief Invokes the protected completion path for lifecycle tests. */
	void CompleteForTest() { CompleteObjective(); }
	/** @brief Invokes the protected progress mutator. */
	void SetProgressForTest(float Current, float Max) { SetObjectiveProgress(Current, Max); }
	/** @brief Whether the objective completes itself from the objective-start callback. */
	bool bCompleteOnStart = false;
	/** @brief Number of times the data-changed callback has run. */
	int32 DataChangedCount = 0;
	/** @brief Number of times the objective-start callback has run. */
	int32 StartedCount = 0;
	/** @brief Number of times the objective-completed callback has run. */
	int32 CompletedCount = 0;

protected:
	/** @brief Counts starts delivered by the base objective lifecycle. */
	virtual void ObjectiveStarted_Implementation(APlayerController* Controller, APawn* Pawn) override
	{
		++StartedCount;
		if (bCompleteOnStart)
		{
			CompleteObjective();
		}
	}
	/** @brief Counts completions delivered by the base objective lifecycle. */
	virtual void ObjectiveCompleted_Implementation(APlayerController* Controller, APawn* Pawn) override { ++CompletedCount; }
	/** @brief Counts data changes delivered by the base objective. */
	virtual void ObjectiveDataChanged_Implementation(const FObjectiveData& NewData) override { ++DataChangedCount; }
};

/** @brief Objective component test double exposing the protected untracking paths. */
UCLASS(Transient)
class ULimenTestObjectiveComponent : public ULimenObjectiveComponent
{
	GENERATED_BODY()

public:
	/** @brief Invokes the protected single-objective untracking path. */
	void UntrackForTest(ALimenObjective* Objective) { UntrackObjective(Objective); }
	/** @brief Invokes the protected untrack-all path. */
	void ResetForTest() { ResetObjectives(); }
};

/** @brief Records objective and component delegate broadcasts. */
UCLASS(Transient)
class ULimenObjectiveTestListener : public UObject
{
	GENERATED_BODY()

public:
	/** @brief Component that tracks objectives when they are added, mirroring the objectives manager. */
	UPROPERTY()
	TObjectPtr<ULimenObjectiveComponent> TrackingComponent;

	/** @brief Objective added and completed events in the order received. */
	TArray<FName> Events;
	/** @brief State carried by the last objective-added broadcast. */
	EObjectiveState AddedState = EObjectiveState::NotStarted;
	/** @brief Data carried by the last objective-updated broadcast. */
	FObjectiveData UpdatedData;
	int32 UpdatedCount = 0;
	int32 ComponentUpdatedCount = 0;
	int32 ComponentCompletedCount = 0;
	int32 LoadedCount = 0;
	int32 UntrackedCount = 0;

	UFUNCTION()
	void ObjectiveAdded(ALimenObjective* Objective, const FObjectiveData& NewData)
	{
		Events.Add(TEXT("Added"));
		AddedState = NewData.State;
		if (TrackingComponent != nullptr)
		{
			TrackingComponent->TrackObjective(Objective);
		}
	}

	UFUNCTION()
	void ObjectiveCompleted(ALimenObjective* Objective, const FObjectiveData& NewData) { Events.Add(TEXT("Completed")); }

	UFUNCTION()
	void ObjectiveUpdated(ALimenObjective* Objective, const FObjectiveData& NewData)
	{
		++UpdatedCount;
		UpdatedData = NewData;
	}

	UFUNCTION()
	void ComponentObjectiveUpdated(ALimenObjective* Objective) { ++ComponentUpdatedCount; }

	UFUNCTION()
	void ComponentObjectiveCompleted(ALimenObjective* Objective) { ++ComponentCompletedCount; }

	UFUNCTION()
	void ComponentObjectivesLoaded(ULimenObjectiveComponent* ObjectiveComponent) { ++LoadedCount; }

	UFUNCTION()
	void ComponentObjectiveUntracked(ALimenObjective* Objective) { ++UntrackedCount; }
};
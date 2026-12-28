// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Managers/LimenObjective.h"
#include "LimenObjectiveComponent.generated.h"


/** @brief Delegate carrying an objective whose state or tracking status changed. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FObjectiveUpdate, ALimenObjective*, Objective);
/** @brief Delegate carrying the component after its objectives have been loaded. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FObjectiveComponentUpdate, ULimenObjectiveComponent*, ObjectiveComponent);

/** @brief Tracks objectives for an owning actor and exposes objective lifecycle events. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENOBJECTIVES_API ULimenObjectiveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when a new objective is added to this component. */
	UPROPERTY(BlueprintAssignable)
	FObjectiveUpdate OnNewObjectiveAdded;
	/** @brief Broadcast when a tracked objective's data changes. */
	UPROPERTY(BlueprintAssignable)
	FObjectiveUpdate OnObjectiveUpdated;
	/** @brief Broadcast when a tracked objective is completed. */
	UPROPERTY(BlueprintAssignable)
	FObjectiveUpdate OnObjectiveCompleted;
	
	/** @brief Broadcast after objectives have been loaded into the component. */
	UPROPERTY(BlueprintAssignable)
	FObjectiveComponentUpdate OnObjectivesLoaded;

	/** @brief Broadcast when an objective is no longer tracked. */
	UPROPERTY(BlueprintAssignable)
	FObjectiveUpdate OnObjectivesUntracked;
	
	/** @brief Creates the objective component. */
	ULimenObjectiveComponent();

	/** @brief Begins tracking an objective, returning whether it was newly added. */
	bool TrackObjective(ALimenObjective* NewObjective);
	/** @brief Tests whether the specified objective is currently tracked. */
	bool IsTrackingObjective(ALimenObjective* Test) const;

	/** @brief Replaces tracked objectives with the supplied instances. */
	void LoadObjectives(const TArray<ALimenObjective*>& InObjectives);

	/** @brief Returns the objectives currently tracked by this component. */
	UFUNCTION(BlueprintCallable, Category="Limen|Objective Component")
	const TArray<ALimenObjective*>& GetObjectives() const;

protected:
	/** @brief Stops tracking an objective and removes its event bindings. */
	void UntrackObjective(ALimenObjective* NewObjective);
	/** @brief Stops tracking all objectives. */
	void ResetObjectives();
	
private:
	/** @brief Objective instances currently tracked by this component. */
	UPROPERTY()
	TArray<ALimenObjective*> ObjectivesList;

	/** @brief Checks whether an equivalent objective is already in the tracked list. */
	bool ObjectiveAlreadyExist(const ALimenObjective* InTest) const;

	/** @brief Subscribes to the events of a newly tracked objective. */
	void BindObjectiveDelegates(ALimenObjective* Objective);
	/** @brief Removes the event subscriptions of an objective that is no longer tracked. */
	void UnbindObjectiveDelegates(ALimenObjective* Objective);

	/** @brief Handles updates from a tracked objective. */
	UFUNCTION()
	void ObjectiveUpdated(ALimenObjective* InObjective, const FObjectiveData& NewData);
	/** @brief Handles completion of a tracked objective. */
	UFUNCTION()
	void ObjectiveCompleted(ALimenObjective* InObjective, const FObjectiveData& NewData);
};

// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "Utils/PuzzleHelpers.h"
#include "DataAssets/LimenPuzzleDefinition.h"
#include "LimenPuzzleController.generated.h"


class ULimenPuzzleElementComponent;
class UPuzzleDefinition;

/** @brief Broadcast when the controller's solved state changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPuzzleStateDelegate, bool, bIsSolved);
/** @brief Broadcast when a puzzle element changes and the puzzle is reevaluated. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPuzzleDelegate, ULimenPuzzleController*, Component);

/** @brief Evaluates a configured puzzle graph and replicates its solved state. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENMODULARPUZZLES_API ULimenPuzzleController : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when the replicated solved state changes. */
	UPROPERTY(BlueprintAssignable)
	FPuzzleStateDelegate OnPuzzleStateChanged;
	/** @brief Broadcast when puzzle elements cause the graph to be reevaluated. */
	UPROPERTY(BlueprintAssignable)
	FPuzzleDelegate OnPuzzleElementUpdated;

	/** @brief Creates the puzzle controller component. */
	ULimenPuzzleController();
	/** @brief Registers the solved state for replication. */
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	/** @brief Binds puzzle elements and initializes puzzle evaluation. */
	virtual void BeginPlay() override;
	/** @brief Removes runtime bindings when the component leaves play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** @brief Returns puzzle completion as a normalized value (zero or one). */
	UFUNCTION(BlueprintCallable)
	float GetCompletionNormalized() const;

	/** @brief Clears timer state for the specified graph node and reevaluates the puzzle (authority only). */
	UFUNCTION(BlueprintCallable)
	void ResetTimerGate(FName NodeId);

protected:
	/** @brief Data asset describing the puzzle elements and evaluation graph. */
	UPROPERTY(EditAnywhere, Category="Puzzle")
	TObjectPtr<UPuzzleDefinition> PuzzleDefinition;

	/** @brief Handles replication of the solved state and notifies listeners. */
	UFUNCTION()
	virtual void OnRep_PuzzleState();
	/** @brief Recomputes the puzzle after an element value changes. */
	UFUNCTION()
	virtual void AnyPuzzleElementChanged();

private:
	/** @brief Replicated result of evaluating the configured puzzle output. */
	UPROPERTY(ReplicatedUsing=OnRep_PuzzleState)
	bool bSolved = false;

	/** @brief Memoized boolean results for the current graph evaluation. */
	TMap<FName, bool> CachedStateValues;
	/** @brief Strong reference retaining the configured definition during play. */
	TStrongObjectPtr<UPuzzleDefinition> PuzzleDefinitionPtr;
	/** @brief Runtime timing data for timer-gate nodes. */
	TMap<FName, FTimerGateState> TimerStates;
	/** @brief Pending one-shot reevaluation timers for timer-gate nodes. */
	TMap<FName, FTimerHandle> TimerHandles;
	/** @brief Puzzle elements bound to this controller. */
	TArray<TWeakObjectPtr<ULimenPuzzleElementComponent>> PuzzleElements;

	/** @brief Finds puzzle elements and binds their activation/deactivation events. */
	void BindElements();
	/** @brief Evaluates the graph node or element identified by Id. */
	bool EvalElementOrNode(const FName& Id);
	/** @brief Returns the cached boolean value associated with Id. */
	bool EvalCached(const FName& Id);
	/** @brief Recomputes and updates the overall solved state. */
	void Recompute();
	/** @brief Evaluates a timer gate from its input states and configured timing. */
	bool TimerGate(const FName& NodeId, const TArray<bool>& Inputs);
	/** @brief Schedules a reevaluation of the puzzle after Delay seconds for a timer-gate node. */
	void ScheduleGateTimer(const FName& NodeId, float Delay);
	/** @brief Cancels the pending reevaluation of a timer-gate node. */
	void ClearGateTimer(const FName& NodeId);

	/** @brief Handles component activation and optional reset of a puzzle element. */
	UFUNCTION()
	void AnyComponentActivated(UActorComponent* Component, bool bReset);
	/** @brief Handles component deactivation of a puzzle element. */
	UFUNCTION()
	void AnyComponentDeactivated(UActorComponent* Component);
};

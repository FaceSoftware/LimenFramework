// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/ValueOrBBKey.h"
#include "Runtime/AIModule/Classes/BehaviorTree/BTService.h"
#include "BTService_Timer.generated.h"

/**
 * @brief Behavior tree service that runs a configurable timer and sets a blackboard key when it elapses.
 * The timer duration can be bound to a blackboard key, and the service can either fire once or loop.
 */
UCLASS()
class LIMENCORE_API UBTService_Timer : public UBTService
{
	GENERATED_BODY()

public:
	/** @brief Sets default node name, tick interval, duration (5s), and non-looping behavior. */
	UBTService_Timer();
    /** @brief Returns the size of the per-instance timer memory stored by the behavior tree. */
    virtual uint16 GetInstanceMemorySize() const override { return sizeof(FTimerMem); }
    /** @brief Resolves the DoneKey blackboard key against the tree's blackboard asset. */
    virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
    /** @brief Starts (or restarts) the deadline using the current duration and clears the DoneKey value. */
    virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;\
	/**
	 * @brief Checks the deadline each tick; when reached, sets DoneKey to true and either restarts
	 * the timer (when looping) or marks the service as fired.
	 */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
    /** @brief Cancels the deadline and resets DoneKey to false when the node ceases to be relevant. */
    virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	

protected:
	/** @brief Timer duration in seconds; may be overridden by a blackboard key. */
	UPROPERTY(EditAnywhere, Category="Timer")
	FValueOrBBKey_Float Duration;
	/** @brief Whether the timer restarts automatically after each elapsed period. */
	UPROPERTY(EditAnywhere, Category="Timer")
	bool bLoop;
	/** @brief Blackboard key set to true while the timer has elapsed and false otherwise. */
	UPROPERTY(EditAnywhere, Category="Blackboard")
	FBlackboardKeySelector DoneKey;

	/** @brief Per-instance node memory holding the current deadline and fired state. */
	struct FTimerMem { float Deadline = -1.f; bool bFired = false; };

private:
};

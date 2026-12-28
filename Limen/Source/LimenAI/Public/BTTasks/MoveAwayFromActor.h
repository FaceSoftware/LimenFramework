// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "MoveAwayFromActor.generated.h"

/** Behavior-tree task that requests movement away from a blackboard target. */
UCLASS()
class LIMENAI_API UMoveAwayFromActor : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** Initializes the default search radius. */
	UMoveAwayFromActor();
	/** Finds a navigable destination away from the target and requests movement to it. */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:

private:
	friend struct FLimenAITestAccess;
	/** Blackboard object key containing the actor to move away from. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector TargetActor;
	/** Cached actor pointer retained by the task type. */
	UPROPERTY()
	TObjectPtr<AActor> Actor;

	/** Radius used when choosing a navigable destination and issuing the move request. */
	UPROPERTY(EditAnywhere)
	float Radius;
	
};

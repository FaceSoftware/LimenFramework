// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_LimenDeactivateAbility.generated.h"

/** Behavior-tree task that requests deactivation of the ability stored in a blackboard object key. */
UCLASS()
class LIMENABILITYSYSTEM_API UBTTask_LimenDeactivateAbility : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** Creates the task and restricts its key to active-ability objects. */
	UBTTask_LimenDeactivateAbility();

	/** Resolves the selected ability key against the behavior tree's blackboard. */
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	/** Deactivates the selected ability using the behavior tree owner and its pawn. */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	/** Blackboard object key containing the ability to deactivate. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector AbilityInstance;
};

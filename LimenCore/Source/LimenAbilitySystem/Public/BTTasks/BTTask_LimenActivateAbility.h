// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_LimenActivateAbility.generated.h"

/** Behavior-tree task that requests activation of the ability stored in a blackboard object key. */
UCLASS()
class LIMENABILITYSYSTEM_API UBTTask_LimenActivateAbility : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** Creates the task and restricts its key to active-ability objects. */
	UBTTask_LimenActivateAbility();
	/** Resolves the selected ability key against the behavior tree's blackboard. */
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	/** Activates the selected ability using the behavior tree owner and its pawn. */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	/** Blackboard object key containing the ability to activate. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector AbilityInstance;
};

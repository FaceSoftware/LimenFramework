// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/ValueOrBBKey.h"
#include "LimenBTTask_SetFastMovement.generated.h"


/**
 * @brief Behavior tree task that toggles sprint mode on the pawn's Limen movement component.
 */
UCLASS()
class LIMENLOCOMOTION_API ULimenBTTask_SetFastMovement : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** @brief Sets the pawn's sprint mode from Activate and succeeds when the movement component is found. */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	/** @brief Whether sprint should be active; can be a literal value or a blackboard key. */
	UPROPERTY(EditAnywhere)
	FValueOrBBKey_Bool Activate;

};

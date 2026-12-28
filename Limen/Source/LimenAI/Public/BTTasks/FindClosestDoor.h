// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "FindClosestDoor.generated.h"

/** Finds the nearest in-range interactable door and stores it in the blackboard. */
UCLASS()
class LIMENAI_API UFindClosestDoor : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** Searches the pawn's in-range interactables and writes the nearest door to the selected key. */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	/** Blackboard object key receiving the nearest eligible door, or null if none is found. */
	UPROPERTY(EditAnywhere, Category="Blackboard")
	FBlackboardKeySelector DoorActor;
};
